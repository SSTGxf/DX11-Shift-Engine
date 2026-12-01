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
    var scene_raw: vec3<f32>;
    var ssr: vec4<f32>;
    var w_ssr: f32;
    var diff_floor: vec3<f32>;
    var local_3: f32;
    var pix_dist: f32;
    var res_scale: f32;
    var aspect: f32;
    var focal_d: f32;
    var focal_rng: f32;
    var local_4: f32;
    var coc: f32;
    var rad: vec2<f32>;
    var acc: vec3<f32>;
    var poisson: array<vec2<f32>, 8> = array<vec2<f32>, 8>(vec2<f32>(-0.707f, -0.707f), vec2<f32>(0.707f, -0.707f), vec2<f32>(-0.707f, 0.707f), vec2<f32>(0.707f, 0.707f), vec2<f32>(1f, 0f), vec2<f32>(-1f, 0f), vec2<f32>(0f, 1f), vec2<f32>(0f, -1f));
    var rad_1: vec2<f32>;
    var acc_1: vec3<f32>;
    var wsum: f32 = 1f;
    var i_1: i32 = 0i;
    var suv: vec2<f32>;
    var sd: f32;
    var local_5: f32;
    var w_2: f32;
    var mcguire_taps: i32;
    var vn: vec2<f32>;
    var shutter: f32;
    var texel: vec2<f32>;
    var max_uv: f32;
    var vn_len: f32;
    var mv_c: vec4<f32>;
    var vc: vec2<f32>;
    var vc_len: f32;
    var jitter: f32;
    var wsum_1: f32;
    var acc_2: vec3<f32>;
    var n_taps: i32;
    var i_2: i32 = 0i;
    var t_5: f32;
    var suv_1: vec2<f32>;
    var mv_s: vec4<f32>;
    var ds: f32;
    var vs: vec2<f32>;
    var vs_len: f32;
    var sample_d: f32;
    var f: f32;
    var b_2: f32;
    var ay: f32;
    var s_col: vec3<f32>;
    var protect_m: f32;
    var local_6: f32;
    var car_mask: f32;
    var span: vec2<f32>;
    var acc_3: vec3<f32> = vec3(0f);
    var k_1: i32 = 0i;
    var t_6: f32;
    var to_edge: vec2<f32>;
    var r_2: f32;
    var protect_m_1: f32;
    var local_7: f32;
    var car_mask_1: f32;
    var blur_w: f32;
    var step_uv: vec2<f32>;
    var acc_4: vec3<f32>;
    var wsum_2: f32 = 0.28f;
    var k_2: i32 = 1i;
    var fk: f32;
    var wt: f32;
    var c_lin: vec3<f32>;
    var gtao: vec4<f32>;
    var ao_vis: f32;
    var albedo_est: vec3<f32>;
    var ao_mb: vec3<f32>;
    var bent_n: vec3<f32>;
    var bn_open: f32;
    var bn_mod: f32;
    var lum_lin: f32;
    var emissive_keep: f32;
    var ao_amt: f32;
    var sstep: vec2<f32>;
    var sscs_c: f32;
    var sscs_acc: f32;
    var sscs_w: f32 = 2f;
    var z_tol_s: f32;
    var soffs: array<vec2<f32>, 4> = array<vec2<f32>, 4>(vec2<f32>(-1f, 0f), vec2<f32>(1f, 0f), vec2<f32>(0f, -1f), vec2<f32>(0f, 1f));
    var i_3: i32 = 0i;
    var suv_2: vec2<f32>;
    var sd_1: f32;
    var w_3: f32;
    var sscs: f32;
    var lum_lin_1: f32;
    var emissive_keep_1: f32;
    var vstep: vec2<f32>;
    var boffs: array<vec2<f32>, 4> = array<vec2<f32>, 4>(vec2<f32>(-0.5f, -0.5f), vec2<f32>(0.5f, -0.5f), vec2<f32>(-0.5f, 0.5f), vec2<f32>(0.5f, 0.5f));
    var vol_acc: vec4<f32> = vec4(0f);
    var w_sum: f32 = 0f;
    var z_tol: f32;
    var i_4: i32 = 0i;
    var suv_3: vec2<f32>;
    var sd_2: f32;
    var w_4: f32;
    var local_8: vec4<f32>;
    var vol_s: vec4<f32>;
    var sun_uv: vec2<f32>;
    var sun_dist: f32;
    var radial_falloff: f32;
    var ray_weight: f32;
    var to_sun: vec2<f32>;
    var ray_len: f32;
    var delta: vec2<f32>;
    var bp: vec2<i32>;
    var bi: i32;
    var bayer16_: array<f32, 16> = array<f32, 16>(0.03125f, 0.53125f, 0.15625f, 0.65625f, 0.78125f, 0.28125f, 0.90625f, 0.40625f, 0.21875f, 0.71875f, 0.09375f, 0.59375f, 0.96875f, 0.46875f, 0.84375f, 0.34375f);
    var sub: f32;
    var sample_uv: vec2<f32>;
    var illum: vec3<f32> = vec3(0f);
    var decay: f32 = 1f;
    var w_norm: f32 = 0f;
    var i_5: i32 = 0i;
    var sz: f32;
    var local_9: f32;
    var sky_w: f32;
    var b_sky: vec3<f32>;
    var b_lum: f32;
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
    var local_10: f32;
    var local_11: f32;
    var local_12: f32;
    var local_13: f32;
    var local_14: f32;
    var flare_vis: f32;
    var halo: f32;
    var streak: f32;
    var flare: vec3<f32>;
    var fg_atten: f32;
    var g_rad: array<f32, 3> = array<f32, 3>(0.032f, 0.048f, 0.026f);
    var g_d: array<f32, 3>;
    var g_col: array<vec3<f32>, 3> = array<vec3<f32>, 3>(vec3<f32>(1f, 0.78f, 0.52f), vec3<f32>(0.62f, 0.88f, 1f), vec3<f32>(1f, 0.66f, 0.82f));
    var i_6: i32 = 0i;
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
    var local_15: f32;
    var m_1: f32;
    var t_perc: vec3<f32>;
    var uvw: vec3<f32>;
    var lut_perc: vec3<f32>;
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
    var local_16: f32;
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
    var m_lin: vec3<f32>;
    var m_tm: vec3<f32>;
    var denom_1: vec3<f32>;
    var n_1: f32;
    var local_17: f32;
    var m_2: f32;
    var m_perc: vec3<f32>;
    var uvw_1: vec3<f32>;
    var lut_perc_1: vec3<f32>;
    var ml: f32;
    var edge_vig: f32;
    var disp: vec3<f32>;
    var g_1: f32;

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
            let _e101 = v_uv_1;
            let _e102 = t_3;
            let _e104 = t_3;
            let _e109 = raw_scene((_e101 + vec2<f32>(_e102.x, -(_e104.y))));
            let _e111 = v_uv_1;
            let _e112 = t_3;
            let _e115 = t_3;
            let _e119 = raw_scene((_e111 + vec2<f32>(-(_e112.x), _e115.y)));
            let _e121 = v_uv_1;
            let _e122 = t_3;
            let _e124 = t_3;
            let _e128 = raw_scene((_e121 + vec2<f32>(_e122.x, _e124.y)));
            c_3 = (0.25f * (((_e100 + _e109) + _e119) + _e128));
            let _e132 = c_3;
            lum = dot(_e132, vec3<f32>(0.2125f, 0.7154f, 0.0721f));
            let _e139 = v_uv_1;
            r_1 = length(((_e139 - vec2<f32>(0.5f, 0.55f)) * 2f));
            let _e152 = r_1;
            w = mix(1f, 0.2f, smoothstep(0.25f, 1.15f, _e152));
            let _e156 = lum;
            let _e157 = w;
            let _e159 = w;
            out_color = vec4<f32>((_e156 * _e157), _e159, 0f, 1f);
            return;
        }
    }
    let _e163 = mode;
    if (_e163 == 4i) {
        {
            loop {
                let _e172 = y;
                if !((_e172 < 8i)) {
                    break;
                }
                {
                    x_5 = 0i;
                    loop {
                        let _e181 = x_5;
                        if !((_e181 < 8i)) {
                            break;
                        }
                        {
                            let _e188 = x_5;
                            let _e190 = y;
                            uv_8 = ((vec2<f32>(f32(_e188), f32(_e190)) + vec2(0.5f)) / vec2(8f));
                            let _e200 = uv_8;
                            let _e201 = textureSample(src_tex, src_smp, _e200);
                            s = _e201.xy;
                            let _e204 = sum_l;
                            let _e205 = s;
                            sum_l = (_e204 + _e205.x);
                            let _e208 = sum_w;
                            let _e209 = s;
                            sum_w = (_e208 + _e209.y);
                        }
                        continuing {
                            let _e185 = x_5;
                            x_5 = (_e185 + 1i);
                        }
                    }
                }
                continuing {
                    let _e176 = y;
                    y = (_e176 + 1i);
                }
            }
            let _e212 = sum_l;
            let _e213 = sum_w;
            l_frame = (_e212 / max(_e213, 0.0001f));
            let _e218 = l_frame;
            let _e219 = wgsl_isnan(_e218);
            let _e220 = l_frame;
            let _e221 = wgsl_isinf(_e220);
            if (_e219 || _e221) {
                l_frame = 0.25f;
            }
            let _e224 = l_frame;
            l_frame = clamp(_e224, 0.0001f, 64f);
            let _e230 = textureSample(aux_tex, aux_smp, vec2(0.5f));
            l_prev = _e230.x;
            let _e233 = l_prev;
            let _e234 = wgsl_isnan(_e233);
            let _e235 = l_prev;
            let _e236 = wgsl_isinf(_e235);
            let _e238 = l_prev;
            if ((_e234 || _e236) || (_e238 <= 0f)) {
                let _e242 = l_frame;
                l_prev = _e242;
            }
            let _e243 = p;
            alpha = clamp(_e243.mode.w, 0f, 1f);
            let _e250 = l_frame;
            let _e253 = l_frame;
            let _e254 = l_prev;
            if ((_e250 > 0.05f) && (_e253 > (_e254 * 3f))) {
                alpha = 1f;
            }
            let _e260 = l_prev;
            let _e261 = l_frame;
            let _e262 = alpha;
            l_adapt = clamp(mix(_e260, _e261, _e262), 0.0001f, 64f);
            let _e268 = l_adapt;
            let _e269 = l_frame;
            out_color = vec4<f32>(_e268, _e269, 0f, 1f);
            return;
        }
    }
    let _e273 = mode;
    if (_e273 == 0i) {
        {
            let _e276 = eval_auto_exposure();
            exp_scale = _e276;
            let _e278 = p;
            t_4 = _e278.mode.yz;
            let _e283 = v_uv_1;
            let _e284 = t_4;
            let _e287 = t_4;
            let _e292 = raw_scene((_e283 + vec2<f32>(-(_e284.x), -(_e287.y))));
            let _e293 = v_uv_1;
            let _e294 = t_4;
            let _e296 = t_4;
            let _e301 = raw_scene((_e293 + vec2<f32>(_e294.x, -(_e296.y))));
            let _e303 = v_uv_1;
            let _e304 = t_4;
            let _e307 = t_4;
            let _e311 = raw_scene((_e303 + vec2<f32>(-(_e304.x), _e307.y)));
            let _e313 = v_uv_1;
            let _e314 = t_4;
            let _e316 = t_4;
            let _e320 = raw_scene((_e313 + vec2<f32>(_e314.x, _e316.y)));
            let _e323 = exp_scale;
            c_4 = ((0.25f * (((_e292 + _e301) + _e311) + _e320)) * _e323);
            let _e326 = c_4;
            lum_1 = dot(_e326, vec3<f32>(0.2125f, 0.7154f, 0.0721f));
            let _e333 = p;
            cutoff = max(_e333.bloom_p.x, 0.01f);
            let _e339 = p;
            lo_g = max(_e339.bloom_p.w, 0f);
            let _e345 = p;
            hi_g = max(_e345.balance.w, 0.01f);
            let _e351 = lo_g;
            let _e352 = lum_1;
            let _e354 = hi_g;
            let _e355 = lum_1;
            let _e356 = cutoff;
            let _e359 = lo_g;
            let _e360 = cutoff;
            mapped = max((_e351 * _e352), ((_e354 * (_e355 - _e356)) + (_e359 * _e360)));
            let _e365 = c_4;
            let _e366 = mapped;
            let _e367 = lum_1;
            let _e372 = cutoff;
            bright = max(((_e365 * (_e366 / max(_e367, 0.0001f))) - vec3(_e372)), vec3(0f));
            let _e379 = bright;
            out_color = vec4<f32>(_e379.x, _e379.y, _e379.z, 1f);
            return;
        }
    }
    let _e385 = mode;
    if (_e385 == 1i) {
        {
            let _e398 = v_uv_1;
            let _e399 = textureSample(src_tex, src_smp, _e398);
            let _e403 = w_1[0];
            c_5 = (_e399.xyz * _e403);
            loop {
                let _e408 = i;
                if !((_e408 < 3i)) {
                    break;
                }
                {
                    let _e415 = c_5;
                    let _e416 = v_uv_1;
                    let _e417 = p;
                    let _e420 = i;
                    let _e422 = o[_e420];
                    let _e425 = textureSample(src_tex, src_smp, (_e416 + (_e417.mode.yz * _e422)));
                    let _e427 = i;
                    let _e429 = w_1[_e427];
                    c_5 = (_e415 + (_e425.xyz * _e429));
                    let _e432 = c_5;
                    let _e433 = v_uv_1;
                    let _e434 = p;
                    let _e437 = i;
                    let _e439 = o[_e437];
                    let _e442 = textureSample(src_tex, src_smp, (_e433 - (_e434.mode.yz * _e439)));
                    let _e444 = i;
                    let _e446 = w_1[_e444];
                    c_5 = (_e432 + (_e442.xyz * _e446));
                }
                continuing {
                    let _e412 = i;
                    i = (_e412 + 1i);
                }
            }
            let _e449 = c_5;
            out_color = vec4<f32>(_e449.x, _e449.y, _e449.z, 1f);
            return;
        }
    }
    let _e455 = mode;
    if (_e455 == 5i) {
        {
            let _e458 = v_uv_1;
            let _e459 = textureSample(src_tex, src_smp, _e458);
            let _e461 = p;
            cur = (_e459.xyz * _e461.mode.y);
            let _e466 = v_uv_1;
            let _e467 = textureSample(aux_tex, aux_smp, _e466);
            let _e469 = p;
            prev = (_e467.xyz * _e469.mode.z);
            let _e474 = cur;
            let _e475 = prev;
            let _e476 = (_e474 + _e475);
            out_color = vec4<f32>(_e476.x, _e476.y, _e476.z, 1f);
            return;
        }
    }
    let _e482 = p;
    flags_1 = u32((_e482.bloom_p.z + 0.5f));
    let _e489 = opt;
    oflags = u32((_e489.flags_near.x + 0.5f));
    let _e496 = oflags;
    rev_z_4 = ((_e496 & 16u) != 0u);
    let _e502 = eval_auto_exposure();
    exp_scale_1 = _e502;
    let _e504 = v_uv_1;
    let _e505 = raw_scene(_e504);
    scene_raw = _e505;
    let _e507 = opt;
    if (_e507.phase_b.x > 0.001f) {
        {
            let _e512 = v_uv_1;
            let _e518 = textureSample(ssr_tex_tex, ssr_tex_smp, clamp(_e512, vec2(0.001f), vec2(0.999f)));
            ssr = _e518;
            let _e520 = ssr;
            if (_e520.w > 0.002f) {
                {
                    let _e524 = ssr;
                    let _e526 = opt;
                    w_ssr = clamp((_e524.w * _e526.phase_b.x), 0f, 0.85f);
                    let _e534 = scene_raw;
                    let _e537 = w_ssr;
                    diff_floor = (_e534 * (1f - (0.38f * _e537)));
                    let _e542 = scene_raw;
                    let _e543 = ssr;
                    let _e545 = diff_floor;
                    let _e547 = w_ssr;
                    scene_raw = mix(_e542, max(_e543.xyz, _e545), vec3(_e547));
                }
            }
        }
    }
    let _e550 = oflags;
    let _e555 = opt;
    let _e561 = opt;
    if ((((_e550 & 11u) != 0u) || (_e555.phase_b.y > 0.5f)) || (_e561.sota_p.y > 0.001f)) {
        let _e567 = v_uv_1;
        let _e568 = rev_z_4;
        let _e569 = linear_depth_m(_e567, _e568);
        local_3 = _e569;
    } else {
        local_3 = 100f;
    }
    let _e572 = local_3;
    pix_dist = _e572;
    let _e575 = opt;
    res_scale = clamp(((1f / max(_e575.texel_size.y, 0.00001f)) / 720f), 0.5f, 6f);
    let _e587 = opt;
    let _e590 = opt;
    aspect = clamp((_e587.texel_size.y / max(_e590.texel_size.x, 0.000001f)), 0.5f, 5f);
    let _e600 = oflags;
    let _e605 = opt;
    if (((_e600 & 2u) != 0u) && (_e605.dof.z > 0.005f)) {
        {
            let _e611 = opt;
            focal_d = max(_e611.dof.x, 2f);
            let _e617 = opt;
            focal_rng = max(_e617.dof.y, 6f);
            let _e623 = oflags;
            if ((_e623 & 128u) != 0u) {
                let _e628 = opt;
                local_4 = _e628.dof.z;
            } else {
                let _e631 = pix_dist;
                let _e632 = focal_d;
                let _e637 = focal_rng;
                let _e643 = opt;
                local_4 = (f32(clamp(((abs((_e631 - _e632)) - 4f) / _e637), 0f, 1f)) * _e643.dof.z);
            }
            let _e648 = local_4;
            coc = _e648;
            let _e650 = coc;
            if (_e650 > 0.02f) {
                {
                    let _e653 = oflags;
                    if ((_e653 & 128u) != 0u) {
                        {
                            let _e658 = opt;
                            let _e661 = coc;
                            let _e664 = res_scale;
                            rad = (_e658.texel_size.xy * ((_e661 * 5f) * _e664));
                            let _e668 = scene_raw;
                            acc = _e668;
                            let _e670 = acc;
                            let _e671 = v_uv_1;
                            let _e677 = rad;
                            let _e685 = raw_scene(clamp((_e671 + (vec2<f32>(-0.707f, -0.707f) * _e677)), vec2(0.001f), vec2(0.999f)));
                            acc = (_e670 + _e685);
                            let _e687 = acc;
                            let _e688 = v_uv_1;
                            let _e693 = rad;
                            let _e701 = raw_scene(clamp((_e688 + (vec2<f32>(0.707f, -0.707f) * _e693)), vec2(0.001f), vec2(0.999f)));
                            acc = (_e687 + _e701);
                            let _e703 = acc;
                            let _e704 = v_uv_1;
                            let _e709 = rad;
                            let _e717 = raw_scene(clamp((_e704 + (vec2<f32>(-0.707f, 0.707f) * _e709)), vec2(0.001f), vec2(0.999f)));
                            acc = (_e703 + _e717);
                            let _e719 = acc;
                            let _e720 = v_uv_1;
                            let _e724 = rad;
                            let _e732 = raw_scene(clamp((_e720 + (vec2<f32>(0.707f, 0.707f) * _e724)), vec2(0.001f), vec2(0.999f)));
                            acc = (_e719 + _e732);
                            let _e734 = scene_raw;
                            let _e735 = acc;
                            let _e738 = coc;
                            scene_raw = mix(_e734, (_e735 * 0.2f), vec3(_e738));
                        }
                    } else {
                        {
                            let _e773 = opt;
                            let _e776 = coc;
                            let _e779 = res_scale;
                            rad_1 = (_e773.texel_size.xy * ((_e776 * 5.5f) * _e779));
                            let _e783 = scene_raw;
                            acc_1 = _e783;
                            loop {
                                let _e789 = i_1;
                                if !((_e789 < 8i)) {
                                    break;
                                }
                                {
                                    let _e796 = v_uv_1;
                                    let _e797 = i_1;
                                    let _e799 = poisson[_e797];
                                    let _e800 = rad_1;
                                    suv = clamp((_e796 + (_e799 * _e800)), vec2(0.001f), vec2(0.999f));
                                    let _e809 = suv;
                                    let _e810 = rev_z_4;
                                    let _e811 = linear_depth_m(_e809, _e810);
                                    sd = _e811;
                                    let _e813 = sd;
                                    let _e816 = pix_dist;
                                    let _e818 = pix_dist;
                                    let _e819 = focal_d;
                                    if (((_e813 + 1.5f) < _e816) && (_e818 > _e819)) {
                                        local_5 = 0.15f;
                                    } else {
                                        local_5 = 1f;
                                    }
                                    let _e825 = local_5;
                                    w_2 = _e825;
                                    let _e827 = acc_1;
                                    let _e828 = suv;
                                    let _e829 = raw_scene(_e828);
                                    let _e830 = w_2;
                                    acc_1 = (_e827 + (_e829 * _e830));
                                    let _e833 = wsum;
                                    let _e834 = w_2;
                                    wsum = (_e833 + _e834);
                                }
                                continuing {
                                    let _e793 = i_1;
                                    i_1 = (_e793 + 1i);
                                }
                            }
                            let _e836 = scene_raw;
                            let _e837 = acc_1;
                            let _e838 = wsum;
                            let _e841 = coc;
                            scene_raw = mix(_e836, (_e837 / vec3(_e838)), vec3(_e841));
                        }
                    }
                }
            }
        }
    }
    let _e844 = oflags;
    let _e849 = opt;
    if (((_e844 & 1u) != 0u) && (_e849.mblur.z > 0.005f)) {
        {
            let _e855 = opt;
            mcguire_taps = i32((_e855.sota_p.z + 0.5f));
            let _e862 = mcguire_taps;
            if (_e862 >= 7i) {
                {
                    let _e865 = v_uv_1;
                    let _e871 = textureSample(mblur_neighbor_tex_tex, mblur_neighbor_tex_smp, clamp(_e865, vec2(0.001f), vec2(0.999f)));
                    vn = _e871.xy;
                    let _e874 = opt;
                    shutter = clamp(((_e874.mblur.z * 0.85f) + 0.2f), 0.15f, 1.15f);
                    let _e885 = vn;
                    let _e886 = shutter;
                    vn = (_e885 * _e886);
                    let _e888 = opt;
                    texel = _e888.texel_size.xy;
                    let _e892 = texel;
                    let _e895 = res_scale;
                    max_uv = (length(_e892) * (24f * _e895));
                    let _e899 = vn;
                    vn_len = length(_e899);
                    let _e902 = vn_len;
                    let _e903 = max_uv;
                    if (_e902 > _e903) {
                        {
                            let _e905 = vn;
                            let _e906 = max_uv;
                            let _e907 = vn_len;
                            vn = (_e905 * (_e906 / _e907));
                            let _e910 = max_uv;
                            vn_len = _e910;
                        }
                    }
                    let _e911 = vn_len;
                    let _e912 = texel;
                    if (_e911 > (length(_e912) * 0.6f)) {
                        {
                            let _e917 = v_uv_1;
                            let _e918 = textureSample(motion_tex_tex, motion_tex_smp, _e917);
                            mv_c = _e918;
                            let _e920 = mv_c;
                            let _e922 = shutter;
                            vc = (_e920.xy * _e922);
                            let _e925 = vc;
                            vc_len = length(_e925);
                            let _e929 = gl_FragCoord_1;
                            let _e931 = ign_noise(_e929.xy);
                            let _e932 = opt;
                            jitter = (fract((_e931 + (_e932.texel_size.w * 0.618034f))) - 0.5f);
                            let _e943 = vc_len;
                            let _e944 = texel;
                            wsum_1 = (1f / max(_e943, (length(_e944) * 0.5f)));
                            let _e951 = scene_raw;
                            acc_2 = _e951;
                            let _e953 = acc_2;
                            let _e954 = wsum_1;
                            acc_2 = (_e953 * _e954);
                            let _e956 = mcguire_taps;
                            n_taps = clamp(_e956, 7i, 15i);
                            loop {
                                let _e963 = i_2;
                                let _e964 = n_taps;
                                if !((_e963 < _e964)) {
                                    break;
                                }
                                {
                                    let _e970 = i_2;
                                    let _e974 = jitter;
                                    let _e976 = n_taps;
                                    t_5 = (((((f32(_e970) + 0.5f) + _e974) / f32(_e976)) - 0.5f) * 2f);
                                    let _e984 = v_uv_1;
                                    let _e985 = vn;
                                    let _e986 = t_5;
                                    suv_1 = clamp((_e984 + (_e985 * _e986)), vec2(0.001f), vec2(0.999f));
                                    let _e995 = suv_1;
                                    let _e996 = textureSample(motion_tex_tex, motion_tex_smp, _e995);
                                    mv_s = _e996;
                                    let _e998 = mv_s;
                                    ds = _e998.w;
                                    let _e1001 = mv_s;
                                    let _e1003 = shutter;
                                    vs = (_e1001.xy * _e1003);
                                    let _e1006 = vs;
                                    vs_len = length(_e1006);
                                    let _e1009 = t_5;
                                    let _e1011 = vn_len;
                                    sample_d = (abs(_e1009) * _e1011);
                                    let _e1014 = ds;
                                    let _e1015 = pix_dist;
                                    let _e1016 = soft_depth_compare(_e1014, _e1015);
                                    f = _e1016;
                                    let _e1018 = pix_dist;
                                    let _e1019 = ds;
                                    let _e1020 = soft_depth_compare(_e1018, _e1019);
                                    b_2 = _e1020;
                                    let _e1022 = f;
                                    let _e1023 = sample_d;
                                    let _e1024 = vs_len;
                                    let _e1025 = cone_weight(_e1023, _e1024);
                                    let _e1027 = b_2;
                                    let _e1028 = sample_d;
                                    let _e1029 = vc_len;
                                    let _e1030 = cone_weight(_e1028, _e1029);
                                    let _e1033 = sample_d;
                                    let _e1034 = vs_len;
                                    let _e1035 = cylinder_weight(_e1033, _e1034);
                                    let _e1036 = sample_d;
                                    let _e1037 = vc_len;
                                    let _e1038 = cylinder_weight(_e1036, _e1037);
                                    ay = (((_e1022 * _e1025) + (_e1027 * _e1030)) + ((_e1035 * _e1038) * 2f));
                                    let _e1044 = suv_1;
                                    let _e1045 = raw_scene(_e1044);
                                    s_col = _e1045;
                                    let _e1047 = acc_2;
                                    let _e1048 = s_col;
                                    let _e1049 = ay;
                                    acc_2 = (_e1047 + (_e1048 * _e1049));
                                    let _e1052 = wsum_1;
                                    let _e1053 = ay;
                                    wsum_1 = (_e1052 + _e1053);
                                }
                                continuing {
                                    let _e967 = i_2;
                                    i_2 = (_e967 + 1i);
                                }
                            }
                            let _e1055 = acc_2;
                            let _e1056 = wsum_1;
                            scene_raw = vec3<f32>((_e1055 / vec3(max(_e1056, 0.0001f))));
                        }
                    }
                }
            } else {
                let _e1062 = oflags;
                if ((_e1062 & 64u) != 0u) {
                    {
                        let _e1067 = opt;
                        protect_m = max(_e1067.mblur.w, 0f);
                        let _e1073 = protect_m;
                        if (_e1073 > 0.05f) {
                            let _e1076 = protect_m;
                            let _e1079 = protect_m;
                            let _e1082 = pix_dist;
                            local_6 = f32(smoothstep((_e1076 * 0.75f), (_e1079 * 1.45f), _e1082));
                        } else {
                            local_6 = 1f;
                        }
                        let _e1087 = local_6;
                        car_mask = _e1087;
                        let _e1089 = opt;
                        let _e1092 = opt;
                        let _e1095 = car_mask;
                        span = (_e1089.mblur.xy * (_e1092.mblur.z * _e1095));
                        let _e1099 = span;
                        let _e1100 = span;
                        let _e1102 = opt;
                        let _e1105 = opt;
                        if (dot(_e1099, _e1100) > (dot(_e1102.texel_size.xy, _e1105.texel_size.xy) * 0.25f)) {
                            {
                                loop {
                                    let _e1117 = k_1;
                                    if !((_e1117 < 6i)) {
                                        break;
                                    }
                                    {
                                        let _e1124 = k_1;
                                        t_6 = (((f32(_e1124) + 0.5f) / 6f) - 0.5f);
                                        let _e1133 = acc_3;
                                        let _e1134 = v_uv_1;
                                        let _e1135 = span;
                                        let _e1136 = t_6;
                                        let _e1144 = raw_scene(clamp((_e1134 - (_e1135 * _e1136)), vec2(0.001f), vec2(0.999f)));
                                        acc_3 = (_e1133 + _e1144);
                                    }
                                    continuing {
                                        let _e1121 = k_1;
                                        k_1 = (_e1121 + 1i);
                                    }
                                }
                                let _e1146 = acc_3;
                                scene_raw = (_e1146 / vec3(6f));
                            }
                        }
                    }
                } else {
                    {
                        let _e1150 = v_uv_1;
                        let _e1151 = opt;
                        to_edge = (_e1150 - _e1151.mblur.xy);
                        let _e1156 = to_edge;
                        r_2 = f32(length(_e1156));
                        let _e1160 = opt;
                        protect_m_1 = max(_e1160.mblur.w, 0f);
                        let _e1166 = protect_m_1;
                        if (_e1166 > 0.05f) {
                            let _e1169 = protect_m_1;
                            let _e1172 = protect_m_1;
                            let _e1175 = pix_dist;
                            local_7 = f32(smoothstep((_e1169 * 0.75f), (_e1172 * 1.45f), _e1175));
                        } else {
                            local_7 = 1f;
                        }
                        let _e1180 = local_7;
                        car_mask_1 = _e1180;
                        let _e1184 = r_2;
                        let _e1186 = opt;
                        let _e1190 = car_mask_1;
                        blur_w = ((smoothstep(0.1f, 0.85f, _e1184) * _e1186.mblur.z) * _e1190);
                        let _e1193 = blur_w;
                        if (_e1193 > 0.005f) {
                            {
                                let _e1196 = to_edge;
                                let _e1197 = blur_w;
                                step_uv = (_e1196 * (_e1197 * 0.032f));
                                let _e1202 = scene_raw;
                                acc_4 = (_e1202 * 0.28f);
                                loop {
                                    let _e1210 = k_2;
                                    if !((_e1210 <= 5i)) {
                                        break;
                                    }
                                    {
                                        let _e1217 = k_2;
                                        fk = (f32(_e1217) / 5f);
                                        let _e1225 = fk;
                                        wt = (0.18f * (1f - (0.55f * _e1225)));
                                        let _e1230 = acc_4;
                                        let _e1231 = v_uv_1;
                                        let _e1232 = step_uv;
                                        let _e1233 = fk;
                                        let _e1236 = raw_scene((_e1231 - (_e1232 * _e1233)));
                                        let _e1237 = wt;
                                        acc_4 = (_e1230 + (_e1236 * _e1237));
                                        let _e1240 = wsum_2;
                                        let _e1241 = wt;
                                        wsum_2 = (_e1240 + _e1241);
                                    }
                                    continuing {
                                        let _e1214 = k_2;
                                        k_2 = (_e1214 + 1i);
                                    }
                                }
                                let _e1243 = acc_4;
                                let _e1244 = wsum_2;
                                scene_raw = (_e1243 / vec3(_e1244));
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1247 = scene_raw;
    let _e1248 = exp_scale_1;
    c_lin = (_e1247 * _e1248);
    let _e1251 = opt;
    if (_e1251.modern_p.x > 0.001f) {
        {
            let _e1256 = v_uv_1;
            let _e1262 = textureSample(ao_tex_tex, ao_tex_smp, clamp(_e1256, vec2(0.001f), vec2(0.999f)));
            gtao = _e1262;
            let _e1264 = gtao;
            ao_vis = clamp(_e1264.x, 0f, 1f);
            let _e1270 = c_lin;
            let _e1271 = c_lin;
            albedo_est = clamp((_e1270 / (_e1271 + vec3(0.45f))), vec3(0.02f), vec3(0.92f));
            let _e1282 = ao_vis;
            let _e1283 = albedo_est;
            let _e1284 = gtao_multi_bounce(_e1282, _e1283);
            ao_mb = _e1284;
            let _e1286 = gtao;
            bent_n = normalize(((_e1286.yzw * 2f) - vec3(1f)));
            let _e1295 = bent_n;
            bn_open = clamp(((_e1295.z * 0.5f) + 0.5f), 0.25f, 1f);
            let _e1306 = bn_open;
            let _e1308 = ao_vis;
            let _e1310 = opt;
            bn_mod = mix(1f, mix(_e1306, 1f, _e1308), (clamp(_e1310.sota_p.w, 0f, 1f) * 0.35f));
            let _e1320 = c_lin;
            lum_lin = dot(_e1320, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1329 = lum_lin;
            emissive_keep = (1f / (1f + (max((_e1329 - 1.5f), 0f) * 1.4f)));
            let _e1339 = opt;
            let _e1345 = emissive_keep;
            ao_amt = (clamp(_e1339.modern_p.x, 0f, 1f) * _e1345);
            let _e1348 = c_lin;
            let _e1351 = ao_mb;
            let _e1352 = bn_mod;
            let _e1354 = ao_amt;
            c_lin = (_e1348 * mix(vec3(1f), (_e1351 * _e1352), vec3(_e1354)));
        }
    }
    let _e1358 = opt;
    if (_e1358.sota_p.y > 0.001f) {
        {
            let _e1363 = opt;
            sstep = (_e1363.texel_size.xy * 1.5f);
            let _e1369 = v_uv_1;
            let _e1375 = textureSample(sscs_tex_tex, sscs_tex_smp, clamp(_e1369, vec2(0.001f), vec2(0.999f)));
            sscs_c = _e1375.x;
            let _e1378 = sscs_c;
            sscs_acc = (_e1378 * 2f);
            let _e1384 = pix_dist;
            z_tol_s = max((_e1384 * 0.04f), 0.35f);
            loop {
                let _e1408 = i_3;
                if !((_e1408 < 4i)) {
                    break;
                }
                {
                    let _e1415 = v_uv_1;
                    let _e1416 = i_3;
                    let _e1418 = soffs[_e1416];
                    let _e1419 = sstep;
                    suv_2 = clamp((_e1415 + (_e1418 * _e1419)), vec2(0.001f), vec2(0.999f));
                    let _e1428 = suv_2;
                    let _e1429 = rev_z_4;
                    let _e1430 = linear_depth_m(_e1428, _e1429);
                    sd_1 = _e1430;
                    let _e1432 = sd_1;
                    let _e1433 = pix_dist;
                    let _e1437 = z_tol_s;
                    w_3 = f32(exp((-(abs((_e1432 - _e1433))) / _e1437)));
                    let _e1442 = sscs_acc;
                    let _e1443 = suv_2;
                    let _e1444 = textureSample(sscs_tex_tex, sscs_tex_smp, _e1443);
                    let _e1446 = w_3;
                    sscs_acc = (_e1442 + (_e1444.x * _e1446));
                    let _e1449 = sscs_w;
                    let _e1450 = w_3;
                    sscs_w = (_e1449 + _e1450);
                }
                continuing {
                    let _e1412 = i_3;
                    i_3 = (_e1412 + 1i);
                }
            }
            let _e1452 = sscs_acc;
            let _e1453 = sscs_w;
            sscs = clamp((_e1452 / _e1453), 0f, 1f);
            let _e1459 = c_lin;
            lum_lin_1 = dot(_e1459, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1468 = lum_lin_1;
            emissive_keep_1 = (1f / (1f + (max((_e1468 - 1.4f), 0f) * 1.2f)));
            let _e1478 = c_lin;
            let _e1480 = sscs;
            let _e1481 = opt;
            let _e1487 = emissive_keep_1;
            c_lin = (_e1478 * mix(1f, _e1480, (clamp(_e1481.sota_p.y, 0f, 1f) * _e1487)));
        }
    }
    let _e1491 = opt;
    if (_e1491.phase_b.y > 0.5f) {
        {
            let _e1496 = opt;
            let _e1499 = opt;
            vstep = max(_e1496.phase_b.zw, (_e1499.texel_size.xy * 2f));
            let _e1529 = pix_dist;
            z_tol = max((_e1529 * 0.12f), 2f);
            loop {
                let _e1537 = i_4;
                if !((_e1537 < 4i)) {
                    break;
                }
                {
                    let _e1544 = v_uv_1;
                    let _e1545 = i_4;
                    let _e1547 = boffs[_e1545];
                    let _e1548 = vstep;
                    suv_3 = clamp((_e1544 + (_e1547 * _e1548)), vec2(0.001f), vec2(0.999f));
                    let _e1557 = suv_3;
                    let _e1558 = rev_z_4;
                    let _e1559 = linear_depth_m(_e1557, _e1558);
                    sd_2 = _e1559;
                    let _e1561 = sd_2;
                    let _e1562 = pix_dist;
                    let _e1566 = z_tol;
                    w_4 = f32(exp((-(abs((_e1561 - _e1562))) / _e1566)));
                    let _e1571 = vol_acc;
                    let _e1572 = suv_3;
                    let _e1573 = textureSample(vol_tex_tex, vol_tex_smp, _e1572);
                    let _e1574 = w_4;
                    vol_acc = (_e1571 + (_e1573 * _e1574));
                    let _e1577 = w_sum;
                    let _e1578 = w_4;
                    w_sum = (_e1577 + _e1578);
                }
                continuing {
                    let _e1541 = i_4;
                    i_4 = (_e1541 + 1i);
                }
            }
            let _e1580 = w_sum;
            if (_e1580 > 0.0001f) {
                let _e1583 = vol_acc;
                let _e1584 = w_sum;
                local_8 = (_e1583 / vec4(_e1584));
            } else {
                let _e1587 = v_uv_1;
                let _e1588 = textureSample(vol_tex_tex, vol_tex_smp, _e1587);
                local_8 = _e1588;
            }
            let _e1590 = local_8;
            vol_s = _e1590;
            let _e1592 = c_lin;
            let _e1593 = vol_s;
            let _e1599 = vol_s;
            let _e1604 = exp_scale_1;
            c_lin = ((_e1592 * clamp(_e1593.w, 0.55f, 1f)) + (max(_e1599.xyz, vec3(0f)) * _e1604));
        }
    } else {
        let _e1607 = oflags;
        let _e1612 = opt;
        let _e1618 = opt;
        if ((((_e1607 & 4u) != 0u) && (_e1612.sun.z > 0.01f)) && (_e1618.sun.w > 0.005f)) {
            {
                let _e1624 = opt;
                sun_uv = _e1624.sun.xy;
                let _e1628 = v_uv_1;
                let _e1629 = sun_uv;
                let _e1631 = aspect;
                sun_dist = length(((_e1628 - _e1629) * vec2<f32>(_e1631, 1f)));
                let _e1637 = sun_dist;
                radial_falloff = exp((-(_e1637) * 2.4f));
                let _e1643 = radial_falloff;
                let _e1644 = opt;
                let _e1648 = opt;
                ray_weight = (((_e1643 * _e1644.sun.z) * _e1648.sun.w) * 0.85f);
                let _e1655 = ray_weight;
                if (_e1655 > 0.004f) {
                    {
                        let _e1658 = sun_uv;
                        let _e1659 = v_uv_1;
                        to_sun = ((_e1658 - _e1659) * 0.45f);
                        let _e1664 = to_sun;
                        ray_len = length(_e1664);
                        let _e1667 = ray_len;
                        if (_e1667 > 0.36f) {
                            let _e1670 = to_sun;
                            let _e1672 = ray_len;
                            to_sun = (_e1670 * (0.36f / _e1672));
                        }
                        let _e1675 = to_sun;
                        delta = (_e1675 * 0.125f);
                        let _e1681 = gl_FragCoord_1;
                        bp = (vec2<i32>(_e1681.xy) & vec2(3i));
                        let _e1688 = bp;
                        let _e1692 = bp;
                        bi = ((_e1688.y * 4i) + _e1692.x);
                        let _e1714 = bi;
                        let _e1716 = bayer16_[_e1714];
                        sub = _e1716;
                        let _e1718 = v_uv_1;
                        let _e1719 = delta;
                        let _e1720 = sub;
                        sample_uv = (_e1718 + (_e1719 * _e1720));
                        loop {
                            let _e1733 = i_5;
                            if !((_e1733 < 8i)) {
                                break;
                            }
                            {
                                let _e1740 = sample_uv;
                                let _e1744 = sample_uv;
                                let _e1749 = sample_uv;
                                let _e1754 = sample_uv;
                                if ((((_e1740.x < 0.001f) || (_e1744.x > 0.999f)) || (_e1749.y < 0.001f)) || (_e1754.y > 0.999f)) {
                                    break;
                                }
                                let _e1759 = sample_uv;
                                let _e1760 = textureSample(depth_tex_tex, depth_tex_smp, _e1759);
                                sz = _e1760.x;
                                let _e1763 = rev_z_4;
                                if _e1763 {
                                    let _e1767 = sz;
                                    local_9 = (1f - smoothstep(0.00004f, 0.00035f, _e1767));
                                } else {
                                    let _e1772 = sz;
                                    local_9 = smoothstep(0.99965f, 0.99996f, _e1772);
                                }
                                let _e1775 = local_9;
                                sky_w = _e1775;
                                let _e1777 = sky_w;
                                if (_e1777 > 0.005f) {
                                    {
                                        let _e1780 = sample_uv;
                                        let _e1781 = textureSample(aux_tex, aux_smp, _e1780);
                                        b_sky = _e1781.xyz;
                                        let _e1784 = b_sky;
                                        b_lum = clamp(dot(_e1784, vec3<f32>(0.299f, 0.587f, 0.114f)), 0f, 2f);
                                        let _e1794 = illum;
                                        let _e1795 = opt;
                                        let _e1800 = b_lum;
                                        let _e1804 = sky_w;
                                        let _e1805 = decay;
                                        illum = (_e1794 + ((_e1795.sun_color.xyz * (0.35f + (0.65f * _e1800))) * (_e1804 * _e1805)));
                                    }
                                }
                                let _e1809 = w_norm;
                                let _e1810 = decay;
                                w_norm = (_e1809 + _e1810);
                                let _e1812 = decay;
                                decay = (_e1812 * 0.84f);
                                let _e1815 = sample_uv;
                                let _e1816 = delta;
                                sample_uv = (_e1815 + _e1816);
                            }
                            continuing {
                                let _e1737 = i_5;
                                i_5 = (_e1737 + 1i);
                            }
                        }
                        let _e1818 = illum;
                        let _e1819 = w_norm;
                        illum = (_e1818 / vec3(max(_e1819, 1f)));
                        let _e1824 = c_lin;
                        let _e1825 = illum;
                        let _e1826 = ray_weight;
                        c_lin = (_e1824 + (_e1825 * _e1826));
                    }
                }
            }
        }
    }
    let _e1829 = oflags;
    let _e1834 = opt;
    let _e1840 = opt;
    if ((((_e1829 & 8u) != 0u) && (_e1834.sun.z > 0.01f)) && (_e1840.sun_color.w > 0.005f)) {
        {
            let _e1846 = opt;
            sun_uv_1 = _e1846.sun.xy;
            let _e1850 = sun_uv_1;
            let _e1855 = sun_uv_1;
            let _e1860 = sun_uv_1;
            let _e1866 = sun_uv_1;
            if ((((_e1850.x > -0.15f) && (_e1855.x < 1.15f)) && (_e1860.y > -0.15f)) && (_e1866.y < 1.15f)) {
                {
                    let _e1871 = aspect;
                    asp = vec2<f32>(_e1871, 1f);
                    let _e1875 = v_uv_1;
                    let _e1876 = sun_uv_1;
                    let _e1878 = asp;
                    d_sun = ((_e1875 - _e1876) * _e1878);
                    let _e1881 = d_sun;
                    r_sun = length(_e1881);
                    let _e1886 = sun_uv_1;
                    axis = (vec2(0.5f) - _e1886);
                    let _e1889 = v_uv_1;
                    let _e1892 = axis;
                    let _e1897 = asp;
                    g_dist0_ = length(((_e1889 - (vec2(0.5f) + (_e1892 * 0.45f))) * _e1897));
                    let _e1901 = v_uv_1;
                    let _e1904 = axis;
                    let _e1909 = asp;
                    g_dist1_ = length(((_e1901 - (vec2(0.5f) + (_e1904 * 0.92f))) * _e1909));
                    let _e1913 = v_uv_1;
                    let _e1916 = axis;
                    let _e1921 = asp;
                    g_dist2_ = length(((_e1913 - (vec2(0.5f) + (_e1916 * 1.48f))) * _e1921));
                    let _e1925 = r_sun;
                    let _e1928 = g_dist0_;
                    let _e1929 = g_dist1_;
                    let _e1930 = g_dist2_;
                    if ((_e1925 < 0.75f) || (min(_e1928, min(_e1929, _e1930)) < 0.085f)) {
                        {
                            let _e1938 = opt;
                            let _e1942 = res_scale;
                            o_1 = (_e1938.texel_size.xy * (5f * _e1942));
                            let _e1946 = unocc;
                            let _e1947 = sun_uv_1;
                            let _e1953 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e1947, vec2(0.002f), vec2(0.998f)));
                            let _e1955 = rev_z_4;
                            let _e1956 = is_sky_depth(_e1953.x, _e1955);
                            if _e1956 {
                                local_10 = 0.4f;
                            } else {
                                local_10 = 0f;
                            }
                            let _e1960 = local_10;
                            unocc = (_e1946 + _e1960);
                            let _e1962 = unocc;
                            let _e1963 = sun_uv_1;
                            let _e1964 = o_1;
                            let _e1974 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e1963 + vec2<f32>(_e1964.x, 0f)), vec2(0.002f), vec2(0.998f)));
                            let _e1976 = rev_z_4;
                            let _e1977 = is_sky_depth(_e1974.x, _e1976);
                            if _e1977 {
                                local_11 = 0.15f;
                            } else {
                                local_11 = 0f;
                            }
                            let _e1981 = local_11;
                            unocc = (_e1962 + _e1981);
                            let _e1983 = unocc;
                            let _e1984 = sun_uv_1;
                            let _e1985 = o_1;
                            let _e1995 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e1984 - vec2<f32>(_e1985.x, 0f)), vec2(0.002f), vec2(0.998f)));
                            let _e1997 = rev_z_4;
                            let _e1998 = is_sky_depth(_e1995.x, _e1997);
                            if _e1998 {
                                local_12 = 0.15f;
                            } else {
                                local_12 = 0f;
                            }
                            let _e2002 = local_12;
                            unocc = (_e1983 + _e2002);
                            let _e2004 = unocc;
                            let _e2005 = sun_uv_1;
                            let _e2007 = o_1;
                            let _e2016 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2005 + vec2<f32>(0f, _e2007.y)), vec2(0.002f), vec2(0.998f)));
                            let _e2018 = rev_z_4;
                            let _e2019 = is_sky_depth(_e2016.x, _e2018);
                            if _e2019 {
                                local_13 = 0.15f;
                            } else {
                                local_13 = 0f;
                            }
                            let _e2023 = local_13;
                            unocc = (_e2004 + _e2023);
                            let _e2025 = unocc;
                            let _e2026 = sun_uv_1;
                            let _e2028 = o_1;
                            let _e2037 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2026 - vec2<f32>(0f, _e2028.y)), vec2(0.002f), vec2(0.998f)));
                            let _e2039 = rev_z_4;
                            let _e2040 = is_sky_depth(_e2037.x, _e2039);
                            if _e2040 {
                                local_14 = 0.15f;
                            } else {
                                local_14 = 0f;
                            }
                            let _e2044 = local_14;
                            unocc = (_e2025 + _e2044);
                            let _e2048 = unocc;
                            let _e2050 = opt;
                            let _e2054 = opt;
                            flare_vis = ((smoothstep(0.35f, 0.9f, _e2048) * _e2050.sun.z) * _e2054.sun_color.w);
                            let _e2059 = flare_vis;
                            if (_e2059 > 0.005f) {
                                {
                                    let _e2062 = r_sun;
                                    let _e2069 = r_sun;
                                    halo = ((exp((-(_e2062) * 4.2f)) * 0.34f) + (exp((-(_e2069) * 11f)) * 0.24f));
                                    let _e2078 = d_sun;
                                    let _e2085 = d_sun;
                                    streak = ((exp((-(abs(_e2078.y)) * 72f)) * exp((-(abs(_e2085.x)) * 2.8f))) * 0.26f);
                                    let _e2096 = opt;
                                    let _e2099 = halo;
                                    let _e2100 = streak;
                                    flare = (_e2096.sun_color.xyz * (_e2099 + _e2100));
                                    let _e2106 = pix_dist;
                                    fg_atten = smoothstep(2.5f, 9.5f, _e2106);
                                    let _e2109 = fg_atten;
                                    if (_e2109 > 0.01f) {
                                        {
                                            let _e2117 = g_dist0_;
                                            let _e2118 = g_dist1_;
                                            let _e2119 = g_dist2_;
                                            g_d = array<f32, 3>(_e2117, _e2118, _e2119);
                                            loop {
                                                let _e2138 = i_6;
                                                if !((_e2138 < 3i)) {
                                                    break;
                                                }
                                                {
                                                    let _e2145 = i_6;
                                                    let _e2147 = g_d[_e2145];
                                                    gd = _e2147;
                                                    let _e2149 = i_6;
                                                    let _e2151 = g_rad[_e2149];
                                                    w_r = (_e2151 * 0.2f);
                                                    let _e2155 = gd;
                                                    let _e2156 = i_6;
                                                    let _e2158 = g_rad[_e2156];
                                                    let _e2162 = w_r;
                                                    ring_r = exp(-(pow(((_e2155 - (_e2158 * 0.96f)) / _e2162), 2f)));
                                                    let _e2169 = gd;
                                                    let _e2170 = i_6;
                                                    let _e2172 = g_rad[_e2170];
                                                    let _e2174 = w_r;
                                                    ring_g = exp(-(pow(((_e2169 - _e2172) / _e2174), 2f)));
                                                    let _e2181 = gd;
                                                    let _e2182 = i_6;
                                                    let _e2184 = g_rad[_e2182];
                                                    let _e2188 = w_r;
                                                    ring_b = exp(-(pow(((_e2181 - (_e2184 * 1.04f)) / _e2188), 2f)));
                                                    let _e2195 = flare;
                                                    let _e2196 = i_6;
                                                    let _e2198 = g_col[_e2196];
                                                    let _e2199 = ring_r;
                                                    let _e2200 = ring_g;
                                                    let _e2201 = ring_b;
                                                    let _e2205 = fg_atten;
                                                    flare = (_e2195 + ((_e2198 * vec3<f32>(_e2199, _e2200, _e2201)) * (0.045f * _e2205)));
                                                }
                                                continuing {
                                                    let _e2142 = i_6;
                                                    i_6 = (_e2142 + 1i);
                                                }
                                            }
                                            let _e2209 = v_uv_1;
                                            let _e2210 = procedural_lens_dirt(_e2209);
                                            let _e2211 = r_sun;
                                            let _e2219 = fg_atten;
                                            dirt = (((_e2210 * exp((-(_e2211) * 2.4f))) * 0.045f) * _e2219);
                                            let _e2222 = flare;
                                            let _e2223 = opt;
                                            let _e2226 = dirt;
                                            flare = (_e2222 + (_e2223.sun_color.xyz * _e2226));
                                        }
                                    }
                                    let _e2229 = c_lin;
                                    let _e2230 = flare;
                                    let _e2231 = flare_vis;
                                    c_lin = (_e2229 + (_e2230 * _e2231));
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    let _e2234 = flags_1;
    if ((_e2234 & 1u) != 0u) {
        {
            let _e2239 = v_uv_1;
            let _e2245 = textureSample(aux_tex, aux_smp, clamp(_e2239, vec2(0.001f), vec2(0.999f)));
            bloom_rgb = _e2245.xyz;
            let _e2248 = bloom_rgb;
            let _e2251 = bloom_rgb;
            let _e2252 = wgsl_isnan_1(_e2251);
            bloom_rgb = select(_e2248, vec3(0f), _e2252);
            let _e2254 = bloom_rgb;
            let _e2257 = bloom_rgb;
            let _e2258 = wgsl_isinf_1(_e2257);
            bloom_rgb = select(_e2254, vec3(0f), _e2258);
            let _e2260 = bloom_rgb;
            bloom_rgb = clamp(_e2260, vec3(0f), vec3(8f));
            let _e2266 = c_lin;
            let _e2267 = bloom_rgb;
            let _e2268 = p;
            c_lin = (_e2266 + (_e2267 * _e2268.bloom_p.y));
        }
    }
    let _e2273 = opt;
    tm_mode = i32((_e2273.sota_p.x + 0.5f));
    let _e2281 = tm_mode;
    if (_e2281 == 1i) {
        {
            let _e2284 = c_lin;
            let _e2287 = tonemap_agx((_e2284 * 2.5f));
            t_7 = _e2287;
        }
    } else {
        let _e2288 = tm_mode;
        if (_e2288 == 2i) {
            {
                let _e2291 = c_lin;
                let _e2294 = tonemap_gt_filmic((_e2291 * 2.3f));
                t_7 = _e2294;
            }
        } else {
            let _e2295 = tm_mode;
            if (_e2295 == 3i) {
                {
                    let _e2298 = c_lin;
                    let _e2301 = tonemap_pbr_neutral((_e2298 * 2.2f));
                    t_7 = _e2301;
                }
            } else {
                {
                    let _e2302 = p;
                    let _e2308 = hable(vec3(max(_e2302.abc.w, 0.05f)));
                    denom = max(_e2308, vec3(0.0001f));
                    let _e2313 = c_lin;
                    let _e2314 = hable(_e2313);
                    let _e2315 = denom;
                    t_7 = clamp((_e2314 / _e2315), vec3(0f), vec3(1f));
                }
            }
        }
    }
    let _e2322 = flags_1;
    let _e2327 = opt;
    if (((_e2322 & 2u) != 0u) && (_e2327.modern_p.z > 0.001f)) {
        {
            let _e2333 = opt;
            n = max(_e2333.modern_p.y, 2f);
            let _e2339 = opt;
            if (_e2339.vig_top_rot.w > 1.5f) {
                let _e2344 = opt;
                local_15 = _e2344.vig_top_rot.w;
            } else {
                let _e2347 = n;
                local_15 = _e2347;
            }
            let _e2349 = local_15;
            m_1 = _e2349;
            let _e2351 = t_7;
            t_perc = sqrt(clamp(_e2351, vec3(0f), vec3(1f)));
            let _e2359 = t_perc;
            let _e2360 = n;
            let _e2363 = m_1;
            let _e2367 = m_1;
            uvw = ((_e2359 * ((_e2360 - 1f) / _e2363)) + vec3((0.5f / _e2367)));
            let _e2372 = uvw;
            let _e2373 = textureSample(lut3d_tex, lut3d_smp, _e2372);
            lut_perc = clamp(_e2373.xyz, vec3(0f), vec3(1f));
            let _e2381 = t_7;
            let _e2382 = lut_perc;
            let _e2383 = lut_perc;
            let _e2385 = opt;
            t_7 = mix(_e2381, (_e2382 * _e2383), vec3(clamp(_e2385.modern_p.z, 0f, 1f)));
        }
    }
    let _e2393 = p;
    vig_scale = clamp(_e2393.mode.w, 0f, 1f);
    let _e2400 = oflags;
    let _e2405 = vig_scale;
    if (((_e2400 & 32u) != 0u) && (_e2405 > 0.001f)) {
        {
            let _e2409 = t_7;
            s_1 = sqrt(max(_e2409, vec3(0f)));
            let _e2415 = opt;
            if (_e2415.vig_top_col.w > 0.001f) {
                {
                    let _e2420 = v_uv_1;
                    let _e2421 = opt;
                    let _e2423 = opt;
                    let _e2427 = eval_rotated_vignette(_e2420, _e2421.vig_top_geom, _e2423.vig_top_rot, -1f);
                    m_top = _e2427;
                    let _e2429 = m_top;
                    let _e2430 = opt;
                    let _e2434 = vig_scale;
                    a_top = clamp(((_e2429 * _e2430.vig_top_col.w) * _e2434), 0f, 1f);
                    let _e2440 = s_1;
                    let _e2444 = opt;
                    target_top = clamp(((_e2440 - vec3(1f)) + _e2444.vig_top_col.xyz), vec3(0f), vec3(1f));
                    let _e2454 = s_1;
                    let _e2455 = target_top;
                    let _e2456 = a_top;
                    s_1 = mix(_e2454, _e2455, vec3(_e2456));
                }
            }
            let _e2459 = opt;
            if (_e2459.vig_bot_col.w > 0.001f) {
                {
                    let _e2464 = v_uv_1;
                    let _e2465 = opt;
                    let _e2467 = opt;
                    let _e2470 = eval_rotated_vignette(_e2464, _e2465.vig_bot_geom, _e2467.vig_bot_rot, 1f);
                    m_bot = _e2470;
                    let _e2472 = m_bot;
                    let _e2473 = opt;
                    let _e2477 = vig_scale;
                    a_bot = clamp(((_e2472 * _e2473.vig_bot_col.w) * _e2477), 0f, 1f);
                    let _e2483 = s_1;
                    let _e2487 = opt;
                    target_bot = clamp(((_e2483 - vec3(1f)) + _e2487.vig_bot_col.xyz), vec3(0f), vec3(1f));
                    let _e2497 = s_1;
                    let _e2498 = target_bot;
                    let _e2499 = a_bot;
                    s_1 = mix(_e2497, _e2498, vec3(_e2499));
                }
            }
            let _e2502 = s_1;
            let _e2503 = s_1;
            t_7 = (_e2502 * _e2503);
        }
    } else {
        let _e2505 = vig_scale;
        if (_e2505 > 0.001f) {
            {
                let _e2508 = v_uv_1;
                q_2 = ((_e2508 - vec2(0.5f)) * 2f);
                let _e2515 = q_2;
                let _e2516 = q_2;
                r2_1 = dot(_e2515, _e2516);
                let _e2521 = vig_scale;
                let _e2523 = r2_1;
                vig = clamp((1f - ((0.14f * _e2521) * pow((_e2523 * 0.5f), 1.6f))), 0.72f, 1f);
                let _e2534 = t_7;
                let _e2535 = vig;
                t_7 = (_e2534 * _e2535);
            }
        }
    }
    let _e2537 = opt;
    if (_e2537.flags_near.z > 0.01f) {
        let _e2542 = opt;
        local_16 = _e2542.flags_near.z;
    } else {
        local_16 = 1f;
    }
    let _e2547 = local_16;
    contrast = _e2547;
    let _e2549 = opt;
    bright_off = _e2549.flags_near.w;
    let _e2553 = t_7;
    let _e2557 = contrast;
    let _e2560 = bright_off;
    t_7 = clamp((((_e2553 - vec3(0.5f)) * _e2557) + vec3((0.5f + _e2560))), vec3(0f), vec3(1f));
    let _e2569 = t_7;
    let _e2570 = p;
    l_1 = dot(_e2569, _e2570.desat.xyz);
    let _e2575 = l_1;
    let _e2577 = t_7;
    let _e2578 = p;
    t_7 = mix(vec3(_e2575), _e2577, vec3(_e2578.desat.w));
    let _e2583 = opt;
    if (_e2583.dof.w > 0.001f) {
        {
            let _e2588 = t_7;
            let _e2594 = t_7;
            let _e2600 = t_7;
            sep = clamp(vec3<f32>(dot(_e2588, vec3<f32>(0.393f, 0.769f, 0.189f)), dot(_e2594, vec3<f32>(0.349f, 0.686f, 0.168f)), dot(_e2600, vec3<f32>(0.272f, 0.534f, 0.131f))), vec3(0f), vec3(1f));
            let _e2613 = t_7;
            let _e2614 = sep;
            let _e2615 = opt;
            t_7 = mix(_e2613, _e2614, vec3(clamp(_e2615.dof.w, 0f, 1f)));
        }
    }
    let _e2623 = t_7;
    let _e2624 = p;
    t_7 = clamp((_e2623 * _e2624.balance.xyz), vec3(0f), vec3(1f));
    let _e2633 = opt;
    vm_alpha = clamp(_e2633.vig_bot_rot.w, 0f, 1f);
    let _e2640 = vm_alpha;
    if (_e2640 > 0.01f) {
        {
            let _e2645 = half_h;
            let _e2647 = aspect;
            half_w_1 = min((_e2645 * (3.6f / _e2647)), 0.24f);
            let _e2657 = v_uv_1;
            let _e2658 = m_center;
            let _e2660 = aspect;
            p_m = ((_e2657 - _e2658) * vec2<f32>(_e2660, 1f));
            let _e2665 = half_w_1;
            let _e2666 = aspect;
            let _e2668 = half_h;
            b_in = vec2<f32>((_e2665 * _e2666), _e2668);
            let _e2675 = p_m;
            let _e2677 = b_in;
            let _e2678 = r_in;
            q_in = (abs(_e2675) - (_e2677 - vec2(_e2678)));
            let _e2683 = q_in;
            let _e2688 = q_in;
            let _e2690 = q_in;
            let _e2696 = r_in;
            sd_in = ((length(max(_e2683, vec2(0f))) + min(max(_e2688.x, _e2690.y), 0f)) - _e2696);
            let _e2699 = sd_in;
            let _e2700 = bezel_w;
            sd_out = (_e2699 - _e2700);
            let _e2703 = sd_out;
            if (_e2703 < 0.02f) {
                {
                    let _e2706 = opt;
                    aa = max((_e2706.texel_size.y * 1.35f), 0.0008f);
                    let _e2717 = sd_out;
                    let _e2724 = vm_alpha;
                    shadow_a = (((1f - smoothstep(0f, 0.018f, max(_e2717, 0f))) * 0.45f) * _e2724);
                    let _e2727 = t_7;
                    let _e2729 = shadow_a;
                    t_7 = (_e2727 * (1f - _e2729));
                    let _e2733 = aa;
                    let _e2735 = aa;
                    let _e2736 = sd_out;
                    let _e2739 = vm_alpha;
                    bezel_cov = ((1f - smoothstep(-(_e2733), _e2735, _e2736)) * _e2739);
                    let _e2742 = bezel_cov;
                    if (_e2742 > 0.001f) {
                        {
                            let _e2746 = half_h;
                            let _e2748 = bezel_w;
                            let _e2750 = half_h;
                            let _e2751 = bezel_w;
                            let _e2753 = p_m;
                            top_sheen = ((1f - smoothstep((-(_e2746) - _e2748), (_e2750 + _e2751), _e2753.y)) * 0.025f);
                            let _e2763 = sd_in;
                            rim_hi = ((1f - smoothstep(0f, 0.0022f, abs(_e2763))) * 0.16f);
                            let _e2774 = top_sheen;
                            let _e2775 = rim_hi;
                            bezel_col = (vec3<f32>(0.026f, 0.03f, 0.038f) + vec3((_e2774 + _e2775)));
                            let _e2781 = aa;
                            let _e2783 = aa;
                            let _e2784 = sd_in;
                            glass_cov = (1f - smoothstep(-(_e2781), _e2783, _e2784));
                            let _e2788 = bezel_col;
                            mirror_col = _e2788;
                            let _e2790 = glass_cov;
                            if (_e2790 > 0.001f) {
                                {
                                    let _e2793 = v_uv_1;
                                    let _e2795 = m_center;
                                    let _e2797 = half_w_1;
                                    let _e2801 = half_w_1;
                                    local_u = clamp(((_e2793.x - (_e2795.x - _e2797)) / max((2f * _e2801), 0.0001f)), 0f, 1f);
                                    let _e2810 = v_uv_1;
                                    let _e2812 = m_center;
                                    let _e2814 = half_h;
                                    let _e2818 = half_h;
                                    local_v = clamp(((_e2810.y - (_e2812.y - _e2814)) / max((2f * _e2818), 0.0001f)), 0f, 1f);
                                    let _e2829 = local_u;
                                    let _e2833 = local_v;
                                    muv = vec2<f32>(mix(0.662f, 0.338f, _e2829), mix(0.02f, 0.98f, _e2833));
                                    let _e2837 = muv;
                                    let _e2838 = textureSample(virtual_mirror_tex_tex, virtual_mirror_tex_smp, _e2837);
                                    let _e2843 = exp_scale_1;
                                    m_lin = (max(_e2838.xyz, vec3(0f)) * _e2843);
                                    let _e2847 = tm_mode;
                                    if (_e2847 == 1i) {
                                        {
                                            let _e2850 = m_lin;
                                            let _e2853 = tonemap_agx((_e2850 * 2.5f));
                                            m_tm = _e2853;
                                        }
                                    } else {
                                        let _e2854 = tm_mode;
                                        if (_e2854 == 2i) {
                                            {
                                                let _e2857 = m_lin;
                                                let _e2860 = tonemap_gt_filmic((_e2857 * 2.3f));
                                                m_tm = _e2860;
                                            }
                                        } else {
                                            let _e2861 = tm_mode;
                                            if (_e2861 == 3i) {
                                                {
                                                    let _e2864 = m_lin;
                                                    let _e2867 = tonemap_pbr_neutral((_e2864 * 2.2f));
                                                    m_tm = _e2867;
                                                }
                                            } else {
                                                {
                                                    let _e2868 = p;
                                                    let _e2874 = hable(vec3(max(_e2868.abc.w, 0.05f)));
                                                    denom_1 = max(_e2874, vec3(0.0001f));
                                                    let _e2879 = m_lin;
                                                    let _e2880 = hable(_e2879);
                                                    let _e2881 = denom_1;
                                                    m_tm = clamp((_e2880 / _e2881), vec3(0f), vec3(1f));
                                                }
                                            }
                                        }
                                    }
                                    let _e2888 = flags_1;
                                    let _e2893 = opt;
                                    if (((_e2888 & 2u) != 0u) && (_e2893.modern_p.z > 0.001f)) {
                                        {
                                            let _e2899 = opt;
                                            n_1 = max(_e2899.modern_p.y, 2f);
                                            let _e2905 = opt;
                                            if (_e2905.vig_top_rot.w > 1.5f) {
                                                let _e2910 = opt;
                                                local_17 = _e2910.vig_top_rot.w;
                                            } else {
                                                let _e2913 = n_1;
                                                local_17 = _e2913;
                                            }
                                            let _e2915 = local_17;
                                            m_2 = _e2915;
                                            let _e2917 = m_tm;
                                            m_perc = sqrt(clamp(_e2917, vec3(0f), vec3(1f)));
                                            let _e2925 = m_perc;
                                            let _e2926 = n_1;
                                            let _e2929 = m_2;
                                            let _e2933 = m_2;
                                            uvw_1 = ((_e2925 * ((_e2926 - 1f) / _e2929)) + vec3((0.5f / _e2933)));
                                            let _e2938 = uvw_1;
                                            let _e2939 = textureSample(lut3d_tex, lut3d_smp, _e2938);
                                            lut_perc_1 = clamp(_e2939.xyz, vec3(0f), vec3(1f));
                                            let _e2947 = m_tm;
                                            let _e2948 = lut_perc_1;
                                            let _e2949 = lut_perc_1;
                                            let _e2951 = opt;
                                            m_tm = mix(_e2947, (_e2948 * _e2949), vec3(clamp(_e2951.modern_p.z, 0f, 1f)));
                                        }
                                    }
                                    let _e2959 = m_tm;
                                    let _e2963 = contrast;
                                    let _e2966 = bright_off;
                                    m_tm = clamp((((_e2959 - vec3(0.5f)) * _e2963) + vec3((0.5f + _e2966))), vec3(0f), vec3(1f));
                                    let _e2975 = m_tm;
                                    let _e2976 = p;
                                    ml = dot(_e2975, _e2976.desat.xyz);
                                    let _e2981 = ml;
                                    let _e2983 = m_tm;
                                    let _e2984 = p;
                                    m_tm = mix(vec3(_e2981), _e2983, vec3(_e2984.desat.w));
                                    let _e2989 = m_tm;
                                    let _e2990 = p;
                                    m_tm = clamp(((_e2989 * _e2990.balance.xyz) * vec3<f32>(0.95f, 0.97f, 0.99f)), vec3(0f), vec3(1f));
                                    let _e3006 = local_v;
                                    edge_vig = (1f - (0.14f * pow(abs(((_e3006 * 2f) - 1f)), 3f)));
                                    let _e3017 = bezel_col;
                                    let _e3018 = m_tm;
                                    let _e3019 = edge_vig;
                                    let _e3021 = glass_cov;
                                    mirror_col = mix(_e3017, (_e3018 * _e3019), vec3(_e3021));
                                }
                            }
                            let _e3024 = t_7;
                            let _e3025 = mirror_col;
                            let _e3026 = bezel_cov;
                            t_7 = mix(_e3024, _e3025, vec3(_e3026));
                        }
                    }
                }
            }
        }
    }
    let _e3029 = t_7;
    disp = sqrt(max(_e3029, vec3(0f)));
    let _e3035 = opt;
    if (abs(_e3035.display_p.x) > 0.00001f) {
        {
            let _e3041 = opt;
            g_1 = exp2((-(clamp(_e3041.display_p.x, -0.35f, 0.35f)) * 1.8f));
            let _e3053 = disp;
            let _e3054 = g_1;
            disp = clamp(pow(_e3053, vec3(_e3054)), vec3(0f), vec3(1f));
        }
    }
    let _e3062 = disp;
    let _e3063 = opt;
    out_color = vec4<f32>(_e3062.x, _e3062.y, _e3062.z, _e3063.modern_p.w);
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
