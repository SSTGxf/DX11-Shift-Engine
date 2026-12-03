diagnostic(off, derivative_uniformity);

struct Optical {
    flags_near: vec4<f32>,
    mblur: vec4<f32>,
    dof: vec4<f32>,
    sun: vec4<f32>,
    sun_color: vec4<f32>,
    vig_top_col: vec4<f32>,
    vig_top_geom: vec4<f32>,
    vig_top_rot: vec4<f32>,
    vig_bot_col: vec4<f32>,
    vig_bot_geom: vec4<f32>,
    vig_bot_rot: vec4<f32>,
    texel_size: vec4<f32>,
    modern_p: vec4<f32>,
    sota_p: vec4<f32>,
    phase_b: vec4<f32>,
    display_p: vec4<f32>,
}

struct Post {
    mode: vec4<f32>,
    abc: vec4<f32>,
    def: vec4<f32>,
    desat: vec4<f32>,
    bloom_p: vec4<f32>,
    balance: vec4<f32>,
    exp_keys: vec4<f32>,
    exp_ev: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

@group(0) @binding(0) 
var src_tex: texture_2d<f32>;
@group(0) @binding(16) 
var src_smp: sampler;
@group(0) @binding(1) 
var aux_tex: texture_2d<f32>;
@group(0) @binding(17) 
var aux_smp: sampler;
@group(0) @binding(2) 
var lut3d_tex: texture_3d<f32>;
@group(0) @binding(18) 
var lut3d_smp: sampler;
@group(0) @binding(3) 
var lum_adapt_tex: texture_2d<f32>;
@group(0) @binding(19) 
var lum_adapt_smp: sampler;
@group(0) @binding(4) 
var depth_tex_tex: texture_2d<f32>;
@group(0) @binding(20) 
var depth_tex_smp: sampler;
@group(0) @binding(6) 
var ao_tex_tex: texture_2d<f32>;
@group(0) @binding(22) 
var ao_tex_smp: sampler;
@group(0) @binding(7) 
var sscs_tex_tex: texture_2d<f32>;
@group(0) @binding(23) 
var sscs_tex_smp: sampler;
@group(0) @binding(8) 
var motion_tex_tex: texture_2d<f32>;
@group(0) @binding(24) 
var motion_tex_smp: sampler;
@group(0) @binding(9) 
var mblur_neighbor_tex_tex: texture_2d<f32>;
@group(0) @binding(25) 
var mblur_neighbor_tex_smp: sampler;
@group(0) @binding(10) 
var ssr_tex_tex: texture_2d<f32>;
@group(0) @binding(26) 
var ssr_tex_smp: sampler;
@group(0) @binding(11) 
var vol_tex_tex: texture_2d<f32>;
@group(0) @binding(27) 
var vol_tex_smp: sampler;
@group(0) @binding(12) 
var virtual_mirror_tex_tex: texture_2d<f32>;
@group(0) @binding(28) 
var virtual_mirror_tex_smp: sampler;
@group(0) @binding(5) 
var<uniform> opt: Optical;
@group(2) @binding(0) 
var<uniform> p: Post;
var<private> v_uv_1: vec2<f32>;
var<private> out_color: vec4<f32>;
var<private> gl_FragCoord_1: vec4<f32>;

fn wgsl_isnan(v: f32) -> bool {
    var v_1: f32;

    v_1 = v;
    let _e2 = v_1;
    return ((bitcast<u32>(_e2) & 2147483647u) > 2139095040u);
}

fn wgsl_isinf(v_2: f32) -> bool {
    var v_3: f32;

    v_3 = v_2;
    let _e2 = v_3;
    return ((bitcast<u32>(_e2) & 2147483647u) == 2139095040u);
}

fn wgsl_isnan_1(v_4: vec3<f32>) -> vec3<bool> {
    var v_5: vec3<f32>;

    v_5 = v_4;
    let _e2 = v_5;
    let _e4 = wgsl_isnan(_e2.x);
    let _e5 = v_5;
    let _e7 = wgsl_isnan(_e5.y);
    let _e8 = v_5;
    let _e10 = wgsl_isnan(_e8.z);
    return vec3<bool>(_e4, _e7, _e10);
}

fn wgsl_isinf_1(v_6: vec3<f32>) -> vec3<bool> {
    var v_7: vec3<f32>;

    v_7 = v_6;
    let _e2 = v_7;
    let _e4 = wgsl_isinf(_e2.x);
    let _e5 = v_7;
    let _e7 = wgsl_isinf(_e5.y);
    let _e8 = v_7;
    let _e10 = wgsl_isinf(_e8.z);
    return vec3<bool>(_e4, _e7, _e10);
}

fn hable(x: vec3<f32>) -> vec3<f32> {
    var x_1: vec3<f32>;
    var A: f32;
    var B: f32;
    var C: f32;
    var D: f32;
    var E: f32;
    var F: f32;

    x_1 = x;
    let _e78 = p;
    A = _e78.abc.x;
    let _e82 = p;
    B = _e82.abc.y;
    let _e86 = p;
    C = _e86.abc.z;
    let _e90 = p;
    D = _e90.def.x;
    let _e94 = p;
    E = _e94.def.y;
    let _e98 = p;
    F = _e98.def.z;
    let _e102 = x_1;
    let _e103 = A;
    let _e104 = x_1;
    let _e106 = C;
    let _e107 = B;
    let _e112 = D;
    let _e113 = E;
    let _e117 = x_1;
    let _e118 = A;
    let _e119 = x_1;
    let _e121 = B;
    let _e125 = D;
    let _e126 = F;
    let _e131 = E;
    let _e132 = F;
    return ((((_e102 * ((_e103 * _e104) + vec3((_e106 * _e107)))) + vec3((_e112 * _e113))) / ((_e117 * ((_e118 * _e119) + vec3(_e121))) + vec3((_e125 * _e126)))) - vec3((_e131 / _e132)));
}

fn tonemap_agx(color: vec3<f32>) -> vec3<f32> {
    var color_1: vec3<f32>;
    var kAgxInset: mat3x3<f32> = mat3x3<f32>(vec3<f32>(0.84247905f, 0.042328242f, 0.042375654f), vec3<f32>(0.0784336f, 0.87846863f, 0.0784336f), vec3<f32>(0.079223745f, 0.07916613f, 0.879143f));
    var kAgxOutset: mat3x3<f32> = mat3x3<f32>(vec3<f32>(1.196879f, -0.052896854f, -0.052971635f), vec3<f32>(-0.09802088f, 1.1519032f, -0.09804345f), vec3<f32>(-0.09902974f, -0.098961174f, 1.1510737f));
    var v_8: vec3<f32>;
    var kMinEv: f32 = -12.47393f;
    var kMaxEv: f32 = 4.026069f;
    var v2_: vec3<f32>;
    var v4_: vec3<f32>;
    var out_srgb: vec3<f32>;

    color_1 = color;
    let _e78 = color_1;
    color_1 = max(_e78, vec3(0f));
    let _e116 = kAgxInset;
    let _e117 = color_1;
    v_8 = (_e116 * _e117);
    let _e125 = v_8;
    let _e130 = kMinEv;
    let _e132 = kMaxEv;
    v_8 = clamp(log2(max(_e125, vec3(0.000001f))), vec3(_e130), vec3(_e132));
    let _e135 = v_8;
    let _e136 = kMinEv;
    let _e139 = kMaxEv;
    let _e140 = kMinEv;
    v_8 = ((_e135 - vec3(_e136)) / vec3((_e139 - _e140)));
    let _e144 = v_8;
    let _e145 = v_8;
    v2_ = (_e144 * _e145);
    let _e148 = v2_;
    let _e149 = v2_;
    v4_ = (_e148 * _e149);
    let _e153 = v4_;
    let _e155 = v2_;
    let _e158 = v4_;
    let _e160 = v_8;
    let _e164 = v4_;
    let _e168 = v2_;
    let _e170 = v_8;
    let _e174 = v2_;
    let _e178 = v_8;
    v_8 = ((((((((15.5f * _e153) * _e155) - ((40.14f * _e158) * _e160)) + (31.96f * _e164)) - ((6.868f * _e168) * _e170)) + (0.4298f * _e174)) + (0.1191f * _e178)) - vec3(0.00232f));
    let _e184 = kAgxOutset;
    let _e185 = v_8;
    out_srgb = clamp((_e184 * _e185), vec3(0f), vec3(1f));
    let _e193 = out_srgb;
    return pow(_e193, vec3(2.2f));
}

fn gt_filmic_channel(x_2: f32) -> f32 {
    var x_3: f32;
    var P: f32 = 1f;
    var a: f32 = 1f;
    var m: f32 = 0.22f;
    var l: f32 = 0.4f;
    var c: f32 = 1.33f;
    var b: f32 = 0f;
    var l0_: f32;
    var S0_: f32;
    var S1_: f32;
    var C2_: f32;
    var CP: f32;
    var w0_: f32;
    var w2_: f32;
    var w1_: f32;
    var T: f32;
    var S: f32;
    var L: f32;

    x_3 = x_2;
    let _e90 = P;
    let _e91 = m;
    let _e93 = l;
    let _e95 = a;
    l0_ = (((_e90 - _e91) * _e93) / _e95);
    let _e98 = m;
    let _e99 = l0_;
    S0_ = (_e98 + _e99);
    let _e102 = m;
    let _e103 = a;
    let _e104 = l0_;
    S1_ = (_e102 + (_e103 * _e104));
    let _e108 = a;
    let _e109 = P;
    let _e111 = P;
    let _e112 = S1_;
    C2_ = ((_e108 * _e109) / (_e111 - _e112));
    let _e116 = C2_;
    let _e118 = P;
    CP = (-(_e116) / _e118);
    let _e121 = x_3;
    x_3 = max(_e121, 0f);
    let _e126 = m;
    let _e127 = x_3;
    w0_ = (1f - smoothstep(0f, _e126, _e127));
    let _e131 = m;
    let _e132 = l0_;
    let _e134 = x_3;
    w2_ = step((_e131 + _e132), _e134);
    let _e138 = w0_;
    let _e140 = w2_;
    w1_ = ((1f - _e138) - _e140);
    let _e143 = m;
    let _e144 = x_3;
    let _e145 = m;
    let _e147 = c;
    let _e150 = b;
    T = ((_e143 * pow((_e144 / _e145), _e147)) + _e150);
    let _e153 = P;
    let _e154 = P;
    let _e155 = S1_;
    let _e157 = CP;
    let _e158 = x_3;
    let _e159 = S0_;
    S = (_e153 - ((_e154 - _e155) * exp((_e157 * (_e158 - _e159)))));
    let _e166 = m;
    let _e167 = a;
    let _e168 = x_3;
    let _e169 = m;
    L = (_e166 + (_e167 * (_e168 - _e169)));
    let _e174 = T;
    let _e175 = w0_;
    let _e177 = L;
    let _e178 = w1_;
    let _e181 = S;
    let _e182 = w2_;
    return clamp((((_e174 * _e175) + (_e177 * _e178)) + (_e181 * _e182)), 0f, 1f);
}

fn tonemap_gt_filmic(color_2: vec3<f32>) -> vec3<f32> {
    var color_3: vec3<f32>;

    color_3 = color_2;
    let _e78 = color_3;
    let _e80 = gt_filmic_channel(_e78.x);
    let _e81 = color_3;
    let _e83 = gt_filmic_channel(_e81.y);
    let _e84 = color_3;
    let _e86 = gt_filmic_channel(_e84.z);
    return vec3<f32>(_e80, _e83, _e86);
}

fn tonemap_pbr_neutral(color_4: vec3<f32>) -> vec3<f32> {
    var color_5: vec3<f32>;
    var startCompression: f32 = 0.76f;
    var desaturation: f32 = 0.15f;
    var x_4: f32;
    var local: f32;
    var offset: f32;
    var peak: f32;
    var d: f32;
    var newPeak: f32;
    var g: f32;

    color_5 = color_4;
    let _e78 = color_5;
    color_5 = max(_e78, vec3(0f));
    let _e88 = color_5;
    let _e90 = color_5;
    let _e92 = color_5;
    x_4 = min(_e88.x, min(_e90.y, _e92.z));
    let _e97 = x_4;
    if (_e97 < 0.08f) {
        let _e100 = x_4;
        let _e102 = x_4;
        let _e104 = x_4;
        local = (_e100 - ((6.25f * _e102) * _e104));
    } else {
        local = 0.04f;
    }
    let _e109 = local;
    offset = _e109;
    let _e111 = color_5;
    let _e112 = offset;
    color_5 = (_e111 - vec3(_e112));
    let _e115 = color_5;
    let _e117 = color_5;
    let _e119 = color_5;
    peak = max(_e115.x, max(_e117.y, _e119.z));
    let _e124 = peak;
    let _e125 = startCompression;
    if (_e124 < _e125) {
        let _e127 = color_5;
        return clamp(_e127, vec3(0f), vec3(1f));
    }
    let _e134 = startCompression;
    d = (1f - _e134);
    let _e138 = d;
    let _e139 = d;
    let _e141 = peak;
    let _e142 = d;
    let _e144 = startCompression;
    newPeak = (1f - ((_e138 * _e139) / ((_e141 + _e142) - _e144)));
    let _e149 = color_5;
    let _e150 = newPeak;
    let _e151 = peak;
    color_5 = (_e149 * (_e150 / max(_e151, 0.000001f)));
    let _e158 = desaturation;
    let _e159 = peak;
    let _e160 = newPeak;
    g = (1f - (1f / ((_e158 * (_e159 - _e160)) + 1f)));
    let _e168 = color_5;
    let _e169 = newPeak;
    let _e171 = g;
    return clamp(mix(_e168, vec3(_e169), vec3(_e171)), vec3(0f), vec3(1f));
}

fn gtao_multi_bounce(visibility: f32, albedo_approx: vec3<f32>) -> vec3<f32> {
    var visibility_1: f32;
    var albedo_approx_1: vec3<f32>;
    var a_1: vec3<f32>;
    var b_1: vec3<f32>;
    var c_1: vec3<f32>;
    var v_9: f32;

    visibility_1 = visibility;
    albedo_approx_1 = albedo_approx;
    let _e81 = albedo_approx_1;
    a_1 = ((2.0404f * _e81) - vec3(0.3324f));
    let _e89 = albedo_approx_1;
    b_1 = ((-4.7951f * _e89) + vec3(0.6417f));
    let _e96 = albedo_approx_1;
    c_1 = ((2.7552f * _e96) + vec3(0.6903f));
    let _e102 = visibility_1;
    v_9 = clamp(_e102, 0f, 1f);
    let _e107 = v_9;
    let _e109 = v_9;
    let _e110 = a_1;
    let _e112 = b_1;
    let _e114 = v_9;
    let _e116 = c_1;
    let _e118 = v_9;
    return max(vec3(_e107), (((((_e109 * _e110) + _e112) * _e114) + _e116) * _e118));
}

fn eval_auto_exposure() -> f32 {
    var flags: u32;
    var raw_l: f32;
    var L_1: f32;
    var keys: vec4<f32>;
    var ev_curve: f32;
    var t: f32;
    var t_1: f32;
    var t_2: f32;
    var ev_total: f32;

    let _e76 = p;
    flags = u32((_e76.bloom_p.z + 0.5f));
    let _e83 = flags;
    if ((_e83 & 4u) == 0u) {
        let _e88 = p;
        return _e88.def.w;
    }
    let _e93 = textureSample(lum_adapt_tex, lum_adapt_smp, vec2(0.5f));
    raw_l = _e93.x;
    let _e96 = raw_l;
    let _e97 = wgsl_isnan(_e96);
    let _e98 = raw_l;
    let _e99 = wgsl_isinf(_e98);
    if (_e97 || _e99) {
        raw_l = 0.25f;
    }
    let _e102 = raw_l;
    L_1 = max(_e102, 0f);
    let _e106 = p;
    keys = (_e106.exp_keys * 0.003921569f);
    let _e113 = p;
    ev_curve = _e113.exp_ev.x;
    let _e117 = L_1;
    let _e118 = keys;
    if (_e117 <= _e118.x) {
        {
            let _e121 = p;
            ev_curve = _e121.exp_ev.x;
        }
    } else {
        let _e124 = L_1;
        let _e125 = keys;
        if (_e124 <= _e125.y) {
            {
                let _e128 = L_1;
                let _e129 = keys;
                let _e132 = keys;
                let _e134 = keys;
                t = clamp(((_e128 - _e129.x) / max((_e132.y - _e134.x), 0.000001f)), 0f, 1f);
                let _e144 = p;
                let _e147 = p;
                let _e150 = t;
                ev_curve = mix(_e144.exp_ev.x, _e147.exp_ev.y, _e150);
            }
        } else {
            let _e152 = L_1;
            let _e153 = keys;
            if (_e152 <= _e153.z) {
                {
                    let _e156 = L_1;
                    let _e157 = keys;
                    let _e160 = keys;
                    let _e162 = keys;
                    t_1 = clamp(((_e156 - _e157.y) / max((_e160.z - _e162.y), 0.000001f)), 0f, 1f);
                    let _e172 = p;
                    let _e175 = p;
                    let _e178 = t_1;
                    ev_curve = mix(_e172.exp_ev.y, _e175.exp_ev.z, _e178);
                }
            } else {
                let _e180 = L_1;
                let _e181 = keys;
                if (_e180 <= _e181.w) {
                    {
                        let _e184 = L_1;
                        let _e185 = keys;
                        let _e188 = keys;
                        let _e190 = keys;
                        t_2 = clamp(((_e184 - _e185.z) / max((_e188.w - _e190.z), 0.000001f)), 0f, 1f);
                        let _e200 = p;
                        let _e203 = p;
                        let _e206 = t_2;
                        ev_curve = mix(_e200.exp_ev.z, _e203.exp_ev.w, _e206);
                    }
                } else {
                    {
                        let _e208 = p;
                        ev_curve = _e208.exp_ev.w;
                    }
                }
            }
        }
    }
    let _e211 = ev_curve;
    let _e212 = p;
    ev_total = clamp((_e211 + _e212.def.w), -2f, 6f);
    let _e221 = ev_total;
    return exp2(_e221);
}

fn raw_scene(uv: vec2<f32>) -> vec3<f32> {
    var uv_1: vec2<f32>;
    var c_2: vec3<f32>;

    uv_1 = uv;
    let _e78 = uv_1;
    let _e84 = textureSample(src_tex, src_smp, clamp(_e78, vec2(0.001f), vec2(0.999f)));
    c_2 = _e84.xyz;
    let _e87 = c_2;
    let _e90 = c_2;
    let _e91 = wgsl_isnan_1(_e90);
    c_2 = select(_e87, vec3(0f), _e91);
    let _e93 = c_2;
    let _e96 = c_2;
    let _e97 = wgsl_isinf_1(_e96);
    c_2 = select(_e93, vec3(0f), _e97);
    let _e99 = c_2;
    return clamp(_e99, vec3(0f), vec3(64f));
}

fn is_sky_depth(z: f32, rev_z: bool) -> bool {
    var z_1: f32;
    var rev_z_1: bool;
    var local_1: bool;

    z_1 = z;
    rev_z_1 = rev_z;
    let _e80 = rev_z_1;
    if _e80 {
        let _e81 = z_1;
        local_1 = (_e81 <= 0.0001f);
    } else {
        let _e84 = z_1;
        local_1 = (_e84 >= 0.9999f);
    }
    let _e88 = local_1;
    return _e88;
}

fn linear_depth_m(uv_2: vec2<f32>, rev_z_2: bool) -> f32 {
    var uv_3: vec2<f32>;
    var rev_z_3: bool;
    var z_2: f32;
    var near_p: f32;
    var local_2: f32;
    var far_p: f32 = 16000f;

    uv_3 = uv_2;
    rev_z_3 = rev_z_2;
    let _e80 = uv_3;
    let _e86 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e80, vec2(0.001f), vec2(0.999f)));
    z_2 = _e86.x;
    let _e89 = opt;
    near_p = max(_e89.flags_near.y, 0.05f);
    let _e95 = rev_z_3;
    if _e95 {
        {
            let _e96 = z_2;
            if (_e96 <= 0.00001f) {
                local_2 = 100000f;
            } else {
                let _e100 = near_p;
                let _e101 = z_2;
                local_2 = (_e100 / _e101);
            }
            let _e104 = local_2;
            return _e104;
        }
    }
    let _e107 = near_p;
    let _e108 = far_p;
    let _e110 = far_p;
    let _e111 = z_2;
    let _e112 = far_p;
    let _e113 = near_p;
    return ((_e107 * _e108) / max((_e110 - (_e111 * (_e112 - _e113))), 0.0001f));
}

