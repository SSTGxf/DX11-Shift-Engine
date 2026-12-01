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
    var local_68: vec3<f32>;
    var lamp_alive: f32 = 1f;
    var is_front: bool;
    var is_left: bool;
    var local_69: f32;
    var local_70: f32;
    var local_71: f32;
    var corner_dmg: f32;
    var lf: f32;
    var lr: f32;
    var ll: f32;
    var lri: f32;
    var shatter: f32;
    var peak: f32;
    var lens_detail: f32;
    var ang: f32;
    var local_72: f32;
    var local_73: vec3<f32>;
    var head_amt: f32;
    var gauge_scale: f32;
    var local_74: f32;
    var needle_emit: f32;
    var local_75: f32;
    var local_76: vec2<f32>;
    var muv_2: vec2<f32>;
    var mfd_lit: vec3<f32>;
    var local_77: f32;
    var mfd_gain: f32;
    var local_78: vec3<f32>;
    var dial_bg: vec3<f32>;
    var local_79: vec3<f32>;
    var mark: vec3<f32>;
    var local_80: f32;
    var dial_emit: f32;
    var local_81: f32;
    var local_82: vec3<f32>;
    var fallback_col: vec3<f32>;
    var surround_a: f32;
    var mint_excess: f32;
    var keep_dial: f32;
    var local_83: vec3<f32>;
    var local_84: f32;
    var mud_n: f32;
    var mud: f32;
    var local_85: vec3<f32>;
    var local_86: vec3<f32>;
    var local_87: vec3<f32>;
    var local_88: vec3<f32>;
    var rim_default: vec3<f32>;
    var local_89: vec3<f32>;
    var rim_xml_tint: vec3<f32>;
    var local_90: vec3<f32>;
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
    var local_91: f32;
    var wblur_1: f32;
    var duv_2: vec2<f32>;
    var acc_1: vec3<f32>;
    var span_1: f32;
    var k_2: i32 = -3i;
    var a_2: f32;
    var ca_1: f32;
    var sa_1: f32;
    var ruv_1: vec2<f32>;
    var local_92: vec3<f32>;
    var local_93: vec3<f32>;
    var local_94: vec3<f32>;
    var ao: vec3<f32>;
    var local_95: vec3<f32>;
    var uc: vec3<f32>;
    var z_front: f32;
    var z_rear: f32;
    var x_left: f32;
    var x_right: f32;
    var local_dmg: f32;
    var dmg_amt: f32;
    var local_96: f32;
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
    var local_97: vec3<f32>;
    var local_98: vec3<f32>;
    var local_99: vec3<f32>;
    var sun_col_1: vec3<f32>;
    var local_100: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_101: vec3<f32>;
    var gnd_col_1: vec3<f32>;
    var local_102: vec3<f32>;
    var world_gnd: vec3<f32>;
    var local_103: f32;
    var shadow_scale: f32;
    var local_104: f32;
    var raw_lit: f32;
    var term_w: f32;
    var local_105: f32;
    var ibl_amb: f32;
    var sh_amb_tint: vec3<f32>;
    var local_106: i32;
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
    var local_107: i32;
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
    var local_108: f32;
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
    var local_109: vec2<f32>;
    var local_110: vec2<f32>;
    var puv: vec2<f32>;
    var gp_1: vec2<f32>;
    var p0_: f32;
    var g_peel: vec2<f32>;
    var r_coat: vec3<f32>;
    var nv_c: f32;
    var nl_c: f32;
    var nh_c: f32;
    var is_inst: bool;
    var local_111: f32;
    var p_fidx: f32;
    var local_112: f32;
    var p_fscl: f32;
    var local_113: f32;
    var p_cube: f32;
    var f0_ratio: f32;
    var F0_coat: f32;
    var omv_c: f32;
    var omv_c2_: f32;
    var oml_c: f32;
    var oml_c2_: f32;
    var F_coat_v: f32;
    var F_coat_l: f32;
    var local_114: f32;
    var coat_env_scale: f32;
    var coat_refl: vec3<f32>;
    var coat_ggx: f32;
    var local_115: f32;
    var xml_spec1_: f32;
    var coat_spec: vec3<f32>;
    var base_atten_direct: f32;
    var base_atten_ibl: f32;
    var basecoat: vec3<f32>;
    var met_cube: vec3<f32>;
    var local_116: vec4<f32>;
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
    var local_117: vec3<f32>;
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
    var local_118: f32;
    var rear_h: f32;
    var local_119: f32;
    var reflection: vec3<f32>;
    var omv_std: f32;
    var omv_std2_: f32;
    var fresnel: f32;
    var specular_colour: vec3<f32>;
    var env_gain: f32;
    var local_120: f32;
    var local_121: f32;
    var local_122: f32;
    var reflection_1: vec3<f32>;
    var spec_exp: f32;
    var spec_gain: f32;
    var local_123: f32;
    var local_124: vec3<f32>;
    var highlight: vec3<f32>;
    var nh2_: f32;
    var rubber_spec: f32;
    var rubber_rim: f32;
    var out_a: f32;
    var post_premul: bool = false;
    var local_125: f32;
    var local_126: f32;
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
                        local_54 = _e761;
                    } else {
                        let _e762 = frame;
                        local_54 = _e762.paint_finish;
                    }
                    let _e765 = local_54;
                    reg_fin = _e765;
                    let _e767 = use_reg;
                    if _e767 {
                        let _e768 = submat;
                        let _e773 = frame.region_two_tone[(_e768 - 1u)];
                        local_55 = _e773;
                    } else {
                        let _e774 = frame;
                        local_55 = _e774.paint_two_tone;
                    }
                    let _e777 = local_55;
                    reg_tt = _e777;
                    let _e779 = kIsInstPass;
                    if _e779 {
                        let _e780 = draw;
                        if (_e780.params.w > 0.5f) {
                            let _e785 = draw;
                            local_57 = (i32((_e785.params.w + 0.5f)) - 1i);
                        } else {
                            let _e793 = flags;
                            if ((_e793 & kFlagMetallic) != 0u) {
                                local_56 = 1i;
                            } else {
                                local_56 = 0i;
                            }
                            let _e800 = local_56;
                            local_57 = _e800;
                        }
                        let _e802 = local_57;
                        local_62 = _e802;
                    } else {
                        let _e803 = use_reg;
                        if _e803 {
                            let _e804 = reg_fin;
                            local_61 = i32((_e804.x + 0.5f));
                        } else {
                            let _e809 = draw;
                            if (_e809.params.w > 0.5f) {
                                let _e814 = draw;
                                local_60 = (i32((_e814.params.w + 0.5f)) - 1i);
                            } else {
                                let _e822 = flags;
                                let _e827 = frame;
                                if (((_e822 & kFlagInstanced) == 0u) || (!(kDriveMode) && (_e827.drive.w < 0.5f))) {
                                    let _e834 = frame;
                                    local_59 = i32((_e834.paint_finish.x + 0.5f));
                                } else {
                                    let _e840 = flags;
                                    if ((_e840 & kFlagMetallic) != 0u) {
                                        local_58 = 1i;
                                    } else {
                                        local_58 = 0i;
                                    }
                                    let _e847 = local_58;
                                    local_59 = _e847;
                                }
                                let _e849 = local_59;
                                local_60 = _e849;
                            }
                            let _e851 = local_60;
                            local_61 = _e851;
                        }
                        let _e853 = local_61;
                        local_62 = _e853;
                    }
                    let _e855 = local_62;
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
                                                local_64 = _e976.xz;
                                            } else {
                                                let _e978 = an_c;
                                                let _e980 = an_c;
                                                if (_e978.x >= _e980.z) {
                                                    let _e983 = v_local_pos_1;
                                                    local_63 = _e983.zy;
                                                } else {
                                                    let _e985 = v_local_pos_1;
                                                    local_63 = _e985.xy;
                                                }
                                                let _e988 = local_63;
                                                local_64 = _e988;
                                            }
                                            let _e990 = local_64;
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
                                                        local_66 = _e1180;
                                                    } else {
                                                        let _e1181 = c2_;
                                                        if (_e1181 > 0.56f) {
                                                            let _e1184 = mid_c;
                                                            local_65 = _e1184;
                                                        } else {
                                                            let _e1185 = paint_col;
                                                            local_65 = _e1185;
                                                        }
                                                        let _e1187 = local_65;
                                                        local_66 = _e1187;
                                                    }
                                                    let _e1189 = local_66;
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
                        local_67 = (_e1302.xyz * _e1304);
                    } else {
                        let _e1306 = t0_;
                        local_67 = _e1306.xyz;
                    }
                    let _e1309 = local_67;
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
                                local_68 = _e1464.xyz;
                            } else {
                                let _e1466 = t0_;
                                local_68 = _e1466.xyz;
                            }
                            let _e1469 = local_68;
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
                                            local_69 = _e1494.damage_corners.x;
                                        } else {
                                            let _e1497 = frame;
                                            local_69 = _e1497.damage_corners.y;
                                        }
                                        let _e1501 = local_69;
                                        local_71 = _e1501;
                                    } else {
                                        let _e1502 = is_left;
                                        if _e1502 {
                                            let _e1503 = frame;
                                            local_70 = _e1503.damage_corners.z;
                                        } else {
                                            let _e1506 = frame;
                                            local_70 = _e1506.damage_corners.w;
                                        }
                                        let _e1510 = local_70;
                                        local_71 = _e1510;
                                    }
                                    let _e1512 = local_71;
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
                                        local_72 = 1.85f;
                                    } else {
                                        local_72 = 0.95f;
                                    }
                                    let _e1652 = local_72;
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
                                    local_73 = _e1669.xyz;
                                } else {
                                    let _e1671 = t0_;
                                    local_73 = _e1671.xyz;
                                }
                                let _e1674 = local_73;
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
                                            local_74 = (max(_e1708.x, max(_e1710.y, _e1712.z)) * 0.35f);
                                        } else {
                                            let _e1718 = head_amt;
                                            let _e1719 = gauge_scale;
                                            local_74 = (_e1718 * _e1719);
                                        }
                                        let _e1722 = local_74;
                                        needle_emit = _e1722;
                                        let _e1728 = needle_emit;
                                        if kLinearOut {
                                            local_75 = 0.85f;
                                        } else {
                                            local_75 = 0.65f;
                                        }
                                        let _e1733 = local_75;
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
                                                local_76 = clamp(((_e1752.xy - _e1754.uv1_.xz) * _e1758.uv1_.yw), vec2(0f), vec2(1f));
                                            } else {
                                                let _e1767 = v_uv0_1;
                                                local_76 = clamp(_e1767, vec2(0f), vec2(1f));
                                            }
                                            let _e1774 = local_76;
                                            muv_2 = _e1774;
                                            let _e1776 = muv_2;
                                            let _e1777 = eval_cockpit_mfd(_e1776);
                                            mfd_lit = _e1777;
                                            let _e1783 = mfd_lit;
                                            base = (vec3<f32>(0.015f, 0.022f, 0.032f) + (_e1783 * 0.15f));
                                            if kLinearOut {
                                                local_77 = 0.72f;
                                            } else {
                                                local_77 = 0.65f;
                                            }
                                            let _e1790 = local_77;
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
                                                    local_78 = (_e1806.xyz * 0.35f);
                                                } else {
                                                    local_78 = vec3<f32>(0.015f, 0.016f, 0.018f);
                                                }
                                                let _e1815 = local_78;
                                                dial_bg = _e1815;
                                                let _e1817 = flags;
                                                if ((_e1817 & kFlagSlot1_) != 0u) {
                                                    let _e1821 = t1_;
                                                    local_79 = _e1821.xyz;
                                                } else {
                                                    local_79 = vec3(0f);
                                                }
                                                let _e1826 = local_79;
                                                mark = _e1826;
                                                let _e1828 = dial_bg;
                                                let _e1829 = mark;
                                                base = max(_e1828, (_e1829 * 0.58f));
                                                let _e1833 = flags;
                                                if ((_e1833 & kFlagLampEmissive) != 0u) {
                                                    let _e1837 = draw_tint;
                                                    let _e1839 = draw_tint;
                                                    let _e1841 = draw_tint;
                                                    local_80 = (max(_e1837.x, max(_e1839.y, _e1841.z)) * 0.38f);
                                                } else {
                                                    let _e1847 = head_amt;
                                                    let _e1848 = gauge_scale;
                                                    local_80 = (_e1847 * _e1848);
                                                }
                                                let _e1851 = local_80;
                                                dial_emit = _e1851;
                                                let _e1853 = mark;
                                                let _e1854 = dial_emit;
                                                if kLinearOut {
                                                    local_81 = 1.15f;
                                                } else {
                                                    local_81 = 0.9f;
                                                }
                                                let _e1859 = local_81;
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
                                                                local_82 = vec3<f32>(0.24f, 0.25f, 0.27f);
                                                            } else {
                                                                local_82 = vec3<f32>(0.045f, 0.048f, 0.052f);
                                                            }
                                                            let _e1888 = local_82;
                                                            fallback_col = _e1888;
                                                            let _e1890 = fallback_col;
                                                            let _e1891 = draw_tint;
                                                            base = (_e1890 * _e1891.xyz);
                                                        }
                                                    }
                                                    let _e1894 = submat;
                                                    if (_e1894 == 5u) {
                                                        {
                                                            metal = 0.35f;
                                                            gloss = 0.4f;
                                                            reflectivity = 0.08f;
                                                        }
                                                    } else {
                                                        let _e1900 = submat;
                                                        if (_e1900 == 19u) {
                                                            {
                                                                gloss = 0.62f;
                                                                reflectivity = 0.05f;
                                                            }
                                                        } else {
                                                            let _e1905 = submat;
                                                            if (_e1905 == 23u) {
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
                                                    let _e1912 = flags;
                                                    if ((_e1912 & kFlagSlot1_) != 0u) {
                                                        {
                                                            let _e1918 = t1_;
                                                            surround_a = smoothstep(0.15f, 0.55f, _e1918.w);
                                                            let _e1924 = t1_;
                                                            let _e1926 = t1_;
                                                            let _e1934 = t1_;
                                                            let _e1940 = t1_;
                                                            mint_excess = ((smoothstep(0.04f, 0.16f, (_e1924.y - (_e1926.x * 1.08f))) * smoothstep(0.12f, 0.26f, _e1934.y)) * smoothstep(0.08f, 0.22f, _e1940.z));
                                                            let _e1945 = surround_a;
                                                            let _e1947 = mint_excess;
                                                            keep_dial = (_e1945 * (1f - (_e1947 * 0.94f)));
                                                            let _e1957 = base;
                                                            let _e1958 = keep_dial;
                                                            base = mix(vec3<f32>(0.01f, 0.012f, 0.014f), _e1957, vec3(_e1958));
                                                            let _e1961 = flags;
                                                            if ((_e1961 & kFlagLampEmissive) != 0u) {
                                                                {
                                                                    let _e1965 = base;
                                                                    let _e1966 = draw_tint;
                                                                    let _e1969 = keep_dial;
                                                                    emissive = ((_e1965 * _e1966.xyz) * _e1969);
                                                                }
                                                            }
                                                        }
                                                    } else {
                                                        let _e1971 = flags;
                                                        if ((_e1971 & kFlagLampEmissive) != 0u) {
                                                            {
                                                                let _e1975 = base;
                                                                let _e1976 = draw_tint;
                                                                emissive = (_e1975 * _e1976.xyz);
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
                            let _e1980 = kAllowOpaqueMats;
                            let _e1981 = klass;
                            if (_e1980 && (_e1981 == kTyre)) {
                                {
                                    let _e1984 = flags;
                                    if ((_e1984 & kFlagSlot1_) != 0u) {
                                        let _e1988 = t1_;
                                        local_83 = _e1988.xyz;
                                    } else {
                                        local_83 = vec3(0.035f);
                                    }
                                    let _e1993 = local_83;
                                    base = _e1993;
                                    let _e1994 = kIsInstPass;
                                    let _e1996 = flags;
                                    let _e2001 = frame;
                                    if ((!(_e1994) && ((_e1996 & kFlagInstanced) == 0u)) && (_e2001.damage_dirt.y > 0.01f)) {
                                        {
                                            let _e2007 = kIsPlayerDrive;
                                            if _e2007 {
                                                let _e2010 = v_local_pos_1;
                                                let _e2014 = v_local_pos_1;
                                                let _e2021 = v_local_pos_1;
                                                local_84 = (0.5f + ((0.5f * sin(((_e2010.y * 34f) + (_e2014.z * 29f)))) * cos((_e2021.x * 23f))));
                                            } else {
                                                let _e2028 = v_local_pos_1;
                                                let _e2032 = v_local_pos_1;
                                                let _e2036 = v_local_pos_1;
                                                let _e2043 = fbm(((_e2028.yz * 18f) + vec2<f32>((_e2032.x * 14f), (-(_e2036.x) * 11f))));
                                                local_84 = _e2043;
                                            }
                                            let _e2045 = local_84;
                                            mud_n = _e2045;
                                            let _e2047 = frame;
                                            let _e2052 = mud_n;
                                            mud = clamp((_e2047.damage_dirt.y * (0.55f + (0.65f * _e2052))), 0f, 0.88f);
                                            let _e2060 = base;
                                            let _e2065 = mud;
                                            base = mix(_e2060, vec3<f32>(0.16f, 0.11f, 0.065f), vec3(_e2065));
                                        }
                                    }
                                    reflectivity = 0.035f;
                                    gloss = 0.18f;
                                }
                            } else {
                                let _e2070 = kAllowOpaqueMats;
                                let _e2071 = kIsGlassBlend;
                                let _e2073 = klass;
                                if ((_e2070 || _e2071) && (_e2073 == kRim)) {
                                    {
                                        let _e2076 = submat;
                                        if (_e2076 == 1u) {
                                            local_88 = vec3<f32>(0.76f, 0.78f, 0.82f);
                                        } else {
                                            let _e2083 = submat;
                                            if (_e2083 == 2u) {
                                                local_87 = vec3<f32>(0.055f, 0.06f, 0.065f);
                                            } else {
                                                let _e2090 = submat;
                                                let _e2093 = submat;
                                                if ((_e2090 == 3u) || (_e2093 == 13u)) {
                                                    local_86 = vec3<f32>(0.36f, 0.37f, 0.39f);
                                                } else {
                                                    let _e2101 = submat;
                                                    if (_e2101 == 4u) {
                                                        local_85 = vec3<f32>(0.46f, 0.48f, 0.52f);
                                                    } else {
                                                        local_85 = vec3<f32>(0.56f, 0.58f, 0.62f);
                                                    }
                                                    let _e2113 = local_85;
                                                    local_86 = _e2113;
                                                }
                                                let _e2115 = local_86;
                                                local_87 = _e2115;
                                            }
                                            let _e2117 = local_87;
                                            local_88 = _e2117;
                                        }
                                        let _e2119 = local_88;
                                        rim_default = _e2119;
                                        let _e2121 = kIsInstPass;
                                        let _e2123 = frame;
                                        let _e2129 = flags;
                                        if ((!(_e2121) && (_e2123.rim_shader.w > 0.5f)) && ((_e2129 & kFlagInstanced) == 0u)) {
                                            let _e2134 = frame;
                                            local_89 = _e2134.rim_tint_dirt.xyz;
                                        } else {
                                            local_89 = vec3(1f);
                                        }
                                        let _e2140 = local_89;
                                        rim_xml_tint = _e2140;
                                        let _e2142 = submat;
                                        let _e2145 = submat;
                                        let _e2149 = submat;
                                        if (((_e2142 == 2u) || (_e2145 == 3u)) || (_e2149 == 13u)) {
                                            let _e2153 = rim_default;
                                            local_90 = _e2153;
                                        } else {
                                            let _e2154 = rim_default;
                                            let _e2155 = draw_tint;
                                            let _e2158 = rim_xml_tint;
                                            local_90 = ((_e2154 * _e2155.xyz) * _e2158);
                                        }
                                        let _e2161 = local_90;
                                        rim_paint = _e2161;
                                        let _e2163 = draw;
                                        wblur = clamp(_e2163.params.w, 0f, 1f);
                                        let _e2170 = kAllowOpaqueMats;
                                        if _e2170 {
                                            {
                                                let _e2171 = flags;
                                                if ((_e2171 & kFlagNoSlot0_) == 0u) {
                                                    {
                                                        let _e2175 = rim_paint;
                                                        let _e2176 = t0_;
                                                        let _e2178 = t0_;
                                                        base = mix(_e2175, _e2176.xyz, vec3(_e2178.w));
                                                    }
                                                } else {
                                                    {
                                                        let _e2182 = rim_paint;
                                                        base = _e2182;
                                                    }
                                                }
                                                let _e2184 = kIsInstPass;
                                                let _e2187 = flags;
                                                let _e2192 = wblur;
                                                let _e2196 = flags;
                                                if ((((!(kMobileFast) && !(_e2184)) && ((_e2187 & kFlagHasBlurMesh) == 0u)) && (_e2192 > 0.01f)) && ((_e2196 & kFlagNoSlot0_) == 0u)) {
                                                    {
                                                        let _e2201 = v_uv0_1;
                                                        duv_1 = (_e2201 - vec2(0.5f));
                                                        let _e2206 = base;
                                                        acc = _e2206;
                                                        let _e2208 = wblur;
                                                        span = (_e2208 * 0.52f);
                                                        loop {
                                                            let _e2215 = k_1;
                                                            if !((_e2215 <= 3i)) {
                                                                break;
                                                            }
                                                            {
                                                                let _e2222 = k_1;
                                                                if (_e2222 == 0i) {
                                                                    continue;
                                                                }
                                                                let _e2225 = k_1;
                                                                let _e2227 = span;
                                                                a_1 = (f32(_e2225) * (_e2227 / 3f));
                                                                let _e2232 = a_1;
                                                                ca = cos(_e2232);
                                                                let _e2235 = a_1;
                                                                sa = sin(_e2235);
                                                                let _e2240 = ca;
                                                                let _e2241 = duv_1;
                                                                let _e2244 = sa;
                                                                let _e2245 = duv_1;
                                                                let _e2249 = sa;
                                                                let _e2250 = duv_1;
                                                                let _e2253 = ca;
                                                                let _e2254 = duv_1;
                                                                ruv = (vec2(0.5f) + vec2<f32>(((_e2240 * _e2241.x) - (_e2244 * _e2245.y)), ((_e2249 * _e2250.x) + (_e2253 * _e2254.y))));
                                                                let _e2261 = ruv;
                                                                let _e2262 = textureSample(slot0_tex, slot0_smp, _e2261);
                                                                s0_1 = _e2262;
                                                                let _e2264 = acc;
                                                                let _e2265 = rim_paint;
                                                                let _e2266 = s0_1;
                                                                let _e2268 = s0_1;
                                                                acc = (_e2264 + mix(_e2265, _e2266.xyz, vec3(_e2268.w)));
                                                            }
                                                            continuing {
                                                                let _e2219 = k_1;
                                                                k_1 = (_e2219 + 1i);
                                                            }
                                                        }
                                                        let _e2273 = base;
                                                        let _e2274 = acc;
                                                        let _e2278 = wblur;
                                                        base = mix(_e2273, (_e2274 / vec3(7f)), vec3((_e2278 * 0.92f)));
                                                        let _e2283 = base;
                                                        let _e2284 = base;
                                                        let _e2293 = wblur;
                                                        base = mix(_e2283, (vec3(dot(_e2284, vec3<f32>(0.3f, 0.59f, 0.11f))) * 1.08f), vec3((_e2293 * 0.22f)));
                                                    }
                                                }
                                            }
                                        }
                                        let _e2298 = submat;
                                        if (_e2298 == 1u) {
                                            {
                                                metal = 0.94f;
                                                gloss = 0.96f;
                                                reflectivity = 0.72f;
                                            }
                                        } else {
                                            let _e2304 = submat;
                                            if (_e2304 == 2u) {
                                                {
                                                    metal = 0.12f;
                                                    gloss = 0.22f;
                                                    reflectivity = 0.03f;
                                                }
                                            } else {
                                                let _e2310 = submat;
                                                let _e2313 = submat;
                                                if ((_e2310 == 3u) || (_e2313 == 13u)) {
                                                    {
                                                        metal = 0.65f;
                                                        gloss = 0.52f;
                                                        reflectivity = 0.24f;
                                                    }
                                                } else {
                                                    let _e2320 = submat;
                                                    if (_e2320 == 4u) {
                                                        {
                                                            metal = 0.72f;
                                                            gloss = 0.7f;
                                                            reflectivity = 0.35f;
                                                        }
                                                    } else {
                                                        {
                                                            let _e2328 = wblur;
                                                            gloss = mix(0.8f, 0.9f, _e2328);
                                                            metal = 0.66f;
                                                            let _e2331 = kIsInstPass;
                                                            let _e2333 = frame;
                                                            let _e2339 = flags;
                                                            if ((!(_e2331) && (_e2333.rim_shader.w > 0.5f)) && ((_e2339 & kFlagInstanced) == 0u)) {
                                                                let _e2345 = frame;
                                                                let _e2349 = frame;
                                                                local_91 = clamp(((0.42f * _e2345.rim_shader.y) * _e2349.rim_shader.z), 0.08f, 0.9f);
                                                            } else {
                                                                local_91 = 0.42f;
                                                            }
                                                            let _e2358 = local_91;
                                                            reflectivity = _e2358;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                } else {
                                    let _e2359 = kAllowOpaqueMats;
                                    let _e2360 = kIsGlassBlend;
                                    let _e2362 = klass;
                                    if ((_e2359 || _e2360) && (_e2362 == kChrome)) {
                                        {
                                            let _e2365 = draw;
                                            wblur_1 = clamp(_e2365.params.w, 0f, 1f);
                                            let _e2372 = kAllowOpaqueMats;
                                            if _e2372 {
                                                {
                                                    let _e2374 = kIsInstPass;
                                                    let _e2377 = flags;
                                                    let _e2382 = wblur_1;
                                                    let _e2386 = flags;
                                                    if ((((!(kMobileFast) && !(_e2374)) && ((_e2377 & kFlagHasBlurMesh) == 0u)) && (_e2382 > 0.01f)) && ((_e2386 & kFlagNoSlot0_) == 0u)) {
                                                        {
                                                            let _e2391 = v_uv0_1;
                                                            duv_2 = (_e2391 - vec2(0.5f));
                                                            let _e2396 = t0_;
                                                            acc_1 = _e2396.xyz;
                                                            let _e2399 = wblur_1;
                                                            span_1 = (_e2399 * 0.52f);
                                                            loop {
                                                                let _e2406 = k_2;
                                                                if !((_e2406 <= 3i)) {
                                                                    break;
                                                                }
                                                                {
                                                                    let _e2413 = k_2;
                                                                    if (_e2413 == 0i) {
                                                                        continue;
                                                                    }
                                                                    let _e2416 = k_2;
                                                                    let _e2418 = span_1;
                                                                    a_2 = (f32(_e2416) * (_e2418 / 3f));
                                                                    let _e2423 = a_2;
                                                                    ca_1 = cos(_e2423);
                                                                    let _e2426 = a_2;
                                                                    sa_1 = sin(_e2426);
                                                                    let _e2431 = ca_1;
                                                                    let _e2432 = duv_2;
                                                                    let _e2435 = sa_1;
                                                                    let _e2436 = duv_2;
                                                                    let _e2440 = sa_1;
                                                                    let _e2441 = duv_2;
                                                                    let _e2444 = ca_1;
                                                                    let _e2445 = duv_2;
                                                                    ruv_1 = (vec2(0.5f) + vec2<f32>(((_e2431 * _e2432.x) - (_e2435 * _e2436.y)), ((_e2440 * _e2441.x) + (_e2444 * _e2445.y))));
                                                                    let _e2452 = acc_1;
                                                                    let _e2453 = ruv_1;
                                                                    let _e2454 = textureSample(slot0_tex, slot0_smp, _e2453);
                                                                    acc_1 = (_e2452 + _e2454.xyz);
                                                                }
                                                                continuing {
                                                                    let _e2410 = k_2;
                                                                    k_2 = (_e2410 + 1i);
                                                                }
                                                            }
                                                            let _e2457 = base;
                                                            let _e2458 = acc_1;
                                                            let _e2462 = wblur_1;
                                                            base = mix(_e2457, (_e2458 / vec3(7f)), vec3((_e2462 * 0.88f)));
                                                        }
                                                    }
                                                }
                                            }
                                            let _e2467 = submat;
                                            if (_e2467 == 24u) {
                                                {
                                                    let _e2470 = flags;
                                                    if ((_e2470 & kFlagSlot1_) != 0u) {
                                                        let _e2474 = t1_;
                                                        local_92 = (_e2474.xyz * 0.55f);
                                                    } else {
                                                        local_92 = vec3<f32>(0.32f, 0.33f, 0.35f);
                                                    }
                                                    let _e2483 = local_92;
                                                    base = _e2483;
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
                                        let _e2490 = kAllowOpaqueMats;
                                        let _e2491 = klass;
                                        if (_e2490 && (_e2491 == kWorld)) {
                                            {
                                                let _e2494 = draw_tint;
                                                base = _e2494.xyz;
                                                reflectivity = 0.02f;
                                                gloss = 0.05f;
                                            }
                                        } else {
                                            let _e2498 = kAllowOpaqueMats;
                                            let _e2499 = klass;
                                            if (_e2498 && (_e2499 == kCarbon)) {
                                                {
                                                    let _e2502 = t0_;
                                                    let _e2504 = flags;
                                                    if ((_e2504 & kFlagSlot1_) != 0u) {
                                                        let _e2508 = t1_;
                                                        local_93 = _e2508.xyz;
                                                    } else {
                                                        local_93 = vec3(1f);
                                                    }
                                                    let _e2513 = local_93;
                                                    base = (_e2502.xyz * _e2513);
                                                    is_clearcoat = true;
                                                    paint_metallic = 0.12f;
                                                    paint_scale = 0.85f;
                                                    reflectivity = 0.06f;
                                                    gloss = 0.88f;
                                                }
                                            } else {
                                                let _e2520 = kAllowOpaqueMats;
                                                let _e2521 = klass;
                                                if (_e2520 && (_e2521 == kOpaque)) {
                                                    {
                                                        let _e2524 = flags;
                                                        if ((_e2524 & kFlagGrille) != 0u) {
                                                            {
                                                                gloss = 0.25f;
                                                                reflectivity = 0.04f;
                                                            }
                                                        } else {
                                                            let _e2530 = flags;
                                                            if ((_e2530 & kFlagFlat) != 0u) {
                                                                {
                                                                    gloss = 0.15f;
                                                                    reflectivity = 0.03f;
                                                                }
                                                            } else {
                                                                let _e2536 = submat;
                                                                if (_e2536 == 18u) {
                                                                    {
                                                                        let _e2539 = flags;
                                                                        if ((_e2539 & kFlagNoSlot0_) == 0u) {
                                                                            let _e2545 = t0_;
                                                                            local_94 = mix(vec3(0.35f), clamp(_e2545.xyz, vec3(0f), vec3(1f)), vec3(0.65f));
                                                                        } else {
                                                                            local_94 = vec3(1f);
                                                                        }
                                                                        let _e2558 = local_94;
                                                                        ao = _e2558;
                                                                        let _e2560 = flags;
                                                                        if ((_e2560 & kFlagSlot1_) != 0u) {
                                                                            let _e2568 = t1_;
                                                                            local_95 = mix(vec3<f32>(0.028f, 0.03f, 0.033f), (_e2568.xyz * 0.35f), vec3(0.7f));
                                                                        } else {
                                                                            local_95 = vec3<f32>(0.028f, 0.03f, 0.033f);
                                                                        }
                                                                        let _e2580 = local_95;
                                                                        uc = _e2580;
                                                                        let _e2582 = uc;
                                                                        let _e2583 = ao;
                                                                        base = (_e2582 * _e2583);
                                                                        gloss = 0.1f;
                                                                        reflectivity = 0.02f;
                                                                    }
                                                                } else {
                                                                    let _e2587 = flags;
                                                                    if ((_e2587 & kFlagNoSlot0_) != 0u) {
                                                                        {
                                                                            base = vec3<f32>(0.04f, 0.042f, 0.046f);
                                                                            gloss = 0.15f;
                                                                            reflectivity = 0.025f;
                                                                        }
                                                                    } else {
                                                                        let _e2597 = t0_;
                                                                        let _e2601 = n_geom;
                                                                        if ((_e2597.w < 0.1f) && (_e2601.y < -0.45f)) {
                                                                            {
                                                                                let _e2613 = t0_;
                                                                                base = (vec3<f32>(0.03f, 0.032f, 0.035f) * mix(vec3(0.4f), clamp(_e2613.xyz, vec3(0f), vec3(1f)), vec3(0.6f)));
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
            let _e2631 = flags;
            let _e2636 = klass;
            let _e2638 = klass;
            let _e2641 = klass;
            let _e2644 = klass;
            let _e2647 = klass;
            let _e2649 = flags;
            if ((((kCarPassMode == 0i) || (kCarPassMode == 5i)) && ((_e2631 & kFlagInstanced) == 0u)) && (((((_e2636 == kPaint) || (_e2638 == kOpaque)) || (_e2641 == kCarbon)) || (_e2644 == kRim)) || ((_e2647 == kLamp) && ((_e2649 & kFlagDamageMap) != 0u)))) {
                {
                    let _e2658 = v_local_pos_1;
                    let _e2662 = frame;
                    z_front = (smoothstep(0.65f, 1.95f, -(_e2658.z)) * _e2662.damage_zones.x);
                    let _e2669 = v_local_pos_1;
                    let _e2672 = frame;
                    z_rear = (smoothstep(0.65f, 1.95f, _e2669.z) * _e2672.damage_zones.y);
                    let _e2679 = v_local_pos_1;
                    let _e2683 = frame;
                    x_left = (smoothstep(0.5f, 0.95f, -(_e2679.x)) * _e2683.damage_zones.z);
                    let _e2690 = v_local_pos_1;
                    let _e2693 = frame;
                    x_right = (smoothstep(0.5f, 0.95f, _e2690.x) * _e2693.damage_zones.w);
                    let _e2698 = z_front;
                    let _e2699 = z_rear;
                    let _e2701 = x_left;
                    let _e2702 = x_right;
                    local_dmg = clamp(max(max(_e2698, _e2699), max(_e2701, _e2702)), 0f, 1f);
                    let _e2709 = local_dmg;
                    let _e2712 = frame;
                    if ((_e2709 > 0.02f) && (_e2712.damage_dirt.w > 0.01f)) {
                        {
                            let _e2718 = local_dmg;
                            let _e2719 = frame;
                            dmg_amt = clamp((_e2718 * _e2719.damage_dirt.w), 0f, 1f);
                            let _e2727 = kIsPlayerDrive;
                            if (kMobileFast || _e2727) {
                                local_96 = 0.55f;
                            } else {
                                let _e2732 = v_local_pos_1;
                                let _e2736 = v_local_pos_1;
                                let _e2741 = v_local_pos_1;
                                let _e2746 = fbm(vec2<f32>(((_e2732.z * 7.5f) + (_e2736.x * 3f)), (_e2741.y * 22f)));
                                local_96 = smoothstep(0.48f, 0.84f, _e2746);
                            }
                            let _e2749 = local_96;
                            streak = _e2749;
                            let _e2758 = flags;
                            if ((_e2758 & kFlagDamageMap) != 0u) {
                                {
                                    let _e2762 = v_uv0_1;
                                    let _e2763 = textureSample(damage_map_tex, damage_map_smp, _e2762);
                                    dm = _e2763;
                                    let _e2765 = dm;
                                    let _e2767 = t0_;
                                    alpha_delta = clamp((_e2765.w - _e2767.w), 0f, 1f);
                                    let _e2776 = dm;
                                    let _e2778 = t0_;
                                    let _e2784 = t0_;
                                    let _e2786 = dm;
                                    opaque_delta = (smoothstep(0.08f, 0.35f, length((_e2776.xyz - _e2778.xyz))) * step(0.95f, min(_e2784.w, _e2786.w)));
                                    let _e2792 = alpha_delta;
                                    let _e2793 = opaque_delta;
                                    tex_dmg = max(_e2792, _e2793);
                                    let _e2796 = tex_dmg;
                                    let _e2799 = dmg_amt;
                                    let _e2804 = dmg_amt;
                                    scratch_mask = clamp(((_e2796 * smoothstep(0.02f, 0.55f, _e2799)) * (0.45f + (0.55f * _e2804))), 0f, 0.92f);
                                    let _e2811 = dm;
                                    dm_safe = min(_e2811.xyz, vec3(0.36f));
                                    let _e2827 = tex_dmg;
                                    bare_metal = mix(vec3<f32>(0.1f, 0.105f, 0.115f), vec3<f32>(0.28f, 0.3f, 0.33f), vec3(smoothstep(0.45f, 0.85f, _e2827)));
                                    let _e2832 = dm_safe;
                                    let _e2833 = bare_metal;
                                    let _e2836 = tex_dmg;
                                    dmg_col = mix(_e2832, _e2833, vec3((smoothstep(0.5f, 0.9f, _e2836) * 0.55f)));
                                }
                            } else {
                                {
                                    let _e2842 = v_uv0_1;
                                    let _e2845 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e2842 * 4f));
                                    dp_4 = _e2845.xyz;
                                    let _e2848 = streak;
                                    let _e2849 = dmg_amt;
                                    scratch_mask = clamp(((_e2848 * _e2849) * 0.65f), 0f, 0.65f);
                                    let _e2860 = dp_4;
                                    dmg_col = mix(vec3<f32>(0.12f, 0.125f, 0.135f), min(_e2860, vec3(0.28f)), vec3(0.35f));
                                }
                            }
                            let _e2867 = base;
                            let _e2868 = dmg_col;
                            let _e2869 = scratch_mask;
                            base = mix(_e2867, _e2868, vec3(_e2869));
                            let _e2872 = gloss;
                            let _e2874 = scratch_mask;
                            gloss = mix(_e2872, 0.14f, (_e2874 * 0.85f));
                            let _e2878 = metal;
                            let _e2882 = scratch_mask;
                            metal = mix(_e2878, 0.45f, smoothstep(0.5f, 0.88f, _e2882));
                            let _e2885 = coat_mask;
                            let _e2887 = scratch_mask;
                            coat_mask = (_e2885 * (1f - (_e2887 * 0.92f)));
                        }
                    }
                    let _e2892 = frame;
                    if (_e2892.damage_dirt.x > 0.01f) {
                        {
                            let _e2900 = v_local_pos_1;
                            low_mask = (1f - smoothstep(0.02f, 0.76f, _e2900.y));
                            let _e2905 = v_local_pos_1;
                            let _e2909 = v_local_pos_1;
                            let _e2913 = v_local_pos_1;
                            dirt_uv = ((_e2905.xz * 0.75f) + vec2<f32>((_e2909.y * 0.9f), (_e2913.y * 0.6f)));
                            let _e2920 = dirt_uv;
                            let _e2923 = textureSample(shared_dirt_pattern_tex, shared_dirt_pattern_smp, (_e2920 * 2.5f));
                            dpat = _e2923;
                            let _e2925 = frame;
                            has_car_dirt = ((u32((max(_e2925.rim_tint_dirt.w, 0f) + 0.5f)) & 1u) != 0u);
                            let _e2942 = has_car_dirt;
                            let _e2943 = flags;
                            let _e2948 = klass;
                            if ((_e2942 && ((_e2943 & kFlagNoSlot0_) == 0u)) && (_e2948 != kRim)) {
                                {
                                    let _e2951 = v_uv0_1;
                                    let _e2952 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, _e2951);
                                    dmsk = _e2952;
                                    let _e2954 = dmsk;
                                    let _e2956 = dmsk;
                                    let _e2958 = dmsk;
                                    m_1 = clamp(max(_e2954.x, max(_e2956.y, _e2958.w)), 0.05f, 1f);
                                    let _e2965 = frame;
                                    let _e2970 = low_mask;
                                    let _e2973 = m_1;
                                    dirt = clamp(((_e2965.damage_dirt.x * mix(0.45f, 1.05f, _e2970)) * _e2973), 0f, 0.9f);
                                }
                            } else {
                                {
                                    let _e2978 = dirt_uv;
                                    let _e2981 = textureSample(shared_dirt_mask_tex, shared_dirt_mask_smp, (_e2978 * 1.2f));
                                    dmsk_1 = _e2981;
                                    let _e2983 = dmsk_1;
                                    let _e2985 = dmsk_1;
                                    m_1 = clamp(max(_e2983.x, _e2985.w), 0.15f, 1f);
                                    let _e2991 = frame;
                                    let _e2994 = low_mask;
                                    let _e3000 = m_1;
                                    dirt = clamp(((_e2991.damage_dirt.x * ((_e2994 * 0.85f) + 0.2f)) * _e3000), 0f, 0.88f);
                                }
                            }
                            let _e3009 = dpat;
                            mud_col = mix(vec3<f32>(0.18f, 0.12f, 0.075f), (_e3009.xyz * 0.45f), vec3(0.65f));
                            let _e3017 = base;
                            let _e3018 = mud_col;
                            let _e3019 = dirt;
                            base = mix(_e3017, _e3018, vec3(_e3019));
                            let _e3022 = gloss;
                            let _e3024 = dirt;
                            gloss = mix(_e3022, 0.08f, (_e3024 * 0.92f));
                            let _e3028 = metal;
                            let _e3030 = dirt;
                            metal = mix(_e3028, 0f, (_e3030 * 0.95f));
                            let _e3034 = coat_mask;
                            let _e3036 = dirt;
                            coat_mask = (_e3034 * (1f - (_e3036 * 0.95f)));
                        }
                    }
                }
            }
            let _e3043 = v_occlusion_1;
            occlusion = mix(0.35f, 1f, _e3043);
            let _e3046 = klass;
            let _e3048 = klass;
            let _e3051 = klass;
            let _e3053 = submat;
            if (((_e3046 == kInterior) || (_e3048 == kGauge)) || ((_e3051 == kChrome) && (_e3053 == 24u))) {
                let _e3058 = occlusion;
                occlusion = (_e3058 * 0.72f);
            }
            let _e3061 = frame;
            key = normalize(_e3061.key_light.xyz);
            let _e3066 = view;
            let _e3067 = key;
            h_6 = normalize((_e3066 + _e3067));
            let _e3071 = n_6;
            let _e3072 = h_6;
            nh_3 = max(dot(_e3071, _e3072), 0f);
            let _e3077 = n_6;
            let _e3078 = key;
            ndl = max(dot(_e3077, _e3078), 0f);
            let _e3097 = occlusion;
            occ_refl = _e3097;
            let _e3104 = frame;
            if (kDriveMode || (_e3104.drive.w > 0.5f)) {
                {
                    let _e3110 = frame;
                    let _e3113 = frame;
                    if (dot(_e3110.drive.xyz, _e3113.drive.xyz) > 0.000001f) {
                        let _e3119 = frame;
                        local_97 = normalize(_e3119.drive.xyz);
                    } else {
                        local_97 = vec3<f32>(0f, 1f, 0f);
                    }
                    let _e3128 = local_97;
                    up_3 = _e3128;
                    let _e3129 = frame;
                    if (_e3129.car_sun_color.w >= 0f) {
                        let _e3134 = frame;
                        local_99 = _e3134.car_sun_color.xyz;
                    } else {
                        let _e3137 = frame;
                        if (_e3137.sun_color.w >= 0f) {
                            let _e3142 = frame;
                            local_98 = (_e3142.sun_color.xyz * 0.48f);
                        } else {
                            local_98 = vec3<f32>(0.46536f, 0.401184f, 0.28032f);
                        }
                        let _e3158 = local_98;
                        local_99 = _e3158;
                    }
                    let _e3160 = local_99;
                    sun_col_1 = _e3160;
                    let _e3162 = frame;
                    if (_e3162.sun_color.w >= 0f) {
                        let _e3167 = frame;
                        local_100 = _e3167.car_light_top.xyz;
                    } else {
                        local_100 = kSkyColour;
                    }
                    let _e3171 = local_100;
                    sky_col = _e3171;
                    let _e3173 = frame;
                    if (_e3173.sun_color.w >= 0f) {
                        let _e3178 = frame;
                        local_101 = _e3178.car_light_bot.xyz;
                    } else {
                        local_101 = kGroundColour;
                    }
                    let _e3182 = local_101;
                    gnd_col_1 = _e3182;
                    let _e3184 = gnd_col_1;
                    if (dot(_e3184, vec3(1f)) < 0.02f) {
                        {
                            let _e3190 = frame;
                            if (_e3190.sun_color.w >= 0f) {
                                let _e3195 = frame;
                                local_102 = _e3195.ground_color.xyz;
                            } else {
                                local_102 = kGroundColour;
                            }
                            let _e3199 = local_102;
                            world_gnd = _e3199;
                            let _e3201 = world_gnd;
                            let _e3204 = sky_col;
                            gnd_col_1 = max((_e3201 * 0.45f), (_e3204 * 0.16f));
                        }
                    }
                    let _e3208 = frame;
                    if (_e3208.sun_color.w >= 0f) {
                        let _e3213 = frame;
                        local_103 = clamp(_e3213.sun_color.w, 0f, 1f);
                    } else {
                        let _e3219 = frame;
                        local_103 = clamp(_e3219.shadow.z, 0f, 1f);
                    }
                    let _e3226 = local_103;
                    shadow_scale = _e3226;
                    let _e3228 = shadow_scale;
                    let _e3231 = ndl;
                    if ((_e3228 > 0.001f) && (_e3231 > 0f)) {
                        let _e3235 = v_position_1;
                        let _e3236 = n_geom;
                        let _e3237 = drive_shadow(_e3235, _e3236);
                        local_104 = _e3237;
                    } else {
                        local_104 = 1f;
                    }
                    let _e3240 = local_104;
                    raw_lit = _e3240;
                    let _e3244 = ndl;
                    term_w = smoothstep(0.02f, 0.18f, _e3244);
                    let _e3249 = raw_lit;
                    let _e3250 = term_w;
                    let _e3252 = shadow_scale;
                    lit_2 = mix(1f, mix(1f, _e3249, _e3250), _e3252);
                    let _e3254 = frame;
                    if (_e3254.sun_color.w >= 0f) {
                        let _e3259 = frame;
                        local_105 = max(_e3259.car_light_top.w, 0.01f);
                    } else {
                        local_105 = 1f;
                    }
                    let _e3266 = local_105;
                    ibl_amb = _e3266;
                    let _e3269 = lit_2;
                    let _e3271 = shadow_scale;
                    let _e3273 = shadow_ambient_tint(((1f - _e3269) * _e3271));
                    sh_amb_tint = _e3273;
                    let _e3275 = sun_col_1;
                    let _e3276 = ndl;
                    let _e3278 = lit_2;
                    let _e3282 = occlusion;
                    let _e3285 = gnd_col_1;
                    let _e3286 = sky_col;
                    let _e3289 = n_6;
                    let _e3290 = up_3;
                    let _e3296 = ibl_amb;
                    let _e3298 = occlusion;
                    let _e3300 = sh_amb_tint;
                    diffuse_light = ((((_e3275 * _e3276) * _e3278) * mix(0.6f, 1f, _e3282)) + (((mix(_e3285, _e3286, vec3((0.5f + (0.5f * dot(_e3289, _e3290))))) * _e3296) * _e3298) * _e3300));
                    if kMobileFast {
                        local_106 = 6i;
                    } else {
                        local_106 = 16i;
                    }
                    let _e3306 = local_106;
                    hl_cap = _e3306;
                    let _e3308 = headlights;
                    let _e3314 = hl_cap;
                    hl_count = min(i32((_e3308.count_night.x + 0.5f)), _e3314);
                    let _e3317 = headlights;
                    hl_night = _e3317.count_night.y;
                    let _e3321 = hl_count;
                    let _e3324 = hl_night;
                    if ((_e3321 > 0i) && (_e3324 > 0.004f)) {
                        {
                            loop {
                                let _e3333 = i_3;
                                let _e3334 = hl_count;
                                if !((_e3333 < _e3334)) {
                                    break;
                                }
                                {
                                    let _e3340 = i_3;
                                    let _e3343 = headlights.beams[_e3340];
                                    origin = _e3343.origin_range.xyz;
                                    let _e3347 = i_3;
                                    let _e3350 = headlights.beams[_e3347];
                                    range = _e3350.origin_range.w;
                                    let _e3354 = v_position_1;
                                    let _e3355 = origin;
                                    to_p = (_e3354 - _e3355);
                                    let _e3358 = to_p;
                                    let _e3359 = to_p;
                                    d2_1 = dot(_e3358, _e3359);
                                    let _e3362 = d2_1;
                                    let _e3363 = range;
                                    let _e3364 = range;
                                    let _e3367 = d2_1;
                                    if ((_e3362 >= (_e3363 * _e3364)) || (_e3367 < 1.2f)) {
                                        continue;
                                    }
                                    let _e3371 = i_3;
                                    let _e3374 = headlights.beams[_e3371];
                                    bdir = _e3374.dir_power.xyz;
                                    let _e3378 = to_p;
                                    let _e3379 = bdir;
                                    if (dot(_e3378, _e3379) <= 0.35f) {
                                        continue;
                                    }
                                    let _e3383 = i_3;
                                    let _e3386 = headlights.beams[_e3383];
                                    let _e3388 = v_position_1;
                                    c_8 = (_e3386.proj * vec4<f32>(_e3388.x, _e3388.y, _e3388.z, 1f));
                                    let _e3396 = c_8;
                                    if (_e3396.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e3400 = c_8;
                                    let _e3402 = c_8;
                                    buv = (((_e3400.xy / vec2(_e3402.w)) * 0.5f) + vec2(0.5f));
                                    let _e3412 = buv;
                                    let _e3416 = buv;
                                    let _e3421 = buv;
                                    let _e3426 = buv;
                                    if ((((_e3412.x <= 0f) || (_e3416.x >= 1f)) || (_e3421.y <= 0f)) || (_e3426.y >= 1f)) {
                                        continue;
                                    }
                                    let _e3431 = buv;
                                    let _e3432 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e3431);
                                    ck = _e3432;
                                    let _e3434 = ck;
                                    let _e3436 = ck;
                                    let _e3439 = ck;
                                    let _e3442 = ck;
                                    pattern = (max(max(_e3434.x, _e3436.y), _e3439.z) * max(_e3442.w, 0.25f));
                                    let _e3448 = d2_1;
                                    dist = sqrt(_e3448);
                                    let _e3452 = dist;
                                    let _e3453 = range;
                                    att = pow(clamp(f32((1f - (_e3452 / _e3453))), 0f, 1f), 1.45f);
                                    let _e3465 = buv;
                                    let _e3472 = buv;
                                    let _e3480 = buv;
                                    let _e3488 = buv;
                                    edge_1 = (((smoothstep(0f, 0.08f, f32(_e3465.x)) * (1f - smoothstep(0.92f, 1f, f32(_e3472.x)))) * smoothstep(0f, 0.08f, f32(_e3480.y))) * (1f - smoothstep(0.92f, 1f, f32(_e3488.y))));
                                    let _e3495 = n_6;
                                    let _e3496 = to_p;
                                    let _e3498 = dist;
                                    facing = max(dot(_e3495, vec3<f32>((-(_e3496) / vec3(_e3498)))), 0f);
                                    let _e3506 = hl_sum;
                                    let _e3507 = i_3;
                                    let _e3510 = headlights.beams[_e3507];
                                    let _e3513 = pattern;
                                    let _e3515 = att;
                                    let _e3517 = edge_1;
                                    let _e3519 = facing;
                                    let _e3521 = i_3;
                                    let _e3524 = headlights.beams[_e3521];
                                    hl_sum = (_e3506 + (((((_e3510.color.xyz * _e3513) * _e3515) * _e3517) * _e3519) * _e3524.dir_power.w));
                                }
                                continuing {
                                    let _e3337 = i_3;
                                    i_3 = (_e3337 + 1i);
                                }
                            }
                            let _e3529 = diffuse_light;
                            let _e3530 = hl_sum;
                            let _e3531 = hl_night;
                            diffuse_light = (_e3529 + ((_e3530 * _e3531) * 0.85f));
                        }
                    }
                    if kMobileFast {
                        local_107 = 2i;
                    } else {
                        local_107 = 6i;
                    }
                    let _e3539 = local_107;
                    dyn_cap = _e3539;
                    let _e3541 = frame;
                    let _e3548 = dyn_cap;
                    dyn_count = clamp(i32((_e3541.dyn_light_meta.x + 0.5f)), 0i, _e3548);
                    let _e3551 = dyn_count;
                    if (_e3551 > 0i) {
                        {
                            let _e3559 = gloss;
                            std_pow = mix(12f, 220f, _e3559);
                            loop {
                                let _e3564 = i_4;
                                let _e3565 = dyn_count;
                                if !((_e3564 < _e3565)) {
                                    break;
                                }
                                {
                                    let _e3571 = i_4;
                                    let _e3574 = frame.dyn_light_pos[_e3571];
                                    lpos = _e3574.xyz;
                                    let _e3577 = i_4;
                                    let _e3580 = frame.dyn_light_pos[_e3577];
                                    radius_1 = max(_e3580.w, 0.5f);
                                    let _e3585 = lpos;
                                    let _e3586 = v_position_1;
                                    to_l = (_e3585 - _e3586);
                                    let _e3589 = to_l;
                                    let _e3590 = to_l;
                                    d2_2 = dot(_e3589, _e3590);
                                    let _e3593 = radius_1;
                                    let _e3594 = radius_1;
                                    r2_ = (_e3593 * _e3594);
                                    let _e3597 = d2_2;
                                    let _e3598 = r2_;
                                    let _e3600 = d2_2;
                                    if ((_e3597 >= _e3598) || (_e3600 < 0.0001f)) {
                                        continue;
                                    }
                                    let _e3604 = d2_2;
                                    dist_1 = sqrt(_e3604);
                                    let _e3607 = to_l;
                                    let _e3608 = dist_1;
                                    L = vec3<f32>((_e3607 / vec3(_e3608)));
                                    let _e3613 = n_6;
                                    let _e3614 = L;
                                    ndl_l = max(dot(_e3613, _e3614), 0f);
                                    let _e3619 = ndl_l;
                                    if (_e3619 <= 0.001f) {
                                        continue;
                                    }
                                    let _e3622 = d2_2;
                                    let _e3623 = r2_;
                                    ratio = f32((_e3622 / _e3623));
                                    let _e3628 = ratio;
                                    let _e3629 = ratio;
                                    win = clamp((1f - (_e3628 * _e3629)), 0f, 1f);
                                    let _e3636 = win;
                                    let _e3637 = win;
                                    let _e3641 = d2_2;
                                    att_1 = ((_e3636 * _e3637) / f32((1f + (0.28f * _e3641))));
                                    let _e3647 = i_4;
                                    let _e3650 = frame.dyn_light_col[_e3647];
                                    let _e3652 = att_1;
                                    lcol = (_e3650.xyz * _e3652);
                                    let _e3655 = i_4;
                                    let _e3658 = frame.dyn_light_col[_e3655];
                                    spec_s = max(_e3658.w, 0f);
                                    let _e3663 = dyn_diff;
                                    let _e3664 = lcol;
                                    let _e3665 = ndl_l;
                                    dyn_diff = (_e3663 + (_e3664 * _e3665));
                                    if !(kMobileFast) {
                                        {
                                            let _e3669 = L;
                                            let _e3670 = view;
                                            H_l = normalize((_e3669 + _e3670));
                                            let _e3674 = n_6;
                                            let _e3675 = H_l;
                                            nh_l = max(dot(_e3674, _e3675), 0f);
                                            let _e3680 = dyn_spec_coat;
                                            let _e3681 = lcol;
                                            let _e3682 = nh_l;
                                            let _e3684 = ggx_d(_e3682, 0.09f);
                                            let _e3688 = ndl_l;
                                            let _e3690 = spec_s;
                                            dyn_spec_coat = (_e3680 + (((_e3681 * (_e3684 * 0.045f)) * _e3688) * _e3690));
                                            let _e3693 = dyn_spec_std;
                                            let _e3694 = lcol;
                                            let _e3695 = nh_l;
                                            let _e3696 = std_pow;
                                            let _e3699 = std_pow;
                                            let _e3705 = ndl_l;
                                            let _e3707 = gloss;
                                            let _e3709 = spec_s;
                                            dyn_spec_std = (_e3693 + (((((_e3694 * pow(_e3695, _e3696)) * ((_e3699 + 8f) * 0.035f)) * _e3705) * _e3707) * _e3709));
                                        }
                                    }
                                }
                                continuing {
                                    let _e3568 = i_4;
                                    i_4 = (_e3568 + 1i);
                                }
                            }
                            let _e3712 = diffuse_light;
                            let _e3713 = dyn_diff;
                            diffuse_light = (_e3712 + _e3713);
                        }
                    }
                    let _e3715 = sun_col_1;
                    direct_col = _e3715;
                    let _e3716 = klass;
                    let _e3718 = submat;
                    if ((_e3716 == kChrome) && (_e3718 != 24u)) {
                        local_108 = 0.5f;
                    } else {
                        local_108 = 0.3f;
                    }
                    let _e3725 = local_108;
                    damp = _e3725;
                    let _e3727 = occlusion;
                    let _e3728 = damp;
                    let _e3730 = lit_2;
                    occ_refl = (_e3727 * mix(_e3728, 1f, _e3730));
                }
            } else {
                {
                    let _e3733 = frame;
                    fill = normalize(_e3733.fill_light.xyz);
                    let _e3738 = n_6;
                    let _e3740 = env(_e3738, 6f);
                    let _e3741 = frame;
                    let _e3745 = occlusion;
                    let _e3747 = frame;
                    let _e3750 = ndl;
                    let _e3754 = occlusion;
                    let _e3757 = frame;
                    let _e3760 = n_6;
                    let _e3761 = fill;
                    let _e3766 = occlusion;
                    let _e3769 = frame;
                    diffuse_light = (((_e3740 * _e3741.tint_light.xyz) * _e3745) + ((((_e3747.key_light.w * _e3750) * mix(0.5f, 1f, _e3754)) + ((_e3757.fill_light.w * max(dot(_e3760, _e3761), 0f)) * _e3766)) * _e3769.tint_light.xyz));
                    let _e3774 = frame;
                    let _e3777 = frame;
                    direct_col = (_e3774.key_light.w * _e3777.tint_light.xyz);
                }
            }
            let _e3784 = flags;
            if ((kCarPassMode == 0i) && ((_e3784 & kFlagMirror) != 0u)) {
                {
                    let _e3789 = frame;
                    let _e3794 = draw;
                    let _e3800 = draw;
                    if (((_e3789.shadow_far_bias.w > 0.5f) && (_e3794.uv1_.y > 0f)) && (_e3800.uv1_.w > 0f)) {
                        {
                            let _e3810 = submat;
                            if (_e3810 == 10u) {
                                {
                                    u_lo_3 = 0.004f;
                                    u_hi_3 = 0.329f;
                                }
                            } else {
                                let _e3815 = submat;
                                if (_e3815 == 12u) {
                                    {
                                        u_lo_3 = 0.671f;
                                        u_hi_3 = 0.996f;
                                    }
                                }
                            }
                            let _e3820 = v_position_1;
                            let _e3822 = draw;
                            let _e3826 = draw;
                            u_loc = clamp(((_e3820.x - _e3822.uv1_.x) * _e3826.uv1_.y), 0f, 1f);
                            let _e3835 = v_position_1;
                            let _e3837 = draw;
                            let _e3841 = draw;
                            v_loc = clamp((1f - ((_e3835.y - _e3837.uv1_.z) * _e3841.uv1_.w)), 0f, 1f);
                            let _e3850 = u_lo_3;
                            let _e3851 = u_hi_3;
                            let _e3853 = u_loc;
                            let _e3856 = v_loc;
                            muv_3 = vec2<f32>(mix(_e3850, _e3851, (1f - _e3853)), clamp(_e3856, 0.01f, 0.99f));
                            let _e3862 = muv_3;
                            let _e3863 = textureSample(mirror_map_tex, mirror_map_smp, _e3862);
                            colour_2 = (_e3863.xyz * 0.92f);
                        }
                    } else {
                        {
                            let _e3867 = r;
                            let _e3869 = env(_e3867, 0.25f);
                            colour_2 = (_e3869 * 0.85f);
                        }
                    }
                    alpha_2 = 1f;
                }
            } else {
                let _e3873 = kAllowOpaqueMats;
                let _e3874 = is_clearcoat;
                if (_e3873 && _e3874) {
                    {
                        let _e3876 = n_6;
                        n_coat = _e3876;
                        let _e3880 = kIsInstPass;
                        let _e3883 = frame;
                        let _e3889 = eye_dist;
                        let _e3893 = coat_mask;
                        if (((((kEnableCarDetail && !(kEnvProbe)) && !(_e3880)) && (_e3883.phase_b_params.x > 0.5f)) && (_e3889 < 4f)) && (_e3893 > 0.05f)) {
                            {
                                let _e3900 = eye_dist;
                                let _e3903 = coat_mask;
                                peel_fade = ((1f - smoothstep(1.8f, 4f, _e3900)) * _e3903);
                                let _e3906 = n_6;
                                an_p = abs(_e3906);
                                let _e3909 = an_p;
                                let _e3911 = an_p;
                                let _e3914 = an_p;
                                let _e3916 = an_p;
                                if ((_e3909.y >= _e3911.x) && (_e3914.y >= _e3916.z)) {
                                    let _e3920 = v_local_pos_1;
                                    local_110 = _e3920.xz;
                                } else {
                                    let _e3922 = an_p;
                                    let _e3924 = an_p;
                                    if (_e3922.x >= _e3924.z) {
                                        let _e3927 = v_local_pos_1;
                                        local_109 = _e3927.zy;
                                    } else {
                                        let _e3929 = v_local_pos_1;
                                        local_109 = _e3929.xy;
                                    }
                                    let _e3932 = local_109;
                                    local_110 = _e3932;
                                }
                                let _e3934 = local_110;
                                puv = _e3934;
                                let _e3936 = puv;
                                gp_1 = (_e3936 * 115f);
                                let _e3940 = gp_1;
                                let _e3941 = vnoise(_e3940);
                                p0_ = _e3941;
                                let _e3943 = gp_1;
                                let _e3948 = vnoise((_e3943 + vec2<f32>(0.35f, 0f)));
                                let _e3949 = p0_;
                                let _e3951 = gp_1;
                                let _e3956 = vnoise((_e3951 + vec2<f32>(0f, 0.35f)));
                                let _e3957 = p0_;
                                g_peel = vec2<f32>((_e3948 - _e3949), (_e3956 - _e3957));
                                let _e3961 = n_6;
                                let _e3962 = T_frame;
                                let _e3963 = g_peel;
                                let _e3966 = B_frame;
                                let _e3967 = g_peel;
                                let _e3972 = peel_fade;
                                n_coat = normalize((_e3961 + (((_e3962 * _e3963.x) + (_e3966 * _e3967.y)) * (0.045f * _e3972))));
                            }
                        }
                        let _e3977 = view;
                        let _e3979 = n_coat;
                        r_coat = reflect(-(_e3977), _e3979);
                        let _e3982 = n_coat;
                        let _e3983 = view;
                        nv_c = clamp(dot(_e3982, _e3983), 0f, 1f);
                        let _e3989 = n_coat;
                        let _e3990 = key;
                        nl_c = max(dot(_e3989, _e3990), 0f);
                        let _e3995 = n_coat;
                        let _e3996 = h_6;
                        nh_c = max(dot(_e3995, _e3996), 0f);
                        let _e4001 = kIsInstPass;
                        let _e4002 = flags;
                        is_inst = (_e4001 || ((_e4002 & kFlagInstanced) != 0u));
                        let _e4008 = is_inst;
                        if _e4008 {
                            local_111 = 1.55f;
                        } else {
                            let _e4010 = frame;
                            local_111 = clamp(_e4010.paint_shader_a.x, 1f, 5f);
                        }
                        let _e4017 = local_111;
                        p_fidx = _e4017;
                        let _e4019 = is_inst;
                        if _e4019 {
                            local_112 = 0.9f;
                        } else {
                            let _e4021 = frame;
                            local_112 = clamp(_e4021.paint_shader_a.y, 0f, 1.5f);
                        }
                        let _e4028 = local_112;
                        p_fscl = _e4028;
                        let _e4030 = is_inst;
                        if _e4030 {
                            local_113 = 1f;
                        } else {
                            let _e4032 = frame;
                            local_113 = clamp(_e4032.paint_shader_a.z, 0.05f, 2f);
                        }
                        let _e4039 = local_113;
                        p_cube = _e4039;
                        let _e4041 = p_fidx;
                        let _e4044 = p_fidx;
                        f0_ratio = ((_e4041 - 1f) / (_e4044 + 1f));
                        let _e4049 = f0_ratio;
                        let _e4050 = f0_ratio;
                        F0_coat = clamp((_e4049 * _e4050), 0.02f, 0.35f);
                        let _e4057 = nv_c;
                        omv_c = (1f - _e4057);
                        let _e4060 = omv_c;
                        let _e4061 = omv_c;
                        omv_c2_ = (_e4060 * _e4061);
                        let _e4065 = nl_c;
                        oml_c = (1f - _e4065);
                        let _e4068 = oml_c;
                        let _e4069 = oml_c;
                        oml_c2_ = (_e4068 * _e4069);
                        let _e4072 = F0_coat;
                        let _e4074 = F0_coat;
                        let _e4076 = p_fscl;
                        let _e4078 = omv_c2_;
                        let _e4079 = omv_c2_;
                        let _e4081 = omv_c;
                        let _e4085 = F0_coat;
                        let _e4088 = coat_mask;
                        F_coat_v = (clamp((_e4072 + (((1f - _e4074) * _e4076) * ((_e4078 * _e4079) * _e4081))), _e4085, 0.9f) * _e4088);
                        let _e4091 = F0_coat;
                        let _e4093 = F0_coat;
                        let _e4095 = p_fscl;
                        let _e4097 = oml_c2_;
                        let _e4098 = oml_c2_;
                        let _e4100 = oml_c;
                        let _e4104 = F0_coat;
                        let _e4107 = coat_mask;
                        F_coat_l = (clamp((_e4091 + (((1f - _e4093) * _e4095) * ((_e4097 * _e4098) * _e4100))), _e4104, 0.9f) * _e4107);
                        let _e4110 = frame;
                        if (kDriveMode || (_e4110.drive.w > 0.5f)) {
                            local_114 = 0.58f;
                        } else {
                            local_114 = 0.72f;
                        }
                        let _e4119 = local_114;
                        let _e4120 = p_cube;
                        coat_env_scale = (_e4119 * _e4120);
                        let _e4123 = r_coat;
                        let _e4125 = env(_e4123, 0.65f);
                        let _e4126 = frame;
                        let _e4130 = occ_refl;
                        let _e4132 = coat_env_scale;
                        coat_refl = (((_e4125 * _e4126.reflect_tint.xyz) * _e4130) * _e4132);
                        let _e4135 = nh_c;
                        let _e4137 = ggx_d(_e4135, 0.065f);
                        coat_ggx = (_e4137 * 0.022f);
                        let _e4141 = is_inst;
                        let _e4143 = frame;
                        if (!(_e4141) && (_e4143.paint_shader_a.w > 0.001f)) {
                            let _e4149 = nh_c;
                            let _e4150 = frame;
                            let _e4157 = frame;
                            local_115 = ((pow(_e4149, clamp(_e4150.paint_shader_d.z, 8f, 256f)) * _e4157.paint_shader_a.w) * 0.35f);
                        } else {
                            local_115 = 0f;
                        }
                        let _e4165 = local_115;
                        xml_spec1_ = _e4165;
                        let _e4167 = direct_col;
                        let _e4168 = coat_ggx;
                        let _e4169 = xml_spec1_;
                        let _e4172 = nl_c;
                        let _e4174 = lit_2;
                        let _e4176 = dyn_spec_coat;
                        let _e4178 = coat_mask;
                        coat_spec = (((((_e4167 * (_e4168 + _e4169)) * _e4172) * _e4174) + _e4176) * _e4178);
                        let _e4182 = F_coat_v;
                        let _e4185 = F_coat_l;
                        base_atten_direct = ((1f - _e4182) * (1f - _e4185));
                        let _e4190 = F_coat_v;
                        base_atten_ibl = (1f - _e4190);
                        let _e4193 = base;
                        let _e4194 = paint_scale;
                        let _e4196 = diffuse_light;
                        let _e4198 = base_atten_ibl;
                        basecoat = (((_e4193 * _e4194) * _e4196) * _e4198);
                        let _e4201 = paint_metallic;
                        if (_e4201 > 0.01f) {
                            {
                                let _e4204 = r;
                                let _e4206 = env(_e4204, 3.4f);
                                let _e4207 = frame;
                                let _e4211 = occ_refl;
                                let _e4213 = p_cube;
                                met_cube = (((_e4206 * _e4207.reflect_tint.xyz) * _e4211) * _e4213);
                                let _e4216 = is_inst;
                                if _e4216 {
                                    local_116 = vec4<f32>(3f, 12f, 2f, 4f);
                                } else {
                                    let _e4222 = frame;
                                    local_116 = _e4222.paint_shader_b;
                                }
                                let _e4225 = local_116;
                                ps_b = _e4225;
                                let _e4227 = ps_b;
                                s2_gain = clamp((_e4227.x / 7f), 0.25f, 2.2f);
                                let _e4236 = ps_b;
                                s2_alpha = clamp((sqrt((2f / max((_e4236.y + 2f), 3f))) * 0.52f), 0.14f, 0.45f);
                                let _e4250 = ps_b;
                                s3_gain = clamp((_e4250.z / 6f), 0.25f, 2.2f);
                                let _e4259 = ps_b;
                                s3_alpha = clamp((sqrt((2f / max((_e4259.w + 2f), 3f))) * 0.82f), 0.28f, 0.72f);
                                let _e4273 = nh_3;
                                let _e4274 = s2_alpha;
                                let _e4275 = ggx_d(_e4273, _e4274);
                                let _e4278 = s2_gain;
                                lobe_mid = ((_e4275 * 0.15f) * _e4278);
                                let _e4281 = nh_3;
                                let _e4282 = s3_alpha;
                                let _e4283 = ggx_d(_e4281, _e4282);
                                let _e4286 = s3_gain;
                                lobe_broad = ((_e4283 * 0.24f) * _e4286);
                                let _e4289 = base;
                                flake_tint = mix(_e4289, vec3(0.95f), vec3(0.35f));
                                let _e4296 = basecoat;
                                let _e4297 = base;
                                let _e4298 = met_cube;
                                let _e4302 = paint_metallic;
                                let _e4304 = base_atten_ibl;
                                basecoat = (_e4296 + ((((_e4297 * _e4298) * 0.36f) * _e4302) * _e4304));
                                let _e4307 = basecoat;
                                let _e4308 = base;
                                let _e4309 = direct_col;
                                let _e4311 = lobe_mid;
                                let _e4312 = lobe_broad;
                                let _e4315 = ndl;
                                let _e4317 = lit_2;
                                let _e4319 = paint_metallic;
                                let _e4321 = base_atten_direct;
                                basecoat = (_e4307 + ((((((_e4308 * _e4309) * (_e4311 + _e4312)) * _e4315) * _e4317) * _e4319) * _e4321));
                                let _e4328 = is_inst;
                                let _e4331 = flake_boost;
                                if ((((kEnableCarDetail && !(kEnvProbe)) && !(kMobileFast)) && !(_e4328)) && (_e4331 > 0.01f)) {
                                    {
                                        let _e4335 = v_local_pos_1;
                                        let _e4336 = n_6;
                                        let _e4337 = h_6;
                                        let _e4338 = T_frame;
                                        let _e4339 = B_frame;
                                        let _e4341 = frame;
                                        let _e4344 = eval_multiscale_flake(_e4335, _e4336, _e4337, _e4338, _e4339, 220f, _e4341.phase_b_params.x);
                                        glint = _e4344;
                                        let _e4346 = basecoat;
                                        let _e4347 = flake_tint;
                                        let _e4348 = direct_col;
                                        let _e4350 = glint;
                                        let _e4352 = flake_boost;
                                        let _e4354 = ndl;
                                        let _e4356 = lit_2;
                                        let _e4358 = paint_metallic;
                                        let _e4360 = base_atten_direct;
                                        basecoat = (_e4346 + (((((((_e4347 * _e4348) * _e4350) * _e4352) * _e4354) * _e4356) * _e4358) * _e4360));
                                    }
                                }
                            }
                        }
                        let _e4363 = basecoat;
                        let _e4364 = F_coat_v;
                        let _e4365 = coat_refl;
                        let _e4368 = coat_spec;
                        let _e4370 = emissive;
                        colour_2 = (((_e4363 + (_e4364 * _e4365)) + _e4368) + _e4370);
                    }
                } else {
                    let _e4372 = kAllowOpaqueMats;
                    let _e4373 = klass;
                    let _e4376 = submat;
                    let _e4379 = submat;
                    if ((_e4372 && (_e4373 == kRim)) && ((_e4376 == 3u) || (_e4379 == 13u))) {
                        {
                            let _e4384 = v_hub_radial_1;
                            let _e4385 = n_6;
                            let _e4386 = v_hub_radial_1;
                            let _e4387 = n_6;
                            rad_v = (_e4384 - (_e4385 * dot(_e4386, _e4387)));
                            let _e4392 = rad_v;
                            rlen = length(_e4392);
                            let _e4395 = rlen;
                            if (_e4395 > 0.0001f) {
                                let _e4398 = rad_v;
                                let _e4399 = rlen;
                                local_117 = (_e4398 / vec3(_e4399));
                            } else {
                                let _e4402 = T_frame;
                                local_117 = _e4402;
                            }
                            let _e4404 = local_117;
                            R_axis = _e4404;
                            let _e4406 = n_6;
                            let _e4407 = R_axis;
                            T_axis = normalize(cross(_e4406, _e4407));
                            let _e4411 = n_6;
                            let _e4412 = h_6;
                            let _e4413 = T_axis;
                            let _e4414 = R_axis;
                            let _e4417 = aniso_ggx_d(_e4411, _e4412, _e4413, _e4414, 0.09f, 0.45f);
                            d_aniso = _e4417;
                            let _e4421 = base;
                            let _e4424 = metal;
                            rotor_f0_ = mix(vec3(0.04f), (_e4421 * 1.15f), vec3(_e4424));
                            let _e4429 = nv;
                            omv_rot = (1f - _e4429);
                            let _e4432 = omv_rot;
                            let _e4433 = omv_rot;
                            omv_rot2_ = (_e4432 * _e4433);
                            let _e4436 = rotor_f0_;
                            let _e4439 = rotor_f0_;
                            let _e4441 = omv_rot2_;
                            let _e4442 = omv_rot2_;
                            let _e4444 = omv_rot;
                            rotor_f = (_e4436 + ((vec3(1f) - _e4439) * ((_e4441 * _e4442) * _e4444)));
                            let _e4449 = direct_col;
                            let _e4450 = rotor_f;
                            let _e4452 = d_aniso;
                            let _e4456 = ndl;
                            let _e4458 = lit_2;
                            let _e4460 = dyn_spec_std;
                            aniso_spec = (((((_e4449 * _e4450) * (_e4452 * 0.18f)) * _e4456) * _e4458) + (_e4460 * 0.45f));
                            let _e4468 = kIsInstPass;
                            if !(_e4468) {
                                {
                                    let _e4472 = flags;
                                    if ((_e4472 & kFlagInstanced) == 0u) {
                                        {
                                            let _e4476 = v_local_pos_1;
                                            disc_r = length(_e4476.yz);
                                            let _e4482 = disc_r;
                                            let _e4487 = disc_r;
                                            pad_ring = (smoothstep(0.065f, 0.115f, _e4482) * (1f - smoothstep(0.165f, 0.24f, _e4487)));
                                            let _e4492 = submat;
                                            let _e4495 = v_position_1;
                                            is_rear_rotor = ((_e4492 == 13u) || (_e4495.z > 0.15f));
                                            let _e4501 = frame;
                                            let _e4504 = frame;
                                            front_h = max(_e4501.dyn_light_meta.y, _e4504.phase_b_params.y);
                                            let _e4509 = frame;
                                            let _e4514 = frame;
                                            if ((_e4509.dyn_light_meta.y > 0.0001f) || (_e4514.dyn_light_meta.z > 0.0001f)) {
                                                let _e4520 = frame;
                                                local_118 = _e4520.dyn_light_meta.z;
                                            } else {
                                                let _e4523 = frame;
                                                local_118 = (_e4523.phase_b_params.y * 0.4286f);
                                            }
                                            let _e4529 = local_118;
                                            rear_h = _e4529;
                                            let _e4531 = is_rear_rotor;
                                            if _e4531 {
                                                let _e4532 = rear_h;
                                                local_119 = _e4532;
                                            } else {
                                                let _e4533 = front_h;
                                                local_119 = _e4533;
                                            }
                                            let _e4535 = local_119;
                                            rotor_heat = _e4535;
                                            let _e4536 = rotor_heat;
                                            let _e4537 = blackbody_rotor_rgb(_e4536);
                                            let _e4538 = pad_ring;
                                            thermal_glow = (_e4537 * _e4538);
                                        }
                                    }
                                }
                            }
                            let _e4540 = r;
                            let _e4542 = gloss;
                            let _e4546 = env(_e4540, ((1f - _e4542) * 6f));
                            let _e4547 = frame;
                            let _e4551 = occ_refl;
                            reflection = ((_e4546 * _e4547.reflect_tint.xyz) * _e4551);
                            let _e4554 = base;
                            let _e4556 = metal;
                            let _e4559 = diffuse_light;
                            let _e4561 = rotor_f;
                            let _e4562 = reflection;
                            let _e4567 = aniso_spec;
                            let _e4569 = thermal_glow;
                            let _e4571 = emissive;
                            colour_2 = ((((((_e4554 * (1f - _e4556)) * _e4559) + ((_e4561 * _e4562) * 0.85f)) + _e4567) + _e4569) + _e4571);
                        }
                    } else {
                        {
                            let _e4574 = nv;
                            omv_std = (1f - _e4574);
                            let _e4577 = omv_std;
                            let _e4578 = omv_std;
                            omv_std2_ = (_e4577 * _e4578);
                            let _e4581 = reflectivity;
                            let _e4582 = gloss;
                            let _e4583 = reflectivity;
                            let _e4585 = reflectivity;
                            let _e4587 = omv_std2_;
                            let _e4588 = omv_std2_;
                            let _e4590 = omv_std;
                            fresnel = (_e4581 + ((max(_e4582, _e4583) - _e4585) * ((_e4587 * _e4588) * _e4590)));
                            let _e4595 = fresnel;
                            let _e4597 = base;
                            let _e4600 = fresnel;
                            let _e4603 = metal;
                            specular_colour = mix(vec3(_e4595), (_e4597 * mix(0.5f, 1f, _e4600)), vec3(_e4603));
                            let _e4609 = gloss;
                            let _e4610 = gloss;
                            env_gain = mix(0.12f, 1f, (_e4609 * _e4610));
                            let _e4614 = klass;
                            if (_e4614 == kInterior) {
                                {
                                    let _e4616 = submat;
                                    if (_e4616 == 23u) {
                                        local_122 = 0f;
                                    } else {
                                        let _e4620 = submat;
                                        if (_e4620 == 19u) {
                                            local_121 = 0.18f;
                                        } else {
                                            let _e4624 = submat;
                                            if (_e4624 == 5u) {
                                                local_120 = 0.1f;
                                            } else {
                                                local_120 = 0.02f;
                                            }
                                            let _e4630 = local_120;
                                            local_121 = _e4630;
                                        }
                                        let _e4632 = local_121;
                                        local_122 = _e4632;
                                    }
                                    let _e4634 = local_122;
                                    env_gain = _e4634;
                                }
                            } else {
                                let _e4635 = klass;
                                let _e4637 = submat;
                                if ((_e4635 == kChrome) && (_e4637 == 24u)) {
                                    {
                                        env_gain = 0.3f;
                                    }
                                }
                            }
                            let _e4642 = r;
                            let _e4644 = gloss;
                            let _e4648 = env(_e4642, ((1f - _e4644) * 6f));
                            let _e4649 = frame;
                            let _e4653 = occ_refl;
                            let _e4655 = env_gain;
                            reflection_1 = (((_e4648 * _e4649.reflect_tint.xyz) * _e4653) * _e4655);
                            let _e4660 = gloss;
                            spec_exp = mix(8f, 400f, _e4660);
                            let _e4663 = gloss;
                            spec_gain = _e4663;
                            let _e4665 = klass;
                            if (_e4665 == kInterior) {
                                {
                                    let _e4667 = submat;
                                    if (_e4667 == 23u) {
                                        {
                                            spec_gain = 0f;
                                        }
                                    } else {
                                        let _e4671 = submat;
                                        let _e4674 = submat;
                                        if ((_e4671 == 5u) || (_e4674 == 19u)) {
                                            {
                                                let _e4680 = gloss;
                                                spec_exp = mix(16f, 120f, _e4680);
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
                            let _e4684 = frame;
                            if (kDriveMode || (_e4684.drive.w > 0.5f)) {
                                let _e4690 = direct_col;
                                let _e4691 = nh_3;
                                let _e4692 = spec_exp;
                                let _e4695 = spec_exp;
                                let _e4701 = ndl;
                                let _e4703 = lit_2;
                                let _e4705 = spec_gain;
                                let _e4707 = dyn_spec_std;
                                let _e4708 = klass;
                                if (_e4708 == kInterior) {
                                    let _e4710 = spec_gain;
                                    local_123 = _e4710;
                                } else {
                                    local_123 = 1f;
                                }
                                let _e4713 = local_123;
                                local_124 = (((((((_e4690 * pow(_e4691, _e4692)) * (_e4695 + 8f)) * 0.04f) * _e4701) * _e4703) * _e4705) + (_e4707 * _e4713));
                            } else {
                                let _e4716 = nh_3;
                                let _e4717 = spec_exp;
                                let _e4719 = direct_col;
                                let _e4721 = spec_gain;
                                local_124 = ((pow(_e4716, _e4717) * _e4719) * _e4721);
                            }
                            let _e4724 = local_124;
                            highlight = _e4724;
                            let _e4726 = base;
                            let _e4728 = metal;
                            let _e4731 = diffuse_light;
                            let _e4733 = specular_colour;
                            let _e4734 = reflection_1;
                            let _e4735 = highlight;
                            let _e4739 = emissive;
                            colour_2 = ((((_e4726 * (1f - _e4728)) * _e4731) + (_e4733 * (_e4734 + _e4735))) + _e4739);
                            let _e4741 = kAllowOpaqueMats;
                            let _e4742 = klass;
                            if (_e4741 && (_e4742 == kTyre)) {
                                {
                                    let _e4745 = nh_3;
                                    let _e4746 = nh_3;
                                    nh2_ = (_e4745 * _e4746);
                                    let _e4749 = nh2_;
                                    let _e4750 = nh2_;
                                    let _e4752 = nh_3;
                                    let _e4756 = ndl;
                                    let _e4758 = lit_2;
                                    rubber_spec = (((((_e4749 * _e4750) * _e4752) * 0.16f) * _e4756) * _e4758);
                                    let _e4761 = omv_std2_;
                                    let _e4762 = omv_std;
                                    rubber_rim = ((_e4761 * _e4762) * 0.06f);
                                    let _e4767 = colour_2;
                                    let _e4768 = direct_col;
                                    let _e4769 = rubber_spec;
                                    let _e4771 = n_6;
                                    let _e4773 = env(_e4771, 5f);
                                    let _e4774 = rubber_rim;
                                    let _e4776 = occlusion;
                                    colour_2 = (_e4767 + ((_e4768 * _e4769) + ((_e4773 * _e4774) * _e4776)));
                                }
                            }
                        }
                    }
                }
            }
            let _e4780 = frame;
            let _e4788 = flags;
            if ((kDriveMode || (_e4780.drive.w > 0.5f)) && ((kCarPassMode != 0i) || ((_e4788 & kFlagMirror) == 0u))) {
                {
                    let _e4794 = colour_2;
                    let _e4795 = eye_dist;
                    let _e4796 = view;
                    let _e4798 = up_3;
                    let _e4799 = key;
                    let _e4802 = apply_car_haze_dir(_e4794, _e4795, -(_e4796), _e4798, _e4799, 1f, false);
                    colour_2 = _e4802;
                }
            }
            let _e4803 = colour_2;
            let _e4804 = frame;
            colour_2 = (_e4803 * _e4804.options.x);
            let _e4808 = alpha_2;
            out_a = _e4808;
            let _e4813 = kAllowOpaqueMats;
            let _e4815 = klass;
            let _e4820 = flags;
            if ((((kLinearOut && kEnableSsr) && _e4813) && (_e4815 != kGlass)) && ((kCarPassMode != 0i) || ((_e4820 & kFlagMirror) == 0u))) {
                {
                    let _e4826 = is_clearcoat;
                    if _e4826 {
                        {
                            let _e4828 = coat_mask;
                            out_a = clamp((0.52f * _e4828), 0f, 0.58f);
                        }
                    } else {
                        let _e4833 = klass;
                        let _e4835 = submat;
                        if ((_e4833 == kChrome) && (_e4835 != 24u)) {
                            {
                                out_a = 0.95f;
                            }
                        } else {
                            let _e4840 = klass;
                            if (_e4840 == kRim) {
                                {
                                    let _e4842 = submat;
                                    if (_e4842 == 1u) {
                                        local_126 = 0.85f;
                                    } else {
                                        let _e4846 = submat;
                                        if (_e4846 == 2u) {
                                            local_125 = 0f;
                                        } else {
                                            local_125 = 0.45f;
                                        }
                                        let _e4852 = local_125;
                                        local_126 = _e4852;
                                    }
                                    let _e4854 = local_126;
                                    out_a = _e4854;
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
            let _e4856 = colour_2;
            let _e4857 = out_rgb(_e4856);
            encoded_rgb = _e4857;
            let _e4859 = post_premul;
            if _e4859 {
                let _e4860 = encoded_rgb;
                let _e4861 = out_a;
                encoded_rgb = (_e4860 * _e4861);
            }
            let _e4863 = encoded_rgb;
            let _e4864 = out_a;
            out_color = vec4<f32>(_e4863.x, _e4863.y, _e4863.z, _e4864);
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
