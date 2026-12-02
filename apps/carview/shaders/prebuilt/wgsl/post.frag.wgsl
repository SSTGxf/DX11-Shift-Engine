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
    L_1 = (max(_e102, 0f) * 255.75f);
    let _e108 = p;
    ev_curve = _e108.exp_ev.x;
    let _e112 = L_1;
    let _e113 = p;
    if (_e112 <= _e113.exp_keys.x) {
        {
            let _e117 = p;
            ev_curve = _e117.exp_ev.x;
        }
    } else {
        let _e120 = L_1;
        let _e121 = p;
        if (_e120 <= _e121.exp_keys.y) {
            {
                let _e125 = L_1;
                let _e126 = p;
                let _e130 = p;
                let _e133 = p;
                t = clamp(((_e125 - _e126.exp_keys.x) / max((_e130.exp_keys.y - _e133.exp_keys.x), 0.0001f)), 0f, 1f);
                let _e144 = p;
                let _e147 = p;
                let _e150 = t;
                ev_curve = mix(_e144.exp_ev.x, _e147.exp_ev.y, _e150);
            }
        } else {
            let _e152 = L_1;
            let _e153 = p;
            if (_e152 <= _e153.exp_keys.z) {
                {
                    let _e157 = L_1;
                    let _e158 = p;
                    let _e162 = p;
                    let _e165 = p;
                    t_1 = clamp(((_e157 - _e158.exp_keys.y) / max((_e162.exp_keys.z - _e165.exp_keys.y), 0.0001f)), 0f, 1f);
                    let _e176 = p;
                    let _e179 = p;
                    let _e182 = t_1;
                    ev_curve = mix(_e176.exp_ev.y, _e179.exp_ev.z, _e182);
                }
            } else {
                let _e184 = L_1;
                let _e185 = p;
                if (_e184 <= _e185.exp_keys.w) {
                    {
                        let _e189 = L_1;
                        let _e190 = p;
                        let _e194 = p;
                        let _e197 = p;
                        t_2 = clamp(((_e189 - _e190.exp_keys.z) / max((_e194.exp_keys.w - _e197.exp_keys.z), 0.0001f)), 0f, 1f);
                        let _e208 = p;
                        let _e211 = p;
                        let _e214 = t_2;
                        ev_curve = mix(_e208.exp_ev.z, _e211.exp_ev.w, _e214);
                    }
                } else {
                    {
                        let _e216 = p;
                        ev_curve = _e216.exp_ev.w;
                    }
                }
            }
        }
    }
    let _e219 = ev_curve;
    let _e220 = p;
    ev_total = clamp((_e219 + _e220.def.w), -2f, 6f);
    let _e229 = ev_total;
    return exp2(_e229);
}