fn ign_noise(px: vec2<f32>) -> f32 {
    var px_1: vec2<f32>;
    var k: vec2<f32> = vec2<f32>(0.06711056f, 0.00583715f);

    px_1 = px;
    let _e83 = px_1;
    let _e84 = k;
    return fract((52.982918f * fract(dot(_e83, _e84))));
}

fn soft_depth_compare(za: f32, zb: f32) -> f32 {
    var za_1: f32;
    var zb_1: f32;
    var soft_z: f32;

    za_1 = za;
    zb_1 = zb;
    let _e81 = za_1;
    let _e82 = zb_1;
    soft_z = max((0.06f * min(_e81, _e82)), 0.25f);
    let _e89 = za_1;
    let _e90 = zb_1;
    let _e92 = soft_z;
    return clamp((1f - ((_e89 - _e90) / _e92)), 0f, 1f);
}

fn cone_weight(d_1: f32, v_10: f32) -> f32 {
    var d_2: f32;
    var v_11: f32;

    d_2 = d_1;
    v_11 = v_10;
    let _e80 = v_11;
    if (_e80 <= 0.00001f) {
        return 0f;
    }
    let _e85 = d_2;
    let _e86 = v_11;
    return clamp((1f - (_e85 / _e86)), 0f, 1f);
}

fn cylinder_weight(d_3: f32, v_12: f32) -> f32 {
    var d_4: f32;
    var v_13: f32;

    d_4 = d_3;
    v_13 = v_12;
    let _e80 = v_13;
    if (_e80 <= 0.00001f) {
        return 0f;
    }
    let _e86 = v_13;
    let _e89 = v_13;
    let _e91 = d_4;
    return (1f - smoothstep((0.95f * _e86), (1.05f * _e89), _e91));
}

fn eval_rotated_vignette(uv_4: vec2<f32>, geom: vec4<f32>, rot: vec4<f32>, half_sign: f32) -> f32 {
    var uv_5: vec2<f32>;
    var geom_1: vec4<f32>;
    var rot_1: vec4<f32>;
    var half_sign_1: f32;
    var d_5: vec2<f32>;
    var r: vec2<f32>;
    var half_w: f32;
    var scale: vec2<f32>;
    var vp: vec2<f32>;
    var vig_power: f32;

    uv_5 = uv_4;
    geom_1 = geom;
    rot_1 = rot;
    half_sign_1 = half_sign;
    let _e84 = uv_5;
    let _e85 = geom_1;
    d_5 = (_e84 - _e85.xy);
    let _e89 = rot_1;
    let _e91 = d_5;
    let _e94 = rot_1;
    let _e96 = d_5;
    let _e100 = rot_1;
    let _e103 = d_5;
    let _e106 = rot_1;
    let _e108 = d_5;
    r = vec2<f32>(((_e89.x * _e91.x) + (_e94.y * _e96.y)), ((-(_e100.y) * _e103.x) + (_e106.x * _e108.y)));
    let _e117 = r;
    let _e119 = half_sign_1;
    half_w = smoothstep(-0.04f, 0.04f, (_e117.y * _e119));
    let _e123 = geom_1;
    scale = max(_e123.zw, vec2(0f));
    let _e129 = r;
    let _e130 = scale;
    vp = (_e129 * _e130);
    let _e133 = rot_1;
    vig_power = max(_e133.z, 0.25f);
    let _e138 = vp;
    let _e139 = vp;
    let _e143 = vig_power;
    let _e148 = half_w;
    return (clamp(pow(max(dot(_e138, _e139), 0f), _e143), 0f, 1f) * _e148);
}

fn hash12_(q: vec2<f32>) -> f32 {
    var q_1: vec2<f32>;
    var p3_: vec3<f32>;

    q_1 = q;
    let _e78 = q_1;
    p3_ = fract((vec3<f32>(_e78.xyx) * 0.1031f));
    let _e85 = p3_;
    let _e86 = p3_;
    let _e87 = p3_;
    p3_ = (_e85 + vec3(dot(_e86, (_e87.yzx + vec3(33.33f)))));
    let _e95 = p3_;
    let _e97 = p3_;
    let _e100 = p3_;
    return fract(((_e95.x + _e97.y) * _e100.z));
}

fn procedural_lens_dirt(uv_6: vec2<f32>) -> f32 {
    var uv_7: vec2<f32>;
    var g1_: vec2<f32>;
    var f1_: vec2<f32>;
    var r1_: f32;
    var speck1_: f32;
    var g2_: vec2<f32>;
    var f2_: vec2<f32>;
    var r2_: f32;
    var smudge: f32;

    uv_7 = uv_6;
    let _e78 = uv_7;
    g1_ = floor((_e78 * vec2<f32>(18f, 11f)));
    let _e85 = uv_7;
    f1_ = (fract((_e85 * vec2<f32>(18f, 11f))) - vec2(0.5f));
    let _e95 = g1_;
    let _e96 = hash12_(_e95);
    r1_ = _e96;
    let _e101 = f1_;
    let _e102 = g1_;
    let _e106 = hash12_((_e102 + vec2(7.1f)));
    let _e107 = g1_;
    let _e111 = hash12_((_e107 + vec2(19.3f)));
    let _e123 = r1_;
    speck1_ = ((1f - smoothstep(0.05f, 0.32f, length((_e101 - ((vec2<f32>(_e106, _e111) - vec2(0.5f)) * 0.45f))))) * step(0.74f, _e123));
    let _e127 = uv_7;
    g2_ = floor((_e127 * vec2<f32>(9f, 6f)));
    let _e134 = uv_7;
    f2_ = (fract((_e134 * vec2<f32>(9f, 6f))) - vec2(0.5f));
    let _e144 = g2_;
    let _e148 = hash12_((_e144 + vec2(41f)));
    r2_ = _e148;
    let _e153 = f2_;
    let _e158 = r2_;
    smudge = (((1f - smoothstep(0.05f, 0.45f, length(_e153))) * step(0.78f, _e158)) * 0.65f);
    let _e164 = speck1_;
    let _e167 = smudge;
    return clamp(((_e164 * 0.7f) + _e167), 0f, 1f);
}

