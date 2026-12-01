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
    var local_66: vec3<f32>;
    var lamp_alive: f32 = 1f;
    var is_front: bool;
    var is_left: bool;
    var local_67: f32;
    var local_68: f32;
    var local_69: f32;
    var corner_dmg: f32;
    var lf: f32;
    var lr: f32;
    var ll: f32;
    var lri: f32;
    var shatter: f32;
    var peak: f32;
    var lens_detail: f32;
    var ang: f32;
    var local_70: f32;
    var local_71: vec3<f32>;
    var head_amt: f32;
    var gauge_scale: f32;
    var local_72: f32;
    var needle_emit: f32;
    var local_73: f32;
    var local_74: vec2<f32>;
    var muv_2: vec2<f32>;
    var mfd_lit: vec3<f32>;
    var local_75: f32;
    var mfd_gain: f32;
    var local_76: vec3<f32>;
    var dial_bg: vec3<f32>;
    var local_77: vec3<f32>;
    var mark: vec3<f32>;
    var local_78: f32;
    var dial_emit: f32;
    var local_79: f32;
    var local_80: vec3<f32>;
    var fallback_col: vec3<f32>;
    var surround_a: f32;
    var mint_excess: f32;
    var keep_dial: f32;
    var local_81: vec3<f32>;
    var local_82: f32;
    var mud_n: f32;
    var mud: f32;
    var local_83: vec3<f32>;
    var local_84: vec3<f32>;
    var local_85: vec3<f32>;
    var local_86: vec3<f32>;
    var rim_default: vec3<f32>;
    var local_87: vec3<f32>;
    var rim_xml_tint: vec3<f32>;
    var local_88: vec3<f32>;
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
    var local_89: f32;
    var wblur_1: f32;
    var duv_2: vec2<f32>;
    var acc_1: vec3<f32>;
    var span_1: f32;
    var k_2: i32 = -3i;
    var a_2: f32;
    var ca_1: f32;
    var sa_1: f32;
    var ruv_1: vec2<f32>;
    var local_90: vec3<f32>;
    var local_91: vec3<f32>;
    var ao: vec3<f32>;
    var local_92: vec3<f32>;
    var uc: vec3<f32>;
    var z_front: f32;
    var z_rear: f32;
    var x_left: f32;
    var x_right: f32;
    var local_dmg: f32;
    var dmg_amt: f32;
    var local_93: f32;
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
    var local_94: vec3<f32>;
    var local_95: vec3<f32>;
    var sun_col_1: vec3<f32>;
    var local_96: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_97: vec3<f32>;
    var gnd_col_1: vec3<f32>;
    var local_98: vec3<f32>;
    var world_gnd: vec3<f32>;
    var local_99: f32;
    var shadow_scale: f32;
    var local_100: f32;
    var raw_lit: f32;
    var term_w: f32;
    var local_101: f32;
    var ibl_amb: f32;
    var sh_amb_tint: vec3<f32>;
    var local_102: i32;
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
    var local_103: i32;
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
    var local_104: f32;
    var damp: f32;
    var fill: vec3<f32>;
    var colour_2: vec3<f32>;
    var u_lo_3: f32 = 0.338f;
    var u_hi_3: f32 = 0.662f;
    var u_loc: f32;
    var v_loc: f32;
    var muv_3: vec2<f32>;
    var n_coat: vec3<f32>;
    var peel_fade: f32;
    var an_p: vec3<f32>;
    var local_105: vec2<f32>;
    var local_106: vec2<f32>;
    var puv: vec2<f32>;
    var gp_1: vec2<f32>;
    var p0_: f32;
    var g_peel: vec2<f32>;
    var r_coat: vec3<f32>;
    var nv_c: f32;
    var nl_c: f32;
    var nh_c: f32;
    var is_inst: bool;
    var local_107: f32;
    var p_fidx: f32;
    var local_108: f32;
    var p_fscl: f32;
    var local_109: f32;
    var p_cube: f32;
    var f0_ratio: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var local_110: f32;
    var coat_env_scale: f32;
    var coat_refl: vec3<f32>;
    var coat_ggx: f32;
    var local_111: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var basecoat: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_112: vec4<f32>;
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
    var local_113: vec3<f32>;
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
    var local_114: f32;
    var rear_h: f32;
    var local_115: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var local_116: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var out_a: f32;
    var post_premul: bool = false;
    var local_117: f32;
    var local_118: f32;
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
                    let _e689 = t1_;
                    base = _e689.xyz;
                }
            }
            let _e691 = kAllowOpaqueMats;
            let _e692 = klass;
            if (_e691 && (_e692 == kPaint)) {
                {
                    let _e695 = draw_tint;
                    paint_col = _e695.xyz;
                    let _e698 = kIsInstPass;
                    let _e699 = flags;
                    let _e705 = v_instance_1;
                    let _e709 = global.car_instances[_e705].lamp_rgb[0];
                    if ((_e698 || ((_e699 & kFlagInstanced) != 0u)) && (_e709.w > 0.5f)) {
                        {
                            let _e715 = v_instance_1;
                            let _e719 = global.car_instances[_e715].lamp_rgb[0];
                            paint_col = _e719.xyz;
                        }
                    }
                    let _e721 = kIsInstPass;
                    let _e723 = flags;
                    let _e728 = frame;
                    let _e736 = submat;
                    let _e740 = submat;
                    let _e744 = submat;
                    let _e749 = frame.region_finish[(_e744 - 1u)];
                    use_reg = ((((!(_e721) && (((_e723 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e728.drive.w < 0.5f)))) && (_e736 >= 1u)) && (_e740 <= 3u)) && (_e749.w > 0.5f));
                    let _e755 = use_reg;
                    if _e755 {
                        let _e756 = submat;
                        let _e761 = frame.region_finish[(_e756 - 1u)];
                        local_52 = _e761;
                    } else {
                        let _e762 = frame;
                        local_52 = _e762.paint_finish;
                    }
                    let _e765 = local_52;
                    reg_fin = _e765;
                    let _e767 = use_reg;
                    if _e767 {
                        let _e768 = submat;
                        let _e773 = frame.region_two_tone[(_e768 - 1u)];
                        local_53 = _e773;
                    } else {
                        let _e774 = frame;
                        local_53 = _e774.paint_two_tone;
                    }
                    let _e777 = local_53;
                    reg_tt = _e777;
                    let _e779 = kIsInstPass;
                    if _e779 {
                        let _e780 = draw;
                        if (_e780.params.w > 0.5f) {
                            let _e785 = draw;
                            local_55 = (i32((_e785.params.w + 0.5f)) - 1i);
                        } else {
                            let _e793 = flags;
                            if ((_e793 & kFlagMetallic) != 0u) {
                                local_54 = 1i;
                            } else {
                                local_54 = 0i;
                            }
                            let _e800 = local_54;
                            local_55 = _e800;
                        }
                        let _e802 = local_55;
                        local_60 = _e802;
                    } else {
                        let _e803 = use_reg;
                        if _e803 {
                            let _e804 = reg_fin;
                            local_59 = i32((_e804.x + 0.5f));
                        } else {
                            let _e809 = draw;
                            if (_e809.params.w > 0.5f) {
                                let _e814 = draw;
                                local_58 = (i32((_e814.params.w + 0.5f)) - 1i);
                            } else {
                                let _e822 = flags;
                                let _e827 = frame;
                                if (((_e822 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e827.drive.w < 0.5f))) {
                                    let _e834 = frame;
                                    local_57 = i32((_e834.paint_finish.x + 0.5f));
                                } else {
                                    let _e840 = flags;
                                    if ((_e840 & kFlagMetallic) != 0u) {
                                        local_56 = 1i;
                                    } else {
                                        local_56 = 0i;
                                    }
                                    let _e847 = local_56;
                                    local_57 = _e847;
                                }
                                let _e849 = local_57;
                                local_58 = _e849;
                            }
                            let _e851 = local_58;
                            local_59 = _e851;
                        }
                        let _e853 = local_59;
                        local_60 = _e853;
                    }
                    let _e855 = local_60;
                    finish = _e855;
                    let _e857 = draw_tint;
                    xml_paint_scale = clamp(_e857.w, 0.15f, 1.85f);
                    let _e863 = finish;
                    if (_e863 == 1i) {
                        {
                            flake_boost = 1f;
                            is_clearcoat = true;
                            paint_metallic = 1f;
                            paint_scale = 0.5f;
                            gloss = 0.94f;
                            reflectivity = 0.0465f;
                        }
                    } else {
                        let _e872 = finish;
                        if (_e872 == 2i) {
                            {
                                metal = 0.04f;
                                gloss = 0.22f;
                                reflectivity = 0.025f;
                            }
                        } else {
                            let _e878 = kIsInstPass;
                            let _e880 = finish;
                            if (!(_e878) && (_e880 == 3i)) {
                                {
                                    let _e885 = nv;
                                    let _e886 = nv;
                                    sin2_t = (max((1f - (_e885 * _e886)), 0f) / 2.4025f);
                                    let _e897 = sin2_t;
                                    cos_t = sqrt(max((1f - _e897), 0f));
                                    let _e903 = reg_fin;
                                    tt_scale = max(_e903.y, 0.15f);
                                    let _e908 = reg_fin;
                                    tt_bias = _e908.z;
                                    let _e911 = reg_tt;
                                    tt_pow = max(_e911.w, 1f);
                                    let _e917 = cos_t;
                                    let _e919 = tt_pow;
                                    let _e927 = tt_scale;
                                    let _e932 = tt_bias;
                                    fres = clamp(((pow((1f - _e917), clamp((_e919 * 0.25f), 0.8f, 5f)) * (1.35f + (_e927 * 2.2f))) + _e932), 0f, 1f);
                                    let _e938 = paint_col;
                                    let _e939 = reg_tt;
                                    let _e941 = fres;
                                    paint_col = mix(_e938, _e939.xyz, vec3(_e941));
                                    flake_boost = 1.15f;
                                    is_clearcoat = true;
                                    paint_metallic = 1f;
                                    paint_scale = 0.5f;
                                    gloss = 0.95f;
                                    reflectivity = 0.0465f;
                                }
                            } else {
                                let _e950 = finish;
                                if (_e950 == 4i) {
                                    {
                                        metal = 0.94f;
                                        gloss = 0.97f;
                                        reflectivity = 0.72f;
                                    }
                                } else {
                                    let _e956 = kIsInstPass;
                                    let _e958 = finish;
                                    if (!(_e956) && (_e958 == 5i)) {
                                        {
                                            let _e962 = n_6;
                                            an_c = abs(_e962);
                                            let _e965 = an_c;
                                            let _e967 = an_c;
                                            let _e970 = an_c;
                                            let _e972 = an_c;
                                            if ((_e965.y >= _e967.x) && (_e970.y >= _e972.z)) {
                                                let _e976 = v_local_pos_1;
                                                local_62 = _e976.xz;
                                            } else {
                                                let _e978 = an_c;
                                                let _e980 = an_c;
                                                if (_e978.x >= _e980.z) {
                                                    let _e983 = v_local_pos_1;
                                                    local_61 = _e983.zy;
                                                } else {
                                                    let _e985 = v_local_pos_1;
                                                    local_61 = _e985.xy;
                                                }
                                                let _e988 = local_61;
                                                local_62 = _e988;
                                            }
                                            let _e990 = local_62;
                                            cuv = _e990;
                                            let _e992 = flags;
                                            if ((_e992 & kFlagCarbonTex) != 0u) {
                                                {
                                                    let _e996 = cuv;
                                                    cf_uv = (_e996 * 12f);
                                                    let _e1000 = cf_uv;
                                                    let _e1001 = textureSample(slot1_tex, slot1_smp, _e1000);
                                                    cf_diff = _e1001.xyz;
                                                    let _e1004 = cf_uv;
                                                    let _e1005 = textureSample(normal_map_tex, normal_map_smp, _e1004);
                                                    cf_nm = (((_e1005.xy * 2f) - vec2(1f)) * 0.85f);
                                                    let _e1016 = cf_nm;
                                                    let _e1017 = cf_nm;
                                                    cf_nz = sqrt(max((1f - dot(_e1016, _e1017)), 0.04f));
                                                    let _e1024 = T_frame;
                                                    let _e1025 = cf_nm;
                                                    let _e1028 = B_frame;
                                                    let _e1029 = cf_nm;
                                                    let _e1033 = n_6;
                                                    let _e1034 = cf_nz;
                                                    n_6 = normalize((((_e1024 * _e1025.x) + (_e1028 * _e1029.y)) + (_e1033 * _e1034)));
                                                    let _e1038 = view;
                                                    let _e1040 = n_6;
                                                    r = reflect(-(_e1038), _e1040);
                                                    let _e1042 = n_6;
                                                    let _e1043 = view;
                                                    nv = clamp(dot(_e1042, _e1043), 0f, 1f);
                                                    let _e1048 = cf_diff;
                                                    let _e1051 = paint_col;
                                                    let _e1052 = cf_diff;
                                                    paint_col = mix((_e1048 * 0.65f), ((_e1051 * _e1052) * 1.45f), vec3(0.72f));
                                                }
                                            } else {
                                                {
                                                    let _e1059 = v_local_pos_1;
                                                    let _e1063 = v_local_pos_1;
                                                    wuv = ((_e1059.xz * 55f) + (_e1063.yy * 55f));
                                                    let _e1069 = wuv;
                                                    let _e1072 = wuv;
                                                    weave = (sin(_e1069.x) * cos(_e1072.y));
                                                    let _e1077 = paint_col;
                                                    let _e1080 = paint_col;
                                                    let _e1085 = weave;
                                                    paint_col = mix((_e1077 * 0.22f), (_e1080 * 0.52f), vec3((0.5f + (0.5f * _e1085))));
                                                }
                                            }
                                            is_clearcoat = true;
                                            paint_metallic = 0.2f;
                                            paint_scale = 0.9f;
                                            gloss = 0.92f;
                                            reflectivity = 0.047f;
                                        }
                                    } else {
                                        let _e1095 = kAllowFullSpecial;
                                        let _e1096 = finish;
                                        if (_e1095 && (_e1096 == 6i)) {
                                            {
                                                let _e1100 = v_local_pos_1;
                                                let _e1104 = v_local_pos_1;
                                                let _e1108 = fbm((_e1104.xz * 6f));
                                                ring = sin((((_e1100.z * 16f) + (_e1108 * 4f)) * 3.14159f));
                                                let _e1116 = paint_col;
                                                let _e1119 = paint_col;
                                                let _e1124 = ring;
                                                paint_col = mix((_e1116 * 0.45f), (_e1119 * 1.05f), vec3((0.5f + (0.5f * _e1124))));
                                                is_clearcoat = true;
                                                paint_metallic = 0f;
                                                paint_scale = 1f;
                                                gloss = 0.78f;
                                                reflectivity = 0.047f;
                                            }
                                        } else {
                                            let _e1134 = kAllowFullSpecial;
                                            let _e1135 = finish;
                                            if (_e1134 && (_e1135 == 7i)) {
                                                {
                                                    let _e1139 = v_local_pos_1;
                                                    let _e1143 = v_local_pos_1;
                                                    let _e1149 = fbm(((_e1139.xz * 3.2f) + vec2((_e1143.y * 2.4f))));
                                                    c1_ = _e1149;
                                                    let _e1151 = v_local_pos_1;
                                                    let _e1155 = v_local_pos_1;
                                                    let _e1164 = fbm((((_e1151.xz * 5.8f) - vec2((_e1155.y * 3.1f))) + vec2(7.3f)));
                                                    c2_ = _e1164;
                                                    let _e1166 = paint_col;
                                                    dark_c = (_e1166 * 0.3f);
                                                    let _e1170 = paint_col;
                                                    let _e1171 = reg_tt;
                                                    mid_c = mix(_e1170, _e1171.xyz, vec3(0.6f));
                                                    let _e1177 = c1_;
                                                    if (_e1177 < 0.42f) {
                                                        let _e1180 = dark_c;
                                                        local_64 = _e1180;
                                                    } else {
                                                        let _e1181 = c2_;
                                                        if (_e1181 > 0.56f) {
                                                            let _e1184 = mid_c;
                                                            local_63 = _e1184;
                                                        } else {
                                                            let _e1185 = paint_col;
                                                            local_63 = _e1185;
                                                        }
                                                        let _e1187 = local_63;
                                                        local_64 = _e1187;
                                                    }
                                                    let _e1189 = local_64;
                                                    paint_col = _e1189;
                                                    metal = 0f;
                                                    gloss = 0.18f;
                                                    reflectivity = 0.02f;
                                                }
                                            } else {
                                                {
                                                    is_clearcoat = true;
                                                    reflectivity = 0.047f;
                                                    gloss = 0.95f;
                                                    let _e1196 = flags;
                                                    if ((_e1196 & kFlagMetallic) != 0u) {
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
                    let _e1203 = use_reg;
                    let _e1205 = finish;
                    let _e1208 = finish;
                    let _e1212 = finish;
                    if (!(_e1203) && (((_e1205 == 0i) || (_e1208 == 1i)) || (_e1212 == 2i))) {
                        {
                            let _e1217 = kIsInstPass;
                            let _e1219 = flags;
                            if (!(_e1217) && ((_e1219 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1224 = frame;
                                    m_scale = _e1224.paint_shader_d.y;
                                    let _e1228 = m_scale;
                                    if (_e1228 > 0.001f) {
                                        {
                                            let _e1231 = frame;
                                            m_pow = clamp(_e1231.paint_shader_c.w, 0.25f, 16f);
                                            let _e1238 = frame;
                                            m_bias = _e1238.paint_shader_d.x;
                                            let _e1243 = nv;
                                            let _e1245 = m_pow;
                                            let _e1247 = m_scale;
                                            let _e1249 = m_bias;
                                            m_t = clamp(((pow((1f - _e1243), _e1245) * _e1247) + _e1249), 0f, 1f);
                                            let _e1255 = paint_col;
                                            let _e1256 = frame;
                                            let _e1259 = m_t;
                                            let _e1261 = t0_;
                                            paint_col = mix(_e1255, _e1256.paint_shader_c.xyz, vec3((_e1259 * (1f - _e1261.w))));
                                        }
                                    }
                                }
                            } else {
                                let _e1267 = finish;
                                if (_e1267 == 1i) {
                                    {
                                        let _e1270 = paint_col;
                                        inst_flop = (_e1270 * vec3<f32>(0.58f, 0.6f, 0.68f));
                                        let _e1278 = nv;
                                        m_t_1 = clamp((pow((1f - _e1278), 3.2f) * 0.28f), 0f, 0.45f);
                                        let _e1288 = paint_col;
                                        let _e1289 = inst_flop;
                                        let _e1290 = m_t_1;
                                        let _e1292 = t0_;
                                        paint_col = mix(_e1288, _e1289, vec3((_e1290 * (1f - _e1292.w))));
                                    }
                                }
                            }
                        }
                    }
                    let _e1298 = flags;
                    if ((_e1298 & kFlagStripe) != 0u) {
                        let _e1302 = t0_;
                        let _e1304 = stripe_rgb;
                        local_65 = (_e1302.xyz * _e1304);
                    } else {
                        let _e1306 = t0_;
                        local_65 = _e1306.xyz;
                    }
                    let _e1309 = local_65;
                    texel = _e1309;
                    let _e1311 = paint_col;
                    let _e1312 = texel;
                    let _e1313 = t0_;
                    base = mix(_e1311, _e1312, vec3(_e1313.w));
                    let _e1317 = use_reg;
                    let _e1319 = draw;
                    let _e1325 = finish;
                    let _e1328 = finish;
                    let _e1332 = finish;
                    let _e1337 = xml_paint_scale;
                    if (((!(_e1317) && (_e1319.params.w <= 0.5f)) && (((_e1325 == 0i) || (_e1328 == 1i)) || (_e1332 == 2i))) && (abs((_e1337 - 1f)) > 0.01f)) {
                        {
                            let _e1344 = xml_paint_scale;
                            paint_scale = _e1344;
                        }
                    }
                    let _e1345 = paint_metallic;
                    let _e1347 = t0_;
                    paint_metallic = (_e1345 * (1f - _e1347.w));
                    let _e1351 = paint_scale;
                    let _e1353 = t0_;
                    paint_scale = mix(_e1351, 1f, _e1353.w);
                    let _e1356 = flags;
                    if ((_e1356 & kFlagRaceLivery) != 0u) {
                        {
                            let _e1360 = t0_;
                            base = _e1360.xyz;
                            paint_metallic = 0f;
                            paint_scale = 1f;
                        }
                    }
                    let _e1364 = kIsInstPass;
                    if !(_e1364) {
                        {
                            let _e1366 = flags;
                            let _e1370 = frame;
                            if (((_e1366 & kFlagLivery) != 0u) && (_e1370.options.z > 1.5f)) {
                                {
                                    let _e1376 = v_uv0_1;
                                    let _e1377 = textureSample(livery_tex, livery_smp, _e1376);
                                    liv = _e1377;
                                    let _e1379 = liv;
                                    let _e1382 = t0_;
                                    mask_a = (_e1379.w * (1f - _e1382.w));
                                    let _e1387 = base;
                                    let _e1388 = liv;
                                    let _e1390 = mask_a;
                                    base = mix(_e1387, _e1388.xyz, vec3(_e1390));
                                    let _e1393 = paint_metallic;
                                    let _e1395 = mask_a;
                                    paint_metallic = (_e1393 * (1f - (_e1395 * 0.85f)));
                                    let _e1400 = paint_scale;
                                    let _e1402 = mask_a;
                                    paint_scale = mix(_e1400, 1f, _e1402);
                                    let _e1404 = metal;
                                    let _e1406 = mask_a;
                                    metal = mix(_e1404, 0.04f, (_e1406 * 0.85f));
                                    let _e1410 = gloss;
                                    let _e1412 = mask_a;
                                    gloss = mix(_e1410, 0.9f, (_e1412 * 0.75f));
                                }
                            } else {
                                let _e1416 = flags;
                                let _e1420 = frame;
                                if (((_e1416 & kFlagLivery) != 0u) && (_e1420.options.z > 0.5f)) {
                                    {
                                        let _e1426 = base;
                                        let _e1432 = v_uv0_1;
                                        let _e1433 = textureSample(livery_tex, livery_smp, _e1432);
                                        let _e1437 = t0_;
                                        base = mix(_e1426, vec3<f32>(1f, 0f, 1f), vec3(((0.5f * _e1433.x) * (1f - _e1437.w))));
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                let _e1443 = kAllowOpaqueMats;
                let _e1444 = klass;
                if (_e1443 && (_e1444 == kCaliper)) {
                    {
                        let _e1447 = draw_tint;
                        let _e1449 = t0_;
                        let _e1451 = t0_;
                        base = mix(_e1447.xyz, _e1449.xyz, vec3(_e1451.w));
                        gloss = 0.65f;
                    }
                } else {
                    let _e1456 = kAllowOpaqueMats;
                    let _e1457 = klass;
                    if (_e1456 && (_e1457 == kLamp)) {
                        {
                            let _e1460 = flags;
                            if ((_e1460 & kFlagSlot1_) != 0u) {
                                let _e1464 = t1_;
                                local_66 = _e1464.xyz;
                            } else {
                                let _e1466 = t0_;
                                local_66 = _e1466.xyz;
                            }
                            let _e1469 = local_66;
                            base = _e1469;
                            reflectivity = 0.3f;
                            gloss = 0.85f;
                            metal = 0.5f;
                            let _e1475 = kIsInstPass;
                            let _e1477 = flags;
                            if (!(_e1475) && ((_e1477 & kFlagInstanced) == 0u)) {
                                {
                                    let _e1482 = v_local_pos_1;
                                    is_front = (_e1482.z < 0f);
                                    let _e1487 = v_local_pos_1;
                                    is_left = (_e1487.x < 0f);
                                    let _e1492 = is_front;
                                    if _e1492 {
                                        let _e1493 = is_left;
                                        if _e1493 {
                                            let _e1494 = frame;
                                            local_67 = _e1494.damage_corners.x;
                                        } else {
                                            let _e1497 = frame;
                                            local_67 = _e1497.damage_corners.y;
                                        }
                                        let _e1501 = local_67;
                                        local_69 = _e1501;
                                    } else {
                                        let _e1502 = is_left;
                                        if _e1502 {
                                            let _e1503 = frame;
                                            local_68 = _e1503.damage_corners.z;
                                        } else {
                                            let _e1506 = frame;
                                            local_68 = _e1506.damage_corners.w;
                                        }
                                        let _e1510 = local_68;
                                        local_69 = _e1510;
                                    }
                                    let _e1512 = local_69;
                                    corner_dmg = _e1512;
                                    let _e1514 = corner_dmg;
                                    let _e1517 = frame;
                                    if ((_e1514 <= 0.001f) && (_e1517.damage_dirt.w > 0.01f)) {
                                        {
                                            let _e1525 = v_local_pos_1;
                                            let _e1529 = frame;
                                            lf = (smoothstep(0.55f, 1.75f, -(_e1525.z)) * _e1529.damage_zones.x);
                                            let _e1536 = v_local_pos_1;
                                            let _e1539 = frame;
                                            lr = (smoothstep(0.55f, 1.75f, _e1536.z) * _e1539.damage_zones.y);
                                            let _e1546 = v_local_pos_1;
                                            let _e1550 = frame;
                                            ll = (smoothstep(0.35f, 0.88f, -(_e1546.x)) * _e1550.damage_zones.z);
                                            let _e1557 = v_local_pos_1;
                                            let _e1560 = frame;
                                            lri = (smoothstep(0.35f, 0.88f, _e1557.x) * _e1560.damage_zones.w);
                                            let _e1565 = lf;
                                            let _e1566 = lr;
                                            let _e1570 = ll;
                                            let _e1571 = lri;
                                            let _e1579 = frame;
                                            corner_dmg = (clamp(((max(_e1565, _e1566) * 0.72f) + (max(_e1570, _e1571) * 0.35f)), 0f, 1f) * _e1579.damage_dirt.w);
                                        }
                                    }
                                    let _e1583 = corner_dmg;
                                    if (_e1583 >= 0.45f) {
                                        {
                                            let _e1588 = corner_dmg;
                                            shatter = smoothstep(0.45f, 0.78f, _e1588);
                                            lamp_alive = 0f;
                                            let _e1592 = base;
                                            let _e1595 = shatter;
                                            base = (_e1592 * mix(0.55f, 0.25f, _e1595));
                                            let _e1598 = gloss;
                                            let _e1601 = shatter;
                                            gloss = (_e1598 * mix(0.45f, 0.18f, _e1601));
                                        }
                                    } else {
                                        let _e1604 = corner_dmg;
                                        if (_e1604 > 0.22f) {
                                            {
                                                let _e1611 = corner_dmg;
                                                lamp_alive = mix(1f, 0.65f, smoothstep(0.22f, 0.45f, _e1611));
                                            }
                                        }
                                    }
                                }
                            }
                            let _e1614 = flags;
                            if ((_e1614 & kFlagLampEmissive) != 0u) {
                                {
                                    let _e1618 = base;
                                    let _e1620 = base;
                                    let _e1622 = base;
                                    peak = max(_e1618.x, max(_e1620.y, _e1622.z));
                                    let _e1631 = peak;
                                    lens_detail = mix(0.65f, 1.3f, smoothstep(0.02f, 0.6f, _e1631));
                                    let _e1637 = nv;
                                    ang = (0.65f + (0.35f * pow(_e1637, 0.85f)));
                                    let _e1643 = draw_tint;
                                    let _e1645 = lens_detail;
                                    let _e1647 = ang;
                                    if kLinearOut {
                                        local_70 = 1.85f;
                                    } else {
                                        local_70 = 0.95f;
                                    }
                                    let _e1652 = local_70;
                                    let _e1654 = lamp_alive;
                                    emissive = ((((_e1643.xyz * _e1645) * _e1647) * _e1652) * _e1654);
                                }
                            }
                        }
                    } else {
                        let _e1656 = kAllowOpaqueMats;
                        let _e1657 = klass;
                        let _e1659 = kAllowFullSpecial;
                        let _e1660 = klass;
                        if (_e1656 && ((_e1657 == kInterior) || (_e1659 && (_e1660 == kGauge)))) {
                            {
                                let _e1665 = flags;
                                if ((_e1665 & kFlagSlot1_) != 0u) {
                                    let _e1669 = t1_;
                                    local_71 = _e1669.xyz;
                                } else {
                                    let _e1671 = t0_;
                                    local_71 = _e1671.xyz;
                                }
                                let _e1674 = local_71;
                                base = _e1674;
                                let _e1675 = frame;
                                head_amt = clamp(_e1675.cockpit_mfd_ext.w, 0f, 1f);
                                let _e1682 = frame;
                                gauge_scale = clamp((_e1682.paint_shader_d.w / 3f), 0f, 3f);
                                let _e1691 = kAllowFullSpecial;
                                let _e1692 = submat;
                                if (_e1691 && (_e1692 == 15u)) {
                                    {
                                        let _e1700 = base;
                                        base = mix(vec3<f32>(0.78f, 0.12f, 0.025f), _e1700, vec3(0.25f));
                                        let _e1704 = flags;
                                        if ((_e1704 & kFlagLampEmissive) != 0u) {
                                            let _e1708 = draw_tint;
                                            let _e1710 = draw_tint;
                                            let _e1712 = draw_tint;
                                            local_72 = (max(_e1708.x, max(_e1710.y, _e1712.z)) * 0.35f);
                                        } else {
                                            let _e1718 = head_amt;
                                            let _e1719 = gauge_scale;
                                            local_72 = (_e1718 * _e1719);
                                        }
                                        let _e1722 = local_72;
                                        needle_emit = _e1722;
                                        let _e1728 = needle_emit;
                                        if kLinearOut {
                                            local_73 = 0.85f;
                                        } else {
                                            local_73 = 0.65f;
                                        }
                                        let _e1733 = local_73;
                                        emissive = ((vec3<f32>(0.95f, 0.18f, 0.04f) * _e1728) * _e1733);
                                        gloss = 0.35f;
                                    }
                                } else {
                                    let _e1736 = kAllowFullSpecial;
                                    let _e1737 = submat;
                                    if (_e1736 && (_e1737 == 16u)) {
                                        {
                                            let _e1741 = draw;
                                            let _e1746 = draw;
                                            if ((_e1741.uv1_.y > 0.01f) && (_e1746.uv1_.w > 0.01f)) {
                                                let _e1752 = v_local_pos_1;
                                                let _e1754 = draw;
                                                let _e1758 = draw;
                                                local_74 = clamp(((_e1752.xy - _e1754.uv1_.xz) * _e1758.uv1_.yw), vec2(0f), vec2(1f));
                                            } else {
                                                let _e1767 = v_uv0_1;
                                                local_74 = clamp(_e1767, vec2(0f), vec2(1f));
                                            }
                                            let _e1774 = local_74;
                                            muv_2 = _e1774;
                                            let _e1776 = muv_2;
                                            let _e1777 = eval_cockpit_mfd(_e1776);
                                            mfd_lit = _e1777;
                                            let _e1783 = mfd_lit;
                                            base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e1783 * 0.15f));
                                            if kLinearOut {
                                                local_75 = 0.72f;
                                            } else {
                                                local_75 = 0.65f;
                                            }
                                            let _e1790 = local_75;
                                            mfd_gain = _e1790;
                                            let _e1792 = mfd_lit;
                                            let _e1793 = mfd_gain;
                                            emissive = (_e1792 * _e1793);
                                            gloss = 0.88f;
                                            reflectivity = 0.06f;
                                        }
                                    } else {
                                        let _e1797 = kAllowFullSpecial;
                                        let _e1798 = submat;
                                        if (_e1797 && (_e1798 == 17u)) {
                                            {
                                                let _e1802 = flags;
                                                if ((_e1802 & kFlagNoSlot0_) == 0u) {
                                                    let _e1806 = t0_;
                                                    local_76 = (_e1806.xyz * 0.35f);
                                                } else {
                                                    local_76 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                }
                                                let _e1815 = local_76;
                                                dial_bg = _e1815;
                                                let _e1817 = flags;
                                                if ((_e1817 & kFlagSlot1_) != 0u) {
                                                    let _e1821 = t1_;
                                                    local_77 = _e1821.xyz;
                                                } else {
                                                    local_77 = vec3(0f);
                                                }
                                                let _e1826 = local_77;
                                                mark = _e1826;
                                                let _e1828 = dial_bg;
                                                let _e1829 = mark;
                                                base = max(_e1828, (_e1829 * 0.58f));
                                                let _e1833 = flags;
                                                if ((_e1833 & kFlagLampEmissive) != 0u) {
                                                    let _e1837 = draw_tint;
                                                    let _e1839 = draw_tint;
                                                    let _e1841 = draw_tint;
                                                    local_78 = (max(_e1837.x, max(_e1839.y, _e1841.z)) * 0.38f);
                                                } else {
                                                    let _e1847 = head_amt;
                                                    let _e1848 = gauge_scale;
                                                    local_78 = (_e1847 * _e1848);
                                                }
                                                let _e1851 = local_78;
                                                dial_emit = _e1851;
                                                let _e1853 = mark;
                                                let _e1854 = dial_emit;
                                                if kLinearOut {
                                                    local_79 = 1.15f;
                                                } else {
                                                    local_79 = 0.9f;
                                                }
                                                let _e1859 = local_79;
                                                emissive = ((_e1853 * _e1854) * _e1859);
                                                gloss = 0.32f;
                                            }
                                        } else {
                                            let _e1862 = kAllowFullSpecial;
                                            let _e1864 = klass;
                                            if (!(_e1862) || (_e1864 == kInterior)) {
                                                {
                                                    let _e1867 = flags;
                                                    if ((_e1867 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e1871 = t1_;
                                                            let _e1873 = draw_tint;
                                                            base = (_e1871.xyz * _e1873.xyz);
                                                        }
                                                    } else {
                                                        {
                                                            let _e1876 = submat;
                                                            if (_e1876 == 5u) {
                                                                local_80 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                            } else {
                                                                local_80 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                            }
                                                            let _e1888 = local_80;
                                                            fallback_col = _e1888;
                                                            let _e1890 = fallback_col;
                                                            let _e1891 = draw_tint;
                                                            base = (_e1890 * _e1891.xyz);
                                                        }
                                                    }
                                                    let _e1894 = submat;
                                                    if (_e1894 == 5u) {
                                                        {
                                                            metal = 0.6f;
                                                            gloss = 0.65f;
                                                            reflectivity = 0.22f;
                                                        }
                                                    } else {
                                                        let _e1900 = submat;
                                                        if (_e1900 == 19u) {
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
                                                    let _e1906 = flags;
                                                    if ((_e1906 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e1912 = t1_;
                                                            surround_a = smoothstep(0.15f, 0.55f, _e1912.w);
                                                            let _e1918 = t1_;
                                                            let _e1920 = t1_;
                                                            let _e1928 = t1_;
                                                            let _e1934 = t1_;
                                                            mint_excess = ((smoothstep(0.04f, 0.16f, (_e1918.y - (_e1920.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e1928.y)) * smoothstep(0.08f, 0.22f, _e1934.z));
                                                            let _e1939 = surround_a;
                                                            let _e1941 = mint_excess;
                                                            keep_dial = (_e1939 * (1f - (_e1941 * 0.94f)));
                                                            let _e1951 = base;
                                                            let _e1952 = keep_dial;
                                                            base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e1951, vec3(_e1952));
                                                            let _e1955 = flags;
                                                            if ((_e1955 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e1959 = base;
                                                                    let _e1960 = draw_tint;
                                                                    let _e1963 = keep_dial;
                                                                    emissive = ((_e1959 * _e1960.xyz) * _e1963);
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        let _e1965 = flags;
                                                        if ((_e1965 & kFlagLampEmissive) != 0u) {
                                                            {
                                                                let _e1969 = base;
                                                                let _e1970 = draw_tint;
                                                                emissive = (_e1969 * _e1970.xyz);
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
                            let _e1974 = kAllowOpaqueMats;
                            let _e1975 = klass;
                            if (_e1974 && (_e1975 == kTyre)) {
                                {
                                    let _e1978 = flags;
                                    if ((_e1978 & kFlagSlot1_) != 0u) {
                                        let _e1982 = t1_;
                                        local_81 = _e1982.xyz;
                                    } else {
                                        local_81 = vec3(0.035f);
                                    }
                                    let _e1987 = local_81;
                                    base = _e1987;
                                    let _e1988 = kIsInstPass;
                                    let _e1990 = flags;
                                    let _e1995 = frame;
                                    if ((!(_e1988) && ((_e1990 & kFlagInstanced) == 0u)) && (_e1995.damage_dirt.y > 0.01f)) {
                                        {
                                            let _e2001 = kIsPlayerDrive;
                                            if _e2001 {
                                                let _e2004 = v_local_pos_1;
                                                let _e2008 = v_local_pos_1;
                                                let _e2015 = v_local_pos_1;
                                                local_82 = (0.5f + ((0.5f * sin(((_e2004.y * 34f) + (_e2008.z * 29f)))) * cos((_e2015.x * 23f))));
                                            } else {
                                                let _e2022 = v_local_pos_1;
                                                let _e2026 = v_local_pos_1;
                                                let _e2030 = v_local_pos_1;
                                                let _e2037 = fbm(((_e2022.yz * 18f) + vec2<f32>((_e2026.x * 14f), (-(_e2030.x) * 11f))));
                                                local_82 = _e2037;
                                            }
                                            let _e2039 = local_82;
                                            mud_n = _e2039;
                                            let _e2041 = frame;
                                            let _e2046 = mud_n;
                                            mud = clamp((_e2041.damage_dirt.y * (0.55f + (0.65f * _e2046))), 0f, 0.88f);
                                            let _e2054 = base;
                                            let _e2059 = mud;
                                            base = mix(_e2054, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2059));
                                        }
                                    }
                                    reflectivity = 0.035f;
                                    gloss = 0.18f;
                                }
                            } else {
                                let _e2064 = kAllowOpaqueMats;
                                let _e2065 = kIsGlassBlend;
                                let _e2067 = klass;
                                if ((_e2064 || _e2065) && (_e2067 == kRim)) {
                                    {
                                        let _e2070 = submat;
                                        if (_e2070 == 1u) {
                                            local_86 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                        } else {
                                            let _e2077 = submat;
                                            if (_e2077 == 2u) {
                                                local_85 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                            } else {
                                                let _e2084 = submat;
                                                let _e2087 = submat;
                                                if ((_e2084 == 3u) || (_e2087 == 13u)) {
                                                    local_84 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                } else {
                                                    let _e2095 = submat;
                                                    if (_e2095 == 4u) {
                                                        local_83 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                    } else {
                                                        local_83 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                    }
                                                    let _e2107 = local_83;
                                                    local_84 = _e2107;
                                                }
                                                let _e2109 = local_84;
                                                local_85 = _e2109;
                                            }
                                            let _e2111 = local_85;
                                            local_86 = _e2111;
                                        }
                                        let _e2113 = local_86;
                                        rim_default = _e2113;
                                        let _e2115 = kIsInstPass;
                                        let _e2117 = frame;
                                        let _e2123 = flags;
                                        if ((!(_e2115) && (_e2117.rim_shader.w > 0.5f)) && ((_e2123 & kFlagInstanced) == 0u)) {
                                            let _e2128 = frame;
                                            local_87 = _e2128.rim_tint_dirt.xyz;
                                        } else {
                                            local_87 = vec3(1f);
                                        }
                                        let _e2134 = local_87;
                                        rim_xml_tint = _e2134;
                                        let _e2136 = submat;
                                        let _e2139 = submat;
                                        let _e2143 = submat;
                                        if (((_e2136 == 2u) || (_e2139 == 3u)) || (_e2143 == 13u)) {
                                            let _e2147 = rim_default;
                                            local_88 = _e2147;
                                        } else {
                                            let _e2148 = rim_default;
                                            let _e2149 = draw_tint;
                                            let _e2152 = rim_xml_tint;
                                            local_88 = ((_e2148 * _e2149.xyz) * _e2152);
                                        }
                                        let _e2155 = local_88;
                                        rim_paint = _e2155;
                                        let _e2157 = draw;
                                        wblur = clamp(_e2157.params.w, 0f, 1f);
                                        let _e2164 = kAllowOpaqueMats;
                                        if _e2164 {
                                            {
                                                let _e2165 = flags;
                                                if ((_e2165 & kFlagNoSlot0_) == 0u) {
                                                    {
                                                        let _e2169 = rim_paint;
                                                        let _e2170 = t0_;
                                                        let _e2172 = t0_;
                                                        base = mix(_e2169, _e2170.xyz, vec3(_e2172.w));
                                                    }
                                                } else {
                                                    {
                                                        let _e2176 = rim_paint;
                                                        base = _e2176;
                                                    }
                                                }
                                                let _e2178 = kIsInstPass;
                                                let _e2181 = flags;
                                                let _e2186 = wblur;
                                                let _e2190 = flags;
                                                if ((((!(kMobileFast) && !(_e2178)) && ((_e2181 & kFlagHasBlurMesh) == 0u)) && (_e2186 > 0.01f)) && ((_e2190 & kFlagNoSlot0_) == 0u)) {
                                                    {
                                                        let _e2195 = v_uv0_1;
                                                        duv_1 = (_e2195 - vec2(0.5f));
                                                        let _e2200 = base;
                                                        acc = _e2200;
                                                        let _e2202 = wblur;
                                                        span = (_e2202 * 0.52f);
                                                        loop {
                                                            let _e2209 = k_1;
                                                            if !((_e2209 <= 3i)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e2216 = k_1;
                                                                if (_e2216 == 0i) {
                                                                    continue;
                                                                }
                                                                let _e2219 = k_1;
                                                                let _e2221 = span;
                                                                a_1 = (f32(_e2219) * (_e2221 / 3f));
                                                                let _e2226 = a_1;
                                                                ca = cos(_e2226);
                                                                let _e2229 = a_1;
                                                                sa = sin(_e2229);
                                                                let _e2234 = ca;
                                                                let _e2235 = duv_1;
                                                                let _e2238 = sa;
                                                                let _e2239 = duv_1;
                                                                let _e2243 = sa;
                                                                let _e2244 = duv_1;
                                                                let _e2247 = ca;
                                                                let _e2248 = duv_1;
                                                                ruv = (vec2(0.5f) + vec2<f32>(((_e2234 * _e2235.x) - (_e2238 * _e2239.y)), ((_e2243 * _e2244.x) + (_e2247 * _e2248.y))));
                                                                let _e2255 = ruv;
                                                                let _e2256 = textureSample(slot0_tex, slot0_smp, _e2255);
                                                                s0_1 = _e2256;
                                                                let _e2258 = acc;
                                                                let _e2259 = rim_paint;
                                                                let _e2260 = s0_1;
                                                                let _e2262 = s0_1;
                                                                acc = (_e2258 + mix(_e2259, _e2260.xyz, vec3(_e2262.w)));
                                                            }
                                                            continuing {
                                                                let _e2213 = k_1;
                                                                k_1 = (_e2213 + 1i);
                                                            }
                                                        }
                                                        let _e2267 = base;
                                                        let _e2268 = acc;
                                                        let _e2272 = wblur;
                                                        base = mix(_e2267, (_e2268 / vec3(7f)), vec3((_e2272 * 0.92f)));
                                                        let _e2277 = base;
                                                        let _e2278 = base;
                                                        let _e2287 = wblur;
                                                        base = mix(_e2277, (vec3(dot(_e2278, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e2287 * 0.22f)));
                                                    }
                                                }
                                            }
                                        }
                                        let _e2292 = submat;
                                        if (_e2292 == 1u) {
                                            {
                                                metal = 0.94f;
                                                gloss = 0.96f;
                                                reflectivity = 0.72f;
                                            }
                                        } else {
                                            let _e2298 = submat;
                                            if (_e2298 == 2u) {
                                                {
                                                    metal = 0.12f;
                                                    gloss = 0.22f;
                                                    reflectivity = 0.03f;
                                                }
                                            } else {
                                                let _e2304 = submat;
                                                let _e2307 = submat;
                                                if ((_e2304 == 3u) || (_e2307 == 13u)) {
                                                    {
                                                        metal = 0.65f;
                                                        gloss = 0.52f;
                                                        reflectivity = 0.24f;
                                                    }
                                                } else {
                                                    let _e2314 = submat;
                                                    if (_e2314 == 4u) {
                                                        {
                                                            metal = 0.72f;
                                                            gloss = 0.7f;
                                                            reflectivity = 0.35f;
                                                        }
                                                    } else {
                                                        {
                                                            let _e2322 = wblur;
                                                            gloss = mix(0.8f, 0.9f, _e2322);
                                                            metal = 0.66f;
                                                            let _e2325 = kIsInstPass;
                                                            let _e2327 = frame;
                                                            let _e2333 = flags;
                                                            if ((!(_e2325) && (_e2327.rim_shader.w > 0.5f)) && ((_e2333 & kFlagInstanced) == 0u)) {
                                                                let _e2339 = frame;
                                                                let _e2343 = frame;
                                                                local_89 = clamp(((0.42f * _e2339.rim_shader.y) * _e2343.rim_shader.z), 0.08f, 0.9f);
                                                            } else {
                                                                local_89 = 0.42f;
                                                            }
                                                            let _e2352 = local_89;
                                                            reflectivity = _e2352;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                } else {
                                    let _e2353 = kAllowOpaqueMats;
                                    let _e2354 = kIsGlassBlend;
                                    let _e2356 = klass;
                                    if ((_e2353 || _e2354) && (_e2356 == kChrome)) {
                                        {
                                            let _e2359 = draw;
                                            wblur_1 = clamp(_e2359.params.w, 0f, 1f);
                                            let _e2366 = kAllowOpaqueMats;
                                            if _e2366 {
                                                {
                                                    let _e2368 = kIsInstPass;
                                                    let _e2371 = flags;
                                                    let _e2376 = wblur_1;
                                                    let _e2380 = flags;
                                                    if ((((!(kMobileFast) && !(_e2368)) && ((_e2371 & kFlagHasBlurMesh) == 0u)) && (_e2376 > 0.01f)) && ((_e2380 & kFlagNoSlot0_) == 0u)) {
                                                        {
                                                            let _e2385 = v_uv0_1;
                                                            duv_2 = (_e2385 - vec2(0.5f));
                                                            let _e2390 = t0_;
                                                            acc_1 = _e2390.xyz;
                                                            let _e2393 = wblur_1;
                                                            span_1 = (_e2393 * 0.52f);
                                                            loop {
                                                                let _e2400 = k_2;
                                                                if !((_e2400 <= 3i)) {
                                                                    break;
                                                                }
                                                                {
                                                                    let _e2407 = k_2;
                                                                    if (_e2407 == 0i) {
                                                                        continue;
                                                                    }
                                                                    let _e2410 = k_2;
                                                                    let _e2412 = span_1;
                                                                    a_2 = (f32(_e2410) * (_e2412 / 3f));
                                                                    let _e2417 = a_2;
                                                                    ca_1 = cos(_e2417);
                                                                    let _e2420 = a_2;
                                                                    sa_1 = sin(_e2420);
                                                                    let _e2425 = ca_1;
                                                                    let _e2426 = duv_2;
                                                                    let _e2429 = sa_1;
                                                                    let _e2430 = duv_2;
                                                                    let _e2434 = sa_1;
                                                                    let _e2435 = duv_2;
                                                                    let _e2438 = ca_1;
                                                                    let _e2439 = duv_2;
                                                                    ruv_1 = (vec2(0.5f) + vec2<f32>(((_e2425 * _e2426.x) - (_e2429 * _e2430.y)), ((_e2434 * _e2435.x) + (_e2438 * _e2439.y))));
                                                                    let _e2446 = acc_1;
                                                                    let _e2447 = ruv_1;
                                                                    let _e2448 = textureSample(slot0_tex, slot0_smp, _e2447);
                                                                    acc_1 = (_e2446 + _e2448.xyz);
                                                                }
                                                                continuing {
                                                                    let _e2404 = k_2;
                                                                    k_2 = (_e2404 + 1i);
                                                                }
                                                            }
                                                            let _e2451 = base;
                                                            let _e2452 = acc_1;
                                                            let _e2456 = wblur_1;
                                                            base = mix(_e2451, (_e2452 / vec3(7f)), vec3((_e2456 * 0.88f)));
                                                        }
                                                    }
                                                }
                                            }
                                            gloss = 0.96f;
                                            metal = 0.92f;
                                            reflectivity = 0.8f;
                                        }
                                    } else {
                                        let _e2464 = kAllowOpaqueMats;
                                        let _e2465 = klass;
                                        if (_e2464 && (_e2465 == kWorld)) {
                                            {
                                                let _e2468 = draw_tint;
                                                base = _e2468.xyz;
                                                reflectivity = 0.02f;
                                                gloss = 0.05f;
                                            }
                                        } else {
                                            let _e2472 = kAllowOpaqueMats;
                                            let _e2473 = klass;
                                            if (_e2472 && (_e2473 == kCarbon)) {
                                                {
                                                    let _e2476 = t0_;
                                                    let _e2478 = flags;
                                                    if ((_e2478 & kFlagSlot1_) != 0u) {
                                                        let _e2482 = t1_;
                                                        local_90 = _e2482.xyz;
                                                    } else {
                                                        local_90 = vec3(1f);
                                                    }
                                                    let _e2487 = local_90;
                                                    base = (_e2476.xyz * _e2487);
                                                    is_clearcoat = true;
                                                    paint_metallic = 0.12f;
                                                    paint_scale = 0.85f;
                                                    reflectivity = 0.06f;
                                                    gloss = 0.88f;
                                                }
                                            } else {
                                                let _e2494 = kAllowOpaqueMats;
                                                let _e2495 = klass;
                                                if (_e2494 && (_e2495 == kOpaque)) {
                                                    {
                                                        let _e2498 = flags;
                                                        if ((_e2498 & kFlagGrille) != 0u) {
                                                            {
                                                                gloss = 0.25f;
                                                                reflectivity = 0.04f;
                                                            }
                                                        } else {
                                                            let _e2504 = flags;
                                                            if ((_e2504 & kFlagFlat) != 0u) {
                                                                {
                                                                    gloss = 0.15f;
                                                                    reflectivity = 0.03f;
                                                                }
                                                            } else {
                                                                let _e2510 = submat;
                                                                if (_e2510 == 18u) {
                                                                    {
                                                                        let _e2513 = flags;
                                                                        if ((_e2513 & kFlagNoSlot0_) == 0u) {
                                                                            let _e2519 = t0_;
                                                                            local_91 = mix(vec3(0.35f), clamp(_e2519.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                        } else {
                                                                            local_91 = vec3(1f);
                                                                        }
                                                                        let _e2532 = local_91;
                                                                        ao = _e2532;
                                                                        let _e2534 = flags;
                                                                        if ((_e2534 & kFlagSlot1_) != 0u) {
                                                                            let _e2542 = t1_;
                                                                            local_92 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e2542.xyz * 0.35f), vec3(0.7f));
                                                                        } else {
                                                                            local_92 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                        }
                                                                        let _e2554 = local_92;
                                                                        uc = _e2554;
                                                                        let _e2556 = uc;
                                                                        let _e2557 = ao;
                                                                        base = (_e2556 * _e2557);
                                                                        gloss = 0.1f;
                                                                        reflectivity = 0.02f;
                                                                    }
                                                                } else {
                                                                    let _e2561 = flags;
                                                                    if ((_e2561 & kFlagNoSlot0_) != 0u) {
                                                                        {
                                                                            base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                            gloss = 0.15f;
                                                                            reflectivity = 0.025f;
                                                                        }
                                                                    } else {
                                                                        let _e2571 = t0_;
                                                                        let _e2575 = n_geom;
                                                                        if ((_e2571.w < 0.1f) && (_e2575.y < -0.45f)) {
                                                                            {
                                                                                let _e2587 = t0_;
                                                                                base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e2587.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
            let _e2605 = flags;
            let _e2610 = klass;
            let _e2612 = klass;
            let _e2615 = klass;
            let _e2618 = klass;
            let _e2621 = klass;
            let _e2623 = flags;
            if ((((kCarPassMode == 0i) || (kCarPassMode == 5i)) && ((_e2605 & kFlagInstanced) == 0u)) && (((((_e2610 == kPaint) || (_e2612 == kOpaque)) || (_e2615 == kCarbon)) || (_e2618 == kRim)) || ((_e2621 == kLamp) && ((_e2623 & kFlagDamageMap) != 0u)))) {
                {
                    let _e2632 = v_local_pos_1;
                    let _e2636 = frame;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e2632.z)) * _e2636.damage_zones.x);
                    let _e2643 = v_local_pos_1;
                    let _e2646 = frame;
                    z_rear = (smoothstep(0.65f, 1.95f, _e2643.z) * _e2646.damage_zones.y);
                    let _e2653 = v_local_pos_1;
                    let _e2657 = frame;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e2653.x)) * _e2657.damage_zones.z);
                    let _e2664 = v_local_pos_1;
                    let _e2667 = frame;
                    x_right = (smoothstep(0.5f, 0.95f, _e2664.x) * _e2667.damage_zones.w);
                    let _e2672 = z_front;
                    let _e2673 = z_rear;
                    let _e2675 = x_left;
                    let _e2676 = x_right;
                    local_dmg = clamp(max(max(_e2672, _e2673), max(_e2675, _e2676)), 0f, 1f);
                    let _e2683 = local_dmg;
                    let _e2686 = frame;
                    if ((_e2683 > 0.02f) && (_e2686.damage_dirt.w > 0.01f)) {
                        {
                            let _e2692 = local_dmg;
                            let _e2693 = frame;
                            dmg_amt = clamp((_e2692 * _e2693.damage_dirt.w), 0f, 1f);
                            let _e2701 = kIsPlayerDrive;
                            if (kMobileFast || _e2701) {
                                local_93 = 0.55f;
                            } else {
                                let _e2706 = v_local_pos_1;
                                let _e2710 = v_local_pos_1;
                                let _e2715 = v_local_pos_1;
                                let _e2720 = fbm(vec2<f32>(((_e2706.z * 7.5f) + (_e2710.x * 3f)), (_e2715.y * 22f)));
                                local_93 = smoothstep(0.48f, 0.84f, _e2720);
                            }
                            let _e2723 = local_93;
                            streak = _e2723;
                            let _e2732 = flags;
                            if ((_e2732 & kFlagDamageMap) != 0u) {
                                {
                                    let _e2736 = v_uv0_1;
                                    let _e2737 = textureSample(damage_map_tex, damage_map_smp, _e2736);
                                    dm = _e2737;
                                    let _e2739 = dm;
                                    let _e2741 = t0_;
                                    alpha_delta = clamp((_e2739.w - _e2741.w), 0f, 1f);
                                    let _e2750 = dm;
                                    let _e2752 = t0_;
                                    let _e2758 = t0_;
                                    let _e2760 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e2750.xyz - _e2752.xyz))) * step(0.95f, min(_e2758.w, _e2760.w)));
                                    let _e2766 = alpha_delta;
                                    let _e2767 = opaque_delta;
                                    tex_dmg = max(_e2766, _e2767);
                                    let _e2770 = tex_dmg;
                                    let _e2773 = dmg_amt;
                                    let _e2778 = dmg_amt;
                                    scratch_mask = clamp(((_e2770 * smoothstep(0.02f, 0.55f, _e2773)) * (0.45f + (0.55f * _e2778))), 0f, 0.92f);
                                    let _e2785 = dm;
                                    dm_safe = min(_e2785.xyz, vec3(0.36f));
                                    let _e2801 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e2801)));
                                    let _e2806 = dm_safe;
                                    let _e2807 = bare_metal;
                                    let _e2810 = tex_dmg;
                                    dmg_col = mix(_e2806, _e2807, vec3((smoothstep(0.5f, 0.9f, _e2810) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e2816 = v_uv0_1;
                                    let _e2819 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e2816 * 4f));
                                    dp_4 = _e2819.xyz;
                                    let _e2822 = streak;
                                    let _e2823 = dmg_amt;
                                    scratch_mask = clamp(((_e2822 * _e2823) * 0.65f), 0f, 0.65f);
                                    let _e2834 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e2834, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e2841 = base;
                            let _e2842 = dmg_col;
                            let _e2843 = scratch_mask;
                            base = mix(_e2841, _e2842, vec3(_e2843));
                            let _e2846 = gloss;
                            let _e2848 = scratch_mask;
                            gloss = mix(_e2846, 0.14f, (_e2848 * 0.85f));
                            let _e2852 = metal;
                            let _e2856 = scratch_mask;
                            metal = mix(_e2852, 0.45f, smoothstep(0.5f, 0.88f, _e2856));
                            let _e2859 = coat_mask;
                            let _e2861 = scratch_mask;
                            coat_mask = (_e2859 * (1f - (_e2861 * 0.92f)));
                        }
                    }
                    let _e2866 = frame;
                    if (_e2866.damage_dirt.x > 0.01f) {
                        {
                            let _e2874 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e2874.y));
                            let _e2879 = v_local_pos_1;
                            let _e2883 = v_local_pos_1;
                            let _e2887 = v_local_pos_1;
                            dirt_uv = ((_e2879.xz * 0.75f) + vec2<f32>((_e2883.y * 0.9f), (_e2887.y * 0.6f)));
                            let _e2894 = dirt_uv;
                            let _e2897 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e2894 * 2.5f));
                            dpat = _e2897;
                            let _e2899 = frame;
                            has_car_dirt = ((u32((max(_e2899.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u);
                            let _e2916 = has_car_dirt;
                            let _e2917 = flags;
                            let _e2922 = klass;
                            if ((_e2916 && ((_e2917 & kFlagNoSlot0_) == 0u)) && (_e2922 != kRim)) {
                                {
                                    let _e2925 = v_uv0_1;
                                    let _e2926 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e2925);
                                    dmsk = _e2926;
                                    let _e2928 = dmsk;
                                    let _e2930 = dmsk;
                                    let _e2932 = dmsk;
                                    m_1 = clamp(max(_e2928.x, max(_e2930.y, _e2932.w)), 0.05f, 1f);
                                    let _e2939 = frame;
                                    let _e2944 = low_mask;
                                    let _e2947 = m_1;
                                    dirt = clamp(((_e2939.damage_dirt.x * mix(0.45f, 1.05f, _e2944)) * _e2947), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e2952 = dirt_uv;
                                    let _e2955 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e2952 * 1.2f));
                                    dmsk_1 = _e2955;
                                    let _e2957 = dmsk_1;
                                    let _e2959 = dmsk_1;
                                    m_1 = clamp(max(_e2957.x, _e2959.w), 0.15f, 1f);
                                    let _e2965 = frame;
                                    let _e2968 = low_mask;
                                    let _e2974 = m_1;
                                    dirt = clamp(((_e2965.damage_dirt.x * ((_e2968 * 0.85f) + 0.2f)) * _e2974), 0f, 0.88f);
                                }
                            }
                            let _e2983 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e2983.xyz * 0.45f), vec3(0.65f));
                            let _e2991 = base;
                            let _e2992 = mud_col;
                            let _e2993 = dirt;
                            base = mix(_e2991, _e2992, vec3(_e2993));
                            let _e2996 = gloss;
                            let _e2998 = dirt;
                            gloss = mix(_e2996, 0.08f, (_e2998 * 0.92f));
                            let _e3002 = metal;
                            let _e3004 = dirt;
                            metal = mix(_e3002, 0f, (_e3004 * 0.95f));
                            let _e3008 = coat_mask;
                            let _e3010 = dirt;
                            coat_mask = (_e3008 * (1f - (_e3010 * 0.95f)));
                        }
                    }
                }
            }
            let _e3017 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3017);
            let _e3020 = klass;
            let _e3022 = klass;
            if ((_e3020 == kInterior) || (_e3022 == kGauge)) {
                let _e3025 = occlusion;
                occlusion = (_e3025 * 0.72f);
            }
            let _e3028 = frame;
            key = normalize(_e3028.key_light.xyz);
            let _e3033 = view;
            let _e3034 = key;
            h_6 = normalize((_e3033 + _e3034));
            let _e3038 = n_6;
            let _e3039 = h_6;
            nh_3 = max(dot(_e3038, _e3039), 0f);
            let _e3044 = n_6;
            let _e3045 = key;
            ndl = max(dot(_e3044, _e3045), 0f);
            let _e3064 = occlusion;
            occ_refl = _e3064;
            let _e3071 = frame;
            if (kDriveMode || (_e3071.drive.w > 0.5f)) {
                {
                    let _e3077 = frame;
                    up_3 = normalize(_e3077.drive.xyz);
                    let _e3081 = frame;
                    if (_e3081.car_sun_color.w >= 0f) {
                        let _e3086 = frame;
                        local_95 = _e3086.car_sun_color.xyz;
                    } else {
                        let _e3089 = frame;
                        if (_e3089.sun_color.w >= 0f) {
                            let _e3094 = frame;
                            local_94 = (_e3094.sun_color.xyz * 0.48f);
                        } else {
                            local_94 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e3110 = local_94;
                        local_95 = _e3110;
                    }
                    let _e3112 = local_95;
                    sun_col_1 = _e3112;
                    let _e3114 = frame;
                    if (_e3114.sun_color.w >= 0f) {
                        let _e3119 = frame;
                        local_96 = _e3119.car_light_top.xyz;
                    } else {
                        local_96 = kSkyColour;
                    }
                    let _e3123 = local_96;
                    sky_col = _e3123;
                    let _e3125 = frame;
                    if (_e3125.sun_color.w >= 0f) {
                        let _e3130 = frame;
                        local_97 = _e3130.car_light_bot.xyz;
                    } else {
                        local_97 = kGroundColour;
                    }
                    let _e3134 = local_97;
                    gnd_col_1 = _e3134;
                    let _e3136 = gnd_col_1;
                    if (dot(_e3136, vec3(1f)) < 0.02f) {
                        {
                            let _e3142 = frame;
                            if (_e3142.sun_color.w >= 0f) {
                                let _e3147 = frame;
                                local_98 = _e3147.ground_color.xyz;
                            } else {
                                local_98 = kGroundColour;
                            }
                            let _e3151 = local_98;
                            world_gnd = _e3151;
                            let _e3153 = world_gnd;
                            let _e3156 = sky_col;
                            gnd_col_1 = max((_e3153 * 0.45f), (_e3156 * 0.16f));
                        }
                    }
                    let _e3160 = frame;
                    if (_e3160.sun_color.w >= 0f) {
                        let _e3165 = frame;
                        local_99 = clamp(_e3165.sun_color.w, 0f, 1f);
                    } else {
                        let _e3171 = frame;
                        local_99 = clamp(_e3171.shadow.z, 0f, 1f);
                    }
                    let _e3178 = local_99;
                    shadow_scale = _e3178;
                    let _e3180 = shadow_scale;
                    let _e3183 = ndl;
                    if ((_e3180 > 0.001f) && (_e3183 > 0f)) {
                        let _e3187 = v_position_1;
                        let _e3188 = n_geom;
                        let _e3189 = drive_shadow(_e3187, _e3188);
                        local_100 = _e3189;
                    } else {
                        local_100 = 1f;
                    }
                    let _e3192 = local_100;
                    raw_lit = _e3192;
                    let _e3196 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e3196);
                    let _e3201 = raw_lit;
                    let _e3202 = term_w;
                    let _e3204 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e3201, _e3202), _e3204);
                    let _e3206 = frame;
                    if (_e3206.sun_color.w >= 0f) {
                        let _e3211 = frame;
                        local_101 = max(_e3211.car_light_top.w, 0.01f);
                    } else {
                        local_101 = 1f;
                    }
                    let _e3218 = local_101;
                    ibl_amb = _e3218;
                    let _e3221 = lit_2;
                    let _e3223 = shadow_scale;
                    let _e3225 = shadow_ambient_tint(((1f - _e3221) * _e3223));
                    sh_amb_tint = _e3225;
                    let _e3227 = sun_col_1;
                    let _e3228 = ndl;
                    let _e3230 = lit_2;
                    let _e3234 = occlusion;
                    let _e3237 = gnd_col_1;
                    let _e3238 = sky_col;
                    let _e3241 = n_6;
                    let _e3242 = up_3;
                    let _e3248 = ibl_amb;
                    let _e3250 = occlusion;
                    let _e3252 = sh_amb_tint;
                    diffuse_light = ((((_e3227 * _e3228) * _e3230) * mix(0.6f, 1f, _e3234)) + (((mix(_e3237, _e3238, vec3((0.5f + (0.5f * dot(_e3241, _e3242))))) * _e3248) * _e3250) * _e3252));
                    if kMobileFast {
                        local_102 = 6i;
                    } else {
                        local_102 = 16i;
                    }
                    let _e3258 = local_102;
                    hl_cap = _e3258;
                    let _e3260 = headlights;
                    let _e3266 = hl_cap;
                    hl_count = min(i32((_e3260.count_night.x + 0.5f)), _e3266);
                    let _e3269 = headlights;
                    hl_night = _e3269.count_night.y;
                    let _e3273 = hl_count;
                    let _e3276 = hl_night;
                    if ((_e3273 > 0i) && (_e3276 > 0.004f)) {
                        {
                            loop {
                                let _e3285 = i_3;
                                let _e3286 = hl_count;
                                if !((_e3285 < _e3286)) {
                                    break;
                                }
                                {
                                    let _e3292 = i_3;
                                    let _e3295 = headlights.beams[_e3292];
                                    origin = _e3295.origin_range.xyz;
                                    let _e3299 = i_3;
                                    let _e3302 = headlights.beams[_e3299];
                                    range = _e3302.origin_range.w;
                                    let _e3306 = v_position_1;
                                    let _e3307 = origin;
                                    to_p = (_e3306 - _e3307);
                                    let _e3310 = to_p;
                                    let _e3311 = to_p;
                                    d2_1 = dot(_e3310, _e3311);
                                    let _e3314 = d2_1;
                                    let _e3315 = range;
                                    let _e3316 = range;
                                    let _e3319 = d2_1;
                                    if ((_e3314 >= (_e3315 * _e3316)) || (_e3319 < 1.2f)) {
                                        continue;
                                    }
                                    let _e3323 = i_3;
                                    let _e3326 = headlights.beams[_e3323];
                                    bdir = _e3326.dir_power.xyz;
                                    let _e3330 = to_p;
                                    let _e3331 = bdir;
                                    if (dot(_e3330, _e3331) <= 0.35f) {
                                        continue;
                                    }
                                    let _e3335 = i_3;
                                    let _e3338 = headlights.beams[_e3335];
                                    let _e3340 = v_position_1;
                                    c_8 = (_e3338.proj * vec4<f32>(_e3340.x, _e3340.y, _e3340.z, 1f));
                                    let _e3348 = c_8;
                                    if (_e3348.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e3352 = c_8;
                                    let _e3354 = c_8;
                                    buv = (((_e3352.xy / vec2(_e3354.w)) * 0.5f) + vec2(0.5f));
                                    let _e3364 = buv;
                                    let _e3368 = buv;
                                    let _e3373 = buv;
                                    let _e3378 = buv;
                                    if ((((_e3364.x <= 0f) || (_e3368.x >= 1f)) || (_e3373.y <= 0f)) || (_e3378.y >= 1f)) {
                                        continue;
                                    }
                                    let _e3383 = buv;
                                    let _e3384 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e3383);
                                    ck = _e3384;
                                    let _e3386 = ck;
                                    let _e3388 = ck;
                                    let _e3391 = ck;
                                    let _e3394 = ck;
                                    pattern = (max(max(_e3386.x, _e3388.y), _e3391.z) * max(_e3394.w, 0.25f));
                                    let _e3400 = d2_1;
                                    dist = sqrt(_e3400);
                                    let _e3404 = dist;
                                    let _e3405 = range;
                                    att = pow(clamp(f32((1f - (_e3404 / _e3405))), 0f, 1f), 1.45f);
                                    let _e3417 = buv;
                                    let _e3424 = buv;
                                    let _e3432 = buv;
                                    let _e3440 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e3417.x)) * (1f - smoothstep(0.92f, 1f, f32(_e3424.x)))) * smoothstep(0f, 0.08f, f32(_e3432.y))) * (1f - smoothstep(0.92f, 1f, f32(_e3440.y))));
                                    let _e3447 = n_6;
                                    let _e3448 = to_p;
                                    let _e3450 = dist;
                                    facing = max(dot(_e3447, vec3<f32>((-(_e3448) / vec3(_e3450)))), 0f);
                                    let _e3458 = hl_sum;
                                    let _e3459 = i_3;
                                    let _e3462 = headlights.beams[_e3459];
                                    let _e3465 = pattern;
                                    let _e3467 = att;
                                    let _e3469 = edge_1;
                                    let _e3471 = facing;
                                    let _e3473 = i_3;
                                    let _e3476 = headlights.beams[_e3473];
                                    hl_sum = (_e3458 + (((((_e3462.color.xyz * _e3465) * _e3467) * _e3469) * _e3471) * _e3476.dir_power.w));
                                }
                                continuing {
                                    let _e3289 = i_3;
                                    i_3 = (_e3289 + 1i);
                                }
                            }
                            let _e3481 = diffuse_light;
                            let _e3482 = hl_sum;
                            let _e3483 = hl_night;
                            diffuse_light = (_e3481 + ((_e3482 * _e3483) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_103 = 2i;
                    } else {
                        local_103 = 6i;
                    }
                    let _e3491 = local_103;
                    dyn_cap = _e3491;
                    let _e3493 = frame;
                    let _e3500 = dyn_cap;
                    dyn_count = clamp(i32((_e3493.dyn_light_meta.x + 0.5f)), 0i, _e3500);
                    let _e3503 = dyn_count;
                    if (_e3503 > 0i) {
                        {
                            let _e3511 = gloss;
                            std_pow = mix(12f, 220f, _e3511);
                            loop {
                                let _e3516 = i_4;
                                let _e3517 = dyn_count;
                                if !((_e3516 < _e3517)) {
                                    break;
                                }
                                {
                                    let _e3523 = i_4;
                                    let _e3526 = frame.dyn_light_pos[_e3523];
                                    lpos = _e3526.xyz;
                                    let _e3529 = i_4;
                                    let _e3532 = frame.dyn_light_pos[_e3529];
                                    radius_1 = max(_e3532.w, 0.5f);
                                    let _e3537 = lpos;
                                    let _e3538 = v_position_1;
                                    to_l = (_e3537 - _e3538);
                                    let _e3541 = to_l;
                                    let _e3542 = to_l;
                                    d2_2 = dot(_e3541, _e3542);
                                    let _e3545 = radius_1;
                                    let _e3546 = radius_1;
                                    r2_ = (_e3545 * _e3546);
                                    let _e3549 = d2_2;
                                    let _e3550 = r2_;
                                    let _e3552 = d2_2;
                                    if ((_e3549 >= _e3550) || (_e3552 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e3556 = d2_2;
                                    dist_1 = sqrt(_e3556);
                                    let _e3559 = to_l;
                                    let _e3560 = dist_1;
                                    L = vec3<f32>((_e3559 / vec3(_e3560)));
                                    let _e3565 = n_6;
                                    let _e3566 = L;
                                    ndl_l = max(dot(_e3565, _e3566), 0f);
                                    let _e3571 = ndl_l;
                                    if (_e3571 <= 0.001f) {
                                        continue;
                                    }
                                    let _e3574 = d2_2;
                                    let _e3575 = r2_;
                                    ratio = f32((_e3574 / _e3575));
                                    let _e3580 = ratio;
                                    let _e3581 = ratio;
                                    win = clamp((1f - (_e3580 * _e3581)), 0f, 1f);
                                    let _e3588 = win;
                                    let _e3589 = win;
                                    let _e3593 = d2_2;
                                    att_1 = ((_e3588 * _e3589) / f32((1f + (0.28f * _e3593))));
                                    let _e3599 = i_4;
                                    let _e3602 = frame.dyn_light_col[_e3599];
                                    let _e3604 = att_1;
                                    lcol = (_e3602.xyz * _e3604);
                                    let _e3607 = i_4;
                                    let _e3610 = frame.dyn_light_col[_e3607];
                                    spec_s = max(_e3610.w, 0f);
                                    let _e3615 = dyn_diff;
                                    let _e3616 = lcol;
                                    let _e3617 = ndl_l;
                                    dyn_diff = (_e3615 + (_e3616 * _e3617));
                                    if !(kMobileFast) {
                                        {
                                            let _e3621 = L;
                                            let _e3622 = view;
                                            H_l = normalize((_e3621 + _e3622));
                                            let _e3626 = n_6;
                                            let _e3627 = H_l;
                                            nh_l = max(dot(_e3626, _e3627), 0f);
                                            let _e3632 = dyn_spec_coat;
                                            let _e3633 = lcol;
                                            let _e3634 = nh_l;
                                            let _e3636 = ggx_d(_e3634, 0.09f);
                                            let _e3640 = ndl_l;
                                            let _e3642 = spec_s;
                                            dyn_spec_coat = (_e3632 + (((_e3633 * (_e3636 * 0.045f)) * _e3640) * _e3642));
                                            let _e3645 = dyn_spec_std;
                                            let _e3646 = lcol;
                                            let _e3647 = nh_l;
                                            let _e3648 = std_pow;
                                            let _e3651 = std_pow;
                                            let _e3657 = ndl_l;
                                            let _e3659 = gloss;
                                            let _e3661 = spec_s;
                                            dyn_spec_std = (_e3645 + (((((_e3646 * pow(_e3647, _e3648)) * ((_e3651 + 8f) * 0.035f)) * _e3657) * _e3659) * _e3661));
                                        }
                                    }
                                }
                                continuing {
                                    let _e3520 = i_4;
                                    i_4 = (_e3520 + 1i);
                                }
                            }
                            let _e3664 = diffuse_light;
                            let _e3665 = dyn_diff;
                            diffuse_light = (_e3664 + _e3665);
                        }
                    }
                    let _e3667 = sun_col_1;
                    direct_col = _e3667;
                    let _e3668 = klass;
                    if (_e3668 == kChrome) {
                        local_104 = 0.5f;
                    } else {
                        local_104 = 0.35f;
                    }
                    let _e3673 = local_104;
                    damp = _e3673;
                    let _e3675 = occlusion;
                    let _e3676 = damp;
                    let _e3678 = lit_2;
                    occ_refl = (_e3675 * mix(_e3676, 1f, _e3678));
                }
            } else {
                {
                    let _e3681 = frame;
                    fill = normalize(_e3681.fill_light.xyz);
                    let _e3686 = n_6;
                    let _e3688 = env(_e3686, 6f);
                    let _e3689 = frame;
                    let _e3693 = occlusion;
                    let _e3695 = frame;
                    let _e3698 = ndl;
                    let _e3702 = occlusion;
                    let _e3705 = frame;
                    let _e3708 = n_6;
                    let _e3709 = fill;
                    let _e3714 = occlusion;
                    let _e3717 = frame;
                    diffuse_light = (((_e3688 * _e3689.tint_light.xyz) * _e3693) + ((((_e3695.key_light.w * _e3698) * mix(0.5f, 1f, _e3702)) + ((_e3705.fill_light.w * max(dot(_e3708, _e3709), 0f)) * _e3714)) * _e3717.tint_light.xyz));
                    let _e3722 = frame;
                    let _e3725 = frame;
                    direct_col = (_e3722.key_light.w * _e3725.tint_light.xyz);
                }
            }
            let _e3732 = flags;
            if ((kCarPassMode == 0i) && ((_e3732 & kFlagMirror) != 0u)) {
                {
                    let _e3737 = frame;
                    let _e3742 = draw;
                    let _e3748 = draw;
                    if (((_e3737.shadow_far_bias.w > 0.5f) && (_e3742.uv1_.y > 0f)) && (_e3748.uv1_.w > 0f)) {
                        {
                            let _e3758 = submat;
                            if (_e3758 == 10u) {
                                {
                                    u_lo_3 = 0.004f;
                                    u_hi_3 = 0.329f;
                                }
                            } else {
                                let _e3763 = submat;
                                if (_e3763 == 12u) {
                                    {
                                        u_lo_3 = 0.671f;
                                        u_hi_3 = 0.996f;
                                    }
                                }
                            }
                            let _e3768 = v_position_1;
                            let _e3770 = draw;
                            let _e3774 = draw;
                            u_loc = clamp(((_e3768.x - _e3770.uv1_.x) * _e3774.uv1_.y), 0f, 1f);
                            let _e3783 = v_position_1;
                            let _e3785 = draw;
                            let _e3789 = draw;
                            v_loc = clamp((1f - ((_e3783.y - _e3785.uv1_.z) * _e3789.uv1_.w)), 0f, 1f);
                            let _e3798 = u_lo_3;
                            let _e3799 = u_hi_3;
                            let _e3801 = u_loc;
                            let _e3804 = v_loc;
                            muv_3 = vec2<f32>(mix(_e3798, _e3799, (1f - _e3801)), clamp(_e3804, 0.01f, 0.99f));
                            let _e3810 = muv_3;
                            let _e3811 = textureSample(mirror_map_tex, mirror_map_smp, _e3810);
                            colour_2 = (_e3811.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e3815 = r;
                            let _e3817 = env(_e3815, 0.25f);
                            colour_2 = (_e3817 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e3821 = kAllowOpaqueMats;
                let _e3822 = is_clearcoat;
                if (_e3821 && _e3822) {
                    {
                        let _e3824 = n_6;
                        n_coat = _e3824;
                        let _e3828 = kIsInstPass;
                        let _e3831 = frame;
                        let _e3837 = eye_dist;
                        let _e3841 = coat_mask;
                        if (((((kEnableCarDetail && !(kEnvProbe)) && !(_e3828)) && (_e3831.phase_b_params.x > 0.5f)) && (_e3837 < 4f)) && (_e3841 > 0.05f)) {
                            {
                                let _e3848 = eye_dist;
                                let _e3851 = coat_mask;
                                peel_fade = ((1f - smoothstep(1.8f, 4f, _e3848)) * _e3851);
                                let _e3854 = n_6;
                                an_p = abs(_e3854);
                                let _e3857 = an_p;
                                let _e3859 = an_p;
                                let _e3862 = an_p;
                                let _e3864 = an_p;
                                if ((_e3857.y >= _e3859.x) && (_e3862.y >= _e3864.z)) {
                                    let _e3868 = v_local_pos_1;
                                    local_106 = _e3868.xz;
                                } else {
                                    let _e3870 = an_p;
                                    let _e3872 = an_p;
                                    if (_e3870.x >= _e3872.z) {
                                        let _e3875 = v_local_pos_1;
                                        local_105 = _e3875.zy;
                                    } else {
                                        let _e3877 = v_local_pos_1;
                                        local_105 = _e3877.xy;
                                    }
                                    let _e3880 = local_105;
                                    local_106 = _e3880;
                                }
                                let _e3882 = local_106;
                                puv = _e3882;
                                let _e3884 = puv;
                                gp_1 = (_e3884 * 115f);
                                let _e3888 = gp_1;
                                let _e3889 = vnoise(_e3888);
                                p0_ = _e3889;
                                let _e3891 = gp_1;
                                let _e3896 = vnoise((_e3891 + vec2<f32>(0.35f, 0f)));
                                let _e3897 = p0_;
                                let _e3899 = gp_1;
                                let _e3904 = vnoise((_e3899 + vec2<f32>(0f, 0.35f)));
                                let _e3905 = p0_;
                                g_peel = vec2<f32>((_e3896 - _e3897), (_e3904 - _e3905));
                                let _e3909 = n_6;
                                let _e3910 = T_frame;
                                let _e3911 = g_peel;
                                let _e3914 = B_frame;
                                let _e3915 = g_peel;
                                let _e3920 = peel_fade;
                                n_coat = normalize((_e3909 + (((_e3910 * _e3911.x) + (_e3914 * _e3915.y)) * (0.045f * _e3920))));
                            }
                        }
                        let _e3925 = view;
                        let _e3927 = n_coat;
                        r_coat = reflect(-(_e3925), _e3927);
                        let _e3930 = n_coat;
                        let _e3931 = view;
                        nv_c = clamp(dot(_e3930, _e3931), 0f, 1f);
                        let _e3937 = n_coat;
                        let _e3938 = key;
                        nl_c = max(dot(_e3937, _e3938), 0f);
                        let _e3943 = n_coat;
                        let _e3944 = h_6;
                        nh_c = max(dot(_e3943, _e3944), 0f);
                        let _e3949 = kIsInstPass;
                        let _e3950 = flags;
                        is_inst = (_e3949 || ((_e3950 & kFlagInstanced) != 0u));
                        let _e3956 = is_inst;
                        if _e3956 {
                            local_107 = 1.55f;
                        } else {
                            let _e3958 = frame;
                            local_107 = clamp(_e3958.paint_shader_a.x, 1f, 5f);
                        }
                        let _e3965 = local_107;
                        p_fidx = _e3965;
                        let _e3967 = is_inst;
                        if _e3967 {
                            local_108 = 0.9f;
                        } else {
                            let _e3969 = frame;
                            local_108 = clamp(_e3969.paint_shader_a.y, 0f, 1.5f);
                        }
                        let _e3976 = local_108;
                        p_fscl = _e3976;
                        let _e3978 = is_inst;
                        if _e3978 {
                            local_109 = 1f;
                        } else {
                            let _e3980 = frame;
                            local_109 = clamp(_e3980.paint_shader_a.z, 0.05f, 2f);
                        }
                        let _e3987 = local_109;
                        p_cube = _e3987;
                        let _e3989 = p_fidx;
                        let _e3992 = p_fidx;
                        f0_ratio = ((_e3989 - 1f) / (_e3992 + 1f));
                        let _e3997 = f0_ratio;
                        let _e3998 = f0_ratio;
                        F0_coat = clamp((_e3997 * _e3998), 0.02f, 0.35f);
                        let _e4005 = nv_c;
                        omv_c = (1f - _e4005);
                        let _e4008 = omv_c;
                        let _e4009 = omv_c;
                        omv_c2_ = (_e4008 * _e4009);
                        let _e4013 = nl_c;
                        oml_c = (1f - _e4013);
                        let _e4016 = oml_c;
                        let _e4017 = oml_c;
                        oml_c2_ = (_e4016 * _e4017);
                        let _e4020 = F0_coat;
                        let _e4022 = F0_coat;
                        let _e4024 = p_fscl;
                        let _e4026 = omv_c2_;
                        let _e4027 = omv_c2_;
                        let _e4029 = omv_c;
                        let _e4033 = F0_coat;
                        let _e4036 = coat_mask;
                        F_coat_v = (clamp((_e4020 + (((1f - _e4022) * _e4024) * ((_e4026 * _e4027) * _e4029))), _e4033, 0.9f) * _e4036);
                        let _e4039 = F0_coat;
                        let _e4041 = F0_coat;
                        let _e4043 = p_fscl;
                        let _e4045 = oml_c2_;
                        let _e4046 = oml_c2_;
                        let _e4048 = oml_c;
                        let _e4052 = F0_coat;
                        let _e4055 = coat_mask;
                        F_coat_l = (clamp((_e4039 + (((1f - _e4041) * _e4043) * ((_e4045 * _e4046) * _e4048))), _e4052, 0.9f) * _e4055);
                        let _e4058 = frame;
                        if (kDriveMode || (_e4058.drive.w > 0.5f)) {
                            local_110 = 0.58f;
                        } else {
                            local_110 = 0.72f;
                        }
                        let _e4067 = local_110;
                        let _e4068 = p_cube;
                        coat_env_scale = (_e4067 * _e4068);
                        let _e4071 = r_coat;
                        let _e4073 = env(_e4071, 0.65f);
                        let _e4074 = frame;
                        let _e4078 = occ_refl;
                        let _e4080 = coat_env_scale;
                        coat_refl = (((_e4073 * _e4074.reflect_tint.xyz) * _e4078) * _e4080);
                        let _e4083 = nh_c;
                        let _e4085 = ggx_d(_e4083, 0.065f);
                        coat_ggx = (_e4085 * 0.022f);
                        let _e4089 = is_inst;
                        let _e4091 = frame;
                        if (!(_e4089) && (_e4091.paint_shader_a.w > 0.001f)) {
                            let _e4097 = nh_c;
                            let _e4098 = frame;
                            let _e4105 = frame;
                            local_111 = ((pow(_e4097, clamp(_e4098.paint_shader_d.z, 8f, 256f)) * _e4105.paint_shader_a.w) * 0.35f);
                        } else {
                            local_111 = 0f;
                        }
                        let _e4113 = local_111;
                        xml_spec1_ = _e4113;
                        let _e4115 = direct_col;
                        let _e4116 = coat_ggx;
                        let _e4117 = xml_spec1_;
                        let _e4120 = nl_c;
                        let _e4122 = lit_2;
                        let _e4124 = dyn_spec_coat;
                        let _e4126 = coat_mask;
                        coat_spec = (((((_e4115 * (_e4116 + _e4117)) * _e4120) * _e4122) + _e4124) * _e4126);
                        let _e4130 = F_coat_v;
                        let _e4133 = F_coat_l;
                        base_atten_direct = ((1f - _e4130) * (1f - _e4133));
                        let _e4138 = F_coat_v;
                        base_atten_ibl = (1f - _e4138);
                        let _e4141 = base;
                        let _e4142 = paint_scale;
                        let _e4144 = diffuse_light;
                        let _e4146 = base_atten_ibl;
                        basecoat = (((_e4141 * _e4142) * _e4144) * _e4146);
                        let _e4149 = paint_metallic;
                        if (_e4149 > 0.01f) {
                            {
                                let _e4152 = r;
                                let _e4154 = env(_e4152, 3.4f);
                                let _e4155 = frame;
                                let _e4159 = occ_refl;
                                let _e4161 = p_cube;
                                met_cube = (((_e4154 * _e4155.reflect_tint.xyz) * _e4159) * _e4161);
                                let _e4164 = is_inst;
                                if _e4164 {
                                    local_112 = vec4<f32>(3f, 12f, 2f, 4f);
                                } else {
                                    let _e4170 = frame;
                                    local_112 = _e4170.paint_shader_b;
                                }
                                let _e4173 = local_112;
                                ps_b = _e4173;
                                let _e4175 = ps_b;
                                s2_gain = clamp((_e4175.x / 7f), 0.25f, 2.2f);
                                let _e4184 = ps_b;
                                s2_alpha = clamp((sqrt((2f / max((_e4184.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                let _e4198 = ps_b;
                                s3_gain = clamp((_e4198.z / 6f), 0.25f, 2.2f);
                                let _e4207 = ps_b;
                                s3_alpha = clamp((sqrt((2f / max((_e4207.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                let _e4221 = nh_3;
                                let _e4222 = s2_alpha;
                                let _e4223 = ggx_d(_e4221, _e4222);
                                let _e4226 = s2_gain;
                                lobe_mid = ((_e4223 * 0.15f) * _e4226);
                                let _e4229 = nh_3;
                                let _e4230 = s3_alpha;
                                let _e4231 = ggx_d(_e4229, _e4230);
                                let _e4234 = s3_gain;
                                lobe_broad = ((_e4231 * 0.24f) * _e4234);
                                let _e4237 = base;
                                flake_tint = mix(_e4237, vec3(0.95f), vec3(0.35f));
                                let _e4244 = basecoat;
                                let _e4245 = base;
                                let _e4246 = met_cube;
                                let _e4250 = paint_metallic;
                                let _e4252 = base_atten_ibl;
                                basecoat = (_e4244 + ((((_e4245 * _e4246) * 0.36f) * _e4250) * _e4252));
                                let _e4255 = basecoat;
                                let _e4256 = base;
                                let _e4257 = direct_col;
                                let _e4259 = lobe_mid;
                                let _e4260 = lobe_broad;
                                let _e4263 = ndl;
                                let _e4265 = lit_2;
                                let _e4267 = paint_metallic;
                                let _e4269 = base_atten_direct;
                                basecoat = (_e4255 + ((((((_e4256 * _e4257) * (_e4259 + _e4260)) * _e4263) * _e4265) * _e4267) * _e4269));
                                let _e4276 = is_inst;
                                let _e4279 = flake_boost;
                                if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e4276)) && (_e4279 > 0.01f)) {
                                    {
                                        let _e4283 = v_local_pos_1;
                                        let _e4284 = n_6;
                                        let _e4285 = h_6;
                                        let _e4286 = T_frame;
                                        let _e4287 = B_frame;
                                        let _e4289 = frame;
                                        let _e4292 = eval_multiscale_flake(_e4283, _e4284, _e4285, _e4286, _e4287, 220f, _e4289.phase_b_params.x);
                                        glint = _e4292;
                                        let _e4294 = basecoat;
                                        let _e4295 = flake_tint;
                                        let _e4296 = direct_col;
                                        let _e4298 = glint;
                                        let _e4300 = flake_boost;
                                        let _e4302 = ndl;
                                        let _e4304 = lit_2;
                                        let _e4306 = paint_metallic;
                                        let _e4308 = base_atten_direct;
                                        basecoat = (_e4294 + (((((((_e4295 * _e4296) * _e4298) * _e4300) * _e4302) * _e4304) * _e4306) * _e4308));
                                    }
                                }
                            }
                        }
                        let _e4311 = basecoat;
                        let _e4312 = F_coat_v;
                        let _e4313 = coat_refl;
                        let _e4316 = coat_spec;
                        let _e4318 = emissive;
                        colour_2 = (((_e4311 + (_e4312 * _e4313)) + _e4316) + _e4318);
                    }
                } else {
                    let _e4320 = kAllowOpaqueMats;
                    let _e4321 = klass;
                    let _e4324 = submat;
                    let _e4327 = submat;
                    if ((_e4320 && (_e4321 == kRim)) && ((_e4324 == 3u) || (_e4327 == 13u))) {
                        {
                            let _e4332 = v_hub_radial_1;
                            let _e4333 = n_6;
                            let _e4334 = v_hub_radial_1;
                            let _e4335 = n_6;
                            rad_v = (_e4332 - (_e4333 * dot(_e4334, _e4335)));
                            let _e4340 = rad_v;
                            rlen = length(_e4340);
                            let _e4343 = rlen;
                            if (_e4343 > 0.0001f) {
                                let _e4346 = rad_v;
                                let _e4347 = rlen;
                                local_113 = (_e4346 / vec3(_e4347));
                            } else {
                                let _e4350 = T_frame;
                                local_113 = _e4350;
                            }
                            let _e4352 = local_113;
                            R_axis = _e4352;
                            let _e4354 = n_6;
                            let _e4355 = R_axis;
                            T_axis = normalize(cross(_e4354, _e4355));
                            let _e4359 = n_6;
                            let _e4360 = h_6;
                            let _e4361 = T_axis;
                            let _e4362 = R_axis;
                            let _e4365 = aniso_ggx_d(_e4359, _e4360, _e4361, _e4362, 0.09f, 0.45f);
                            d_aniso = _e4365;
                            let _e4369 = base;
                            let _e4372 = metal;
                            rotor_f0_ = mix(vec3(0.04f), (_e4369 * 1.15f), vec3(_e4372));
                            let _e4377 = nv;
                            omv_rot = (1f - _e4377);
                            let _e4380 = omv_rot;
                            let _e4381 = omv_rot;
                            omv_rot2_ = (_e4380 * _e4381);
                            let _e4384 = rotor_f0_;
                            let _e4387 = rotor_f0_;
                            let _e4389 = omv_rot2_;
                            let _e4390 = omv_rot2_;
                            let _e4392 = omv_rot;
                            rotor_f = (_e4384 + ((vec3(1f) - _e4387) * ((_e4389 * _e4390) * _e4392)));
                            let _e4397 = direct_col;
                            let _e4398 = rotor_f;
                            let _e4400 = d_aniso;
                            let _e4404 = ndl;
                            let _e4406 = lit_2;
                            let _e4408 = dyn_spec_std;
                            aniso_spec = (((((_e4397 * _e4398) * (_e4400 * 0.18f)) * _e4404) * _e4406) + (_e4408 * 0.45f));
                            let _e4416 = kIsInstPass;
                            if !(_e4416) {
                                {
                                    let _e4420 = flags;
                                    if ((_e4420 & kFlagInstanced) == 0u) {
                                        {
                                            let _e4424 = v_local_pos_1;
                                            disc_r = length(_e4424.yz);
                                            let _e4430 = disc_r;
                                            let _e4435 = disc_r;
                                            pad_ring = (smoothstep(0.065f, 0.115f, _e4430) * (1f - smoothstep(0.165f, 0.24f, _e4435)));
                                            let _e4440 = submat;
                                            let _e4443 = v_position_1;
                                            is_rear_rotor = ((_e4440 == 13u) || (_e4443.z > 0.15f));
                                            let _e4449 = frame;
                                            let _e4452 = frame;
                                            front_h = max(_e4449.dyn_light_meta.y, _e4452.phase_b_params.y);
                                            let _e4457 = frame;
                                            let _e4462 = frame;
                                            if ((_e4457.dyn_light_meta.y > 0.0001f) || (_e4462.dyn_light_meta.z > 0.0001f)) {
                                                let _e4468 = frame;
                                                local_114 = _e4468.dyn_light_meta.z;
                                            } else {
                                                let _e4471 = frame;
                                                local_114 = (_e4471.phase_b_params.y * 0.4286f);
                                            }
                                            let _e4477 = local_114;
                                            rear_h = _e4477;
                                            let _e4479 = is_rear_rotor;
                                            if _e4479 {
                                                let _e4480 = rear_h;
                                                local_115 = _e4480;
                                            } else {
                                                let _e4481 = front_h;
                                                local_115 = _e4481;
                                            }
                                            let _e4483 = local_115;
                                            rotor_heat = _e4483;
                                            let _e4484 = rotor_heat;
                                            let _e4485 = blackbody_rotor_rgb(_e4484);
                                            let _e4486 = pad_ring;
                                            thermal_glow = (_e4485 * _e4486);
                                        }
                                    }
                                }
                            }
                            let _e4488 = r;
                            let _e4490 = gloss;
                            let _e4494 = env(_e4488, ((1f - _e4490) * 6f));
                            let _e4495 = frame;
                            let _e4499 = occ_refl;
                            reflection = ((_e4494 * _e4495.reflect_tint.xyz) * _e4499);
                            let _e4502 = base;
                            let _e4504 = metal;
                            let _e4507 = diffuse_light;
                            let _e4509 = rotor_f;
                            let _e4510 = reflection;
                            let _e4515 = aniso_spec;
                            let _e4517 = thermal_glow;
                            let _e4519 = emissive;
                            colour_2 = ((((((_e4502 * (1f - _e4504)) * _e4507) + ((_e4509 * _e4510) * 0.85f)) + _e4515) + _e4517) + _e4519);
                        }
                    } else {
                        {
                            let _e4522 = nv;
                            omv_std = (1f - _e4522);
                            let _e4525 = omv_std;
                            let _e4526 = omv_std;
                            omv_std2_ = (_e4525 * _e4526);
                            let _e4529 = reflectivity;
                            let _e4531 = reflectivity;
                            let _e4533 = omv_std2_;
                            let _e4534 = omv_std2_;
                            let _e4536 = omv_std;
                            fresnel = (_e4529 + ((1f - _e4531) * ((_e4533 * _e4534) * _e4536)));
                            let _e4541 = fresnel;
                            let _e4543 = base;
                            let _e4546 = fresnel;
                            let _e4549 = metal;
                            specular_colour = mix(vec3(_e4541), (_e4543 * mix(0.5f, 1f, _e4546)), vec3(_e4549));
                            let _e4553 = r;
                            let _e4555 = gloss;
                            let _e4559 = env(_e4553, ((1f - _e4555) * 6f));
                            let _e4560 = frame;
                            let _e4564 = occ_refl;
                            reflection_1 = ((_e4559 * _e4560.reflect_tint.xyz) * _e4564);
                            let _e4569 = gloss;
                            spec_exp = mix(8f, 400f, _e4569);
                            let _e4572 = frame;
                            if (kDriveMode || (_e4572.drive.w > 0.5f)) {
                                let _e4578 = direct_col;
                                let _e4579 = nh_3;
                                let _e4580 = spec_exp;
                                let _e4583 = spec_exp;
                                let _e4589 = ndl;
                                let _e4591 = lit_2;
                                let _e4593 = gloss;
                                let _e4595 = dyn_spec_std;
                                local_116 = (((((((_e4578 * pow(_e4579, _e4580)) * (_e4583 + 8f)) * 0.04f) * _e4589) * _e4591) * _e4593) + _e4595);
                            } else {
                                let _e4597 = nh_3;
                                let _e4598 = spec_exp;
                                let _e4600 = direct_col;
                                let _e4602 = gloss;
                                local_116 = ((pow(_e4597, _e4598) * _e4600) * _e4602);
                            }
                            let _e4605 = local_116;
                            highlight = _e4605;
                            let _e4607 = base;
                            let _e4609 = metal;
                            let _e4612 = diffuse_light;
                            let _e4614 = specular_colour;
                            let _e4615 = reflection_1;
                            let _e4616 = highlight;
                            let _e4620 = emissive;
                            colour_2 = ((((_e4607 * (1f - _e4609)) * _e4612) + (_e4614 * (_e4615 + _e4616))) + _e4620);
                            let _e4622 = kAllowOpaqueMats;
                            let _e4623 = klass;
                            if (_e4622 && (_e4623 == kTyre)) {
                                {
                                    let _e4626 = nh_3;
                                    let _e4627 = nh_3;
                                    nh2_ = (_e4626 * _e4627);
                                    let _e4630 = nh2_;
                                    let _e4631 = nh2_;
                                    let _e4633 = nh_3;
                                    let _e4637 = ndl;
                                    let _e4639 = lit_2;
                                    rubber_spec = (((((_e4630 * _e4631) * _e4633) * 0.16f) * _e4637) * _e4639);
                                    let _e4642 = omv_std2_;
                                    let _e4643 = omv_std;
                                    rubber_rim = ((_e4642 * _e4643) * 0.06f);
                                    let _e4648 = colour_2;
                                    let _e4649 = direct_col;
                                    let _e4650 = rubber_spec;
                                    let _e4652 = n_6;
                                    let _e4654 = env(_e4652, 5f);
                                    let _e4655 = rubber_rim;
                                    let _e4657 = occlusion;
                                    colour_2 = (_e4648 + ((_e4649 * _e4650) + ((_e4654 * _e4655) * _e4657)));
                                }
                            }
                        }
                    }
                }
            }
            let _e4661 = frame;
            let _e4669 = flags;
            if ((kDriveMode || (_e4661.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e4669 & kFlagMirror) == 0u))) {
                {
                    let _e4675 = colour_2;
                    let _e4676 = eye_dist;
                    let _e4677 = view;
                    let _e4679 = up_3;
                    let _e4680 = key;
                    let _e4683 = apply_car_haze_dir(_e4675, _e4676, -(_e4677), _e4679, _e4680, 1f, false);
                    colour_2 = _e4683;
                }
            }
            let _e4684 = colour_2;
            let _e4685 = frame;
            colour_2 = (_e4684 * _e4685.options.x);
            let _e4689 = alpha_2;
            out_a = _e4689;
            let _e4694 = kAllowOpaqueMats;
            let _e4696 = klass;
            let _e4701 = flags;
            if ((((kLinearOut && kEnableSsr) && _e4694) && (_e4696 != kGlass)) && ((kCarPassMode != 0i) || ((_e4701 & kFlagMirror) == 0u))) {
                {
                    let _e4707 = is_clearcoat;
                    if _e4707 {
                        {
                            let _e4709 = coat_mask;
                            out_a = clamp((0.52f * _e4709), 0f, 0.58f);
                        }
                    } else {
                        let _e4714 = klass;
                        if (_e4714 == kChrome) {
                            {
                                out_a = 0.95f;
                            }
                        } else {
                            let _e4717 = klass;
                            if (_e4717 == kRim) {
                                {
                                    let _e4719 = submat;
                                    if (_e4719 == 1u) {
                                        local_118 = 0.85f;
                                    } else {
                                        let _e4723 = submat;
                                        if (_e4723 == 2u) {
                                            local_117 = 0f;
                                        } else {
                                            local_117 = 0.45f;
                                        }
                                        let _e4729 = local_117;
                                        local_118 = _e4729;
                                    }
                                    let _e4731 = local_118;
                                    out_a = _e4731;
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
            let _e4733 = colour_2;
            let _e4734 = out_rgb(_e4733);
            encoded_rgb = _e4734;
            let _e4736 = post_premul;
            if _e4736 {
                let _e4737 = encoded_rgb;
                let _e4738 = out_a;
                encoded_rgb = (_e4737 * _e4738);
            }
            let _e4740 = encoded_rgb;
            let _e4741 = out_a;
            out_color = vec4<f32>(_e4740.x, _e4740.y, _e4740.z, _e4741);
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