fn raw_scene(uv: vec2<f32>) -> vec3<f32> {
    var uv_1: vec2<f32>;
    var c_2: vec3<f32>;

    uv_1 = uv;
    let _e78 = uv_1;
    let _e84 = textureSample(src_tex, src_smp, clamp(_e78, vec2(0.001f), vec2(0.999f)));
    c_2 = _e84.xyz;
    let _e87 = c_2;
    return min(max(_e87, vec3(0f)), vec3(64f));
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
    var c_3: vec3<f32>;
    var lum: f32;
    var r_1: f32;
    var w: f32;
    var sum_l: f32 = 0f;
    var sum_w: f32 = 0f;
    var y: i32 = 0i;
    var x_5: i32;
    var uv_8: vec2<f32>;
    var s: vec2<f32>;
    var l_frame: f32;
    var l_prev: f32;
    var log_frame: f32;
    var log_prev: f32;
    var log_delta: f32;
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
    var r_2: f32;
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
    var kRayTaps: i32 = 20i;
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
    var local_12: f32;
    var sky_w: f32;
    var local_13: vec3<f32>;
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
    var local_14: f32;
    var local_15: f32;
    var local_16: f32;
    var local_17: f32;
    var local_18: f32;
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
    var local_19: f32;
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
    var q_2: vec2<f32>;
    var r2_1: f32;
    var vig: f32;
    var local_20: f32;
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
    var local_21: f32;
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
            let _e91 = v_uv_1;
            let _e92 = t_3;
            let _e95 = t_3;
            let _e100 = raw_scene((_e91 + vec2<f32>(-(_e92.x), -(_e95.y))));
            let _e102 = v_uv_1;
            let _e103 = t_3;
            let _e105 = t_3;
            let _e110 = raw_scene((_e102 + vec2<f32>(_e103.x, -(_e105.y))));
            let _e113 = v_uv_1;
            let _e114 = t_3;
            let _e117 = t_3;
            let _e121 = raw_scene((_e113 + vec2<f32>(-(_e114.x), _e117.y)));
            let _e124 = v_uv_1;
            let _e125 = t_3;
            let _e127 = t_3;
            let _e131 = raw_scene((_e124 + vec2<f32>(_e125.x, _e127.y)));
            c_3 = (0.25f * (((vec3<f32>(_e100) + vec3<f32>(_e110)) + vec3<f32>(_e121)) + vec3<f32>(_e131)));
            let _e136 = c_3;
            lum = dot(_e136, vec3<f32>(0.2125f, 0.7154f, 0.0721f));
            let _e143 = v_uv_1;
            r_1 = length(((_e143 - vec2<f32>(0.5f, 0.55f)) * 2f));
            let _e156 = r_1;
            w = mix(1f, 0.2f, smoothstep(0.25f, 1.15f, _e156));
            let _e160 = lum;
            let _e161 = w;
            let _e163 = w;
            out_color = vec4<f32>((_e160 * _e161), _e163, 0f, 1f);
            return;
        }
    }
    let _e167 = mode;
    if (_e167 == 4i) {
        {
            loop {
                let _e176 = y;
                if !((_e176 < 8i)) {
                    break;
                }
                {
                    x_5 = 0i;
                    loop {
                        let _e185 = x_5;
                        if !((_e185 < 8i)) {
                            break;
                        }
                        {
                            let _e192 = x_5;
                            let _e194 = y;
                            uv_8 = ((vec2<f32>(f32(_e192), f32(_e194)) + vec2(0.5f)) / vec2(8f));
                            let _e204 = uv_8;
                            let _e205 = textureSample(src_tex, src_smp, _e204);
                            s = _e205.xy;
                            let _e208 = sum_l;
                            let _e209 = s;
                            sum_l = (_e208 + _e209.x);
                            let _e212 = sum_w;
                            let _e213 = s;
                            sum_w = (_e212 + _e213.y);
                        }
                        continuing {
                            let _e189 = x_5;
                            x_5 = (_e189 + 1i);
                        }
                    }
                }
                continuing {
                    let _e180 = y;
                    y = (_e180 + 1i);
                }
            }
            let _e216 = sum_l;
            let _e217 = sum_w;
            l_frame = (_e216 / max(_e217, 0.0001f));
            let _e222 = l_frame;
            let _e223 = wgsl_isnan(_e222);
            let _e224 = l_frame;
            let _e225 = wgsl_isinf(_e224);
            if (_e223 || _e225) {
                l_frame = 0.25f;
            }
            let _e228 = l_frame;
            l_frame = clamp(_e228, 0.0001f, 64f);
            let _e234 = textureSample(aux_tex, aux_smp, vec2(0.5f));
            l_prev = _e234.x;
            let _e237 = l_prev;
            let _e238 = wgsl_isnan(_e237);
            let _e239 = l_prev;
            let _e240 = wgsl_isinf(_e239);
            let _e242 = l_prev;
            if ((_e238 || _e240) || (_e242 <= 0f)) {
                let _e246 = l_frame;
                l_prev = _e246;
            }
            let _e247 = l_prev;
            l_prev = clamp(_e247, 0.0001f, 64f);
            let _e251 = l_frame;
            log_frame = log2(_e251);
            let _e254 = l_prev;
            log_prev = log2(_e254);
            let _e257 = log_frame;
            let _e258 = log_prev;
            log_delta = (_e257 - _e258);
            let _e261 = p;
            alpha = clamp(_e261.mode.w, 0f, 1f);
            let _e268 = l_frame;
            let _e271 = log_delta;
            if ((_e268 > 0.05f) && (_e271 > 1.6f)) {
                {
                    alpha = 1f;
                }
            } else {
                let _e276 = l_prev;
                let _e279 = log_delta;
                if ((_e276 > 0.05f) && (_e279 < -2f)) {
                    {
                        alpha = 1f;
                    }
                } else {
                    let _e285 = log_delta;
                    if (_e285 > 0f) {
                        {
                            let _e288 = alpha;
                            alpha = clamp((_e288 * 2f), 0f, 1f);
                        }
                    }
                }
            }
            let _e294 = log_prev;
            let _e295 = log_frame;
            let _e296 = alpha;
            l_adapt = clamp(exp2(mix(_e294, _e295, _e296)), 0.0001f, 64f);
            let _e303 = l_adapt;
            let _e304 = l_frame;
            out_color = vec4<f32>(_e303, _e304, 0f, 1f);
            return;
        }
    }
    let _e308 = mode;
    if (_e308 == 0i) {
        {
            let _e311 = eval_auto_exposure();
            exp_scale = _e311;
            let _e313 = p;
            t_4 = _e313.mode.yz;
            let _e318 = v_uv_1;
            let _e319 = t_4;
            let _e322 = t_4;
            let _e327 = raw_scene((_e318 + vec2<f32>(-(_e319.x), -(_e322.y))));
            let _e328 = v_uv_1;
            let _e329 = t_4;
            let _e331 = t_4;
            let _e336 = raw_scene((_e328 + vec2<f32>(_e329.x, -(_e331.y))));
            let _e338 = v_uv_1;
            let _e339 = t_4;
            let _e342 = t_4;
            let _e346 = raw_scene((_e338 + vec2<f32>(-(_e339.x), _e342.y)));
            let _e348 = v_uv_1;
            let _e349 = t_4;
            let _e351 = t_4;
            let _e355 = raw_scene((_e348 + vec2<f32>(_e349.x, _e351.y)));
            let _e358 = exp_scale;
            c_4 = ((0.25f * (((_e327 + _e336) + _e346) + _e355)) * _e358);
            let _e361 = c_4;
            lum_1 = dot(_e361, vec3<f32>(0.2125f, 0.7154f, 0.0721f));
            let _e368 = p;
            cutoff = max(_e368.bloom_p.x, 0.01f);
            let _e374 = p;
            lo_g = max(_e374.bloom_p.w, 0f);
            let _e380 = p;
            hi_g = max(_e380.balance.w, 0.01f);
            let _e386 = lo_g;
            let _e387 = lum_1;
            let _e389 = hi_g;
            let _e390 = lum_1;
            let _e391 = cutoff;
            let _e394 = lo_g;
            let _e395 = cutoff;
            mapped = max((_e386 * _e387), ((_e389 * (_e390 - _e391)) + (_e394 * _e395)));
            let _e400 = c_4;
            let _e401 = mapped;
            let _e402 = lum_1;
            let _e407 = cutoff;
            bright = max(((_e400 * (_e401 / max(_e402, 0.0001f))) - vec3(_e407)), vec3(0f));
            let _e414 = bright;
            out_color = vec4<f32>(_e414.x, _e414.y, _e414.z, 1f);
            return;
        }
    }
    let _e420 = mode;
    if (_e420 == 1i) {
        {
            let _e433 = v_uv_1;
            let _e434 = textureSample(src_tex, src_smp, _e433);
            let _e438 = w_1[0];
            c_5 = (_e434.xyz * _e438);
            loop {
                let _e443 = i;
                if !((_e443 < 3i)) {
                    break;
                }
                {
                    let _e450 = c_5;
                    let _e451 = v_uv_1;
                    let _e452 = p;
                    let _e455 = i;
                    let _e457 = o[_e455];
                    let _e460 = textureSample(src_tex, src_smp, (_e451 + (_e452.mode.yz * _e457)));
                    let _e462 = i;
                    let _e464 = w_1[_e462];
                    c_5 = (_e450 + (_e460.xyz * _e464));
                    let _e467 = c_5;
                    let _e468 = v_uv_1;
                    let _e469 = p;
                    let _e472 = i;
                    let _e474 = o[_e472];
                    let _e477 = textureSample(src_tex, src_smp, (_e468 - (_e469.mode.yz * _e474)));
                    let _e479 = i;
                    let _e481 = w_1[_e479];
                    c_5 = (_e467 + (_e477.xyz * _e481));
                }
                continuing {
                    let _e447 = i;
                    i = (_e447 + 1i);
                }
            }
            let _e484 = c_5;
            out_color = vec4<f32>(_e484.x, _e484.y, _e484.z, 1f);
            return;
        }
    }
    let _e490 = mode;
    if (_e490 == 5i) {
        {
            let _e493 = v_uv_1;
            let _e494 = textureSample(src_tex, src_smp, _e493);
            let _e496 = p;
            cur = (_e494.xyz * _e496.mode.y);
            let _e501 = v_uv_1;
            let _e502 = textureSample(aux_tex, aux_smp, _e501);
            let _e504 = p;
            prev = (_e502.xyz * _e504.mode.z);
            let _e509 = cur;
            let _e510 = prev;
            let _e511 = (_e509 + _e510);
            out_color = vec4<f32>(_e511.x, _e511.y, _e511.z, 1f);
            return;
        }
    }
    let _e517 = p;
    flags_1 = u32((_e517.bloom_p.z + 0.5f));
    let _e524 = opt;
    oflags = u32((_e524.flags_near.x + 0.5f));
    let _e531 = oflags;
    rev_z_4 = ((_e531 & 16u) != 0u);
    let _e537 = eval_auto_exposure();
    exp_scale_1 = _e537;
    let _e539 = v_uv_1;
    let _e545 = textureSample(src_tex, src_smp, clamp(_e539, vec2(0.001f), vec2(0.999f)));
    scene_rgba = _e545;
    let _e547 = scene_rgba;
    scene_raw = min(max(_e547.xyz, vec3(0f)), vec3(64f));
    let _e556 = scene_rgba;
    scene_gloss = clamp(_e556.w, 0f, 1f);
    let _e562 = oflags;
    let _e567 = opt;
    let _e573 = opt;
    let _e579 = opt;
    let _e585 = opt;
    if ((((((_e562 & 11u) != 0u) || (_e567.phase_b.x > 0.001f)) || (_e573.phase_b.y > 0.5f)) || (_e579.modern_p.x > 0.001f)) || (_e585.sota_p.y > 0.001f)) {
        let _e591 = v_uv_1;
        let _e592 = rev_z_4;
        let _e593 = linear_depth_m(_e591, _e592);
        local_3 = _e593;
    } else {
        local_3 = 100f;
    }
    let _e596 = local_3;
    pix_dist = _e596;
    let _e599 = textureDimensions(depth_tex_tex, 0i);
    depth_sz = vec2<i32>(_e599);
    let _e602 = opt;
    if (_e602.phase_b.x > 0.001f) {
        {
            let _e608 = textureDimensions(ssr_tex_tex, 0i);
            ssr_sz = vec2<i32>(_e608);
            let _e612 = ssr_sz;
            let _e616 = ssr_sz;
            let _e618 = depth_sz;
            if ((_e612.x > 1i) && (_e616.x < _e618.x)) {
                {
                    let _e622 = ssr_sz;
                    lr_size = vec2<f32>(_e622);
                    let _e626 = lr_size;
                    lr_inv = (vec2(1f) / max(_e626, vec2(1f)));
                    let _e633 = v_uv_1;
                    let _e634 = lr_size;
                    lr_coord = ((_e633 * _e634) - vec2(0.5f));
                    let _e640 = lr_coord;
                    lr_base = floor(_e640);
                    let _e643 = lr_coord;
                    let _e644 = lr_base;
                    f = clamp((_e643 - _e644), vec2(0f), vec2(1f));
                    let _e667 = f;
                    let _e671 = f;
                    let _e675 = f;
                    let _e678 = f;
                    let _e683 = f;
                    let _e686 = f;
                    let _e689 = f;
                    let _e691 = f;
                    sp_w = array<f32, 4>(((1f - _e667.x) * (1f - _e671.y)), (_e675.x * (1f - _e678.y)), ((1f - _e683.x) * _e686.y), (_e689.x * _e691.y));
                    let _e696 = pix_dist;
                    z_tol = max((_e696 * 0.06f), 0.35f);
                    loop {
                        let _e714 = i_1;
                        if !((_e714 < 4i)) {
                            break;
                        }
                        {
                            let _e721 = lr_base;
                            let _e722 = i_1;
                            let _e724 = kTapOff[_e722];
                            let _e726 = lr_inv;
                            suv = clamp(((_e721 + _e724) * _e726), vec2(0.001f), vec2(0.999f));
                            let _e734 = suv;
                            let _e735 = rev_z_4;
                            let _e736 = linear_depth_m(_e734, _e735);
                            sd = _e736;
                            let _e738 = sd;
                            let _e739 = pix_dist;
                            dz = abs((_e738 - _e739));
                            let _e743 = suv;
                            let _e744 = textureSample(ssr_tex_tex, ssr_tex_smp, _e743);
                            sv = _e744;
                            let _e746 = dz;
                            let _e747 = best_dz;
                            if (_e746 < _e747) {
                                {
                                    let _e749 = dz;
                                    best_dz = _e749;
                                    let _e750 = sv;
                                    best_s = _e750;
                                }
                            }
                            let _e751 = i_1;
                            let _e753 = sp_w[_e751];
                            let _e754 = dz;
                            let _e756 = z_tol;
                            w_2 = (_e753 * exp((-(_e754) / _e756)));
                            let _e761 = acc;
                            let _e762 = sv;
                            let _e763 = w_2;
                            acc = (_e761 + (_e762 * f32(_e763)));
                            let _e767 = w_sum;
                            let _e768 = w_2;
                            w_sum = (_e767 + _e768);
                        }
                        continuing {
                            let _e718 = i_1;
                            i_1 = (_e718 + 1i);
                        }
                    }
                    let _e770 = w_sum;
                    if (_e770 > 0.0001f) {
                        let _e773 = acc;
                        let _e774 = w_sum;
                        local_4 = (_e773 / vec4(f32(_e774)));
                    } else {
                        let _e778 = best_s;
                        local_4 = _e778;
                    }
                    let _e780 = local_4;
                    ssr = _e780;
                }
            } else {
                {
                    let _e781 = v_uv_1;
                    let _e787 = textureSample(ssr_tex_tex, ssr_tex_smp, clamp(_e781, vec2(0.001f), vec2(0.999f)));
                    ssr = _e787;
                }
            }
            let _e788 = ssr;
            if (_e788.w > 0.002f) {
                {
                    let _e792 = ssr;
                    let _e794 = opt;
                    w_ssr = clamp((_e792.w * _e794.phase_b.x), 0f, 0.85f);
                    let _e802 = scene_raw;
                    let _e805 = w_ssr;
                    diff_floor = (_e802 * (1f - (0.38f * _e805)));
                    let _e810 = scene_raw;
                    let _e811 = ssr;
                    let _e813 = diff_floor;
                    let _e815 = w_ssr;
                    scene_raw = mix(_e810, max(_e811.xyz, _e813), vec3(_e815));
                }
            }
        }
    }
    let _e819 = opt;
    res_scale = clamp(((1f / max(_e819.texel_size.y, 0.00001f)) / 720f), 0.5f, 6f);
    let _e831 = opt;
    let _e834 = opt;
    aspect = clamp((_e831.texel_size.y / max(_e834.texel_size.x, 0.000001f)), 0.5f, 5f);
    let _e844 = oflags;
    let _e849 = opt;
    if (((_e844 & 2u) != 0u) && (_e849.dof.z > 0.005f)) {
        {
            let _e855 = opt;
            focal_d = max(_e855.dof.x, 2f);
            let _e861 = opt;
            focal_rng = max(_e861.dof.y, 6f);
            let _e867 = oflags;
            if ((_e867 & 128u) != 0u) {
                let _e872 = opt;
                local_5 = _e872.dof.z;
            } else {
                let _e875 = pix_dist;
                let _e876 = focal_d;
                let _e881 = focal_rng;
                let _e887 = opt;
                local_5 = (f32(clamp(((abs((_e875 - _e876)) - 4f) / _e881), 0f, 1f)) * _e887.dof.z);
            }
            let _e892 = local_5;
            coc = _e892;
            let _e894 = coc;
            if (_e894 > 0.02f) {
                {
                    let _e897 = oflags;
                    if ((_e897 & 128u) != 0u) {
                        {
                            let _e902 = opt;
                            let _e905 = coc;
                            let _e908 = res_scale;
                            rad = (_e902.texel_size.xy * ((_e905 * 5f) * _e908));
                            let _e912 = scene_raw;
                            acc_1 = _e912;
                            let _e914 = acc_1;
                            let _e915 = v_uv_1;
                            let _e921 = rad;
                            let _e929 = raw_scene(clamp((_e915 + (vec2<f32>(-0.707f, -0.707f) * _e921)), vec2(0.001f), vec2(0.999f)));
                            acc_1 = (_e914 + _e929);
                            let _e931 = acc_1;
                            let _e932 = v_uv_1;
                            let _e937 = rad;
                            let _e945 = raw_scene(clamp((_e932 + (vec2<f32>(0.707f, -0.707f) * _e937)), vec2(0.001f), vec2(0.999f)));
                            acc_1 = (_e931 + _e945);
                            let _e947 = acc_1;
                            let _e948 = v_uv_1;
                            let _e953 = rad;
                            let _e961 = raw_scene(clamp((_e948 + (vec2<f32>(-0.707f, 0.707f) * _e953)), vec2(0.001f), vec2(0.999f)));
                            acc_1 = (_e947 + _e961);
                            let _e963 = acc_1;
                            let _e964 = v_uv_1;
                            let _e968 = rad;
                            let _e976 = raw_scene(clamp((_e964 + (vec2<f32>(0.707f, 0.707f) * _e968)), vec2(0.001f), vec2(0.999f)));
                            acc_1 = (_e963 + _e976);
                            let _e978 = scene_raw;
                            let _e979 = acc_1;
                            let _e982 = coc;
                            scene_raw = mix(_e978, (_e979 * 0.2f), vec3(_e982));
                        }
                    } else {
                        {
                            let _e1017 = opt;
                            let _e1020 = coc;
                            let _e1023 = res_scale;
                            rad_1 = (_e1017.texel_size.xy * ((_e1020 * 5.5f) * _e1023));
                            let _e1027 = scene_raw;
                            acc_2 = _e1027;
                            loop {
                                let _e1033 = i_2;
                                if !((_e1033 < 8i)) {
                                    break;
                                }
                                {
                                    let _e1040 = v_uv_1;
                                    let _e1041 = i_2;
                                    let _e1043 = poisson[_e1041];
                                    let _e1044 = rad_1;
                                    suv_1 = clamp((_e1040 + (_e1043 * _e1044)), vec2(0.001f), vec2(0.999f));
                                    let _e1053 = suv_1;
                                    let _e1054 = rev_z_4;
                                    let _e1055 = linear_depth_m(_e1053, _e1054);
                                    sd_1 = _e1055;
                                    let _e1057 = sd_1;
                                    let _e1060 = pix_dist;
                                    let _e1062 = pix_dist;
                                    let _e1063 = focal_d;
                                    if (((_e1057 + 1.5f) < _e1060) && (_e1062 > _e1063)) {
                                        local_6 = 0.15f;
                                    } else {
                                        local_6 = 1f;
                                    }
                                    let _e1069 = local_6;
                                    w_3 = _e1069;
                                    let _e1071 = acc_2;
                                    let _e1072 = suv_1;
                                    let _e1073 = raw_scene(_e1072);
                                    let _e1074 = w_3;
                                    acc_2 = (_e1071 + (_e1073 * _e1074));
                                    let _e1077 = wsum;
                                    let _e1078 = w_3;
                                    wsum = (_e1077 + _e1078);
                                }
                                continuing {
                                    let _e1037 = i_2;
                                    i_2 = (_e1037 + 1i);
                                }
                            }
                            let _e1080 = scene_raw;
                            let _e1081 = acc_2;
                            let _e1082 = wsum;
                            let _e1085 = coc;
                            scene_raw = mix(_e1080, (_e1081 / vec3(_e1082)), vec3(_e1085));
                        }
                    }
                }
            }
        }
    }
    let _e1088 = oflags;
    let _e1093 = opt;
    if (((_e1088 & 1u) != 0u) && (_e1093.mblur.z > 0.005f)) {
        {
            let _e1099 = opt;
            mcguire_taps = i32((_e1099.sota_p.z + 0.5f));
            let _e1106 = mcguire_taps;
            if (_e1106 >= 7i) {
                {
                    let _e1109 = v_uv_1;
                    let _e1115 = textureSample(mblur_neighbor_tex_tex, mblur_neighbor_tex_smp, clamp(_e1109, vec2(0.001f), vec2(0.999f)));
                    vn = _e1115.xy;
                    let _e1118 = opt;
                    shutter = clamp(((_e1118.mblur.z * 0.85f) + 0.2f), 0.15f, 1.15f);
                    let _e1129 = vn;
                    let _e1130 = shutter;
                    vn = (_e1129 * _e1130);
                    let _e1133 = opt;
                    inv_texel = (vec2(1f) / max(_e1133.texel_size.xy, vec2(0.000001f)));
                    let _e1143 = res_scale;
                    max_px = (24f * _e1143);
                    let _e1146 = vn;
                    let _e1147 = inv_texel;
                    vn_px = length((_e1146 * _e1147));
                    let _e1151 = vn_px;
                    let _e1152 = max_px;
                    if (_e1151 > _e1152) {
                        {
                            let _e1154 = vn;
                            let _e1155 = max_px;
                            let _e1156 = vn_px;
                            vn = (_e1154 * (_e1155 / _e1156));
                            let _e1159 = max_px;
                            vn_px = _e1159;
                        }
                    }
                    let _e1160 = vn_px;
                    if (_e1160 > 0.6f) {
                        {
                            let _e1163 = v_uv_1;
                            let _e1164 = textureSample(motion_tex_tex, motion_tex_smp, _e1163);
                            mv_c = _e1164;
                            let _e1166 = mv_c;
                            let _e1168 = shutter;
                            vc = (_e1166.xy * _e1168);
                            let _e1171 = vc;
                            let _e1172 = inv_texel;
                            let _e1175 = max_px;
                            vc_px = min(length((_e1171 * _e1172)), _e1175);
                            let _e1179 = gl_FragCoord_1;
                            let _e1181 = ign_noise(_e1179.xy);
                            let _e1182 = opt;
                            jitter = (fract((_e1181 + (_e1182.texel_size.w * 0.618034f))) - 0.5f);
                            let _e1193 = vc_px;
                            wsum_1 = (1f / max((_e1193 * 0.5f), 0.5f));
                            let _e1200 = scene_raw;
                            acc_3 = _e1200;
                            let _e1202 = acc_3;
                            let _e1203 = wsum_1;
                            acc_3 = (_e1202 * _e1203);
                            let _e1205 = mcguire_taps;
                            n_taps = clamp(_e1205, 7i, 15i);
                            loop {
                                let _e1212 = i_3;
                                let _e1213 = n_taps;
                                if !((_e1212 < _e1213)) {
                                    break;
                                }
                                {
                                    let _e1219 = i_3;
                                    let _e1223 = jitter;
                                    let _e1225 = n_taps;
                                    t_5 = (((((f32(_e1219) + 0.5f) + _e1223) / f32(_e1225)) - 0.5f) * 2f);
                                    let _e1233 = v_uv_1;
                                    let _e1234 = vn;
                                    let _e1235 = t_5;
                                    suv_2 = clamp((_e1233 + (_e1234 * _e1235)), vec2(0.001f), vec2(0.999f));
                                    let _e1244 = suv_2;
                                    let _e1245 = textureSample(motion_tex_tex, motion_tex_smp, _e1244);
                                    mv_s = _e1245;
                                    let _e1247 = mv_s;
                                    ds = _e1247.w;
                                    let _e1250 = mv_s;
                                    let _e1252 = shutter;
                                    vs = (_e1250.xy * _e1252);
                                    let _e1255 = vs;
                                    let _e1256 = inv_texel;
                                    let _e1259 = max_px;
                                    vs_px = min(length((_e1255 * _e1256)), _e1259);
                                    let _e1262 = t_5;
                                    let _e1264 = vn_px;
                                    sample_d_px = (abs(_e1262) * _e1264);
                                    let _e1267 = ds;
                                    let _e1268 = pix_dist;
                                    let _e1269 = soft_depth_compare(_e1267, _e1268);
                                    f_1 = _e1269;
                                    let _e1271 = pix_dist;
                                    let _e1272 = ds;
                                    let _e1273 = soft_depth_compare(_e1271, _e1272);
                                    b_2 = _e1273;
                                    let _e1275 = f_1;
                                    let _e1276 = sample_d_px;
                                    let _e1277 = vs_px;
                                    let _e1278 = cone_weight(_e1276, _e1277);
                                    let _e1280 = b_2;
                                    let _e1281 = sample_d_px;
                                    let _e1282 = vc_px;
                                    let _e1283 = cone_weight(_e1281, _e1282);
                                    let _e1286 = sample_d_px;
                                    let _e1287 = vs_px;
                                    let _e1288 = cylinder_weight(_e1286, _e1287);
                                    let _e1289 = sample_d_px;
                                    let _e1290 = vc_px;
                                    let _e1291 = cylinder_weight(_e1289, _e1290);
                                    ay = (((_e1275 * _e1278) + (_e1280 * _e1283)) + ((_e1288 * _e1291) * 2f));
                                    let _e1297 = suv_2;
                                    let _e1298 = raw_scene(_e1297);
                                    s_col = _e1298;
                                    let _e1300 = acc_3;
                                    let _e1301 = s_col;
                                    let _e1302 = ay;
                                    acc_3 = (_e1300 + (_e1301 * _e1302));
                                    let _e1305 = wsum_1;
                                    let _e1306 = ay;
                                    wsum_1 = (_e1305 + _e1306);
                                }
                                continuing {
                                    let _e1216 = i_3;
                                    i_3 = (_e1216 + 1i);
                                }
                            }
                            let _e1308 = acc_3;
                            let _e1309 = wsum_1;
                            scene_raw = vec3<f32>((_e1308 / vec3(max(_e1309, 0.0001f))));
                        }
                    }
                }
            } else {
                let _e1315 = oflags;
                if ((_e1315 & 64u) != 0u) {
                    {
                        let _e1320 = opt;
                        protect_m = max(_e1320.mblur.w, 0f);
                        let _e1326 = protect_m;
                        if (_e1326 > 0.05f) {
                            let _e1329 = protect_m;
                            let _e1332 = protect_m;
                            let _e1335 = pix_dist;
                            local_7 = f32(smoothstep((_e1329 * 0.75f), (_e1332 * 1.45f), _e1335));
                        } else {
                            local_7 = 1f;
                        }
                        let _e1340 = local_7;
                        car_mask = _e1340;
                        let _e1342 = opt;
                        let _e1345 = opt;
                        let _e1348 = car_mask;
                        span = (_e1342.mblur.xy * (_e1345.mblur.z * _e1348));
                        let _e1352 = span;
                        let _e1353 = span;
                        let _e1355 = opt;
                        let _e1358 = opt;
                        if (dot(_e1352, _e1353) > (dot(_e1355.texel_size.xy, _e1358.texel_size.xy) * 0.25f)) {
                            {
                                loop {
                                    let _e1370 = k_1;
                                    if !((_e1370 < 6i)) {
                                        break;
                                    }
                                    {
                                        let _e1377 = k_1;
                                        t_6 = (((f32(_e1377) + 0.5f) / 6f) - 0.5f);
                                        let _e1386 = acc_4;
                                        let _e1387 = v_uv_1;
                                        let _e1388 = span;
                                        let _e1389 = t_6;
                                        let _e1397 = raw_scene(clamp((_e1387 - (_e1388 * _e1389)), vec2(0.001f), vec2(0.999f)));
                                        acc_4 = (_e1386 + _e1397);
                                    }
                                    continuing {
                                        let _e1374 = k_1;
                                        k_1 = (_e1374 + 1i);
                                    }
                                }
                                let _e1399 = acc_4;
                                scene_raw = (_e1399 / vec3(6f));
                            }
                        }
                    }
                } else {
                    {
                        let _e1403 = v_uv_1;
                        let _e1404 = opt;
                        to_edge = (_e1403 - _e1404.mblur.xy);
                        let _e1409 = to_edge;
                        r_2 = f32(length(_e1409));
                        let _e1413 = opt;
                        protect_m_1 = max(_e1413.mblur.w, 0f);
                        let _e1419 = protect_m_1;
                        if (_e1419 > 0.05f) {
                            let _e1422 = protect_m_1;
                            let _e1425 = protect_m_1;
                            let _e1428 = pix_dist;
                            local_8 = f32(smoothstep((_e1422 * 0.75f), (_e1425 * 1.45f), _e1428));
                        } else {
                            local_8 = 1f;
                        }
                        let _e1433 = local_8;
                        car_mask_1 = _e1433;
                        let _e1437 = r_2;
                        let _e1439 = opt;
                        let _e1443 = car_mask_1;
                        blur_w = ((smoothstep(0.1f, 0.85f, _e1437) * _e1439.mblur.z) * _e1443);
                        let _e1446 = blur_w;
                        if (_e1446 > 0.005f) {
                            {
                                let _e1449 = to_edge;
                                let _e1450 = blur_w;
                                step_uv = (_e1449 * (_e1450 * 0.032f));
                                let _e1455 = scene_raw;
                                acc_5 = (_e1455 * 0.28f);
                                loop {
                                    let _e1463 = k_2;
                                    if !((_e1463 <= 5i)) {
                                        break;
                                    }
                                    {
                                        let _e1470 = k_2;
                                        fk = (f32(_e1470) / 5f);
                                        let _e1478 = fk;
                                        wt = (0.18f * (1f - (0.55f * _e1478)));
                                        let _e1483 = acc_5;
                                        let _e1484 = v_uv_1;
                                        let _e1485 = step_uv;
                                        let _e1486 = fk;
                                        let _e1489 = raw_scene((_e1484 - (_e1485 * _e1486)));
                                        let _e1490 = wt;
                                        acc_5 = (_e1483 + (_e1489 * _e1490));
                                        let _e1493 = wsum_2;
                                        let _e1494 = wt;
                                        wsum_2 = (_e1493 + _e1494);
                                    }
                                    continuing {
                                        let _e1467 = k_2;
                                        k_2 = (_e1467 + 1i);
                                    }
                                }
                                let _e1496 = acc_5;
                                let _e1497 = wsum_2;
                                scene_raw = (_e1496 / vec3(_e1497));
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1500 = scene_raw;
    let _e1501 = exp_scale_1;
    c_lin = (_e1500 * _e1501);
    let _e1504 = opt;
    if (_e1504.modern_p.x > 0.001f) {
        {
            let _e1510 = textureDimensions(ao_tex_tex, 0i);
            ao_sz = vec2<i32>(_e1510);
            let _e1514 = ao_sz;
            let _e1518 = ao_sz;
            let _e1520 = depth_sz;
            if ((_e1514.x > 1i) && (_e1518.x < _e1520.x)) {
                {
                    let _e1524 = ao_sz;
                    lr_size_1 = vec2<f32>(_e1524);
                    let _e1528 = lr_size_1;
                    lr_inv_1 = (vec2(1f) / max(_e1528, vec2(1f)));
                    let _e1535 = v_uv_1;
                    let _e1536 = lr_size_1;
                    lr_coord_1 = ((_e1535 * _e1536) - vec2(0.5f));
                    let _e1542 = lr_coord_1;
                    lr_base_1 = floor(_e1542);
                    let _e1545 = lr_coord_1;
                    let _e1546 = lr_base_1;
                    f_2 = clamp((_e1545 - _e1546), vec2(0f), vec2(1f));
                    let _e1569 = f_2;
                    let _e1573 = f_2;
                    let _e1577 = f_2;
                    let _e1580 = f_2;
                    let _e1585 = f_2;
                    let _e1588 = f_2;
                    let _e1591 = f_2;
                    let _e1593 = f_2;
                    sp_w_1 = array<f32, 4>(((1f - _e1569.x) * (1f - _e1573.y)), (_e1577.x * (1f - _e1580.y)), ((1f - _e1585.x) * _e1588.y), (_e1591.x * _e1593.y));
                    let _e1598 = pix_dist;
                    z_tol_1 = max((_e1598 * 0.06f), 0.35f);
                    loop {
                        let _e1619 = i_4;
                        if !((_e1619 < 4i)) {
                            break;
                        }
                        {
                            let _e1626 = lr_base_1;
                            let _e1627 = i_4;
                            let _e1629 = kTapOff_1[_e1627];
                            let _e1631 = lr_inv_1;
                            suv_3 = clamp(((_e1626 + _e1629) * _e1631), vec2(0.001f), vec2(0.999f));
                            let _e1639 = suv_3;
                            let _e1640 = rev_z_4;
                            let _e1641 = linear_depth_m(_e1639, _e1640);
                            sd_2 = _e1641;
                            let _e1643 = sd_2;
                            let _e1644 = pix_dist;
                            dz_1 = abs((_e1643 - _e1644));
                            let _e1648 = suv_3;
                            let _e1649 = textureSample(ao_tex_tex, ao_tex_smp, _e1648);
                            sv_1 = _e1649;
                            let _e1651 = dz_1;
                            let _e1652 = best_dz_1;
                            if (_e1651 < _e1652) {
                                {
                                    let _e1654 = dz_1;
                                    best_dz_1 = _e1654;
                                    let _e1655 = sv_1;
                                    best_a = _e1655;
                                }
                            }
                            let _e1656 = i_4;
                            let _e1658 = sp_w_1[_e1656];
                            let _e1659 = dz_1;
                            let _e1661 = z_tol_1;
                            w_4 = (_e1658 * exp((-(_e1659) / _e1661)));
                            let _e1666 = acc_6;
                            let _e1667 = sv_1;
                            let _e1668 = w_4;
                            acc_6 = (_e1666 + (_e1667 * f32(_e1668)));
                            let _e1672 = w_sum_1;
                            let _e1673 = w_4;
                            w_sum_1 = (_e1672 + _e1673);
                        }
                        continuing {
                            let _e1623 = i_4;
                            i_4 = (_e1623 + 1i);
                        }
                    }
                    let _e1675 = w_sum_1;
                    if (_e1675 > 0.0001f) {
                        let _e1678 = acc_6;
                        let _e1679 = w_sum_1;
                        local_9 = (_e1678 / vec4(f32(_e1679)));
                    } else {
                        let _e1683 = best_a;
                        local_9 = _e1683;
                    }
                    let _e1685 = local_9;
                    gtao = _e1685;
                }
            } else {
                {
                    let _e1686 = v_uv_1;
                    let _e1692 = textureSample(ao_tex_tex, ao_tex_smp, clamp(_e1686, vec2(0.001f), vec2(0.999f)));
                    gtao = _e1692;
                }
            }
            let _e1693 = gtao;
            ao_vis = clamp(_e1693.x, 0f, 1f);
            let _e1699 = c_lin;
            let _e1700 = c_lin;
            albedo_est = clamp((_e1699 / (_e1700 + vec3(0.45f))), vec3(0.02f), vec3(0.92f));
            let _e1711 = ao_vis;
            let _e1712 = albedo_est;
            let _e1713 = gtao_multi_bounce(_e1711, _e1712);
            ao_mb = _e1713;
            let _e1715 = gtao;
            bn_raw = ((vec3<f32>(_e1715.yzw) * 2f) - vec3(1f));
            let _e1724 = bn_raw;
            bn_len = length(_e1724);
            let _e1727 = bn_len;
            if (_e1727 > 0.0001f) {
                let _e1730 = bn_raw;
                let _e1731 = bn_len;
                local_10 = vec3<f32>((_e1730 / vec3(_e1731)));
            } else {
                local_10 = vec3<f32>(0f, 0f, 1f);
            }
            let _e1740 = local_10;
            bent_n = _e1740;
            let _e1742 = bent_n;
            bn_open = clamp(((_e1742.z * 0.5f) + 0.5f), 0.25f, 1f);
            let _e1753 = bn_open;
            let _e1755 = ao_vis;
            let _e1757 = opt;
            bn_mod = mix(1f, mix(_e1753, 1f, _e1755), (clamp(_e1757.sota_p.w, 0f, 1f) * 0.35f));
            let _e1767 = c_lin;
            lum_lin = dot(_e1767, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1778 = lum_lin;
            direct_fade = (1f - (0.65f * smoothstep(0.25f, 1.15f, _e1778)));
            let _e1785 = scene_gloss;
            let _e1789 = lum_lin;
            spec_keep = (1f - ((0.35f * _e1785) * smoothstep(0.2f, 0.85f, _e1789)));
            let _e1796 = lum_lin;
            emissive_keep = (1f / (1f + (max((_e1796 - 1.2f), 0f) * 1.6f)));
            let _e1806 = opt;
            let _e1812 = direct_fade;
            let _e1814 = spec_keep;
            let _e1816 = emissive_keep;
            ao_amt = (((clamp(_e1806.modern_p.x, 0f, 1f) * _e1812) * _e1814) * _e1816);
            let _e1819 = c_lin;
            let _e1822 = ao_mb;
            let _e1823 = bn_mod;
            let _e1825 = ao_amt;
            c_lin = (_e1819 * mix(vec3(1f), (_e1822 * _e1823), vec3(_e1825)));
        }
    }
    let _e1829 = opt;
    if (_e1829.sota_p.y > 0.001f) {
        {
            let _e1834 = opt;
            sstep = (_e1834.texel_size.xy * 1.5f);
            let _e1840 = v_uv_1;
            let _e1846 = textureSample(sscs_tex_tex, sscs_tex_smp, clamp(_e1840, vec2(0.001f), vec2(0.999f)));
            sscs_c = _e1846.x;
            let _e1849 = sscs_c;
            sscs_acc = (_e1849 * 2f);
            let _e1855 = pix_dist;
            z_tol_s = max((_e1855 * 0.06f), 0.35f);
            loop {
                let _e1879 = i_5;
                if !((_e1879 < 4i)) {
                    break;
                }
                {
                    let _e1886 = v_uv_1;
                    let _e1887 = i_5;
                    let _e1889 = soffs[_e1887];
                    let _e1890 = sstep;
                    suv_4 = clamp((_e1886 + (_e1889 * _e1890)), vec2(0.001f), vec2(0.999f));
                    let _e1899 = suv_4;
                    let _e1900 = rev_z_4;
                    let _e1901 = linear_depth_m(_e1899, _e1900);
                    sd_3 = _e1901;
                    let _e1903 = sd_3;
                    let _e1904 = pix_dist;
                    let _e1908 = z_tol_s;
                    w_5 = f32(exp((-(abs((_e1903 - _e1904))) / _e1908)));
                    let _e1913 = sscs_acc;
                    let _e1914 = suv_4;
                    let _e1915 = textureSample(sscs_tex_tex, sscs_tex_smp, _e1914);
                    let _e1917 = w_5;
                    sscs_acc = (_e1913 + (_e1915.x * _e1917));
                    let _e1920 = sscs_w;
                    let _e1921 = w_5;
                    sscs_w = (_e1920 + _e1921);
                }
                continuing {
                    let _e1883 = i_5;
                    i_5 = (_e1883 + 1i);
                }
            }
            let _e1923 = sscs_acc;
            let _e1924 = sscs_w;
            sscs = clamp((_e1923 / _e1924), 0f, 1f);
            let _e1930 = c_lin;
            lum_lin_1 = dot(_e1930, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1941 = lum_lin_1;
            shadow_floor = mix(0.65f, 0f, smoothstep(0.04f, 0.22f, _e1941));
            let _e1945 = sscs;
            let _e1946 = shadow_floor;
            sscs_eff = max(_e1945, _e1946);
            let _e1951 = lum_lin_1;
            emissive_keep_1 = (1f / (1f + (max((_e1951 - 1.4f), 0f) * 1.2f)));
            let _e1961 = c_lin;
            let _e1963 = sscs_eff;
            let _e1964 = opt;
            let _e1970 = emissive_keep_1;
            c_lin = (_e1961 * mix(1f, _e1963, (clamp(_e1964.sota_p.y, 0f, 1f) * _e1970)));
        }
    }
    let _e1974 = opt;
    if (_e1974.phase_b.y > 0.5f) {
        {
            let _e1979 = opt;
            let _e1982 = opt;
            vstep = max(_e1979.phase_b.zw, (_e1982.texel_size.xy * 2f));
            let _e2020 = pix_dist;
            z_tol_2 = max((_e2020 * 0.06f), 0.35f);
            loop {
                let _e2028 = i_6;
                if !((_e2028 < 4i)) {
                    break;
                }
                {
                    let _e2035 = v_uv_1;
                    let _e2036 = i_6;
                    let _e2038 = boffs[_e2036];
                    let _e2039 = vstep;
                    suv_5 = clamp((_e2035 + (_e2038 * _e2039)), vec2(0.001f), vec2(0.999f));
                    let _e2048 = suv_5;
                    let _e2049 = rev_z_4;
                    let _e2050 = linear_depth_m(_e2048, _e2049);
                    sd_4 = _e2050;
                    let _e2052 = sd_4;
                    let _e2053 = pix_dist;
                    dz_2 = abs((_e2052 - _e2053));
                    let _e2057 = suv_5;
                    let _e2058 = textureSample(vol_tex_tex, vol_tex_smp, _e2057);
                    sv_2 = _e2058;
                    let _e2060 = dz_2;
                    let _e2061 = best_dz_2;
                    if (_e2060 < _e2061) {
                        {
                            let _e2063 = dz_2;
                            best_dz_2 = _e2063;
                            let _e2064 = sv_2;
                            best_v = _e2064;
                        }
                    }
                    let _e2065 = dz_2;
                    let _e2067 = z_tol_2;
                    w_6 = exp((-(_e2065) / _e2067));
                    let _e2071 = vol_acc;
                    let _e2072 = sv_2;
                    let _e2073 = w_6;
                    vol_acc = (_e2071 + (_e2072 * f32(_e2073)));
                    let _e2077 = w_sum_2;
                    let _e2078 = w_6;
                    w_sum_2 = (_e2077 + _e2078);
                }
                continuing {
                    let _e2032 = i_6;
                    i_6 = (_e2032 + 1i);
                }
            }
            let _e2080 = w_sum_2;
            if (_e2080 > 0.0001f) {
                let _e2083 = vol_acc;
                let _e2084 = w_sum_2;
                local_11 = (_e2083 / vec4(f32(_e2084)));
            } else {
                let _e2088 = best_v;
                local_11 = _e2088;
            }
            let _e2090 = local_11;
            vol_s = _e2090;
            let _e2092 = c_lin;
            let _e2093 = vol_s;
            let _e2099 = vol_s;
            let _e2104 = exp_scale_1;
            c_lin = ((_e2092 * clamp(_e2093.w, 0.55f, 1f)) + (max(_e2099.xyz, vec3(0f)) * _e2104));
        }
    } else {
        let _e2107 = oflags;
        let _e2112 = opt;
        let _e2118 = opt;
        if ((((_e2107 & 4u) != 0u) && (_e2112.sun.z > 0.01f)) && (_e2118.sun.w > 0.005f)) {
            {
                let _e2124 = opt;
                sun_uv = _e2124.sun.xy;
                let _e2128 = v_uv_1;
                let _e2129 = sun_uv;
                let _e2131 = aspect;
                sun_dist = length(((_e2128 - _e2129) * vec2<f32>(_e2131, 1f)));
                let _e2137 = sun_dist;
                let _e2145 = sun_dist;
                radial_falloff = (exp((-(_e2137) * 2.15f)) * (1f - smoothstep(0.65f, 1.35f, _e2145)));
                let _e2150 = radial_falloff;
                let _e2151 = opt;
                let _e2155 = opt;
                ray_weight = (((_e2150 * _e2151.sun.z) * _e2155.sun.w) * 0.9f);
                let _e2162 = ray_weight;
                if (_e2162 > 0.003f) {
                    {
                        let _e2167 = sun_uv;
                        let _e2168 = v_uv_1;
                        to_sun = ((_e2167 - _e2168) * 0.5f);
                        let _e2173 = to_sun;
                        ray_len = length(_e2173);
                        let _e2176 = ray_len;
                        if (_e2176 > 0.42f) {
                            let _e2179 = to_sun;
                            let _e2181 = ray_len;
                            to_sun = (_e2179 * (0.42f / _e2181));
                        }
                        let _e2184 = to_sun;
                        let _e2186 = kRayTaps;
                        delta = (_e2184 * (1f / f32(_e2186)));
                        let _e2191 = gl_FragCoord_1;
                        let _e2193 = ign_noise(_e2191.xy);
                        let _e2194 = opt;
                        sub = fract((_e2193 + (_e2194.texel_size.w * 0.618034f)));
                        let _e2202 = v_uv_1;
                        let _e2203 = delta;
                        let _e2204 = sub;
                        sample_uv = (_e2202 + (_e2203 * _e2204));
                        let _e2208 = flags_1;
                        use_bloom_aux = ((_e2208 & 1u) != 0u);
                        loop {
                            let _e2223 = i_7;
                            let _e2224 = kRayTaps;
                            if !((_e2223 < _e2224)) {
                                break;
                            }
                            {
                                let _e2230 = sample_uv;
                                let _e2234 = sample_uv;
                                let _e2239 = sample_uv;
                                let _e2244 = sample_uv;
                                if ((((_e2230.x < 0.001f) || (_e2234.x > 0.999f)) || (_e2239.y < 0.001f)) || (_e2244.y > 0.999f)) {
                                    break;
                                }
                                let _e2249 = sample_uv;
                                let _e2250 = textureSample(depth_tex_tex, depth_tex_smp, _e2249);
                                sz = _e2250.x;
                                let _e2253 = rev_z_4;
                                if _e2253 {
                                    let _e2257 = sz;
                                    local_12 = (1f - smoothstep(0.00004f, 0.00035f, _e2257));
                                } else {
                                    let _e2262 = sz;
                                    local_12 = smoothstep(0.99965f, 0.99996f, _e2262);
                                }
                                let _e2265 = local_12;
                                sky_w = _e2265;
                                let _e2267 = sky_w;
                                if (_e2267 > 0.005f) {
                                    {
                                        let _e2270 = use_bloom_aux;
                                        if _e2270 {
                                            let _e2271 = sample_uv;
                                            let _e2272 = textureSample(aux_tex, aux_smp, _e2271);
                                            local_13 = _e2272.xyz;
                                        } else {
                                            let _e2274 = sample_uv;
                                            let _e2275 = raw_scene(_e2274);
                                            local_13 = _e2275;
                                        }
                                        let _e2277 = local_13;
                                        sky_s = _e2277;
                                        let _e2279 = sky_s;
                                        s_lum = clamp(dot(_e2279, vec3<f32>(0.2125f, 0.7154f, 0.0721f)), 0f, 2f);
                                        let _e2289 = illum;
                                        let _e2290 = opt;
                                        let _e2295 = s_lum;
                                        let _e2299 = sky_w;
                                        let _e2300 = decay;
                                        illum = (_e2289 + ((_e2290.sun_color.xyz * (0.45f + (0.55f * _e2295))) * (_e2299 * _e2300)));
                                    }
                                }
                                let _e2304 = w_norm;
                                let _e2305 = decay;
                                w_norm = (_e2304 + _e2305);
                                let _e2307 = decay;
                                decay = (_e2307 * 0.92f);
                                let _e2310 = sample_uv;
                                let _e2311 = delta;
                                sample_uv = (_e2310 + _e2311);
                            }
                            continuing {
                                let _e2227 = i_7;
                                i_7 = (_e2227 + 1i);
                            }
                        }
                        let _e2313 = illum;
                        let _e2314 = w_norm;
                        illum = (_e2313 / vec3(max(_e2314, 1f)));
                        let _e2319 = c_lin;
                        let _e2320 = illum;
                        let _e2321 = ray_weight;
                        c_lin = (_e2319 + (_e2320 * _e2321));
                    }
                }
            }
        }
    }
    let _e2324 = oflags;
    let _e2329 = opt;
    let _e2335 = opt;
    if ((((_e2324 & 8u) != 0u) && (_e2329.sun.z > 0.01f)) && (_e2335.sun_color.w > 0.005f)) {
        {
            let _e2341 = opt;
            sun_uv_1 = _e2341.sun.xy;
            let _e2345 = sun_uv_1;
            let _e2350 = sun_uv_1;
            let _e2355 = sun_uv_1;
            let _e2361 = sun_uv_1;
            if ((((_e2345.x > -0.15f) && (_e2350.x < 1.15f)) && (_e2355.y > -0.15f)) && (_e2361.y < 1.15f)) {
                {
                    let _e2366 = aspect;
                    asp = vec2<f32>(_e2366, 1f);
                    let _e2370 = v_uv_1;
                    let _e2371 = sun_uv_1;
                    let _e2373 = asp;
                    d_sun = ((_e2370 - _e2371) * _e2373);
                    let _e2376 = d_sun;
                    r_sun = length(_e2376);
                    let _e2381 = sun_uv_1;
                    axis = (vec2(0.5f) - _e2381);
                    let _e2384 = v_uv_1;
                    let _e2387 = axis;
                    let _e2392 = asp;
                    g_dist0_ = length(((_e2384 - (vec2(0.5f) + (_e2387 * 0.45f))) * _e2392));
                    let _e2396 = v_uv_1;
                    let _e2399 = axis;
                    let _e2404 = asp;
                    g_dist1_ = length(((_e2396 - (vec2(0.5f) + (_e2399 * 0.92f))) * _e2404));
                    let _e2408 = v_uv_1;
                    let _e2411 = axis;
                    let _e2416 = asp;
                    g_dist2_ = length(((_e2408 - (vec2(0.5f) + (_e2411 * 1.48f))) * _e2416));
                    let _e2420 = r_sun;
                    let _e2423 = g_dist0_;
                    let _e2424 = g_dist1_;
                    let _e2425 = g_dist2_;
                    if ((_e2420 < 0.75f) || (min(_e2423, min(_e2424, _e2425)) < 0.085f)) {
                        {
                            let _e2433 = opt;
                            let _e2437 = res_scale;
                            o_1 = (_e2433.texel_size.xy * (5f * _e2437));
                            let _e2441 = unocc;
                            let _e2442 = sun_uv_1;
                            let _e2448 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e2442, vec2(0.002f), vec2(0.998f)));
                            let _e2450 = rev_z_4;
                            let _e2451 = is_sky_depth(_e2448.x, _e2450);
                            if _e2451 {
                                local_14 = 0.4f;
                            } else {
                                local_14 = 0f;
                            }
                            let _e2455 = local_14;
                            unocc = (_e2441 + _e2455);
                            let _e2457 = unocc;
                            let _e2458 = sun_uv_1;
                            let _e2459 = o_1;
                            let _e2469 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2458 + vec2<f32>(_e2459.x, 0f)), vec2(0.002f), vec2(0.998f)));
                            let _e2471 = rev_z_4;
                            let _e2472 = is_sky_depth(_e2469.x, _e2471);
                            if _e2472 {
                                local_15 = 0.15f;
                            } else {
                                local_15 = 0f;
                            }
                            let _e2476 = local_15;
                            unocc = (_e2457 + _e2476);
                            let _e2478 = unocc;
                            let _e2479 = sun_uv_1;
                            let _e2480 = o_1;
                            let _e2490 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2479 - vec2<f32>(_e2480.x, 0f)), vec2(0.002f), vec2(0.998f)));
                            let _e2492 = rev_z_4;
                            let _e2493 = is_sky_depth(_e2490.x, _e2492);
                            if _e2493 {
                                local_16 = 0.15f;
                            } else {
                                local_16 = 0f;
                            }
                            let _e2497 = local_16;
                            unocc = (_e2478 + _e2497);
                            let _e2499 = unocc;
                            let _e2500 = sun_uv_1;
                            let _e2502 = o_1;
                            let _e2511 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2500 + vec2<f32>(0f, _e2502.y)), vec2(0.002f), vec2(0.998f)));
                            let _e2513 = rev_z_4;
                            let _e2514 = is_sky_depth(_e2511.x, _e2513);
                            if _e2514 {
                                local_17 = 0.15f;
                            } else {
                                local_17 = 0f;
                            }
                            let _e2518 = local_17;
                            unocc = (_e2499 + _e2518);
                            let _e2520 = unocc;
                            let _e2521 = sun_uv_1;
                            let _e2523 = o_1;
                            let _e2532 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2521 - vec2<f32>(0f, _e2523.y)), vec2(0.002f), vec2(0.998f)));
                            let _e2534 = rev_z_4;
                            let _e2535 = is_sky_depth(_e2532.x, _e2534);
                            if _e2535 {
                                local_18 = 0.15f;
                            } else {
                                local_18 = 0f;
                            }
                            let _e2539 = local_18;
                            unocc = (_e2520 + _e2539);
                            let _e2543 = unocc;
                            let _e2545 = opt;
                            let _e2549 = opt;
                            flare_vis = ((smoothstep(0.35f, 0.9f, _e2543) * _e2545.sun.z) * _e2549.sun_color.w);
                            let _e2554 = flare_vis;
                            if (_e2554 > 0.005f) {
                                {
                                    let _e2557 = r_sun;
                                    let _e2564 = r_sun;
                                    halo = ((exp((-(_e2557) * 4.2f)) * 0.34f) + (exp((-(_e2564) * 11f)) * 0.24f));
                                    let _e2573 = d_sun;
                                    let _e2580 = d_sun;
                                    streak = ((exp((-(abs(_e2573.y)) * 72f)) * exp((-(abs(_e2580.x)) * 2.8f))) * 0.26f);
                                    let _e2591 = opt;
                                    let _e2594 = halo;
                                    let _e2595 = streak;
                                    flare = (_e2591.sun_color.xyz * (_e2594 + _e2595));
                                    let _e2601 = pix_dist;
                                    fg_atten = smoothstep(2.5f, 9.5f, _e2601);
                                    let _e2604 = fg_atten;
                                    if (_e2604 > 0.01f) {
                                        {
                                            let _e2612 = g_dist0_;
                                            let _e2613 = g_dist1_;
                                            let _e2614 = g_dist2_;
                                            g_d = array<f32, 3>(_e2612, _e2613, _e2614);
                                            loop {
                                                let _e2633 = i_8;
                                                if !((_e2633 < 3i)) {
                                                    break;
                                                }
                                                {
                                                    let _e2640 = i_8;
                                                    let _e2642 = g_d[_e2640];
                                                    gd = _e2642;
                                                    let _e2644 = i_8;
                                                    let _e2646 = g_rad[_e2644];
                                                    w_r = (_e2646 * 0.2f);
                                                    let _e2650 = gd;
                                                    let _e2651 = i_8;
                                                    let _e2653 = g_rad[_e2651];
                                                    let _e2657 = w_r;
                                                    ring_r = exp(-(pow(((_e2650 - (_e2653 * 0.96f)) / _e2657), 2f)));
                                                    let _e2664 = gd;
                                                    let _e2665 = i_8;
                                                    let _e2667 = g_rad[_e2665];
                                                    let _e2669 = w_r;
                                                    ring_g = exp(-(pow(((_e2664 - _e2667) / _e2669), 2f)));
                                                    let _e2676 = gd;
                                                    let _e2677 = i_8;
                                                    let _e2679 = g_rad[_e2677];
                                                    let _e2683 = w_r;
                                                    ring_b = exp(-(pow(((_e2676 - (_e2679 * 1.04f)) / _e2683), 2f)));
                                                    let _e2690 = flare;
                                                    let _e2691 = i_8;
                                                    let _e2693 = g_col[_e2691];
                                                    let _e2694 = ring_r;
                                                    let _e2695 = ring_g;
                                                    let _e2696 = ring_b;
                                                    let _e2700 = fg_atten;
                                                    flare = (_e2690 + ((_e2693 * vec3<f32>(_e2694, _e2695, _e2696)) * (0.045f * _e2700)));
                                                }
                                                continuing {
                                                    let _e2637 = i_8;
                                                    i_8 = (_e2637 + 1i);
                                                }
                                            }
                                            let _e2704 = v_uv_1;
                                            let _e2705 = procedural_lens_dirt(_e2704);
                                            let _e2706 = r_sun;
                                            let _e2714 = fg_atten;
                                            dirt = (((_e2705 * exp((-(_e2706) * 2.4f))) * 0.045f) * _e2714);
                                            let _e2717 = flare;
                                            let _e2718 = opt;
                                            let _e2721 = dirt;
                                            flare = (_e2717 + (_e2718.sun_color.xyz * _e2721));
                                        }
                                    }
                                    let _e2724 = c_lin;
                                    let _e2725 = flare;
                                    let _e2726 = flare_vis;
                                    c_lin = (_e2724 + (_e2725 * _e2726));
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    let _e2729 = flags_1;
    if ((_e2729 & 1u) != 0u) {
        {
            let _e2734 = v_uv_1;
            let _e2740 = textureSample(aux_tex, aux_smp, clamp(_e2734, vec2(0.001f), vec2(0.999f)));
            bloom_rgb = _e2740.xyz;
            let _e2743 = bloom_rgb;
            let _e2746 = bloom_rgb;
            let _e2747 = wgsl_isnan_1(_e2746);
            bloom_rgb = select(_e2743, vec3(0f), _e2747);
            let _e2749 = bloom_rgb;
            let _e2752 = bloom_rgb;
            let _e2753 = wgsl_isinf_1(_e2752);
            bloom_rgb = select(_e2749, vec3(0f), _e2753);
            let _e2755 = bloom_rgb;
            bloom_rgb = clamp(_e2755, vec3(0f), vec3(8f));
            let _e2761 = c_lin;
            let _e2762 = bloom_rgb;
            let _e2763 = p;
            c_lin = (_e2761 + (_e2762 * _e2763.bloom_p.y));
        }
    }
    let _e2768 = opt;
    tm_mode = i32((_e2768.sota_p.x + 0.5f));
    let _e2776 = tm_mode;
    if (_e2776 == 1i) {
        {
            let _e2779 = c_lin;
            let _e2782 = tonemap_agx((_e2779 * 2.5f));
            t_7 = _e2782;
        }
    } else {
        let _e2783 = tm_mode;
        if (_e2783 == 2i) {
            {
                let _e2786 = c_lin;
                let _e2789 = tonemap_gt_filmic((_e2786 * 2.3f));
                t_7 = _e2789;
            }
        } else {
            let _e2790 = tm_mode;
            if (_e2790 == 3i) {
                {
                    let _e2793 = c_lin;
                    let _e2796 = tonemap_pbr_neutral((_e2793 * 2.2f));
                    t_7 = _e2796;
                }
            } else {
                {
                    let _e2797 = p;
                    let _e2803 = hable(vec3(max(_e2797.abc.w, 0.05f)));
                    denom = max(_e2803, vec3(0.0001f));
                    let _e2808 = c_lin;
                    let _e2809 = hable(_e2808);
                    let _e2810 = denom;
                    t_7 = clamp((_e2809 / _e2810), vec3(0f), vec3(1f));
                }
            }
        }
    }
    let _e2817 = flags_1;
    let _e2822 = opt;
    if (((_e2817 & 2u) != 0u) && (_e2822.modern_p.z > 0.001f)) {
        {
            let _e2828 = opt;
            n = max(_e2828.modern_p.y, 2f);
            let _e2834 = opt;
            if (_e2834.vig_top_rot.w > 1.5f) {
                let _e2839 = opt;
                local_19 = _e2839.vig_top_rot.w;
            } else {
                let _e2842 = n;
                local_19 = _e2842;
            }
            let _e2844 = local_19;
            m_1 = _e2844;
            let _e2846 = t_7;
            c_clamped = clamp(_e2846, vec3(0f), vec3(1f));
            let _e2853 = flags_1;
            if ((_e2853 & 8u) != 0u) {
                {
                    let _e2858 = c_clamped;
                    t_perc = sqrt(_e2858);
                    let _e2861 = t_perc;
                    let _e2862 = n;
                    let _e2865 = m_1;
                    let _e2869 = m_1;
                    uvw = ((_e2861 * ((_e2862 - 1f) / _e2865)) + vec3((0.5f / _e2869)));
                    let _e2874 = uvw;
                    let _e2875 = textureSample(lut3d_tex, lut3d_smp, _e2874);
                    lut_perc = clamp(_e2875.xyz, vec3(0f), vec3(1f));
                    let _e2883 = t_7;
                    let _e2884 = lut_perc;
                    let _e2885 = lut_perc;
                    let _e2887 = opt;
                    t_7 = mix(_e2883, (_e2884 * _e2885), vec3(clamp(_e2887.modern_p.z, 0f, 1f)));
                }
            } else {
                {
                    let _e2895 = c_clamped;
                    let _e2896 = n;
                    let _e2899 = m_1;
                    let _e2903 = m_1;
                    uvw_1 = ((_e2895 * ((_e2896 - 1f) / _e2899)) + vec3((0.5f / _e2903)));
                    let _e2908 = uvw_1;
                    let _e2909 = textureSample(lut3d_tex, lut3d_smp, _e2908);
                    lut_lin = clamp(_e2909.xyz, vec3(0f), vec3(1f));
                    let _e2917 = t_7;
                    let _e2918 = lut_lin;
                    let _e2919 = opt;
                    t_7 = mix(_e2917, _e2918, vec3(clamp(_e2919.modern_p.z, 0f, 1f)));
                }
            }
        }
    }
    let _e2927 = p;
    vig_scale = clamp(_e2927.mode.w, 0f, 1f);
    let _e2934 = oflags;
    let _e2939 = vig_scale;
    if (((_e2934 & 32u) != 0u) && (_e2939 > 0.001f)) {
        {
            let _e2943 = t_7;
            s_1 = sqrt(max(_e2943, vec3(0f)));
            let _e2949 = opt;
            if (_e2949.vig_top_col.w > 0.001f) {
                {
                    let _e2954 = v_uv_1;
                    let _e2955 = opt;
                    let _e2957 = opt;
                    let _e2961 = eval_rotated_vignette(_e2954, _e2955.vig_top_geom, _e2957.vig_top_rot, -1f);
                    m_top = _e2961;
                    let _e2963 = m_top;
                    let _e2964 = opt;
                    let _e2968 = vig_scale;
                    a_top = clamp(((_e2963 * _e2964.vig_top_col.w) * _e2968), 0f, 1f);
                    let _e2974 = s_1;
                    let _e2978 = opt;
                    target_top = clamp(((_e2974 - vec3(1f)) + _e2978.vig_top_col.xyz), vec3(0f), vec3(1f));
                    let _e2988 = s_1;
                    let _e2989 = target_top;
                    let _e2990 = a_top;
                    s_1 = mix(_e2988, _e2989, vec3(_e2990));
                }
            }
            let _e2993 = opt;
            if (_e2993.vig_bot_col.w > 0.001f) {
                {
                    let _e2998 = v_uv_1;
                    let _e2999 = opt;
                    let _e3001 = opt;
                    let _e3004 = eval_rotated_vignette(_e2998, _e2999.vig_bot_geom, _e3001.vig_bot_rot, 1f);
                    m_bot = _e3004;
                    let _e3006 = m_bot;
                    let _e3007 = opt;
                    let _e3011 = vig_scale;
                    a_bot = clamp(((_e3006 * _e3007.vig_bot_col.w) * _e3011), 0f, 1f);
                    let _e3017 = s_1;
                    let _e3021 = opt;
                    target_bot = clamp(((_e3017 - vec3(1f)) + _e3021.vig_bot_col.xyz), vec3(0f), vec3(1f));
                    let _e3031 = s_1;
                    let _e3032 = target_bot;
                    let _e3033 = a_bot;
                    s_1 = mix(_e3031, _e3032, vec3(_e3033));
                }
            }
            let _e3036 = s_1;
            let _e3037 = s_1;
            t_7 = (_e3036 * _e3037);
        }
    } else {
        let _e3039 = vig_scale;
        if (_e3039 > 0.001f) {
            {
                let _e3042 = v_uv_1;
                q_2 = ((_e3042 - vec2(0.5f)) * 2f);
                let _e3049 = q_2;
                let _e3050 = q_2;
                r2_1 = dot(_e3049, _e3050);
                let _e3055 = vig_scale;
                let _e3057 = r2_1;
                vig = clamp((1f - ((0.14f * _e3055) * pow((_e3057 * 0.5f), 1.6f))), 0.72f, 1f);
                let _e3068 = t_7;
                let _e3069 = vig;
                t_7 = (_e3068 * _e3069);
            }
        }
    }
    let _e3071 = opt;
    if (_e3071.flags_near.z > 0.01f) {
        let _e3076 = opt;
        local_20 = _e3076.flags_near.z;
    } else {
        local_20 = 1f;
    }
    let _e3081 = local_20;
    contrast = _e3081;
    let _e3083 = opt;
    bright_off = _e3083.flags_near.w;
    let _e3087 = t_7;
    let _e3091 = contrast;
    let _e3094 = bright_off;
    t_7 = clamp((((_e3087 - vec3(0.5f)) * _e3091) + vec3((0.5f + _e3094))), vec3(0f), vec3(1f));
    let _e3103 = t_7;
    let _e3104 = p;
    l_1 = dot(_e3103, _e3104.desat.xyz);
    let _e3109 = l_1;
    let _e3111 = t_7;
    let _e3112 = p;
    t_7 = mix(vec3(_e3109), _e3111, vec3(_e3112.desat.w));
    let _e3117 = opt;
    if (_e3117.dof.w > 0.001f) {
        {
            let _e3122 = t_7;
            let _e3128 = t_7;
            let _e3134 = t_7;
            sep = clamp(vec3<f32>(dot(_e3122, vec3<f32>(0.393f, 0.769f, 0.189f)), dot(_e3128, vec3<f32>(0.349f, 0.686f, 0.168f)), dot(_e3134, vec3<f32>(0.272f, 0.534f, 0.131f))), vec3(0f), vec3(1f));
            let _e3147 = t_7;
            let _e3148 = sep;
            let _e3149 = opt;
            t_7 = mix(_e3147, _e3148, vec3(clamp(_e3149.dof.w, 0f, 1f)));
        }
    }
    let _e3157 = t_7;
    let _e3158 = p;
    t_7 = clamp((_e3157 * _e3158.balance.xyz), vec3(0f), vec3(1f));
    let _e3167 = opt;
    vm_alpha = clamp(_e3167.vig_bot_rot.w, 0f, 1f);
    let _e3174 = vm_alpha;
    if (_e3174 > 0.01f) {
        {
            let _e3179 = half_h;
            let _e3181 = aspect;
            half_w_1 = min((_e3179 * (3.6f / _e3181)), 0.24f);
            let _e3191 = v_uv_1;
            let _e3192 = m_center;
            let _e3194 = aspect;
            p_m = ((_e3191 - _e3192) * vec2<f32>(_e3194, 1f));
            let _e3199 = half_w_1;
            let _e3200 = aspect;
            let _e3202 = half_h;
            b_in = vec2<f32>((_e3199 * _e3200), _e3202);
            let _e3209 = p_m;
            let _e3211 = b_in;
            let _e3212 = r_in;
            q_in = (abs(_e3209) - (_e3211 - vec2(_e3212)));
            let _e3217 = q_in;
            let _e3222 = q_in;
            let _e3224 = q_in;
            let _e3230 = r_in;
            sd_in = ((length(max(_e3217, vec2(0f))) + min(max(_e3222.x, _e3224.y), 0f)) - _e3230);
            let _e3233 = sd_in;
            let _e3234 = bezel_w;
            sd_out = (_e3233 - _e3234);
            let _e3237 = sd_out;
            if (_e3237 < 0.02f) {
                {
                    let _e3240 = opt;
                    aa = max((_e3240.texel_size.y * 1.35f), 0.0008f);
                    let _e3251 = sd_out;
                    let _e3258 = vm_alpha;
                    shadow_a = (((1f - smoothstep(0f, 0.018f, max(_e3251, 0f))) * 0.45f) * _e3258);
                    let _e3261 = t_7;
                    let _e3263 = shadow_a;
                    t_7 = (_e3261 * (1f - _e3263));
                    let _e3267 = aa;
                    let _e3269 = aa;
                    let _e3270 = sd_out;
                    let _e3273 = vm_alpha;
                    bezel_cov = ((1f - smoothstep(-(_e3267), _e3269, _e3270)) * _e3273);
                    let _e3276 = bezel_cov;
                    if (_e3276 > 0.001f) {
                        {
                            let _e3280 = half_h;
                            let _e3282 = bezel_w;
                            let _e3284 = half_h;
                            let _e3285 = bezel_w;
                            let _e3287 = p_m;
                            top_sheen = ((1f - smoothstep((-(_e3280) - _e3282), (_e3284 + _e3285), _e3287.y)) * 0.025f);
                            let _e3297 = sd_in;
                            rim_hi = ((1f - smoothstep(0f, 0.0022f, abs(_e3297))) * 0.16f);
                            let _e3308 = top_sheen;
                            let _e3309 = rim_hi;
                            bezel_col = (vec3<f32>(0.026f, 0.03f, 0.038f) + vec3((_e3308 + _e3309)));
                            let _e3315 = aa;
                            let _e3317 = aa;
                            let _e3318 = sd_in;
                            glass_cov = (1f - smoothstep(-(_e3315), _e3317, _e3318));
                            let _e3322 = bezel_col;
                            mirror_col = _e3322;
                            let _e3324 = glass_cov;
                            if (_e3324 > 0.001f) {
                                {
                                    let _e3327 = v_uv_1;
                                    let _e3329 = m_center;
                                    let _e3331 = half_w_1;
                                    let _e3335 = half_w_1;
                                    local_u = clamp(((_e3327.x - (_e3329.x - _e3331)) / max((2f * _e3335), 0.0001f)), 0f, 1f);
                                    let _e3344 = v_uv_1;
                                    let _e3346 = m_center;
                                    let _e3348 = half_h;
                                    let _e3352 = half_h;
                                    local_v = clamp(((_e3344.y - (_e3346.y - _e3348)) / max((2f * _e3352), 0.0001f)), 0f, 1f);
                                    let _e3363 = local_u;
                                    let _e3367 = local_v;
                                    muv = vec2<f32>(mix(0.662f, 0.338f, _e3363), mix(0.02f, 0.98f, _e3367));
                                    let _e3371 = muv;
                                    let _e3372 = textureSample(virtual_mirror_tex_tex, virtual_mirror_tex_smp, _e3371);
                                    m_raw = _e3372.xyz;
                                    let _e3375 = m_raw;
                                    let _e3378 = m_raw;
                                    let _e3379 = wgsl_isnan_1(_e3378);
                                    m_raw = select(_e3375, vec3(0f), _e3379);
                                    let _e3381 = m_raw;
                                    let _e3384 = m_raw;
                                    let _e3385 = wgsl_isinf_1(_e3384);
                                    m_raw = select(_e3381, vec3(0f), _e3385);
                                    let _e3387 = m_raw;
                                    let _e3394 = exp_scale_1;
                                    m_lin = (min(max(_e3387, vec3(0f)), vec3(64f)) * _e3394);
                                    let _e3398 = tm_mode;
                                    if (_e3398 == 1i) {
                                        {
                                            let _e3401 = m_lin;
                                            let _e3404 = tonemap_agx((_e3401 * 2.5f));
                                            m_tm = _e3404;
                                        }
                                    } else {
                                        let _e3405 = tm_mode;
                                        if (_e3405 == 2i) {
                                            {
                                                let _e3408 = m_lin;
                                                let _e3411 = tonemap_gt_filmic((_e3408 * 2.3f));
                                                m_tm = _e3411;
                                            }
                                        } else {
                                            let _e3412 = tm_mode;
                                            if (_e3412 == 3i) {
                                                {
                                                    let _e3415 = m_lin;
                                                    let _e3418 = tonemap_pbr_neutral((_e3415 * 2.2f));
                                                    m_tm = _e3418;
                                                }
                                            } else {
                                                {
                                                    let _e3419 = p;
                                                    let _e3425 = hable(vec3(max(_e3419.abc.w, 0.05f)));
                                                    denom_1 = max(_e3425, vec3(0.0001f));
                                                    let _e3430 = m_lin;
                                                    let _e3431 = hable(_e3430);
                                                    let _e3432 = denom_1;
                                                    m_tm = clamp((_e3431 / _e3432), vec3(0f), vec3(1f));
                                                }
                                            }
                                        }
                                    }
                                    let _e3439 = flags_1;
                                    let _e3444 = opt;
                                    if (((_e3439 & 2u) != 0u) && (_e3444.modern_p.z > 0.001f)) {
                                        {
                                            let _e3450 = opt;
                                            n_1 = max(_e3450.modern_p.y, 2f);
                                            let _e3456 = opt;
                                            if (_e3456.vig_top_rot.w > 1.5f) {
                                                let _e3461 = opt;
                                                local_21 = _e3461.vig_top_rot.w;
                                            } else {
                                                let _e3464 = n_1;
                                                local_21 = _e3464;
                                            }
                                            let _e3466 = local_21;
                                            m_2 = _e3466;
                                            let _e3468 = m_tm;
                                            m_clamped = clamp(_e3468, vec3(0f), vec3(1f));
                                            let _e3475 = flags_1;
                                            if ((_e3475 & 8u) != 0u) {
                                                {
                                                    let _e3480 = m_clamped;
                                                    m_perc = sqrt(_e3480);
                                                    let _e3483 = m_perc;
                                                    let _e3484 = n_1;
                                                    let _e3487 = m_2;
                                                    let _e3491 = m_2;
                                                    uvw_2 = ((_e3483 * ((_e3484 - 1f) / _e3487)) + vec3((0.5f / _e3491)));
                                                    let _e3496 = uvw_2;
                                                    let _e3497 = textureSample(lut3d_tex, lut3d_smp, _e3496);
                                                    lut_perc_1 = clamp(_e3497.xyz, vec3(0f), vec3(1f));
                                                    let _e3505 = m_tm;
                                                    let _e3506 = lut_perc_1;
                                                    let _e3507 = lut_perc_1;
                                                    let _e3509 = opt;
                                                    m_tm = mix(_e3505, (_e3506 * _e3507), vec3(clamp(_e3509.modern_p.z, 0f, 1f)));
                                                }
                                            } else {
                                                {
                                                    let _e3517 = m_clamped;
                                                    let _e3518 = n_1;
                                                    let _e3521 = m_2;
                                                    let _e3525 = m_2;
                                                    uvw_3 = ((_e3517 * ((_e3518 - 1f) / _e3521)) + vec3((0.5f / _e3525)));
                                                    let _e3530 = uvw_3;
                                                    let _e3531 = textureSample(lut3d_tex, lut3d_smp, _e3530);
                                                    lut_lin_1 = clamp(_e3531.xyz, vec3(0f), vec3(1f));
                                                    let _e3539 = m_tm;
                                                    let _e3540 = lut_lin_1;
                                                    let _e3541 = opt;
                                                    m_tm = mix(_e3539, _e3540, vec3(clamp(_e3541.modern_p.z, 0f, 1f)));
                                                }
                                            }
                                        }
                                    }
                                    let _e3549 = m_tm;
                                    let _e3553 = contrast;
                                    let _e3556 = bright_off;
                                    m_tm = clamp((((_e3549 - vec3(0.5f)) * _e3553) + vec3((0.5f + _e3556))), vec3(0f), vec3(1f));
                                    let _e3565 = m_tm;
                                    let _e3566 = p;
                                    ml = dot(_e3565, _e3566.desat.xyz);
                                    let _e3571 = ml;
                                    let _e3573 = m_tm;
                                    let _e3574 = p;
                                    m_tm = mix(vec3(_e3571), _e3573, vec3(_e3574.desat.w));
                                    let _e3579 = m_tm;
                                    let _e3580 = p;
                                    m_tm = clamp(((_e3579 * _e3580.balance.xyz) * vec3<f32>(0.95f, 0.97f, 0.99f)), vec3(0f), vec3(1f));
                                    let _e3596 = local_v;
                                    edge_vig = (1f - (0.14f * pow(abs(((_e3596 * 2f) - 1f)), 3f)));
                                    let _e3607 = bezel_col;
                                    let _e3608 = m_tm;
                                    let _e3609 = edge_vig;
                                    let _e3611 = glass_cov;
                                    mirror_col = mix(_e3607, (_e3608 * _e3609), vec3(_e3611));
                                }
                            }
                            let _e3614 = t_7;
                            let _e3615 = mirror_col;
                            let _e3616 = bezel_cov;
                            t_7 = mix(_e3614, _e3615, vec3(_e3616));
                        }
                    }
                }
            }
        }
    }
    let _e3619 = t_7;
    disp = sqrt(max(_e3619, vec3(0f)));
    let _e3625 = opt;
    if (abs(_e3625.display_p.x) > 0.00001f) {
        {
            let _e3631 = opt;
            g_1 = exp2((-(clamp(_e3631.display_p.x, -0.35f, 0.35f)) * 1.8f));
            let _e3643 = disp;
            let _e3644 = g_1;
            disp = clamp(pow(_e3643, vec3(_e3644)), vec3(0f), vec3(1f));
        }
    }
    let _e3652 = gl_FragCoord_1;
    let _e3654 = opt;
    let _e3661 = ign_noise((_e3652.xy + vec2((_e3654.texel_size.w * 5.588238f))));
    r0_ = f32(_e3661);
    let _e3664 = gl_FragCoord_1;
    let _e3670 = opt;
    let _e3677 = ign_noise(((_e3664.xy + vec2<f32>(17f, 59.4f)) + vec2((_e3670.texel_size.w * 5.588238f))));
    r1_1 = f32(_e3677);
    let _e3680 = r0_;
    let _e3681 = r1_1;
    tpdf = ((_e3680 - _e3681) * 0.003921569f);
    let _e3688 = disp;
    let _e3689 = tpdf;
    let _e3693 = disp;
    disp = clamp((_e3688 + (vec3(_e3689) * step(vec3(0.00001f), _e3693))), vec3(0f), vec3(1f));
    let _e3702 = disp;
    let _e3703 = opt;
    out_color = vec4<f32>(_e3702.x, _e3702.y, _e3702.z, _e3703.modern_p.w);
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