fn main_1() {
    var mode: i32;
    var t_3: vec2<f32>;
    var s0_: vec3<f32>;
    var s1_: vec3<f32>;
    var s2_: vec3<f32>;
    var s3_: vec3<f32>;
    var avg_sqrt: vec3<f32>;
    var c_3: vec3<f32>;
    var lum: f32;
    var w_inner: f32;
    var w_outer: f32;
    var w: f32 = 1f;
    var dv: f32;
    var u: f32;
    var sum_l: f32 = 0f;
    var sum_w: f32 = 0f;
    var y: i32 = 0i;
    var x_5: i32;
    var uv_8: vec2<f32>;
    var s: vec2<f32>;
    var l_frame: f32;
    var l_prev: f32;
    var alpha: f32;
    var l_adapt: f32;
    var exp_scale: f32;
    var t_4: vec2<f32>;
    var c_4: vec3<f32>;
    var lum_1: f32;
    var cutoff: f32;
    var lo_g: f32;
    var hi_g: f32;
    var mapped: f32;
    var bright: vec3<f32>;
    var w_1: array<f32, 3> = array<f32, 3>(0.227027f, 0.3162162f, 0.0702703f);
    var o: array<f32, 3> = array<f32, 3>(0f, 1.3846154f, 3.2307692f);
    var c_5: vec3<f32>;
    var i: i32 = 1i;
    var cur: vec3<f32>;
    var prev: vec3<f32>;
    var flags_1: u32;
    var oflags: u32;
    var rev_z_4: bool;
    var exp_scale_1: f32;
    var scene_rgba: vec4<f32>;
    var scene_raw: vec3<f32>;
    var scene_gloss: f32;
    var local_3: f32;
    var pix_dist: f32;
    var depth_sz: vec2<i32>;
    var ssr_sz: vec2<i32>;
    var ssr: vec4<f32>;
    var lr_size: vec2<f32>;
    var lr_inv: vec2<f32>;
    var lr_coord: vec2<f32>;
    var lr_base: vec2<f32>;
    var f: vec2<f32>;
    var kTapOff: array<vec2<f32>, 4> = array<vec2<f32>, 4>(vec2<f32>(0.5f, 0.5f), vec2<f32>(1.5f, 0.5f), vec2<f32>(0.5f, 1.5f), vec2<f32>(1.5f, 1.5f));
    var sp_w: array<f32, 4>;
    var z_tol: f32;
    var acc: vec4<f32> = vec4(0f);
    var w_sum: f32 = 0f;
    var best_s: vec4<f32> = vec4(0f);
    var best_dz: f32 = 1000000000f;
    var i_1: i32 = 0i;
    var suv: vec2<f32>;
    var sd: f32;
    var dz: f32;
    var sv: vec4<f32>;
    var w_2: f32;
    var local_4: vec4<f32>;
    var w_ssr: f32;
    var diff_floor: vec3<f32>;
    var res_scale: f32;
    var aspect: f32;
    var focal_d: f32;
    var focal_rng: f32;
    var local_5: f32;
    var coc: f32;
    var rad: vec2<f32>;
    var acc_1: vec3<f32>;
    var poisson: array<vec2<f32>, 8> = array<vec2<f32>, 8>(vec2<f32>(-0.707f, -0.707f), vec2<f32>(0.707f, -0.707f), vec2<f32>(-0.707f, 0.707f), vec2<f32>(0.707f, 0.707f), vec2<f32>(1f, 0f), vec2<f32>(-1f, 0f), vec2<f32>(0f, 1f), vec2<f32>(0f, -1f));
    var rad_1: vec2<f32>;
    var acc_2: vec3<f32>;
    var wsum: f32 = 1f;
    var i_2: i32 = 0i;
    var suv_1: vec2<f32>;
    var sd_1: f32;
    var local_6: f32;
    var w_3: f32;
    var mcguire_taps: i32;
    var vn: vec2<f32>;
    var shutter: f32;
    var inv_texel: vec2<f32>;
    var max_px: f32;
    var vn_px: f32;
    var mv_c: vec4<f32>;
    var vc: vec2<f32>;
    var vc_px: f32;
    var jitter: f32;
    var wsum_1: f32;
    var acc_3: vec3<f32>;
    var n_taps: i32;
    var i_3: i32 = 0i;
    var t_5: f32;
    var suv_2: vec2<f32>;
    var mv_s: vec4<f32>;
    var ds: f32;
    var vs: vec2<f32>;
    var vs_px: f32;
    var sample_d_px: f32;
    var f_1: f32;
    var b_2: f32;
    var ay: f32;
    var s_col: vec3<f32>;
    var protect_m: f32;
    var local_7: f32;
    var car_mask: f32;
    var span: vec2<f32>;
    var acc_4: vec3<f32> = vec3(0f);
    var k_1: i32 = 0i;
    var t_6: f32;
    var to_edge: vec2<f32>;
    var r_1: f32;
    var protect_m_1: f32;
    var local_8: f32;
    var car_mask_1: f32;
    var blur_w: f32;
    var step_uv: vec2<f32>;
    var acc_5: vec3<f32>;
    var wsum_2: f32 = 0.28f;
    var k_2: i32 = 1i;
    var fk: f32;
    var wt: f32;
    var c_lin: vec3<f32>;
    var ao_sz: vec2<i32>;
    var gtao: vec4<f32>;
    var lr_size_1: vec2<f32>;
    var lr_inv_1: vec2<f32>;
    var lr_coord_1: vec2<f32>;
    var lr_base_1: vec2<f32>;
    var f_2: vec2<f32>;
    var kTapOff_1: array<vec2<f32>, 4> = array<vec2<f32>, 4>(vec2<f32>(0.5f, 0.5f), vec2<f32>(1.5f, 0.5f), vec2<f32>(0.5f, 1.5f), vec2<f32>(1.5f, 1.5f));
    var sp_w_1: array<f32, 4>;
    var z_tol_1: f32;
    var acc_6: vec4<f32> = vec4(0f);
    var w_sum_1: f32 = 0f;
    var best_a: vec4<f32> = vec4<f32>(1f, 0.5f, 0.5f, 1f);
    var best_dz_1: f32 = 1000000000f;
    var i_4: i32 = 0i;
    var suv_3: vec2<f32>;
    var sd_2: f32;
    var dz_1: f32;
    var sv_1: vec4<f32>;
    var w_4: f32;
    var local_9: vec4<f32>;
    var ao_vis: f32;
    var albedo_est: vec3<f32>;
    var ao_mb: vec3<f32>;
    var bn_raw: vec3<f32>;
    var bn_len: f32;
    var local_10: vec3<f32>;
    var bent_n: vec3<f32>;
    var bn_open: f32;
    var bn_mod: f32;
    var lum_lin: f32;
    var direct_fade: f32;
    var spec_keep: f32;
    var emissive_keep: f32;
    var ao_amt: f32;
    var sstep: vec2<f32>;
    var sscs_c: f32;
    var sscs_acc: f32;
    var sscs_w: f32 = 2f;
    var z_tol_s: f32;
    var soffs: array<vec2<f32>, 4> = array<vec2<f32>, 4>(vec2<f32>(-1f, 0f), vec2<f32>(1f, 0f), vec2<f32>(0f, -1f), vec2<f32>(0f, 1f));
    var i_5: i32 = 0i;
    var suv_4: vec2<f32>;
    var sd_3: f32;
    var w_5: f32;
    var sscs: f32;
    var lum_lin_1: f32;
    var shadow_floor: f32;
    var sscs_eff: f32;
    var emissive_keep_1: f32;
    var vstep: vec2<f32>;
    var boffs: array<vec2<f32>, 4> = array<vec2<f32>, 4>(vec2<f32>(-0.5f, -0.5f), vec2<f32>(0.5f, -0.5f), vec2<f32>(-0.5f, 0.5f), vec2<f32>(0.5f, 0.5f));
    var vol_acc: vec4<f32> = vec4(0f);
    var w_sum_2: f32 = 0f;
    var best_v: vec4<f32> = vec4<f32>(0f, 0f, 0f, 1f);
    var best_dz_2: f32 = 1000000000f;
    var z_tol_2: f32;
    var i_6: i32 = 0i;
    var suv_5: vec2<f32>;
    var sd_4: f32;
    var dz_2: f32;
    var sv_2: vec4<f32>;
    var w_6: f32;
    var local_11: vec4<f32>;
    var vol_s: vec4<f32>;
    var sun_uv: vec2<f32>;
    var sun_dist: f32;
    var radial_falloff: f32;
    var ray_weight: f32;
    var local_12: i32;
    var ray_taps: i32;
    var to_sun: vec2<f32>;
    var ray_len: f32;
    var delta: vec2<f32>;
    var sub: f32;
    var sample_uv: vec2<f32>;
    var use_bloom_aux: bool;
    var illum: vec3<f32> = vec3(0f);
    var decay: f32 = 1f;
    var w_norm: f32 = 0f;
    var i_7: i32 = 0i;
    var sz: f32;
    var local_13: f32;
    var sky_w: f32;
    var local_14: vec3<f32>;
    var sky_s: vec3<f32>;
    var s_lum: f32;
    var sun_uv_1: vec2<f32>;
    var asp: vec2<f32>;
    var d_sun: vec2<f32>;
    var r_sun: f32;
    var axis: vec2<f32>;
    var g_dist0_: f32;
    var g_dist1_: f32;
    var g_dist2_: f32;
    var unocc: f32 = 0f;
    var o_1: vec2<f32>;
    var local_15: f32;
    var local_16: f32;
    var local_17: f32;
    var local_18: f32;
    var local_19: f32;
    var flare_vis: f32;
    var halo: f32;
    var streak: f32;
    var flare: vec3<f32>;
    var fg_atten: f32;
    var g_rad: array<f32, 3> = array<f32, 3>(0.032f, 0.048f, 0.026f);
    var g_d: array<f32, 3>;
    var g_col: array<vec3<f32>, 3> = array<vec3<f32>, 3>(vec3<f32>(1f, 0.78f, 0.52f), vec3<f32>(0.62f, 0.88f, 1f), vec3<f32>(1f, 0.66f, 0.82f));
    var i_8: i32 = 0i;
    var gd: f32;
    var w_r: f32;
    var ring_r: f32;
    var ring_g: f32;
    var ring_b: f32;
    var dirt: f32;
    var bloom_rgb: vec3<f32>;
    var tm_mode: i32;
    var t_7: vec3<f32>;
    var denom: vec3<f32>;
    var n: f32;
    var local_20: f32;
    var m_1: f32;
    var c_clamped: vec3<f32>;
    var t_perc: vec3<f32>;
    var uvw: vec3<f32>;
    var lut_perc: vec3<f32>;
    var uvw_1: vec3<f32>;
    var lut_lin: vec3<f32>;
    var vig_scale: f32;
    var s_1: vec3<f32>;
    var m_top: f32;
    var a_top: f32;
    var target_top: vec3<f32>;
    var m_bot: f32;
    var a_bot: f32;
    var target_bot: vec3<f32>;
    var local_21: f32;
    var contrast: f32;
    var bright_off: f32;
    var l_1: f32;
    var sep: vec3<f32>;
    var vm_alpha: f32;
    var half_h: f32 = 0.056f;
    var half_w_1: f32;
    var m_center: vec2<f32> = vec2<f32>(0.5f, 0.082f);
    var p_m: vec2<f32>;
    var b_in: vec2<f32>;
    var r_in: f32 = 0.0085f;
    var bezel_w: f32 = 0.0055f;
    var q_in: vec2<f32>;
    var sd_in: f32;
    var sd_out: f32;
    var aa: f32;
    var shadow_a: f32;
    var bezel_cov: f32;
    var top_sheen: f32;
    var rim_hi: f32;
    var bezel_col: vec3<f32>;
    var glass_cov: f32;
    var mirror_col: vec3<f32>;
    var local_u: f32;
    var local_v: f32;
    var muv: vec2<f32>;
    var m_raw: vec3<f32>;
    var m_lin: vec3<f32>;
    var m_tm: vec3<f32>;
    var denom_1: vec3<f32>;
    var n_1: f32;
    var local_22: f32;
    var m_2: f32;
    var m_clamped: vec3<f32>;
    var m_perc: vec3<f32>;
    var uvw_2: vec3<f32>;
    var lut_perc_1: vec3<f32>;
    var uvw_3: vec3<f32>;
    var lut_lin_1: vec3<f32>;
    var ml: f32;
    var edge_vig: f32;
    var disp: vec3<f32>;
    var g_1: f32;
    var r0_: f32;
    var r1_1: f32;
    var tpdf: f32;

    let _e76 = p;
    mode = i32((_e76.mode.x + 0.5f));
    let _e83 = mode;
    if (_e83 == 3i) {
        {
            let _e86 = p;
            t_3 = _e86.mode.yz;
            let _e90 = v_uv_1;
            let _e91 = t_3;
            let _e94 = t_3;
            let _e99 = raw_scene((_e90 + vec2<f32>(-(_e91.x), -(_e94.y))));
            s0_ = sqrt(min(max(vec3<f32>(_e99), vec3(0f)), vec3(16f)));
            let _e109 = v_uv_1;
            let _e110 = t_3;
            let _e112 = t_3;
            let _e117 = raw_scene((_e109 + vec2<f32>(_e110.x, -(_e112.y))));
            s1_ = sqrt(min(max(vec3<f32>(_e117), vec3(0f)), vec3(16f)));
            let _e127 = v_uv_1;
            let _e128 = t_3;
            let _e131 = t_3;
            let _e135 = raw_scene((_e127 + vec2<f32>(-(_e128.x), _e131.y)));
            s2_ = sqrt(min(max(vec3<f32>(_e135), vec3(0f)), vec3(16f)));
            let _e145 = v_uv_1;
            let _e146 = t_3;
            let _e148 = t_3;
            let _e152 = raw_scene((_e145 + vec2<f32>(_e146.x, _e148.y)));
            s3_ = sqrt(min(max(vec3<f32>(_e152), vec3(0f)), vec3(16f)));
            let _e163 = s0_;
            let _e164 = s1_;
            let _e166 = s2_;
            let _e168 = s3_;
            avg_sqrt = (0.25f * (((_e163 + _e164) + _e166) + _e168));
            let _e172 = avg_sqrt;
            let _e173 = avg_sqrt;
            c_3 = (_e172 * _e173);
            let _e176 = c_3;
            lum = dot(_e176, vec3<f32>(0.2125f, 0.7154f, 0.0721f));
            let _e183 = opt;
            w_inner = _e183.display_p.y;
            let _e187 = opt;
            w_outer = _e187.display_p.z;
            let _e193 = w_outer;
            let _e194 = w_inner;
            if (_e193 > (_e194 + 0.0001f)) {
                {
                    let _e199 = v_uv_1;
                    dv = (0.5f - abs((_e199.y - 0.5f)));
                    let _e206 = dv;
                    let _e207 = w_inner;
                    let _e209 = w_outer;
                    let _e210 = w_inner;
                    u = clamp(((_e206 - _e207) / (_e209 - _e210)), 0f, 1f);
                    let _e217 = u;
                    let _e218 = u;
                    let _e222 = u;
                    w = ((_e217 * _e218) * (3f - (2f * _e222)));
                }
            }
            let _e226 = lum;
            let _e227 = w;
            let _e229 = w;
            out_color = vec4<f32>((_e226 * _e227), _e229, 0f, 1f);
            return;
        }
    }
    let _e233 = mode;
    if (_e233 == 4i) {
        {
            loop {
                let _e242 = y;
                if !((_e242 < 8i)) {
                    break;
                }
                {
                    x_5 = 0i;
                    loop {
                        let _e251 = x_5;
                        if !((_e251 < 8i)) {
                            break;
                        }
                        {
                            let _e258 = x_5;
                            let _e260 = y;
                            uv_8 = ((vec2<f32>(f32(_e258), f32(_e260)) + vec2(0.5f)) / vec2(8f));
                            let _e270 = uv_8;
                            let _e271 = textureSample(src_tex, src_smp, _e270);
                            s = _e271.xy;
                            let _e274 = sum_l;
                            let _e275 = s;
                            sum_l = (_e274 + _e275.x);
                            let _e278 = sum_w;
                            let _e279 = s;
                            sum_w = (_e278 + _e279.y);
                        }
                        continuing {
                            let _e255 = x_5;
                            x_5 = (_e255 + 1i);
                        }
                    }
                }
                continuing {
                    let _e246 = y;
                    y = (_e246 + 1i);
                }
            }
            let _e282 = sum_l;
            let _e283 = sum_w;
            l_frame = (_e282 / max(_e283, 0.0001f));
            let _e288 = l_frame;
            let _e289 = wgsl_isnan(_e288);
            let _e290 = l_frame;
            let _e291 = wgsl_isinf(_e290);
            if (_e289 || _e291) {
                l_frame = 0.25f;
            }
            let _e294 = l_frame;
            l_frame = clamp(_e294, 0.0001f, 16f);
            let _e300 = textureSample(aux_tex, aux_smp, vec2(0.5f));
            l_prev = _e300.x;
            let _e303 = l_prev;
            let _e304 = wgsl_isnan(_e303);
            let _e305 = l_prev;
            let _e306 = wgsl_isinf(_e305);
            let _e308 = l_prev;
            if ((_e304 || _e306) || (_e308 <= 0f)) {
                let _e312 = l_frame;
                l_prev = _e312;
            }
            let _e313 = l_prev;
            l_prev = clamp(_e313, 0.0001f, 16f);
            let _e317 = p;
            alpha = clamp(_e317.mode.w, 0f, 1f);
            let _e324 = l_prev;
            let _e325 = l_frame;
            let _e326 = alpha;
            l_adapt = clamp(mix(_e324, _e325, _e326), 0.0001f, 16f);
            let _e332 = l_adapt;
            let _e333 = l_frame;
            out_color = vec4<f32>(_e332, _e333, 0f, 1f);
            return;
        }
    }
    let _e337 = mode;
    if (_e337 == 0i) {
        {
            let _e340 = eval_auto_exposure();
            exp_scale = _e340;
            let _e342 = p;
            t_4 = _e342.mode.yz;
            let _e347 = v_uv_1;
            let _e348 = t_4;
            let _e351 = t_4;
            let _e356 = raw_scene((_e347 + vec2<f32>(-(_e348.x), -(_e351.y))));
            let _e357 = v_uv_1;
            let _e358 = t_4;
            let _e360 = t_4;
            let _e365 = raw_scene((_e357 + vec2<f32>(_e358.x, -(_e360.y))));
            let _e367 = v_uv_1;
            let _e368 = t_4;
            let _e371 = t_4;
            let _e375 = raw_scene((_e367 + vec2<f32>(-(_e368.x), _e371.y)));
            let _e377 = v_uv_1;
            let _e378 = t_4;
            let _e380 = t_4;
            let _e384 = raw_scene((_e377 + vec2<f32>(_e378.x, _e380.y)));
            let _e387 = exp_scale;
            c_4 = ((0.25f * (((_e356 + _e365) + _e375) + _e384)) * _e387);
            let _e390 = c_4;
            lum_1 = dot(_e390, vec3<f32>(0.2125f, 0.7154f, 0.0721f));
            let _e397 = p;
            cutoff = max(_e397.bloom_p.x, 0.01f);
            let _e403 = p;
            lo_g = max(_e403.bloom_p.w, 0f);
            let _e409 = p;
            hi_g = max(_e409.balance.w, 0.01f);
            let _e415 = lo_g;
            let _e416 = lum_1;
            let _e418 = hi_g;
            let _e419 = lum_1;
            let _e420 = cutoff;
            let _e423 = lo_g;
            let _e424 = cutoff;
            mapped = max((_e415 * _e416), ((_e418 * (_e419 - _e420)) + (_e423 * _e424)));
            let _e429 = c_4;
            let _e430 = mapped;
            let _e431 = lum_1;
            let _e436 = cutoff;
            bright = max(((_e429 * (_e430 / max(_e431, 0.0001f))) - vec3(_e436)), vec3(0f));
            let _e443 = bright;
            out_color = vec4<f32>(_e443.x, _e443.y, _e443.z, 1f);
            return;
        }
    }
    let _e449 = mode;
    if (_e449 == 1i) {
        {
            let _e462 = v_uv_1;
            let _e463 = textureSample(src_tex, src_smp, _e462);
            let _e467 = w_1[0];
            c_5 = (_e463.xyz * _e467);
            loop {
                let _e472 = i;
                if !((_e472 < 3i)) {
                    break;
                }
                {
                    let _e479 = c_5;
                    let _e480 = v_uv_1;
                    let _e481 = p;
                    let _e484 = i;
                    let _e486 = o[_e484];
                    let _e489 = textureSample(src_tex, src_smp, (_e480 + (_e481.mode.yz * _e486)));
                    let _e491 = i;
                    let _e493 = w_1[_e491];
                    c_5 = (_e479 + (_e489.xyz * _e493));
                    let _e496 = c_5;
                    let _e497 = v_uv_1;
                    let _e498 = p;
                    let _e501 = i;
                    let _e503 = o[_e501];
                    let _e506 = textureSample(src_tex, src_smp, (_e497 - (_e498.mode.yz * _e503)));
                    let _e508 = i;
                    let _e510 = w_1[_e508];
                    c_5 = (_e496 + (_e506.xyz * _e510));
                }
                continuing {
                    let _e476 = i;
                    i = (_e476 + 1i);
                }
            }
            let _e513 = c_5;
            out_color = vec4<f32>(_e513.x, _e513.y, _e513.z, 1f);
            return;
        }
    }
    let _e519 = mode;
    if (_e519 == 5i) {
        {
            let _e522 = v_uv_1;
            let _e523 = textureSample(src_tex, src_smp, _e522);
            let _e525 = p;
            cur = (_e523.xyz * _e525.mode.y);
            let _e530 = v_uv_1;
            let _e531 = textureSample(aux_tex, aux_smp, _e530);
            let _e533 = p;
            prev = (_e531.xyz * _e533.mode.z);
            let _e538 = cur;
            let _e539 = prev;
            let _e540 = (_e538 + _e539);
            out_color = vec4<f32>(_e540.x, _e540.y, _e540.z, 1f);
            return;
        }
    }
    let _e546 = p;
    flags_1 = u32((_e546.bloom_p.z + 0.5f));
    let _e553 = opt;
    oflags = u32((_e553.flags_near.x + 0.5f));
    let _e560 = oflags;
    rev_z_4 = ((_e560 & 16u) != 0u);
    let _e566 = eval_auto_exposure();
    exp_scale_1 = _e566;
    let _e568 = v_uv_1;
    let _e574 = textureSample(src_tex, src_smp, clamp(_e568, vec2(0.001f), vec2(0.999f)));
    scene_rgba = _e574;
    let _e576 = scene_rgba;
    scene_raw = min(max(_e576.xyz, vec3(0f)), vec3(64f));
    let _e585 = scene_rgba;
    scene_gloss = clamp(_e585.w, 0f, 1f);
    let _e591 = oflags;
    let _e596 = opt;
    let _e602 = opt;
    let _e608 = opt;
    let _e614 = opt;
    if ((((((_e591 & 11u) != 0u) || (_e596.phase_b.x > 0.001f)) || (_e602.phase_b.y > 0.5f)) || (_e608.modern_p.x > 0.001f)) || (_e614.sota_p.y > 0.001f)) {
        let _e620 = v_uv_1;
        let _e621 = rev_z_4;
        let _e622 = linear_depth_m(_e620, _e621);
        local_3 = _e622;
    } else {
        local_3 = 100f;
    }
    let _e625 = local_3;
    pix_dist = _e625;
    let _e628 = textureDimensions(depth_tex_tex, 0i);
    depth_sz = vec2<i32>(_e628);
    let _e631 = opt;
    if (_e631.phase_b.x > 0.001f) {
        {
            let _e637 = textureDimensions(ssr_tex_tex, 0i);
            ssr_sz = vec2<i32>(_e637);
            let _e641 = ssr_sz;
            let _e645 = ssr_sz;
            let _e647 = depth_sz;
            if ((_e641.x > 1i) && (_e645.x < _e647.x)) {
                {
                    let _e651 = ssr_sz;
                    lr_size = vec2<f32>(_e651);
                    let _e655 = lr_size;
                    lr_inv = (vec2(1f) / max(_e655, vec2(1f)));
                    let _e662 = v_uv_1;
                    let _e663 = lr_size;
                    lr_coord = ((_e662 * _e663) - vec2(0.5f));
                    let _e669 = lr_coord;
                    lr_base = floor(_e669);
                    let _e672 = lr_coord;
                    let _e673 = lr_base;
                    f = clamp((_e672 - _e673), vec2(0f), vec2(1f));
                    let _e696 = f;
                    let _e700 = f;
                    let _e704 = f;
                    let _e707 = f;
                    let _e712 = f;
                    let _e715 = f;
                    let _e718 = f;
                    let _e720 = f;
                    sp_w = array<f32, 4>(((1f - _e696.x) * (1f - _e700.y)), (_e704.x * (1f - _e707.y)), ((1f - _e712.x) * _e715.y), (_e718.x * _e720.y));
                    let _e725 = pix_dist;
                    z_tol = max((_e725 * 0.06f), 0.35f);
                    loop {
                        let _e743 = i_1;
                        if !((_e743 < 4i)) {
                            break;
                        }
                        {
                            let _e750 = lr_base;
                            let _e751 = i_1;
                            let _e753 = kTapOff[_e751];
                            let _e755 = lr_inv;
                            suv = clamp(((_e750 + _e753) * _e755), vec2(0.001f), vec2(0.999f));
                            let _e763 = suv;
                            let _e764 = rev_z_4;
                            let _e765 = linear_depth_m(_e763, _e764);
                            sd = _e765;
                            let _e767 = sd;
                            let _e768 = pix_dist;
                            dz = abs((_e767 - _e768));
                            let _e772 = suv;
                            let _e773 = textureSample(ssr_tex_tex, ssr_tex_smp, _e772);
                            sv = _e773;
                            let _e775 = dz;
                            let _e776 = best_dz;
                            if (_e775 < _e776) {
                                {
                                    let _e778 = dz;
                                    best_dz = _e778;
                                    let _e779 = sv;
                                    best_s = _e779;
                                }
                            }
                            let _e780 = i_1;
                            let _e782 = sp_w[_e780];
                            let _e783 = dz;
                            let _e785 = z_tol;
                            w_2 = (_e782 * exp((-(_e783) / _e785)));
                            let _e790 = acc;
                            let _e791 = sv;
                            let _e792 = w_2;
                            acc = (_e790 + (_e791 * f32(_e792)));
                            let _e796 = w_sum;
                            let _e797 = w_2;
                            w_sum = (_e796 + _e797);
                        }
                        continuing {
                            let _e747 = i_1;
                            i_1 = (_e747 + 1i);
                        }
                    }
                    let _e799 = w_sum;
                    if (_e799 > 0.0001f) {
                        let _e802 = acc;
                        let _e803 = w_sum;
                        local_4 = (_e802 / vec4(f32(_e803)));
                    } else {
                        let _e807 = best_s;
                        local_4 = _e807;
                    }
                    let _e809 = local_4;
                    ssr = _e809;
                }
            } else {
                {
                    let _e810 = v_uv_1;
                    let _e816 = textureSample(ssr_tex_tex, ssr_tex_smp, clamp(_e810, vec2(0.001f), vec2(0.999f)));
                    ssr = _e816;
                }
            }
            let _e817 = ssr;
            if (_e817.w > 0.002f) {
                {
                    let _e821 = ssr;
                    let _e823 = opt;
                    w_ssr = clamp((_e821.w * _e823.phase_b.x), 0f, 0.85f);
                    let _e831 = scene_raw;
                    let _e834 = w_ssr;
                    diff_floor = (_e831 * (1f - (0.38f * _e834)));
                    let _e839 = scene_raw;
                    let _e840 = ssr;
                    let _e842 = diff_floor;
                    let _e844 = w_ssr;
                    scene_raw = mix(_e839, max(_e840.xyz, _e842), vec3(_e844));
                }
            }
        }
    }
    let _e848 = opt;
    res_scale = clamp(((1f / max(_e848.texel_size.y, 0.00001f)) / 720f), 0.5f, 6f);
    let _e860 = opt;
    let _e863 = opt;
    aspect = clamp((_e860.texel_size.y / max(_e863.texel_size.x, 0.000001f)), 0.5f, 5f);
    let _e873 = oflags;
    let _e878 = opt;
    if (((_e873 & 2u) != 0u) && (_e878.dof.z > 0.005f)) {
        {
            let _e884 = opt;
            focal_d = max(_e884.dof.x, 2f);
            let _e890 = opt;
            focal_rng = max(_e890.dof.y, 6f);
            let _e896 = oflags;
            if ((_e896 & 128u) != 0u) {
                let _e901 = opt;
                local_5 = _e901.dof.z;
            } else {
                let _e904 = pix_dist;
                let _e905 = focal_d;
                let _e910 = focal_rng;
                let _e916 = opt;
                local_5 = (f32(clamp(((abs((_e904 - _e905)) - 4f) / _e910), 0f, 1f)) * _e916.dof.z);
            }
            let _e921 = local_5;
            coc = _e921;
            let _e923 = coc;
            if (_e923 > 0.02f) {
                {
                    let _e926 = oflags;
                    if ((_e926 & 128u) != 0u) {
                        {
                            let _e931 = opt;
                            let _e934 = coc;
                            let _e937 = res_scale;
                            rad = (_e931.texel_size.xy * ((_e934 * 5f) * _e937));
                            let _e941 = scene_raw;
                            acc_1 = _e941;
                            let _e943 = acc_1;
                            let _e944 = v_uv_1;
                            let _e950 = rad;
                            let _e958 = raw_scene(clamp((_e944 + (vec2<f32>(-0.707f, -0.707f) * _e950)), vec2(0.001f), vec2(0.999f)));
                            acc_1 = (_e943 + _e958);
                            let _e960 = acc_1;
                            let _e961 = v_uv_1;
                            let _e966 = rad;
                            let _e974 = raw_scene(clamp((_e961 + (vec2<f32>(0.707f, -0.707f) * _e966)), vec2(0.001f), vec2(0.999f)));
                            acc_1 = (_e960 + _e974);
                            let _e976 = acc_1;
                            let _e977 = v_uv_1;
                            let _e982 = rad;
                            let _e990 = raw_scene(clamp((_e977 + (vec2<f32>(-0.707f, 0.707f) * _e982)), vec2(0.001f), vec2(0.999f)));
                            acc_1 = (_e976 + _e990);
                            let _e992 = acc_1;
                            let _e993 = v_uv_1;
                            let _e997 = rad;
                            let _e1005 = raw_scene(clamp((_e993 + (vec2<f32>(0.707f, 0.707f) * _e997)), vec2(0.001f), vec2(0.999f)));
                            acc_1 = (_e992 + _e1005);
                            let _e1007 = scene_raw;
                            let _e1008 = acc_1;
                            let _e1011 = coc;
                            scene_raw = mix(_e1007, (_e1008 * 0.2f), vec3(_e1011));
                        }
                    } else {
                        {
                            let _e1046 = opt;
                            let _e1049 = coc;
                            let _e1052 = res_scale;
                            rad_1 = (_e1046.texel_size.xy * ((_e1049 * 5.5f) * _e1052));
                            let _e1056 = scene_raw;
                            acc_2 = _e1056;
                            loop {
                                let _e1062 = i_2;
                                if !((_e1062 < 8i)) {
                                    break;
                                }
                                {
                                    let _e1069 = v_uv_1;
                                    let _e1070 = i_2;
                                    let _e1072 = poisson[_e1070];
                                    let _e1073 = rad_1;
                                    suv_1 = clamp((_e1069 + (_e1072 * _e1073)), vec2(0.001f), vec2(0.999f));
                                    let _e1082 = suv_1;
                                    let _e1083 = rev_z_4;
                                    let _e1084 = linear_depth_m(_e1082, _e1083);
                                    sd_1 = _e1084;
                                    let _e1086 = sd_1;
                                    let _e1089 = pix_dist;
                                    let _e1091 = pix_dist;
                                    let _e1092 = focal_d;
                                    if (((_e1086 + 1.5f) < _e1089) && (_e1091 > _e1092)) {
                                        local_6 = 0.15f;
                                    } else {
                                        local_6 = 1f;
                                    }
                                    let _e1098 = local_6;
                                    w_3 = _e1098;
                                    let _e1100 = acc_2;
                                    let _e1101 = suv_1;
                                    let _e1102 = raw_scene(_e1101);
                                    let _e1103 = w_3;
                                    acc_2 = (_e1100 + (_e1102 * _e1103));
                                    let _e1106 = wsum;
                                    let _e1107 = w_3;
                                    wsum = (_e1106 + _e1107);
                                }
                                continuing {
                                    let _e1066 = i_2;
                                    i_2 = (_e1066 + 1i);
                                }
                            }
                            let _e1109 = scene_raw;
                            let _e1110 = acc_2;
                            let _e1111 = wsum;
                            let _e1114 = coc;
                            scene_raw = mix(_e1109, (_e1110 / vec3(_e1111)), vec3(_e1114));
                        }
                    }
                }
            }
        }
    }
    let _e1117 = oflags;
    let _e1122 = opt;
    if (((_e1117 & 1u) != 0u) && (_e1122.mblur.z > 0.005f)) {
        {
            let _e1128 = opt;
            mcguire_taps = i32((_e1128.sota_p.z + 0.5f));
            let _e1135 = mcguire_taps;
            if (_e1135 >= 7i) {
                {
                    let _e1138 = v_uv_1;
                    let _e1144 = textureSample(mblur_neighbor_tex_tex, mblur_neighbor_tex_smp, clamp(_e1138, vec2(0.001f), vec2(0.999f)));
                    vn = _e1144.xy;
                    let _e1147 = opt;
                    shutter = clamp(((_e1147.mblur.z * 0.85f) + 0.2f), 0.15f, 1.15f);
                    let _e1158 = vn;
                    let _e1159 = shutter;
                    vn = (_e1158 * _e1159);
                    let _e1162 = opt;
                    inv_texel = (vec2(1f) / max(_e1162.texel_size.xy, vec2(0.000001f)));
                    let _e1172 = res_scale;
                    max_px = (24f * _e1172);
                    let _e1175 = vn;
                    let _e1176 = inv_texel;
                    vn_px = length((_e1175 * _e1176));
                    let _e1180 = vn_px;
                    let _e1181 = max_px;
                    if (_e1180 > _e1181) {
                        {
                            let _e1183 = vn;
                            let _e1184 = max_px;
                            let _e1185 = vn_px;
                            vn = (_e1183 * (_e1184 / _e1185));
                            let _e1188 = max_px;
                            vn_px = _e1188;
                        }
                    }
                    let _e1189 = vn_px;
                    if (_e1189 > 0.6f) {
                        {
                            let _e1192 = v_uv_1;
                            let _e1193 = textureSample(motion_tex_tex, motion_tex_smp, _e1192);
                            mv_c = _e1193;
                            let _e1195 = mv_c;
                            let _e1197 = shutter;
                            vc = (_e1195.xy * _e1197);
                            let _e1200 = vc;
                            let _e1201 = inv_texel;
                            let _e1204 = max_px;
                            vc_px = min(length((_e1200 * _e1201)), _e1204);
                            let _e1208 = gl_FragCoord_1;
                            let _e1210 = ign_noise(_e1208.xy);
                            let _e1211 = opt;
                            jitter = (fract((_e1210 + (_e1211.texel_size.w * 0.618034f))) - 0.5f);
                            let _e1222 = vc_px;
                            wsum_1 = (1f / max((_e1222 * 0.5f), 0.5f));
                            let _e1229 = scene_raw;
                            acc_3 = _e1229;
                            let _e1231 = acc_3;
                            let _e1232 = wsum_1;
                            acc_3 = (_e1231 * _e1232);
                            let _e1234 = mcguire_taps;
                            n_taps = clamp(_e1234, 7i, 15i);
                            loop {
                                let _e1241 = i_3;
                                let _e1242 = n_taps;
                                if !((_e1241 < _e1242)) {
                                    break;
                                }
                                {
                                    let _e1248 = i_3;
                                    let _e1252 = jitter;
                                    let _e1254 = n_taps;
                                    t_5 = (((((f32(_e1248) + 0.5f) + _e1252) / f32(_e1254)) - 0.5f) * 2f);
                                    let _e1262 = v_uv_1;
                                    let _e1263 = vn;
                                    let _e1264 = t_5;
                                    suv_2 = clamp((_e1262 + (_e1263 * _e1264)), vec2(0.001f), vec2(0.999f));
                                    let _e1273 = suv_2;
                                    let _e1274 = textureSample(motion_tex_tex, motion_tex_smp, _e1273);
                                    mv_s = _e1274;
                                    let _e1276 = mv_s;
                                    ds = _e1276.w;
                                    let _e1279 = mv_s;
                                    let _e1281 = shutter;
                                    vs = (_e1279.xy * _e1281);
                                    let _e1284 = vs;
                                    let _e1285 = inv_texel;
                                    let _e1288 = max_px;
                                    vs_px = min(length((_e1284 * _e1285)), _e1288);
                                    let _e1291 = t_5;
                                    let _e1293 = vn_px;
                                    sample_d_px = (abs(_e1291) * _e1293);
                                    let _e1296 = ds;
                                    let _e1297 = pix_dist;
                                    let _e1298 = soft_depth_compare(_e1296, _e1297);
                                    f_1 = _e1298;
                                    let _e1300 = pix_dist;
                                    let _e1301 = ds;
                                    let _e1302 = soft_depth_compare(_e1300, _e1301);
                                    b_2 = _e1302;
                                    let _e1304 = f_1;
                                    let _e1305 = sample_d_px;
                                    let _e1306 = vs_px;
                                    let _e1307 = cone_weight(_e1305, _e1306);
                                    let _e1309 = b_2;
                                    let _e1310 = sample_d_px;
                                    let _e1311 = vc_px;
                                    let _e1312 = cone_weight(_e1310, _e1311);
                                    let _e1315 = sample_d_px;
                                    let _e1316 = vs_px;
                                    let _e1317 = cylinder_weight(_e1315, _e1316);
                                    let _e1318 = sample_d_px;
                                    let _e1319 = vc_px;
                                    let _e1320 = cylinder_weight(_e1318, _e1319);
                                    ay = (((_e1304 * _e1307) + (_e1309 * _e1312)) + ((_e1317 * _e1320) * 2f));
                                    let _e1326 = suv_2;
                                    let _e1327 = raw_scene(_e1326);
                                    s_col = _e1327;
                                    let _e1329 = acc_3;
                                    let _e1330 = s_col;
                                    let _e1331 = ay;
                                    acc_3 = (_e1329 + (_e1330 * _e1331));
                                    let _e1334 = wsum_1;
                                    let _e1335 = ay;
                                    wsum_1 = (_e1334 + _e1335);
                                }
                                continuing {
                                    let _e1245 = i_3;
                                    i_3 = (_e1245 + 1i);
                                }
                            }
                            let _e1337 = acc_3;
                            let _e1338 = wsum_1;
                            scene_raw = vec3<f32>((_e1337 / vec3(max(_e1338, 0.0001f))));
                        }
                    }
                }
            } else {
                let _e1344 = oflags;
                if ((_e1344 & 64u) != 0u) {
                    {
                        let _e1349 = opt;
                        protect_m = max(_e1349.mblur.w, 0f);
                        let _e1355 = protect_m;
                        if (_e1355 > 0.05f) {
                            let _e1358 = protect_m;
                            let _e1361 = protect_m;
                            let _e1364 = pix_dist;
                            local_7 = f32(smoothstep((_e1358 * 0.75f), (_e1361 * 1.45f), _e1364));
                        } else {
                            local_7 = 1f;
                        }
                        let _e1369 = local_7;
                        car_mask = _e1369;
                        let _e1371 = opt;
                        let _e1374 = opt;
                        let _e1377 = car_mask;
                        span = (_e1371.mblur.xy * (_e1374.mblur.z * _e1377));
                        let _e1381 = span;
                        let _e1382 = span;
                        let _e1384 = opt;
                        let _e1387 = opt;
                        if (dot(_e1381, _e1382) > (dot(_e1384.texel_size.xy, _e1387.texel_size.xy) * 0.25f)) {
                            {
                                loop {
                                    let _e1399 = k_1;
                                    if !((_e1399 < 6i)) {
                                        break;
                                    }
                                    {
                                        let _e1406 = k_1;
                                        t_6 = (((f32(_e1406) + 0.5f) / 6f) - 0.5f);
                                        let _e1415 = acc_4;
                                        let _e1416 = v_uv_1;
                                        let _e1417 = span;
                                        let _e1418 = t_6;
                                        let _e1426 = raw_scene(clamp((_e1416 - (_e1417 * _e1418)), vec2(0.001f), vec2(0.999f)));
                                        acc_4 = (_e1415 + _e1426);
                                    }
                                    continuing {
                                        let _e1403 = k_1;
                                        k_1 = (_e1403 + 1i);
                                    }
                                }
                                let _e1428 = acc_4;
                                scene_raw = (_e1428 / vec3(6f));
                            }
                        }
                    }
                } else {
                    {
                        let _e1432 = v_uv_1;
                        let _e1433 = opt;
                        to_edge = (_e1432 - _e1433.mblur.xy);
                        let _e1438 = to_edge;
                        r_1 = f32(length(_e1438));
                        let _e1442 = opt;
                        protect_m_1 = max(_e1442.mblur.w, 0f);
                        let _e1448 = protect_m_1;
                        if (_e1448 > 0.05f) {
                            let _e1451 = protect_m_1;
                            let _e1454 = protect_m_1;
                            let _e1457 = pix_dist;
                            local_8 = f32(smoothstep((_e1451 * 0.75f), (_e1454 * 1.45f), _e1457));
                        } else {
                            local_8 = 1f;
                        }
                        let _e1462 = local_8;
                        car_mask_1 = _e1462;
                        let _e1466 = r_1;
                        let _e1468 = opt;
                        let _e1472 = car_mask_1;
                        blur_w = ((smoothstep(0.1f, 0.85f, _e1466) * _e1468.mblur.z) * _e1472);
                        let _e1475 = blur_w;
                        if (_e1475 > 0.005f) {
                            {
                                let _e1478 = to_edge;
                                let _e1479 = blur_w;
                                step_uv = (_e1478 * (_e1479 * 0.032f));
                                let _e1484 = scene_raw;
                                acc_5 = (_e1484 * 0.28f);
                                loop {
                                    let _e1492 = k_2;
                                    if !((_e1492 <= 5i)) {
                                        break;
                                    }
                                    {
                                        let _e1499 = k_2;
                                        fk = (f32(_e1499) / 5f);
                                        let _e1507 = fk;
                                        wt = (0.18f * (1f - (0.55f * _e1507)));
                                        let _e1512 = acc_5;
                                        let _e1513 = v_uv_1;
                                        let _e1514 = step_uv;
                                        let _e1515 = fk;
                                        let _e1518 = raw_scene((_e1513 - (_e1514 * _e1515)));
                                        let _e1519 = wt;
                                        acc_5 = (_e1512 + (_e1518 * _e1519));
                                        let _e1522 = wsum_2;
                                        let _e1523 = wt;
                                        wsum_2 = (_e1522 + _e1523);
                                    }
                                    continuing {
                                        let _e1496 = k_2;
                                        k_2 = (_e1496 + 1i);
                                    }
                                }
                                let _e1525 = acc_5;
                                let _e1526 = wsum_2;
                                scene_raw = (_e1525 / vec3(_e1526));
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1529 = scene_raw;
    let _e1530 = exp_scale_1;
    c_lin = (_e1529 * _e1530);
    let _e1533 = opt;
    if (_e1533.modern_p.x > 0.001f) {
        {
            let _e1539 = textureDimensions(ao_tex_tex, 0i);
            ao_sz = vec2<i32>(_e1539);
            let _e1543 = ao_sz;
            let _e1547 = ao_sz;
            let _e1549 = depth_sz;
            if ((_e1543.x > 1i) && (_e1547.x < _e1549.x)) {
                {
                    let _e1553 = ao_sz;
                    lr_size_1 = vec2<f32>(_e1553);
                    let _e1557 = lr_size_1;
                    lr_inv_1 = (vec2(1f) / max(_e1557, vec2(1f)));
                    let _e1564 = v_uv_1;
                    let _e1565 = lr_size_1;
                    lr_coord_1 = ((_e1564 * _e1565) - vec2(0.5f));
                    let _e1571 = lr_coord_1;
                    lr_base_1 = floor(_e1571);
                    let _e1574 = lr_coord_1;
                    let _e1575 = lr_base_1;
                    f_2 = clamp((_e1574 - _e1575), vec2(0f), vec2(1f));
                    let _e1598 = f_2;
                    let _e1602 = f_2;
                    let _e1606 = f_2;
                    let _e1609 = f_2;
                    let _e1614 = f_2;
                    let _e1617 = f_2;
                    let _e1620 = f_2;
                    let _e1622 = f_2;
                    sp_w_1 = array<f32, 4>(((1f - _e1598.x) * (1f - _e1602.y)), (_e1606.x * (1f - _e1609.y)), ((1f - _e1614.x) * _e1617.y), (_e1620.x * _e1622.y));
                    let _e1627 = pix_dist;
                    z_tol_1 = max((_e1627 * 0.06f), 0.35f);
                    loop {
                        let _e1648 = i_4;
                        if !((_e1648 < 4i)) {
                            break;
                        }
                        {
                            let _e1655 = lr_base_1;
                            let _e1656 = i_4;
                            let _e1658 = kTapOff_1[_e1656];
                            let _e1660 = lr_inv_1;
                            suv_3 = clamp(((_e1655 + _e1658) * _e1660), vec2(0.001f), vec2(0.999f));
                            let _e1668 = suv_3;
                            let _e1669 = rev_z_4;
                            let _e1670 = linear_depth_m(_e1668, _e1669);
                            sd_2 = _e1670;
                            let _e1672 = sd_2;
                            let _e1673 = pix_dist;
                            dz_1 = abs((_e1672 - _e1673));
                            let _e1677 = suv_3;
                            let _e1678 = textureSample(ao_tex_tex, ao_tex_smp, _e1677);
                            sv_1 = _e1678;
                            let _e1680 = dz_1;
                            let _e1681 = best_dz_1;
                            if (_e1680 < _e1681) {
                                {
                                    let _e1683 = dz_1;
                                    best_dz_1 = _e1683;
                                    let _e1684 = sv_1;
                                    best_a = _e1684;
                                }
                            }
                            let _e1685 = i_4;
                            let _e1687 = sp_w_1[_e1685];
                            let _e1688 = dz_1;
                            let _e1690 = z_tol_1;
                            w_4 = (_e1687 * exp((-(_e1688) / _e1690)));
                            let _e1695 = acc_6;
                            let _e1696 = sv_1;
                            let _e1697 = w_4;
                            acc_6 = (_e1695 + (_e1696 * f32(_e1697)));
                            let _e1701 = w_sum_1;
                            let _e1702 = w_4;
                            w_sum_1 = (_e1701 + _e1702);
                        }
                        continuing {
                            let _e1652 = i_4;
                            i_4 = (_e1652 + 1i);
                        }
                    }
                    let _e1704 = w_sum_1;
                    if (_e1704 > 0.0001f) {
                        let _e1707 = acc_6;
                        let _e1708 = w_sum_1;
                        local_9 = (_e1707 / vec4(f32(_e1708)));
                    } else {
                        let _e1712 = best_a;
                        local_9 = _e1712;
                    }
                    let _e1714 = local_9;
                    gtao = _e1714;
                }
            } else {
                {
                    let _e1715 = v_uv_1;
                    let _e1721 = textureSample(ao_tex_tex, ao_tex_smp, clamp(_e1715, vec2(0.001f), vec2(0.999f)));
                    gtao = _e1721;
                }
            }
            let _e1722 = gtao;
            ao_vis = clamp(_e1722.x, 0f, 1f);
            let _e1728 = c_lin;
            let _e1729 = c_lin;
            albedo_est = clamp((_e1728 / (_e1729 + vec3(0.45f))), vec3(0.02f), vec3(0.92f));
            let _e1740 = ao_vis;
            let _e1741 = albedo_est;
            let _e1742 = gtao_multi_bounce(_e1740, _e1741);
            ao_mb = _e1742;
            let _e1744 = gtao;
            bn_raw = ((vec3<f32>(_e1744.yzw) * 2f) - vec3(1f));
            let _e1753 = bn_raw;
            bn_len = length(_e1753);
            let _e1756 = bn_len;
            if (_e1756 > 0.0001f) {
                let _e1759 = bn_raw;
                let _e1760 = bn_len;
                local_10 = vec3<f32>((_e1759 / vec3(_e1760)));
            } else {
                local_10 = vec3<f32>(0f, 0f, 1f);
            }
            let _e1769 = local_10;
            bent_n = _e1769;
            let _e1771 = bent_n;
            bn_open = clamp(((_e1771.z * 0.5f) + 0.5f), 0.25f, 1f);
            let _e1782 = bn_open;
            let _e1784 = ao_vis;
            let _e1786 = opt;
            bn_mod = mix(1f, mix(_e1782, 1f, _e1784), (clamp(_e1786.sota_p.w, 0f, 1f) * 0.35f));
            let _e1796 = c_lin;
            lum_lin = dot(_e1796, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1807 = lum_lin;
            direct_fade = (1f - (0.65f * smoothstep(0.25f, 1.15f, _e1807)));
            let _e1814 = scene_gloss;
            let _e1818 = lum_lin;
            spec_keep = (1f - ((0.35f * _e1814) * smoothstep(0.2f, 0.85f, _e1818)));
            let _e1825 = lum_lin;
            emissive_keep = (1f / (1f + (max((_e1825 - 1.2f), 0f) * 1.6f)));
            let _e1835 = opt;
            let _e1841 = direct_fade;
            let _e1843 = spec_keep;
            let _e1845 = emissive_keep;
            ao_amt = (((clamp(_e1835.modern_p.x, 0f, 1f) * _e1841) * _e1843) * _e1845);
            let _e1848 = c_lin;
            let _e1851 = ao_mb;
            let _e1852 = bn_mod;
            let _e1854 = ao_amt;
            c_lin = (_e1848 * mix(vec3(1f), (_e1851 * _e1852), vec3(_e1854)));
        }
    }
    let _e1858 = opt;
    if (_e1858.sota_p.y > 0.001f) {
        {
            let _e1863 = opt;
            sstep = (_e1863.texel_size.xy * 1.5f);
            let _e1869 = v_uv_1;
            let _e1875 = textureSample(sscs_tex_tex, sscs_tex_smp, clamp(_e1869, vec2(0.001f), vec2(0.999f)));
            sscs_c = _e1875.x;
            let _e1878 = sscs_c;
            sscs_acc = (_e1878 * 2f);
            let _e1884 = pix_dist;
            z_tol_s = max((_e1884 * 0.06f), 0.35f);
            loop {
                let _e1908 = i_5;
                if !((_e1908 < 4i)) {
                    break;
                }
                {
                    let _e1915 = v_uv_1;
                    let _e1916 = i_5;
                    let _e1918 = soffs[_e1916];
                    let _e1919 = sstep;
                    suv_4 = clamp((_e1915 + (_e1918 * _e1919)), vec2(0.001f), vec2(0.999f));
                    let _e1928 = suv_4;
                    let _e1929 = rev_z_4;
                    let _e1930 = linear_depth_m(_e1928, _e1929);
                    sd_3 = _e1930;
                    let _e1932 = sd_3;
                    let _e1933 = pix_dist;
                    let _e1937 = z_tol_s;
                    w_5 = f32(exp((-(abs((_e1932 - _e1933))) / _e1937)));
                    let _e1942 = sscs_acc;
                    let _e1943 = suv_4;
                    let _e1944 = textureSample(sscs_tex_tex, sscs_tex_smp, _e1943);
                    let _e1946 = w_5;
                    sscs_acc = (_e1942 + (_e1944.x * _e1946));
                    let _e1949 = sscs_w;
                    let _e1950 = w_5;
                    sscs_w = (_e1949 + _e1950);
                }
                continuing {
                    let _e1912 = i_5;
                    i_5 = (_e1912 + 1i);
                }
            }
            let _e1952 = sscs_acc;
            let _e1953 = sscs_w;
            sscs = clamp((_e1952 / _e1953), 0f, 1f);
            let _e1959 = c_lin;
            lum_lin_1 = dot(_e1959, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1970 = lum_lin_1;
            shadow_floor = mix(0.65f, 0f, smoothstep(0.04f, 0.22f, _e1970));
            let _e1974 = sscs;
            let _e1975 = shadow_floor;
            sscs_eff = max(_e1974, _e1975);
            let _e1980 = lum_lin_1;
            emissive_keep_1 = (1f / (1f + (max((_e1980 - 1.4f), 0f) * 1.2f)));
            let _e1990 = c_lin;
            let _e1992 = sscs_eff;
            let _e1993 = opt;
            let _e1999 = emissive_keep_1;
            c_lin = (_e1990 * mix(1f, _e1992, (clamp(_e1993.sota_p.y, 0f, 1f) * _e1999)));
        }
    }
    let _e2003 = opt;
    if (_e2003.phase_b.y > 0.5f) {
        {
            let _e2008 = opt;
            let _e2011 = opt;
            vstep = max(_e2008.phase_b.zw, (_e2011.texel_size.xy * 2f));
            let _e2049 = pix_dist;
            z_tol_2 = max((_e2049 * 0.06f), 0.35f);
            loop {
                let _e2057 = i_6;
                if !((_e2057 < 4i)) {
                    break;
                }
                {
                    let _e2064 = v_uv_1;
                    let _e2065 = i_6;
                    let _e2067 = boffs[_e2065];
                    let _e2068 = vstep;
                    suv_5 = clamp((_e2064 + (_e2067 * _e2068)), vec2(0.001f), vec2(0.999f));
                    let _e2077 = suv_5;
                    let _e2078 = rev_z_4;
                    let _e2079 = linear_depth_m(_e2077, _e2078);
                    sd_4 = _e2079;
                    let _e2081 = sd_4;
                    let _e2082 = pix_dist;
                    dz_2 = abs((_e2081 - _e2082));
                    let _e2086 = suv_5;
                    let _e2087 = textureSample(vol_tex_tex, vol_tex_smp, _e2086);
                    sv_2 = _e2087;
                    let _e2089 = dz_2;
                    let _e2090 = best_dz_2;
                    if (_e2089 < _e2090) {
                        {
                            let _e2092 = dz_2;
                            best_dz_2 = _e2092;
                            let _e2093 = sv_2;
                            best_v = _e2093;
                        }
                    }
                    let _e2094 = dz_2;
                    let _e2096 = z_tol_2;
                    w_6 = exp((-(_e2094) / _e2096));
                    let _e2100 = vol_acc;
                    let _e2101 = sv_2;
                    let _e2102 = w_6;
                    vol_acc = (_e2100 + (_e2101 * f32(_e2102)));
                    let _e2106 = w_sum_2;
                    let _e2107 = w_6;
                    w_sum_2 = (_e2106 + _e2107);
                }
                continuing {
                    let _e2061 = i_6;
                    i_6 = (_e2061 + 1i);
                }
            }
            let _e2109 = w_sum_2;
            if (_e2109 > 0.0001f) {
                let _e2112 = vol_acc;
                let _e2113 = w_sum_2;
                local_11 = (_e2112 / vec4(f32(_e2113)));
            } else {
                let _e2117 = best_v;
                local_11 = _e2117;
            }
            let _e2119 = local_11;
            vol_s = _e2119;
            let _e2121 = c_lin;
            let _e2122 = vol_s;
            let _e2128 = vol_s;
            let _e2133 = exp_scale_1;
            c_lin = ((_e2121 * clamp(_e2122.w, 0.55f, 1f)) + (max(_e2128.xyz, vec3(0f)) * _e2133));
        }
    } else {
        let _e2136 = oflags;
        let _e2141 = opt;
        let _e2147 = opt;
        if ((((_e2136 & 4u) != 0u) && (_e2141.sun.z > 0.01f)) && (_e2147.sun.w > 0.005f)) {
            {
                let _e2153 = opt;
                sun_uv = _e2153.sun.xy;
                let _e2157 = v_uv_1;
                let _e2158 = sun_uv;
                let _e2160 = aspect;
                sun_dist = length(((_e2157 - _e2158) * vec2<f32>(_e2160, 1f)));
                let _e2166 = sun_dist;
                let _e2174 = sun_dist;
                radial_falloff = (exp((-(_e2166) * 2.15f)) * (1f - smoothstep(0.65f, 1.35f, _e2174)));
                let _e2179 = radial_falloff;
                let _e2180 = opt;
                let _e2184 = opt;
                ray_weight = (((_e2179 * _e2180.sun.z) * _e2184.sun.w) * 0.9f);
                let _e2191 = ray_weight;
                if (_e2191 > 0.003f) {
                    {
                        let _e2194 = opt;
                        if (_e2194.texel_size.y > 0.0012f) {
                            local_12 = 12i;
                        } else {
                            local_12 = 20i;
                        }
                        let _e2202 = local_12;
                        ray_taps = _e2202;
                        let _e2204 = sun_uv;
                        let _e2205 = v_uv_1;
                        to_sun = ((_e2204 - _e2205) * 0.5f);
                        let _e2210 = to_sun;
                        ray_len = length(_e2210);
                        let _e2213 = ray_len;
                        if (_e2213 > 0.42f) {
                            let _e2216 = to_sun;
                            let _e2218 = ray_len;
                            to_sun = (_e2216 * (0.42f / _e2218));
                        }
                        let _e2221 = to_sun;
                        let _e2223 = ray_taps;
                        delta = (_e2221 * (1f / f32(_e2223)));
                        let _e2228 = gl_FragCoord_1;
                        let _e2230 = ign_noise(_e2228.xy);
                        let _e2231 = opt;
                        sub = fract((_e2230 + (_e2231.texel_size.w * 0.618034f)));
                        let _e2239 = v_uv_1;
                        let _e2240 = delta;
                        let _e2241 = sub;
                        sample_uv = (_e2239 + (_e2240 * _e2241));
                        let _e2245 = flags_1;
                        use_bloom_aux = ((_e2245 & 1u) != 0u);
                        loop {
                            let _e2260 = i_7;
                            let _e2261 = ray_taps;
                            if !((_e2260 < _e2261)) {
                                break;
                            }
                            {
                                let _e2267 = sample_uv;
                                let _e2271 = sample_uv;
                                let _e2276 = sample_uv;
                                let _e2281 = sample_uv;
                                if ((((_e2267.x < 0.001f) || (_e2271.x > 0.999f)) || (_e2276.y < 0.001f)) || (_e2281.y > 0.999f)) {
                                    break;
                                }
                                let _e2286 = sample_uv;
                                let _e2287 = textureSample(depth_tex_tex, depth_tex_smp, _e2286);
                                sz = _e2287.x;
                                let _e2290 = rev_z_4;
                                if _e2290 {
                                    let _e2294 = sz;
                                    local_13 = (1f - smoothstep(0.00004f, 0.00035f, _e2294));
                                } else {
                                    let _e2299 = sz;
                                    local_13 = smoothstep(0.99965f, 0.99996f, _e2299);
                                }
                                let _e2302 = local_13;
                                sky_w = _e2302;
                                let _e2304 = sky_w;
                                if (_e2304 > 0.005f) {
                                    {
                                        let _e2307 = use_bloom_aux;
                                        if _e2307 {
                                            let _e2308 = sample_uv;
                                            let _e2309 = textureSample(aux_tex, aux_smp, _e2308);
                                            local_14 = _e2309.xyz;
                                        } else {
                                            let _e2311 = sample_uv;
                                            let _e2312 = raw_scene(_e2311);
                                            local_14 = _e2312;
                                        }
                                        let _e2314 = local_14;
                                        sky_s = _e2314;
                                        let _e2316 = sky_s;
                                        s_lum = clamp(dot(_e2316, vec3<f32>(0.2125f, 0.7154f, 0.0721f)), 0f, 2f);
                                        let _e2326 = illum;
                                        let _e2327 = opt;
                                        let _e2332 = s_lum;
                                        let _e2336 = sky_w;
                                        let _e2337 = decay;
                                        illum = (_e2326 + ((_e2327.sun_color.xyz * (0.45f + (0.55f * _e2332))) * (_e2336 * _e2337)));
                                    }
                                }
                                let _e2341 = w_norm;
                                let _e2342 = decay;
                                w_norm = (_e2341 + _e2342);
                                let _e2344 = decay;
                                decay = (_e2344 * 0.92f);
                                let _e2347 = sample_uv;
                                let _e2348 = delta;
                                sample_uv = (_e2347 + _e2348);
                            }
                            continuing {
                                let _e2264 = i_7;
                                i_7 = (_e2264 + 1i);
                            }
                        }
                        let _e2350 = illum;
                        let _e2351 = w_norm;
                        illum = (_e2350 / vec3(max(_e2351, 1f)));
                        let _e2356 = c_lin;
                        let _e2357 = illum;
                        let _e2358 = ray_weight;
                        c_lin = (_e2356 + (_e2357 * _e2358));
                    }
                }
            }
        }
    }
    let _e2361 = oflags;
    let _e2366 = opt;
    let _e2372 = opt;
    if ((((_e2361 & 8u) != 0u) && (_e2366.sun.z > 0.01f)) && (_e2372.sun_color.w > 0.005f)) {
        {
            let _e2378 = opt;
            sun_uv_1 = _e2378.sun.xy;
            let _e2382 = sun_uv_1;
            let _e2387 = sun_uv_1;
            let _e2392 = sun_uv_1;
            let _e2398 = sun_uv_1;
            if ((((_e2382.x > -0.15f) && (_e2387.x < 1.15f)) && (_e2392.y > -0.15f)) && (_e2398.y < 1.15f)) {
                {
                    let _e2403 = aspect;
                    asp = vec2<f32>(_e2403, 1f);
                    let _e2407 = v_uv_1;
                    let _e2408 = sun_uv_1;
                    let _e2410 = asp;
                    d_sun = ((_e2407 - _e2408) * _e2410);
                    let _e2413 = d_sun;
                    r_sun = length(_e2413);
                    let _e2418 = sun_uv_1;
                    axis = (vec2(0.5f) - _e2418);
                    let _e2421 = v_uv_1;
                    let _e2424 = axis;
                    let _e2429 = asp;
                    g_dist0_ = length(((_e2421 - (vec2(0.5f) + (_e2424 * 0.45f))) * _e2429));
                    let _e2433 = v_uv_1;
                    let _e2436 = axis;
                    let _e2441 = asp;
                    g_dist1_ = length(((_e2433 - (vec2(0.5f) + (_e2436 * 0.92f))) * _e2441));
                    let _e2445 = v_uv_1;
                    let _e2448 = axis;
                    let _e2453 = asp;
                    g_dist2_ = length(((_e2445 - (vec2(0.5f) + (_e2448 * 1.48f))) * _e2453));
                    let _e2457 = r_sun;
                    let _e2460 = g_dist0_;
                    let _e2461 = g_dist1_;
                    let _e2462 = g_dist2_;
                    if ((_e2457 < 0.75f) || (min(_e2460, min(_e2461, _e2462)) < 0.085f)) {
                        {
                            let _e2470 = opt;
                            let _e2474 = res_scale;
                            o_1 = (_e2470.texel_size.xy * (5f * _e2474));
                            let _e2478 = unocc;
                            let _e2479 = sun_uv_1;
                            let _e2485 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e2479, vec2(0.002f), vec2(0.998f)));
                            let _e2487 = rev_z_4;
                            let _e2488 = is_sky_depth(_e2485.x, _e2487);
                            if _e2488 {
                                local_15 = 0.4f;
                            } else {
                                local_15 = 0f;
                            }
                            let _e2492 = local_15;
                            unocc = (_e2478 + _e2492);
                            let _e2494 = unocc;
                            let _e2495 = sun_uv_1;
                            let _e2496 = o_1;
                            let _e2506 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2495 + vec2<f32>(_e2496.x, 0f)), vec2(0.002f), vec2(0.998f)));
                            let _e2508 = rev_z_4;
                            let _e2509 = is_sky_depth(_e2506.x, _e2508);
                            if _e2509 {
                                local_16 = 0.15f;
                            } else {
                                local_16 = 0f;
                            }
                            let _e2513 = local_16;
                            unocc = (_e2494 + _e2513);
                            let _e2515 = unocc;
                            let _e2516 = sun_uv_1;
                            let _e2517 = o_1;
                            let _e2527 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2516 - vec2<f32>(_e2517.x, 0f)), vec2(0.002f), vec2(0.998f)));
                            let _e2529 = rev_z_4;
                            let _e2530 = is_sky_depth(_e2527.x, _e2529);
                            if _e2530 {
                                local_17 = 0.15f;
                            } else {
                                local_17 = 0f;
                            }
                            let _e2534 = local_17;
                            unocc = (_e2515 + _e2534);
                            let _e2536 = unocc;
                            let _e2537 = sun_uv_1;
                            let _e2539 = o_1;
                            let _e2548 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2537 + vec2<f32>(0f, _e2539.y)), vec2(0.002f), vec2(0.998f)));
                            let _e2550 = rev_z_4;
                            let _e2551 = is_sky_depth(_e2548.x, _e2550);
                            if _e2551 {
                                local_18 = 0.15f;
                            } else {
                                local_18 = 0f;
                            }
                            let _e2555 = local_18;
                            unocc = (_e2536 + _e2555);
                            let _e2557 = unocc;
                            let _e2558 = sun_uv_1;
                            let _e2560 = o_1;
                            let _e2569 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2558 - vec2<f32>(0f, _e2560.y)), vec2(0.002f), vec2(0.998f)));
                            let _e2571 = rev_z_4;
                            let _e2572 = is_sky_depth(_e2569.x, _e2571);
                            if _e2572 {
                                local_19 = 0.15f;
                            } else {
                                local_19 = 0f;
                            }
                            let _e2576 = local_19;
                            unocc = (_e2557 + _e2576);
                            let _e2580 = unocc;
                            let _e2582 = opt;
                            let _e2586 = opt;
                            flare_vis = ((smoothstep(0.35f, 0.9f, _e2580) * _e2582.sun.z) * _e2586.sun_color.w);
                            let _e2591 = flare_vis;
                            if (_e2591 > 0.005f) {
                                {
                                    let _e2594 = r_sun;
                                    let _e2601 = r_sun;
                                    halo = ((exp((-(_e2594) * 4.2f)) * 0.34f) + (exp((-(_e2601) * 11f)) * 0.24f));
                                    let _e2610 = d_sun;
                                    let _e2617 = d_sun;
                                    streak = ((exp((-(abs(_e2610.y)) * 72f)) * exp((-(abs(_e2617.x)) * 2.8f))) * 0.26f);
                                    let _e2628 = opt;
                                    let _e2631 = halo;
                                    let _e2632 = streak;
                                    flare = (_e2628.sun_color.xyz * (_e2631 + _e2632));
                                    let _e2638 = pix_dist;
                                    fg_atten = smoothstep(2.5f, 9.5f, _e2638);
                                    let _e2641 = fg_atten;
                                    if (_e2641 > 0.01f) {
                                        {
                                            let _e2649 = g_dist0_;
                                            let _e2650 = g_dist1_;
                                            let _e2651 = g_dist2_;
                                            g_d = array<f32, 3>(_e2649, _e2650, _e2651);
                                            loop {
                                                let _e2670 = i_8;
                                                if !((_e2670 < 3i)) {
                                                    break;
                                                }
                                                {
                                                    let _e2677 = i_8;
                                                    let _e2679 = g_d[_e2677];
                                                    gd = _e2679;
                                                    let _e2681 = i_8;
                                                    let _e2683 = g_rad[_e2681];
                                                    w_r = (_e2683 * 0.2f);
                                                    let _e2687 = gd;
                                                    let _e2688 = i_8;
                                                    let _e2690 = g_rad[_e2688];
                                                    let _e2694 = w_r;
                                                    ring_r = exp(-(pow(((_e2687 - (_e2690 * 0.96f)) / _e2694), 2f)));
                                                    let _e2701 = gd;
                                                    let _e2702 = i_8;
                                                    let _e2704 = g_rad[_e2702];
                                                    let _e2706 = w_r;
                                                    ring_g = exp(-(pow(((_e2701 - _e2704) / _e2706), 2f)));
                                                    let _e2713 = gd;
                                                    let _e2714 = i_8;
                                                    let _e2716 = g_rad[_e2714];
                                                    let _e2720 = w_r;
                                                    ring_b = exp(-(pow(((_e2713 - (_e2716 * 1.04f)) / _e2720), 2f)));
                                                    let _e2727 = flare;
                                                    let _e2728 = i_8;
                                                    let _e2730 = g_col[_e2728];
                                                    let _e2731 = ring_r;
                                                    let _e2732 = ring_g;
                                                    let _e2733 = ring_b;
                                                    let _e2737 = fg_atten;
                                                    flare = (_e2727 + ((_e2730 * vec3<f32>(_e2731, _e2732, _e2733)) * (0.045f * _e2737)));
                                                }
                                                continuing {
                                                    let _e2674 = i_8;
                                                    i_8 = (_e2674 + 1i);
                                                }
                                            }
                                            let _e2741 = v_uv_1;
                                            let _e2742 = procedural_lens_dirt(_e2741);
                                            let _e2743 = r_sun;
                                            let _e2751 = fg_atten;
                                            dirt = (((_e2742 * exp((-(_e2743) * 2.4f))) * 0.045f) * _e2751);
                                            let _e2754 = flare;
                                            let _e2755 = opt;
                                            let _e2758 = dirt;
                                            flare = (_e2754 + (_e2755.sun_color.xyz * _e2758));
                                        }
                                    }
                                    let _e2761 = c_lin;
                                    let _e2762 = flare;
                                    let _e2763 = flare_vis;
                                    c_lin = (_e2761 + (_e2762 * _e2763));
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    let _e2766 = flags_1;
    if ((_e2766 & 1u) != 0u) {
        {
            let _e2771 = v_uv_1;
            let _e2777 = textureSample(aux_tex, aux_smp, clamp(_e2771, vec2(0.001f), vec2(0.999f)));
            bloom_rgb = _e2777.xyz;
            let _e2780 = bloom_rgb;
            let _e2783 = bloom_rgb;
            let _e2784 = wgsl_isnan_1(_e2783);
            bloom_rgb = select(_e2780, vec3(0f), _e2784);
            let _e2786 = bloom_rgb;
            let _e2789 = bloom_rgb;
            let _e2790 = wgsl_isinf_1(_e2789);
            bloom_rgb = select(_e2786, vec3(0f), _e2790);
            let _e2792 = bloom_rgb;
            bloom_rgb = clamp(_e2792, vec3(0f), vec3(8f));
            let _e2798 = c_lin;
            let _e2799 = bloom_rgb;
            let _e2800 = p;
            c_lin = (_e2798 + (_e2799 * _e2800.bloom_p.y));
        }
    }
    let _e2805 = opt;
    tm_mode = i32((_e2805.sota_p.x + 0.5f));
    let _e2813 = tm_mode;
    if (_e2813 == 1i) {
        {
            let _e2816 = c_lin;
            let _e2819 = tonemap_agx((_e2816 * 2.5f));
            t_7 = _e2819;
        }
    } else {
        let _e2820 = tm_mode;
        if (_e2820 == 2i) {
            {
                let _e2823 = c_lin;
                let _e2826 = tonemap_gt_filmic((_e2823 * 2.3f));
                t_7 = _e2826;
            }
        } else {
            let _e2827 = tm_mode;
            if (_e2827 == 3i) {
                {
                    let _e2830 = c_lin;
                    let _e2833 = tonemap_pbr_neutral((_e2830 * 2.2f));
                    t_7 = _e2833;
                }
            } else {
                {
                    let _e2834 = p;
                    let _e2840 = hable(vec3(max(_e2834.abc.w, 0.05f)));
                    denom = max(_e2840, vec3(0.0001f));
                    let _e2845 = c_lin;
                    let _e2846 = hable(_e2845);
                    let _e2847 = denom;
                    t_7 = clamp((_e2846 / _e2847), vec3(0f), vec3(1f));
                }
            }
        }
    }
    let _e2854 = flags_1;
    let _e2859 = opt;
    if (((_e2854 & 2u) != 0u) && (_e2859.modern_p.z > 0.001f)) {
        {
            let _e2865 = opt;
            n = max(_e2865.modern_p.y, 2f);
            let _e2871 = opt;
            if (_e2871.vig_top_rot.w > 1.5f) {
                let _e2876 = opt;
                local_20 = _e2876.vig_top_rot.w;
            } else {
                let _e2879 = n;
                local_20 = _e2879;
            }
            let _e2881 = local_20;
            m_1 = _e2881;
            let _e2883 = t_7;
            c_clamped = clamp(_e2883, vec3(0f), vec3(1f));
            let _e2890 = flags_1;
            if ((_e2890 & 8u) != 0u) {
                {
                    let _e2895 = c_clamped;
                    t_perc = sqrt(_e2895);
                    let _e2898 = t_perc;
                    let _e2899 = n;
                    let _e2902 = m_1;
                    let _e2906 = m_1;
                    uvw = ((_e2898 * ((_e2899 - 1f) / _e2902)) + vec3((0.5f / _e2906)));
                    let _e2911 = uvw;
                    let _e2912 = textureSample(lut3d_tex, lut3d_smp, _e2911);
                    lut_perc = clamp(_e2912.xyz, vec3(0f), vec3(1f));
                    let _e2920 = t_7;
                    let _e2921 = lut_perc;
                    let _e2922 = lut_perc;
                    let _e2924 = opt;
                    t_7 = mix(_e2920, (_e2921 * _e2922), vec3(clamp(_e2924.modern_p.z, 0f, 1f)));
                }
            } else {
                {
                    let _e2932 = c_clamped;
                    let _e2933 = n;
                    let _e2936 = m_1;
                    let _e2940 = m_1;
                    uvw_1 = ((_e2932 * ((_e2933 - 1f) / _e2936)) + vec3((0.5f / _e2940)));
                    let _e2945 = uvw_1;
                    let _e2946 = textureSample(lut3d_tex, lut3d_smp, _e2945);
                    lut_lin = clamp(_e2946.xyz, vec3(0f), vec3(1f));
                    let _e2954 = t_7;
                    let _e2955 = lut_lin;
                    let _e2956 = opt;
                    t_7 = mix(_e2954, _e2955, vec3(clamp(_e2956.modern_p.z, 0f, 1f)));
                }
            }
        }
    }
    let _e2964 = p;
    vig_scale = clamp(_e2964.mode.w, 0f, 1f);
    let _e2971 = oflags;
    let _e2976 = vig_scale;
    if (((_e2971 & 32u) != 0u) && (_e2976 > 0.001f)) {
        {
            let _e2980 = t_7;
            s_1 = sqrt(max(_e2980, vec3(0f)));
            let _e2986 = opt;
            if (_e2986.vig_top_col.w > 0.001f) {
                {
                    let _e2991 = v_uv_1;
                    let _e2992 = opt;
                    let _e2994 = opt;
                    let _e2998 = eval_rotated_vignette(_e2991, _e2992.vig_top_geom, _e2994.vig_top_rot, -1f);
                    m_top = _e2998;
                    let _e3000 = m_top;
                    let _e3001 = opt;
                    let _e3005 = vig_scale;
                    a_top = clamp(((_e3000 * _e3001.vig_top_col.w) * _e3005), 0f, 1f);
                    let _e3011 = s_1;
                    let _e3015 = opt;
                    target_top = clamp(((_e3011 - vec3(1f)) + _e3015.vig_top_col.xyz), vec3(0f), vec3(1f));
                    let _e3025 = s_1;
                    let _e3026 = target_top;
                    let _e3027 = a_top;
                    s_1 = mix(_e3025, _e3026, vec3(_e3027));
                }
            }
            let _e3030 = opt;
            if (_e3030.vig_bot_col.w > 0.001f) {
                {
                    let _e3035 = v_uv_1;
                    let _e3036 = opt;
                    let _e3038 = opt;
                    let _e3041 = eval_rotated_vignette(_e3035, _e3036.vig_bot_geom, _e3038.vig_bot_rot, 1f);
                    m_bot = _e3041;
                    let _e3043 = m_bot;
                    let _e3044 = opt;
                    let _e3048 = vig_scale;
                    a_bot = clamp(((_e3043 * _e3044.vig_bot_col.w) * _e3048), 0f, 1f);
                    let _e3054 = s_1;
                    let _e3058 = opt;
                    target_bot = clamp(((_e3054 - vec3(1f)) + _e3058.vig_bot_col.xyz), vec3(0f), vec3(1f));
                    let _e3068 = s_1;
                    let _e3069 = target_bot;
                    let _e3070 = a_bot;
                    s_1 = mix(_e3068, _e3069, vec3(_e3070));
                }
            }
            let _e3073 = s_1;
            let _e3074 = s_1;
            t_7 = (_e3073 * _e3074);
        }
    }
    let _e3076 = opt;
    if (_e3076.flags_near.z > 0.01f) {
        let _e3081 = opt;
        local_21 = _e3081.flags_near.z;
    } else {
        local_21 = 1f;
    }
    let _e3086 = local_21;
    contrast = _e3086;
    let _e3088 = opt;
    bright_off = _e3088.flags_near.w;
    let _e3092 = t_7;
    let _e3096 = contrast;
    let _e3099 = bright_off;
    t_7 = clamp((((_e3092 - vec3(0.5f)) * _e3096) + vec3((0.5f + _e3099))), vec3(0f), vec3(1f));
    let _e3108 = t_7;
    let _e3109 = p;
    l_1 = dot(_e3108, _e3109.desat.xyz);
    let _e3114 = l_1;
    let _e3116 = t_7;
    let _e3117 = p;
    t_7 = mix(vec3(_e3114), _e3116, vec3(_e3117.desat.w));
    let _e3122 = opt;
    if (_e3122.dof.w > 0.001f) {
        {
            let _e3127 = t_7;
            let _e3133 = t_7;
            let _e3139 = t_7;
            sep = clamp(vec3<f32>(dot(_e3127, vec3<f32>(0.393f, 0.769f, 0.189f)), dot(_e3133, vec3<f32>(0.349f, 0.686f, 0.168f)), dot(_e3139, vec3<f32>(0.272f, 0.534f, 0.131f))), vec3(0f), vec3(1f));
            let _e3152 = t_7;
            let _e3153 = sep;
            let _e3154 = opt;
            t_7 = mix(_e3152, _e3153, vec3(clamp(_e3154.dof.w, 0f, 1f)));
        }
    }
    let _e3162 = t_7;
    let _e3163 = p;
    t_7 = clamp((_e3162 * _e3163.balance.xyz), vec3(0f), vec3(1f));
    let _e3172 = opt;
    vm_alpha = clamp(_e3172.vig_bot_rot.w, 0f, 1f);
    let _e3179 = vm_alpha;
    if (_e3179 > 0.01f) {
        {
            let _e3184 = half_h;
            let _e3186 = aspect;
            half_w_1 = min((_e3184 * (3.6f / _e3186)), 0.24f);
            let _e3196 = v_uv_1;
            let _e3197 = m_center;
            let _e3199 = aspect;
            p_m = ((_e3196 - _e3197) * vec2<f32>(_e3199, 1f));
            let _e3204 = half_w_1;
            let _e3205 = aspect;
            let _e3207 = half_h;
            b_in = vec2<f32>((_e3204 * _e3205), _e3207);
            let _e3214 = p_m;
            let _e3216 = b_in;
            let _e3217 = r_in;
            q_in = (abs(_e3214) - (_e3216 - vec2(_e3217)));
            let _e3222 = q_in;
            let _e3227 = q_in;
            let _e3229 = q_in;
            let _e3235 = r_in;
            sd_in = ((length(max(_e3222, vec2(0f))) + min(max(_e3227.x, _e3229.y), 0f)) - _e3235);
            let _e3238 = sd_in;
            let _e3239 = bezel_w;
            sd_out = (_e3238 - _e3239);
            let _e3242 = sd_out;
            if (_e3242 < 0.02f) {
                {
                    let _e3245 = opt;
                    aa = max((_e3245.texel_size.y * 1.35f), 0.0008f);
                    let _e3256 = sd_out;
                    let _e3263 = vm_alpha;
                    shadow_a = (((1f - smoothstep(0f, 0.018f, max(_e3256, 0f))) * 0.45f) * _e3263);
                    let _e3266 = t_7;
                    let _e3268 = shadow_a;
                    t_7 = (_e3266 * (1f - _e3268));
                    let _e3272 = aa;
                    let _e3274 = aa;
                    let _e3275 = sd_out;
                    let _e3278 = vm_alpha;
                    bezel_cov = ((1f - smoothstep(-(_e3272), _e3274, _e3275)) * _e3278);
                    let _e3281 = bezel_cov;
                    if (_e3281 > 0.001f) {
                        {
                            let _e3285 = half_h;
                            let _e3287 = bezel_w;
                            let _e3289 = half_h;
                            let _e3290 = bezel_w;
                            let _e3292 = p_m;
                            top_sheen = ((1f - smoothstep((-(_e3285) - _e3287), (_e3289 + _e3290), _e3292.y)) * 0.025f);
                            let _e3302 = sd_in;
                            rim_hi = ((1f - smoothstep(0f, 0.0022f, abs(_e3302))) * 0.16f);
                            let _e3313 = top_sheen;
                            let _e3314 = rim_hi;
                            bezel_col = (vec3<f32>(0.026f, 0.03f, 0.038f) + vec3((_e3313 + _e3314)));
                            let _e3320 = aa;
                            let _e3322 = aa;
                            let _e3323 = sd_in;
                            glass_cov = (1f - smoothstep(-(_e3320), _e3322, _e3323));
                            let _e3327 = bezel_col;
                            mirror_col = _e3327;
                            let _e3329 = glass_cov;
                            if (_e3329 > 0.001f) {
                                {
                                    let _e3332 = v_uv_1;
                                    let _e3334 = m_center;
                                    let _e3336 = half_w_1;
                                    let _e3340 = half_w_1;
                                    local_u = clamp(((_e3332.x - (_e3334.x - _e3336)) / max((2f * _e3340), 0.0001f)), 0f, 1f);
                                    let _e3349 = v_uv_1;
                                    let _e3351 = m_center;
                                    let _e3353 = half_h;
                                    let _e3357 = half_h;
                                    local_v = clamp(((_e3349.y - (_e3351.y - _e3353)) / max((2f * _e3357), 0.0001f)), 0f, 1f);
                                    let _e3368 = local_u;
                                    let _e3372 = local_v;
                                    muv = vec2<f32>(mix(0.662f, 0.338f, _e3368), mix(0.02f, 0.98f, _e3372));
                                    let _e3376 = muv;
                                    let _e3377 = textureSample(virtual_mirror_tex_tex, virtual_mirror_tex_smp, _e3376);
                                    m_raw = _e3377.xyz;
                                    let _e3380 = m_raw;
                                    let _e3383 = m_raw;
                                    let _e3384 = wgsl_isnan_1(_e3383);
                                    m_raw = select(_e3380, vec3(0f), _e3384);
                                    let _e3386 = m_raw;
                                    let _e3389 = m_raw;
                                    let _e3390 = wgsl_isinf_1(_e3389);
                                    m_raw = select(_e3386, vec3(0f), _e3390);
                                    let _e3392 = m_raw;
                                    let _e3399 = exp_scale_1;
                                    m_lin = (min(max(_e3392, vec3(0f)), vec3(64f)) * _e3399);
                                    let _e3403 = tm_mode;
                                    if (_e3403 == 1i) {
                                        {
                                            let _e3406 = m_lin;
                                            let _e3409 = tonemap_agx((_e3406 * 2.5f));
                                            m_tm = _e3409;
                                        }
                                    } else {
                                        let _e3410 = tm_mode;
                                        if (_e3410 == 2i) {
                                            {
                                                let _e3413 = m_lin;
                                                let _e3416 = tonemap_gt_filmic((_e3413 * 2.3f));
                                                m_tm = _e3416;
                                            }
                                        } else {
                                            let _e3417 = tm_mode;
                                            if (_e3417 == 3i) {
                                                {
                                                    let _e3420 = m_lin;
                                                    let _e3423 = tonemap_pbr_neutral((_e3420 * 2.2f));
                                                    m_tm = _e3423;
                                                }
                                            } else {
                                                {
                                                    let _e3424 = p;
                                                    let _e3430 = hable(vec3(max(_e3424.abc.w, 0.05f)));
                                                    denom_1 = max(_e3430, vec3(0.0001f));
                                                    let _e3435 = m_lin;
                                                    let _e3436 = hable(_e3435);
                                                    let _e3437 = denom_1;
                                                    m_tm = clamp((_e3436 / _e3437), vec3(0f), vec3(1f));
                                                }
                                            }
                                        }
                                    }
                                    let _e3444 = flags_1;
                                    let _e3449 = opt;
                                    if (((_e3444 & 2u) != 0u) && (_e3449.modern_p.z > 0.001f)) {
                                        {
                                            let _e3455 = opt;
                                            n_1 = max(_e3455.modern_p.y, 2f);
                                            let _e3461 = opt;
                                            if (_e3461.vig_top_rot.w > 1.5f) {
                                                let _e3466 = opt;
                                                local_22 = _e3466.vig_top_rot.w;
                                            } else {
                                                let _e3469 = n_1;
                                                local_22 = _e3469;
                                            }
                                            let _e3471 = local_22;
                                            m_2 = _e3471;
                                            let _e3473 = m_tm;
                                            m_clamped = clamp(_e3473, vec3(0f), vec3(1f));
                                            let _e3480 = flags_1;
                                            if ((_e3480 & 8u) != 0u) {
                                                {
                                                    let _e3485 = m_clamped;
                                                    m_perc = sqrt(_e3485);
                                                    let _e3488 = m_perc;
                                                    let _e3489 = n_1;
                                                    let _e3492 = m_2;
                                                    let _e3496 = m_2;
                                                    uvw_2 = ((_e3488 * ((_e3489 - 1f) / _e3492)) + vec3((0.5f / _e3496)));
                                                    let _e3501 = uvw_2;
                                                    let _e3502 = textureSample(lut3d_tex, lut3d_smp, _e3501);
                                                    lut_perc_1 = clamp(_e3502.xyz, vec3(0f), vec3(1f));
                                                    let _e3510 = m_tm;
                                                    let _e3511 = lut_perc_1;
                                                    let _e3512 = lut_perc_1;
                                                    let _e3514 = opt;
                                                    m_tm = mix(_e3510, (_e3511 * _e3512), vec3(clamp(_e3514.modern_p.z, 0f, 1f)));
                                                }
                                            } else {
                                                {
                                                    let _e3522 = m_clamped;
                                                    let _e3523 = n_1;
                                                    let _e3526 = m_2;
                                                    let _e3530 = m_2;
                                                    uvw_3 = ((_e3522 * ((_e3523 - 1f) / _e3526)) + vec3((0.5f / _e3530)));
                                                    let _e3535 = uvw_3;
                                                    let _e3536 = textureSample(lut3d_tex, lut3d_smp, _e3535);
                                                    lut_lin_1 = clamp(_e3536.xyz, vec3(0f), vec3(1f));
                                                    let _e3544 = m_tm;
                                                    let _e3545 = lut_lin_1;
                                                    let _e3546 = opt;
                                                    m_tm = mix(_e3544, _e3545, vec3(clamp(_e3546.modern_p.z, 0f, 1f)));
                                                }
                                            }
                                        }
                                    }
                                    let _e3554 = m_tm;
                                    let _e3558 = contrast;
                                    let _e3561 = bright_off;
                                    m_tm = clamp((((_e3554 - vec3(0.5f)) * _e3558) + vec3((0.5f + _e3561))), vec3(0f), vec3(1f));
                                    let _e3570 = m_tm;
                                    let _e3571 = p;
                                    ml = dot(_e3570, _e3571.desat.xyz);
                                    let _e3576 = ml;
                                    let _e3578 = m_tm;
                                    let _e3579 = p;
                                    m_tm = mix(vec3(_e3576), _e3578, vec3(_e3579.desat.w));
                                    let _e3584 = m_tm;
                                    let _e3585 = p;
                                    m_tm = clamp(((_e3584 * _e3585.balance.xyz) * vec3<f32>(0.95f, 0.97f, 0.99f)), vec3(0f), vec3(1f));
                                    let _e3601 = local_v;
                                    edge_vig = (1f - (0.14f * pow(abs(((_e3601 * 2f) - 1f)), 3f)));
                                    let _e3612 = bezel_col;
                                    let _e3613 = m_tm;
                                    let _e3614 = edge_vig;
                                    let _e3616 = glass_cov;
                                    mirror_col = mix(_e3612, (_e3613 * _e3614), vec3(_e3616));
                                }
                            }
                            let _e3619 = t_7;
                            let _e3620 = mirror_col;
                            let _e3621 = bezel_cov;
                            t_7 = mix(_e3619, _e3620, vec3(_e3621));
                        }
                    }
                }
            }
        }
    }
    let _e3624 = t_7;
    disp = sqrt(max(_e3624, vec3(0f)));
    let _e3630 = opt;
    if (abs(_e3630.display_p.x) > 0.00001f) {
        {
            let _e3636 = opt;
            g_1 = exp2((-(clamp(_e3636.display_p.x, -0.35f, 0.35f)) * 1.8f));
            let _e3648 = disp;
            let _e3649 = g_1;
            disp = clamp(pow(_e3648, vec3(_e3649)), vec3(0f), vec3(1f));
        }
    }
    let _e3657 = gl_FragCoord_1;
    let _e3659 = opt;
    let _e3666 = ign_noise((_e3657.xy + vec2((_e3659.texel_size.w * 5.588238f))));
    r0_ = f32(_e3666);
    let _e3669 = gl_FragCoord_1;
    let _e3675 = opt;
    let _e3682 = ign_noise(((_e3669.xy + vec2<f32>(17f, 59.4f)) + vec2((_e3675.texel_size.w * 5.588238f))));
    r1_1 = f32(_e3682);
    let _e3685 = r0_;
    let _e3686 = r1_1;
    tpdf = ((_e3685 - _e3686) * 0.003921569f);
    let _e3693 = disp;
    let _e3694 = tpdf;
    let _e3698 = disp;
    disp = clamp((_e3693 + (vec3(_e3694) * step(vec3(0.00001f), _e3698))), vec3(0f), vec3(1f));
    let _e3707 = disp;
    let _e3708 = opt;
    out_color = vec4<f32>(_e3707.x, _e3707.y, _e3707.z, _e3708.modern_p.w);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e107 = out_color;
    return FragmentOutput(_e107);
}
