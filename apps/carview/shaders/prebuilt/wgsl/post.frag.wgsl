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
    var poisson: array<vec2<f32>, 8> = array<vec2<f32>, 8>(vec2<f32>(-0.707f, -0.707f), vec2<f32>(0.707f, -0.707f), vec2<f32>(-0.707f, 0.707f), vec2<f32>(0.707f, 0.707f), vec2<f32>(1f, 0f), vec2<f32>(-1f, 0f), vec2<f32>(0f, 1f), vec2<f32>(0f, -1f));
    var rad: vec2<f32>;
    var acc: vec3<f32>;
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
    var acc_1: vec3<f32>;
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
    var acc_2: vec3<f32> = vec3(0f);
    var k_1: i32 = 0i;
    var t_6: f32;
    var to_edge: vec2<f32>;
    var r_2: f32;
    var protect_m_1: f32;
    var local_7: f32;
    var car_mask_1: f32;
    var blur_w: f32;
    var step_uv: vec2<f32>;
    var acc_3: vec3<f32>;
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
                    let _e685 = opt;
                    let _e688 = coc;
                    let _e691 = res_scale;
                    rad = (_e685.texel_size.xy * ((_e688 * 5.5f) * _e691));
                    let _e695 = scene_raw;
                    acc = _e695;
                    loop {
                        let _e701 = i_1;
                        if !((_e701 < 8i)) {
                            break;
                        }
                        {
                            let _e708 = v_uv_1;
                            let _e709 = i_1;
                            let _e711 = poisson[_e709];
                            let _e712 = rad;
                            suv = clamp((_e708 + (_e711 * _e712)), vec2(0.001f), vec2(0.999f));
                            let _e721 = suv;
                            let _e722 = rev_z_4;
                            let _e723 = linear_depth_m(_e721, _e722);
                            sd = _e723;
                            let _e725 = oflags;
                            let _e730 = sd;
                            let _e733 = pix_dist;
                            let _e735 = pix_dist;
                            let _e736 = focal_d;
                            if (((_e725 & 128u) == 0u) && (((_e730 + 1.5f) < _e733) && (_e735 > _e736))) {
                                local_5 = 0.15f;
                            } else {
                                local_5 = 1f;
                            }
                            let _e743 = local_5;
                            w_2 = _e743;
                            let _e745 = acc;
                            let _e746 = suv;
                            let _e747 = raw_scene(_e746);
                            let _e748 = w_2;
                            acc = (_e745 + (_e747 * _e748));
                            let _e751 = wsum;
                            let _e752 = w_2;
                            wsum = (_e751 + _e752);
                        }
                        continuing {
                            let _e705 = i_1;
                            i_1 = (_e705 + 1i);
                        }
                    }
                    let _e754 = scene_raw;
                    let _e755 = acc;
                    let _e756 = wsum;
                    let _e759 = coc;
                    scene_raw = mix(_e754, (_e755 / vec3(_e756)), vec3(_e759));
                }
            }
        }
    }
    let _e762 = oflags;
    let _e767 = opt;
    if (((_e762 & 1u) != 0u) && (_e767.mblur.z > 0.005f)) {
        {
            let _e773 = opt;
            mcguire_taps = i32((_e773.sota_p.z + 0.5f));
            let _e780 = mcguire_taps;
            if (_e780 >= 7i) {
                {
                    let _e783 = v_uv_1;
                    let _e789 = textureSample(mblur_neighbor_tex_tex, mblur_neighbor_tex_smp, clamp(_e783, vec2(0.001f), vec2(0.999f)));
                    vn = _e789.xy;
                    let _e792 = opt;
                    shutter = clamp(((_e792.mblur.z * 0.85f) + 0.2f), 0.15f, 1.15f);
                    let _e803 = vn;
                    let _e804 = shutter;
                    vn = (_e803 * _e804);
                    let _e806 = opt;
                    texel = _e806.texel_size.xy;
                    let _e810 = texel;
                    let _e813 = res_scale;
                    max_uv = (length(_e810) * (24f * _e813));
                    let _e817 = vn;
                    vn_len = length(_e817);
                    let _e820 = vn_len;
                    let _e821 = max_uv;
                    if (_e820 > _e821) {
                        {
                            let _e823 = vn;
                            let _e824 = max_uv;
                            let _e825 = vn_len;
                            vn = (_e823 * (_e824 / _e825));
                            let _e828 = max_uv;
                            vn_len = _e828;
                        }
                    }
                    let _e829 = vn_len;
                    let _e830 = texel;
                    if (_e829 > (length(_e830) * 0.6f)) {
                        {
                            let _e835 = v_uv_1;
                            let _e836 = textureSample(motion_tex_tex, motion_tex_smp, _e835);
                            mv_c = _e836;
                            let _e838 = mv_c;
                            let _e840 = shutter;
                            vc = (_e838.xy * _e840);
                            let _e843 = vc;
                            vc_len = length(_e843);
                            let _e847 = gl_FragCoord_1;
                            let _e849 = ign_noise(_e847.xy);
                            let _e850 = opt;
                            jitter = (fract((_e849 + (_e850.texel_size.w * 0.618034f))) - 0.5f);
                            let _e861 = vc_len;
                            let _e862 = texel;
                            wsum_1 = (1f / max(_e861, (length(_e862) * 0.5f)));
                            let _e869 = scene_raw;
                            acc_1 = _e869;
                            let _e871 = acc_1;
                            let _e872 = wsum_1;
                            acc_1 = (_e871 * _e872);
                            let _e874 = mcguire_taps;
                            n_taps = clamp(_e874, 7i, 15i);
                            loop {
                                let _e881 = i_2;
                                let _e882 = n_taps;
                                if !((_e881 < _e882)) {
                                    break;
                                }
                                {
                                    let _e888 = i_2;
                                    let _e892 = jitter;
                                    let _e894 = n_taps;
                                    t_5 = (((((f32(_e888) + 0.5f) + _e892) / f32(_e894)) - 0.5f) * 2f);
                                    let _e902 = v_uv_1;
                                    let _e903 = vn;
                                    let _e904 = t_5;
                                    suv_1 = clamp((_e902 + (_e903 * _e904)), vec2(0.001f), vec2(0.999f));
                                    let _e913 = suv_1;
                                    let _e914 = textureSample(motion_tex_tex, motion_tex_smp, _e913);
                                    mv_s = _e914;
                                    let _e916 = mv_s;
                                    ds = _e916.w;
                                    let _e919 = mv_s;
                                    let _e921 = shutter;
                                    vs = (_e919.xy * _e921);
                                    let _e924 = vs;
                                    vs_len = length(_e924);
                                    let _e927 = t_5;
                                    let _e929 = vn_len;
                                    sample_d = (abs(_e927) * _e929);
                                    let _e932 = ds;
                                    let _e933 = pix_dist;
                                    let _e934 = soft_depth_compare(_e932, _e933);
                                    f = _e934;
                                    let _e936 = pix_dist;
                                    let _e937 = ds;
                                    let _e938 = soft_depth_compare(_e936, _e937);
                                    b_2 = _e938;
                                    let _e940 = f;
                                    let _e941 = sample_d;
                                    let _e942 = vs_len;
                                    let _e943 = cone_weight(_e941, _e942);
                                    let _e945 = b_2;
                                    let _e946 = sample_d;
                                    let _e947 = vc_len;
                                    let _e948 = cone_weight(_e946, _e947);
                                    let _e951 = sample_d;
                                    let _e952 = vs_len;
                                    let _e953 = cylinder_weight(_e951, _e952);
                                    let _e954 = sample_d;
                                    let _e955 = vc_len;
                                    let _e956 = cylinder_weight(_e954, _e955);
                                    ay = (((_e940 * _e943) + (_e945 * _e948)) + ((_e953 * _e956) * 2f));
                                    let _e962 = suv_1;
                                    let _e963 = raw_scene(_e962);
                                    s_col = _e963;
                                    let _e965 = acc_1;
                                    let _e966 = s_col;
                                    let _e967 = ay;
                                    acc_1 = (_e965 + (_e966 * _e967));
                                    let _e970 = wsum_1;
                                    let _e971 = ay;
                                    wsum_1 = (_e970 + _e971);
                                }
                                continuing {
                                    let _e885 = i_2;
                                    i_2 = (_e885 + 1i);
                                }
                            }
                            let _e973 = acc_1;
                            let _e974 = wsum_1;
                            scene_raw = vec3<f32>((_e973 / vec3(max(_e974, 0.0001f))));
                        }
                    }
                }
            } else {
                let _e980 = oflags;
                if ((_e980 & 64u) != 0u) {
                    {
                        let _e985 = opt;
                        protect_m = max(_e985.mblur.w, 0f);
                        let _e991 = protect_m;
                        if (_e991 > 0.05f) {
                            let _e994 = protect_m;
                            let _e997 = protect_m;
                            let _e1000 = pix_dist;
                            local_6 = f32(smoothstep((_e994 * 0.75f), (_e997 * 1.45f), _e1000));
                        } else {
                            local_6 = 1f;
                        }
                        let _e1005 = local_6;
                        car_mask = _e1005;
                        let _e1007 = opt;
                        let _e1010 = opt;
                        let _e1013 = car_mask;
                        span = (_e1007.mblur.xy * (_e1010.mblur.z * _e1013));
                        let _e1017 = span;
                        let _e1018 = span;
                        let _e1020 = opt;
                        let _e1023 = opt;
                        if (dot(_e1017, _e1018) > (dot(_e1020.texel_size.xy, _e1023.texel_size.xy) * 0.25f)) {
                            {
                                loop {
                                    let _e1035 = k_1;
                                    if !((_e1035 < 6i)) {
                                        break;
                                    }
                                    {
                                        let _e1042 = k_1;
                                        t_6 = (((f32(_e1042) + 0.5f) / 6f) - 0.5f);
                                        let _e1051 = acc_2;
                                        let _e1052 = v_uv_1;
                                        let _e1053 = span;
                                        let _e1054 = t_6;
                                        let _e1062 = raw_scene(clamp((_e1052 - (_e1053 * _e1054)), vec2(0.001f), vec2(0.999f)));
                                        acc_2 = (_e1051 + _e1062);
                                    }
                                    continuing {
                                        let _e1039 = k_1;
                                        k_1 = (_e1039 + 1i);
                                    }
                                }
                                let _e1064 = acc_2;
                                scene_raw = (_e1064 / vec3(6f));
                            }
                        }
                    }
                } else {
                    {
                        let _e1068 = v_uv_1;
                        let _e1069 = opt;
                        to_edge = (_e1068 - _e1069.mblur.xy);
                        let _e1074 = to_edge;
                        r_2 = f32(length(_e1074));
                        let _e1078 = opt;
                        protect_m_1 = max(_e1078.mblur.w, 0f);
                        let _e1084 = protect_m_1;
                        if (_e1084 > 0.05f) {
                            let _e1087 = protect_m_1;
                            let _e1090 = protect_m_1;
                            let _e1093 = pix_dist;
                            local_7 = f32(smoothstep((_e1087 * 0.75f), (_e1090 * 1.45f), _e1093));
                        } else {
                            local_7 = 1f;
                        }
                        let _e1098 = local_7;
                        car_mask_1 = _e1098;
                        let _e1102 = r_2;
                        let _e1104 = opt;
                        let _e1108 = car_mask_1;
                        blur_w = ((smoothstep(0.1f, 0.85f, _e1102) * _e1104.mblur.z) * _e1108);
                        let _e1111 = blur_w;
                        if (_e1111 > 0.005f) {
                            {
                                let _e1114 = to_edge;
                                let _e1115 = blur_w;
                                step_uv = (_e1114 * (_e1115 * 0.032f));
                                let _e1120 = scene_raw;
                                acc_3 = (_e1120 * 0.28f);
                                loop {
                                    let _e1128 = k_2;
                                    if !((_e1128 <= 5i)) {
                                        break;
                                    }
                                    {
                                        let _e1135 = k_2;
                                        fk = (f32(_e1135) / 5f);
                                        let _e1143 = fk;
                                        wt = (0.18f * (1f - (0.55f * _e1143)));
                                        let _e1148 = acc_3;
                                        let _e1149 = v_uv_1;
                                        let _e1150 = step_uv;
                                        let _e1151 = fk;
                                        let _e1154 = raw_scene((_e1149 - (_e1150 * _e1151)));
                                        let _e1155 = wt;
                                        acc_3 = (_e1148 + (_e1154 * _e1155));
                                        let _e1158 = wsum_2;
                                        let _e1159 = wt;
                                        wsum_2 = (_e1158 + _e1159);
                                    }
                                    continuing {
                                        let _e1132 = k_2;
                                        k_2 = (_e1132 + 1i);
                                    }
                                }
                                let _e1161 = acc_3;
                                let _e1162 = wsum_2;
                                scene_raw = (_e1161 / vec3(_e1162));
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1165 = scene_raw;
    let _e1166 = exp_scale_1;
    c_lin = (_e1165 * _e1166);
    let _e1169 = opt;
    if (_e1169.modern_p.x > 0.001f) {
        {
            let _e1174 = v_uv_1;
            let _e1180 = textureSample(ao_tex_tex, ao_tex_smp, clamp(_e1174, vec2(0.001f), vec2(0.999f)));
            gtao = _e1180;
            let _e1182 = gtao;
            ao_vis = clamp(_e1182.x, 0f, 1f);
            let _e1188 = c_lin;
            let _e1189 = c_lin;
            albedo_est = clamp((_e1188 / (_e1189 + vec3(0.45f))), vec3(0.02f), vec3(0.92f));
            let _e1200 = ao_vis;
            let _e1201 = albedo_est;
            let _e1202 = gtao_multi_bounce(_e1200, _e1201);
            ao_mb = _e1202;
            let _e1204 = gtao;
            bent_n = normalize(((_e1204.yzw * 2f) - vec3(1f)));
            let _e1213 = bent_n;
            bn_open = clamp(((_e1213.z * 0.5f) + 0.5f), 0.25f, 1f);
            let _e1224 = bn_open;
            let _e1226 = ao_vis;
            let _e1228 = opt;
            bn_mod = mix(1f, mix(_e1224, 1f, _e1226), (clamp(_e1228.sota_p.w, 0f, 1f) * 0.35f));
            let _e1238 = c_lin;
            lum_lin = dot(_e1238, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1247 = lum_lin;
            emissive_keep = (1f / (1f + (max((_e1247 - 1.5f), 0f) * 1.4f)));
            let _e1257 = opt;
            let _e1263 = emissive_keep;
            ao_amt = (clamp(_e1257.modern_p.x, 0f, 1f) * _e1263);
            let _e1266 = c_lin;
            let _e1269 = ao_mb;
            let _e1270 = bn_mod;
            let _e1272 = ao_amt;
            c_lin = (_e1266 * mix(vec3(1f), (_e1269 * _e1270), vec3(_e1272)));
        }
    }
    let _e1276 = opt;
    if (_e1276.sota_p.y > 0.001f) {
        {
            let _e1281 = opt;
            sstep = (_e1281.texel_size.xy * 1.5f);
            let _e1287 = v_uv_1;
            let _e1293 = textureSample(sscs_tex_tex, sscs_tex_smp, clamp(_e1287, vec2(0.001f), vec2(0.999f)));
            sscs_c = _e1293.x;
            let _e1296 = sscs_c;
            sscs_acc = (_e1296 * 2f);
            let _e1302 = pix_dist;
            z_tol_s = max((_e1302 * 0.04f), 0.35f);
            loop {
                let _e1326 = i_3;
                if !((_e1326 < 4i)) {
                    break;
                }
                {
                    let _e1333 = v_uv_1;
                    let _e1334 = i_3;
                    let _e1336 = soffs[_e1334];
                    let _e1337 = sstep;
                    suv_2 = clamp((_e1333 + (_e1336 * _e1337)), vec2(0.001f), vec2(0.999f));
                    let _e1346 = suv_2;
                    let _e1347 = rev_z_4;
                    let _e1348 = linear_depth_m(_e1346, _e1347);
                    sd_1 = _e1348;
                    let _e1350 = sd_1;
                    let _e1351 = pix_dist;
                    let _e1355 = z_tol_s;
                    w_3 = f32(exp((-(abs((_e1350 - _e1351))) / _e1355)));
                    let _e1360 = sscs_acc;
                    let _e1361 = suv_2;
                    let _e1362 = textureSample(sscs_tex_tex, sscs_tex_smp, _e1361);
                    let _e1364 = w_3;
                    sscs_acc = (_e1360 + (_e1362.x * _e1364));
                    let _e1367 = sscs_w;
                    let _e1368 = w_3;
                    sscs_w = (_e1367 + _e1368);
                }
                continuing {
                    let _e1330 = i_3;
                    i_3 = (_e1330 + 1i);
                }
            }
            let _e1370 = sscs_acc;
            let _e1371 = sscs_w;
            sscs = clamp((_e1370 / _e1371), 0f, 1f);
            let _e1377 = c_lin;
            lum_lin_1 = dot(_e1377, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1386 = lum_lin_1;
            emissive_keep_1 = (1f / (1f + (max((_e1386 - 1.4f), 0f) * 1.2f)));
            let _e1396 = c_lin;
            let _e1398 = sscs;
            let _e1399 = opt;
            let _e1405 = emissive_keep_1;
            c_lin = (_e1396 * mix(1f, _e1398, (clamp(_e1399.sota_p.y, 0f, 1f) * _e1405)));
        }
    }
    let _e1409 = opt;
    if (_e1409.phase_b.y > 0.5f) {
        {
            let _e1414 = opt;
            let _e1417 = opt;
            vstep = max(_e1414.phase_b.zw, (_e1417.texel_size.xy * 2f));
            let _e1447 = pix_dist;
            z_tol = max((_e1447 * 0.12f), 2f);
            loop {
                let _e1455 = i_4;
                if !((_e1455 < 4i)) {
                    break;
                }
                {
                    let _e1462 = v_uv_1;
                    let _e1463 = i_4;
                    let _e1465 = boffs[_e1463];
                    let _e1466 = vstep;
                    suv_3 = clamp((_e1462 + (_e1465 * _e1466)), vec2(0.001f), vec2(0.999f));
                    let _e1475 = suv_3;
                    let _e1476 = rev_z_4;
                    let _e1477 = linear_depth_m(_e1475, _e1476);
                    sd_2 = _e1477;
                    let _e1479 = sd_2;
                    let _e1480 = pix_dist;
                    let _e1484 = z_tol;
                    w_4 = f32(exp((-(abs((_e1479 - _e1480))) / _e1484)));
                    let _e1489 = vol_acc;
                    let _e1490 = suv_3;
                    let _e1491 = textureSample(vol_tex_tex, vol_tex_smp, _e1490);
                    let _e1492 = w_4;
                    vol_acc = (_e1489 + (_e1491 * _e1492));
                    let _e1495 = w_sum;
                    let _e1496 = w_4;
                    w_sum = (_e1495 + _e1496);
                }
                continuing {
                    let _e1459 = i_4;
                    i_4 = (_e1459 + 1i);
                }
            }
            let _e1498 = w_sum;
            if (_e1498 > 0.0001f) {
                let _e1501 = vol_acc;
                let _e1502 = w_sum;
                local_8 = (_e1501 / vec4(_e1502));
            } else {
                let _e1505 = v_uv_1;
                let _e1506 = textureSample(vol_tex_tex, vol_tex_smp, _e1505);
                local_8 = _e1506;
            }
            let _e1508 = local_8;
            vol_s = _e1508;
            let _e1510 = c_lin;
            let _e1511 = vol_s;
            let _e1517 = vol_s;
            let _e1522 = exp_scale_1;
            c_lin = ((_e1510 * clamp(_e1511.w, 0.55f, 1f)) + (max(_e1517.xyz, vec3(0f)) * _e1522));
        }
    } else {
        let _e1525 = oflags;
        let _e1530 = opt;
        let _e1536 = opt;
        if ((((_e1525 & 4u) != 0u) && (_e1530.sun.z > 0.01f)) && (_e1536.sun.w > 0.005f)) {
            {
                let _e1542 = opt;
                sun_uv = _e1542.sun.xy;
                let _e1546 = v_uv_1;
                let _e1547 = sun_uv;
                let _e1549 = aspect;
                sun_dist = length(((_e1546 - _e1547) * vec2<f32>(_e1549, 1f)));
                let _e1555 = sun_dist;
                radial_falloff = exp((-(_e1555) * 2.4f));
                let _e1561 = radial_falloff;
                let _e1562 = opt;
                let _e1566 = opt;
                ray_weight = (((_e1561 * _e1562.sun.z) * _e1566.sun.w) * 0.85f);
                let _e1573 = ray_weight;
                if (_e1573 > 0.004f) {
                    {
                        let _e1576 = sun_uv;
                        let _e1577 = v_uv_1;
                        to_sun = ((_e1576 - _e1577) * 0.45f);
                        let _e1582 = to_sun;
                        ray_len = length(_e1582);
                        let _e1585 = ray_len;
                        if (_e1585 > 0.36f) {
                            let _e1588 = to_sun;
                            let _e1590 = ray_len;
                            to_sun = (_e1588 * (0.36f / _e1590));
                        }
                        let _e1593 = to_sun;
                        delta = (_e1593 * 0.125f);
                        let _e1599 = gl_FragCoord_1;
                        bp = (vec2<i32>(_e1599.xy) & vec2(3i));
                        let _e1606 = bp;
                        let _e1610 = bp;
                        bi = ((_e1606.y * 4i) + _e1610.x);
                        let _e1632 = bi;
                        let _e1634 = bayer16_[_e1632];
                        sub = _e1634;
                        let _e1636 = v_uv_1;
                        let _e1637 = delta;
                        let _e1638 = sub;
                        sample_uv = (_e1636 + (_e1637 * _e1638));
                        loop {
                            let _e1651 = i_5;
                            if !((_e1651 < 8i)) {
                                break;
                            }
                            {
                                let _e1658 = sample_uv;
                                let _e1662 = sample_uv;
                                let _e1667 = sample_uv;
                                let _e1672 = sample_uv;
                                if ((((_e1658.x < 0.001f) || (_e1662.x > 0.999f)) || (_e1667.y < 0.001f)) || (_e1672.y > 0.999f)) {
                                    break;
                                }
                                let _e1677 = sample_uv;
                                let _e1678 = textureSample(depth_tex_tex, depth_tex_smp, _e1677);
                                sz = _e1678.x;
                                let _e1681 = rev_z_4;
                                if _e1681 {
                                    let _e1685 = sz;
                                    local_9 = (1f - smoothstep(0.00004f, 0.00035f, _e1685));
                                } else {
                                    let _e1690 = sz;
                                    local_9 = smoothstep(0.99965f, 0.99996f, _e1690);
                                }
                                let _e1693 = local_9;
                                sky_w = _e1693;
                                let _e1695 = sky_w;
                                if (_e1695 > 0.005f) {
                                    {
                                        let _e1698 = sample_uv;
                                        let _e1699 = textureSample(aux_tex, aux_smp, _e1698);
                                        b_sky = _e1699.xyz;
                                        let _e1702 = b_sky;
                                        b_lum = clamp(dot(_e1702, vec3<f32>(0.299f, 0.587f, 0.114f)), 0f, 2f);
                                        let _e1712 = illum;
                                        let _e1713 = opt;
                                        let _e1718 = b_lum;
                                        let _e1722 = sky_w;
                                        let _e1723 = decay;
                                        illum = (_e1712 + ((_e1713.sun_color.xyz * (0.35f + (0.65f * _e1718))) * (_e1722 * _e1723)));
                                    }
                                }
                                let _e1727 = w_norm;
                                let _e1728 = decay;
                                w_norm = (_e1727 + _e1728);
                                let _e1730 = decay;
                                decay = (_e1730 * 0.84f);
                                let _e1733 = sample_uv;
                                let _e1734 = delta;
                                sample_uv = (_e1733 + _e1734);
                            }
                            continuing {
                                let _e1655 = i_5;
                                i_5 = (_e1655 + 1i);
                            }
                        }
                        let _e1736 = illum;
                        let _e1737 = w_norm;
                        illum = (_e1736 / vec3(max(_e1737, 1f)));
                        let _e1742 = c_lin;
                        let _e1743 = illum;
                        let _e1744 = ray_weight;
                        c_lin = (_e1742 + (_e1743 * _e1744));
                    }
                }
            }
        }
    }
    let _e1747 = oflags;
    let _e1752 = opt;
    let _e1758 = opt;
    if ((((_e1747 & 8u) != 0u) && (_e1752.sun.z > 0.01f)) && (_e1758.sun_color.w > 0.005f)) {
        {
            let _e1764 = opt;
            sun_uv_1 = _e1764.sun.xy;
            let _e1768 = sun_uv_1;
            let _e1773 = sun_uv_1;
            let _e1778 = sun_uv_1;
            let _e1784 = sun_uv_1;
            if ((((_e1768.x > -0.15f) && (_e1773.x < 1.15f)) && (_e1778.y > -0.15f)) && (_e1784.y < 1.15f)) {
                {
                    let _e1789 = aspect;
                    asp = vec2<f32>(_e1789, 1f);
                    let _e1793 = v_uv_1;
                    let _e1794 = sun_uv_1;
                    let _e1796 = asp;
                    d_sun = ((_e1793 - _e1794) * _e1796);
                    let _e1799 = d_sun;
                    r_sun = length(_e1799);
                    let _e1804 = sun_uv_1;
                    axis = (vec2(0.5f) - _e1804);
                    let _e1807 = v_uv_1;
                    let _e1810 = axis;
                    let _e1815 = asp;
                    g_dist0_ = length(((_e1807 - (vec2(0.5f) + (_e1810 * 0.45f))) * _e1815));
                    let _e1819 = v_uv_1;
                    let _e1822 = axis;
                    let _e1827 = asp;
                    g_dist1_ = length(((_e1819 - (vec2(0.5f) + (_e1822 * 0.92f))) * _e1827));
                    let _e1831 = v_uv_1;
                    let _e1834 = axis;
                    let _e1839 = asp;
                    g_dist2_ = length(((_e1831 - (vec2(0.5f) + (_e1834 * 1.48f))) * _e1839));
                    let _e1843 = r_sun;
                    let _e1846 = g_dist0_;
                    let _e1847 = g_dist1_;
                    let _e1848 = g_dist2_;
                    if ((_e1843 < 0.75f) || (min(_e1846, min(_e1847, _e1848)) < 0.085f)) {
                        {
                            let _e1856 = opt;
                            let _e1860 = res_scale;
                            o_1 = (_e1856.texel_size.xy * (5f * _e1860));
                            let _e1864 = unocc;
                            let _e1865 = sun_uv_1;
                            let _e1871 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e1865, vec2(0.002f), vec2(0.998f)));
                            let _e1873 = rev_z_4;
                            let _e1874 = is_sky_depth(_e1871.x, _e1873);
                            if _e1874 {
                                local_10 = 0.4f;
                            } else {
                                local_10 = 0f;
                            }
                            let _e1878 = local_10;
                            unocc = (_e1864 + _e1878);
                            let _e1880 = unocc;
                            let _e1881 = sun_uv_1;
                            let _e1882 = o_1;
                            let _e1892 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e1881 + vec2<f32>(_e1882.x, 0f)), vec2(0.002f), vec2(0.998f)));
                            let _e1894 = rev_z_4;
                            let _e1895 = is_sky_depth(_e1892.x, _e1894);
                            if _e1895 {
                                local_11 = 0.15f;
                            } else {
                                local_11 = 0f;
                            }
                            let _e1899 = local_11;
                            unocc = (_e1880 + _e1899);
                            let _e1901 = unocc;
                            let _e1902 = sun_uv_1;
                            let _e1903 = o_1;
                            let _e1913 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e1902 - vec2<f32>(_e1903.x, 0f)), vec2(0.002f), vec2(0.998f)));
                            let _e1915 = rev_z_4;
                            let _e1916 = is_sky_depth(_e1913.x, _e1915);
                            if _e1916 {
                                local_12 = 0.15f;
                            } else {
                                local_12 = 0f;
                            }
                            let _e1920 = local_12;
                            unocc = (_e1901 + _e1920);
                            let _e1922 = unocc;
                            let _e1923 = sun_uv_1;
                            let _e1925 = o_1;
                            let _e1934 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e1923 + vec2<f32>(0f, _e1925.y)), vec2(0.002f), vec2(0.998f)));
                            let _e1936 = rev_z_4;
                            let _e1937 = is_sky_depth(_e1934.x, _e1936);
                            if _e1937 {
                                local_13 = 0.15f;
                            } else {
                                local_13 = 0f;
                            }
                            let _e1941 = local_13;
                            unocc = (_e1922 + _e1941);
                            let _e1943 = unocc;
                            let _e1944 = sun_uv_1;
                            let _e1946 = o_1;
                            let _e1955 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e1944 - vec2<f32>(0f, _e1946.y)), vec2(0.002f), vec2(0.998f)));
                            let _e1957 = rev_z_4;
                            let _e1958 = is_sky_depth(_e1955.x, _e1957);
                            if _e1958 {
                                local_14 = 0.15f;
                            } else {
                                local_14 = 0f;
                            }
                            let _e1962 = local_14;
                            unocc = (_e1943 + _e1962);
                            let _e1966 = unocc;
                            let _e1968 = opt;
                            let _e1972 = opt;
                            flare_vis = ((smoothstep(0.35f, 0.9f, _e1966) * _e1968.sun.z) * _e1972.sun_color.w);
                            let _e1977 = flare_vis;
                            if (_e1977 > 0.005f) {
                                {
                                    let _e1980 = r_sun;
                                    let _e1987 = r_sun;
                                    halo = ((exp((-(_e1980) * 4.2f)) * 0.34f) + (exp((-(_e1987) * 11f)) * 0.24f));
                                    let _e1996 = d_sun;
                                    let _e2003 = d_sun;
                                    streak = ((exp((-(abs(_e1996.y)) * 72f)) * exp((-(abs(_e2003.x)) * 2.8f))) * 0.26f);
                                    let _e2014 = opt;
                                    let _e2017 = halo;
                                    let _e2018 = streak;
                                    flare = (_e2014.sun_color.xyz * (_e2017 + _e2018));
                                    let _e2024 = pix_dist;
                                    fg_atten = smoothstep(2.5f, 9.5f, _e2024);
                                    let _e2027 = fg_atten;
                                    if (_e2027 > 0.01f) {
                                        {
                                            let _e2035 = g_dist0_;
                                            let _e2036 = g_dist1_;
                                            let _e2037 = g_dist2_;
                                            g_d = array<f32, 3>(_e2035, _e2036, _e2037);
                                            loop {
                                                let _e2056 = i_6;
                                                if !((_e2056 < 3i)) {
                                                    break;
                                                }
                                                {
                                                    let _e2063 = i_6;
                                                    let _e2065 = g_d[_e2063];
                                                    gd = _e2065;
                                                    let _e2067 = i_6;
                                                    let _e2069 = g_rad[_e2067];
                                                    w_r = (_e2069 * 0.2f);
                                                    let _e2073 = gd;
                                                    let _e2074 = i_6;
                                                    let _e2076 = g_rad[_e2074];
                                                    let _e2080 = w_r;
                                                    ring_r = exp(-(pow(((_e2073 - (_e2076 * 0.96f)) / _e2080), 2f)));
                                                    let _e2087 = gd;
                                                    let _e2088 = i_6;
                                                    let _e2090 = g_rad[_e2088];
                                                    let _e2092 = w_r;
                                                    ring_g = exp(-(pow(((_e2087 - _e2090) / _e2092), 2f)));
                                                    let _e2099 = gd;
                                                    let _e2100 = i_6;
                                                    let _e2102 = g_rad[_e2100];
                                                    let _e2106 = w_r;
                                                    ring_b = exp(-(pow(((_e2099 - (_e2102 * 1.04f)) / _e2106), 2f)));
                                                    let _e2113 = flare;
                                                    let _e2114 = i_6;
                                                    let _e2116 = g_col[_e2114];
                                                    let _e2117 = ring_r;
                                                    let _e2118 = ring_g;
                                                    let _e2119 = ring_b;
                                                    let _e2123 = fg_atten;
                                                    flare = (_e2113 + ((_e2116 * vec3<f32>(_e2117, _e2118, _e2119)) * (0.045f * _e2123)));
                                                }
                                                continuing {
                                                    let _e2060 = i_6;
                                                    i_6 = (_e2060 + 1i);
                                                }
                                            }
                                            let _e2127 = v_uv_1;
                                            let _e2128 = procedural_lens_dirt(_e2127);
                                            let _e2129 = r_sun;
                                            let _e2137 = fg_atten;
                                            dirt = (((_e2128 * exp((-(_e2129) * 2.4f))) * 0.045f) * _e2137);
                                            let _e2140 = flare;
                                            let _e2141 = opt;
                                            let _e2144 = dirt;
                                            flare = (_e2140 + (_e2141.sun_color.xyz * _e2144));
                                        }
                                    }
                                    let _e2147 = c_lin;
                                    let _e2148 = flare;
                                    let _e2149 = flare_vis;
                                    c_lin = (_e2147 + (_e2148 * _e2149));
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    let _e2152 = flags_1;
    if ((_e2152 & 1u) != 0u) {
        {
            let _e2157 = v_uv_1;
            let _e2163 = textureSample(aux_tex, aux_smp, clamp(_e2157, vec2(0.001f), vec2(0.999f)));
            bloom_rgb = _e2163.xyz;
            let _e2166 = bloom_rgb;
            let _e2169 = bloom_rgb;
            let _e2170 = wgsl_isnan_1(_e2169);
            bloom_rgb = select(_e2166, vec3(0f), _e2170);
            let _e2172 = bloom_rgb;
            let _e2175 = bloom_rgb;
            let _e2176 = wgsl_isinf_1(_e2175);
            bloom_rgb = select(_e2172, vec3(0f), _e2176);
            let _e2178 = bloom_rgb;
            bloom_rgb = clamp(_e2178, vec3(0f), vec3(8f));
            let _e2184 = c_lin;
            let _e2185 = bloom_rgb;
            let _e2186 = p;
            c_lin = (_e2184 + (_e2185 * _e2186.bloom_p.y));
        }
    }
    let _e2191 = opt;
    tm_mode = i32((_e2191.sota_p.x + 0.5f));
    let _e2199 = tm_mode;
    if (_e2199 == 1i) {
        {
            let _e2202 = c_lin;
            let _e2205 = tonemap_agx((_e2202 * 2.5f));
            t_7 = _e2205;
        }
    } else {
        let _e2206 = tm_mode;
        if (_e2206 == 2i) {
            {
                let _e2209 = c_lin;
                let _e2212 = tonemap_gt_filmic((_e2209 * 2.3f));
                t_7 = _e2212;
            }
        } else {
            let _e2213 = tm_mode;
            if (_e2213 == 3i) {
                {
                    let _e2216 = c_lin;
                    let _e2219 = tonemap_pbr_neutral((_e2216 * 2.2f));
                    t_7 = _e2219;
                }
            } else {
                {
                    let _e2220 = p;
                    let _e2226 = hable(vec3(max(_e2220.abc.w, 0.05f)));
                    denom = max(_e2226, vec3(0.0001f));
                    let _e2231 = c_lin;
                    let _e2232 = hable(_e2231);
                    let _e2233 = denom;
                    t_7 = clamp((_e2232 / _e2233), vec3(0f), vec3(1f));
                }
            }
        }
    }
    let _e2240 = flags_1;
    let _e2245 = opt;
    if (((_e2240 & 2u) != 0u) && (_e2245.modern_p.z > 0.001f)) {
        {
            let _e2251 = opt;
            n = max(_e2251.modern_p.y, 2f);
            let _e2257 = opt;
            if (_e2257.vig_top_rot.w > 1.5f) {
                let _e2262 = opt;
                local_15 = _e2262.vig_top_rot.w;
            } else {
                let _e2265 = n;
                local_15 = _e2265;
            }
            let _e2267 = local_15;
            m_1 = _e2267;
            let _e2269 = t_7;
            t_perc = sqrt(clamp(_e2269, vec3(0f), vec3(1f)));
            let _e2277 = t_perc;
            let _e2278 = n;
            let _e2281 = m_1;
            let _e2285 = m_1;
            uvw = ((_e2277 * ((_e2278 - 1f) / _e2281)) + vec3((0.5f / _e2285)));
            let _e2290 = uvw;
            let _e2291 = textureSample(lut3d_tex, lut3d_smp, _e2290);
            lut_perc = clamp(_e2291.xyz, vec3(0f), vec3(1f));
            let _e2299 = t_7;
            let _e2300 = lut_perc;
            let _e2301 = lut_perc;
            let _e2303 = opt;
            t_7 = mix(_e2299, (_e2300 * _e2301), vec3(clamp(_e2303.modern_p.z, 0f, 1f)));
        }
    }
    let _e2311 = p;
    vig_scale = clamp(_e2311.mode.w, 0f, 1f);
    let _e2318 = oflags;
    let _e2323 = vig_scale;
    if (((_e2318 & 32u) != 0u) && (_e2323 > 0.001f)) {
        {
            let _e2327 = t_7;
            s_1 = sqrt(max(_e2327, vec3(0f)));
            let _e2333 = opt;
            if (_e2333.vig_top_col.w > 0.001f) {
                {
                    let _e2338 = v_uv_1;
                    let _e2339 = opt;
                    let _e2341 = opt;
                    let _e2345 = eval_rotated_vignette(_e2338, _e2339.vig_top_geom, _e2341.vig_top_rot, -1f);
                    m_top = _e2345;
                    let _e2347 = m_top;
                    let _e2348 = opt;
                    let _e2352 = vig_scale;
                    a_top = clamp(((_e2347 * _e2348.vig_top_col.w) * _e2352), 0f, 1f);
                    let _e2358 = s_1;
                    let _e2362 = opt;
                    target_top = clamp(((_e2358 - vec3(1f)) + _e2362.vig_top_col.xyz), vec3(0f), vec3(1f));
                    let _e2372 = s_1;
                    let _e2373 = target_top;
                    let _e2374 = a_top;
                    s_1 = mix(_e2372, _e2373, vec3(_e2374));
                }
            }
            let _e2377 = opt;
            if (_e2377.vig_bot_col.w > 0.001f) {
                {
                    let _e2382 = v_uv_1;
                    let _e2383 = opt;
                    let _e2385 = opt;
                    let _e2388 = eval_rotated_vignette(_e2382, _e2383.vig_bot_geom, _e2385.vig_bot_rot, 1f);
                    m_bot = _e2388;
                    let _e2390 = m_bot;
                    let _e2391 = opt;
                    let _e2395 = vig_scale;
                    a_bot = clamp(((_e2390 * _e2391.vig_bot_col.w) * _e2395), 0f, 1f);
                    let _e2401 = s_1;
                    let _e2405 = opt;
                    target_bot = clamp(((_e2401 - vec3(1f)) + _e2405.vig_bot_col.xyz), vec3(0f), vec3(1f));
                    let _e2415 = s_1;
                    let _e2416 = target_bot;
                    let _e2417 = a_bot;
                    s_1 = mix(_e2415, _e2416, vec3(_e2417));
                }
            }
            let _e2420 = s_1;
            let _e2421 = s_1;
            t_7 = (_e2420 * _e2421);
        }
    } else {
        let _e2423 = vig_scale;
        if (_e2423 > 0.001f) {
            {
                let _e2426 = v_uv_1;
                q_2 = ((_e2426 - vec2(0.5f)) * 2f);
                let _e2433 = q_2;
                let _e2434 = q_2;
                r2_1 = dot(_e2433, _e2434);
                let _e2439 = vig_scale;
                let _e2441 = r2_1;
                vig = clamp((1f - ((0.14f * _e2439) * pow((_e2441 * 0.5f), 1.6f))), 0.72f, 1f);
                let _e2452 = t_7;
                let _e2453 = vig;
                t_7 = (_e2452 * _e2453);
            }
        }
    }
    let _e2455 = opt;
    if (_e2455.flags_near.z > 0.01f) {
        let _e2460 = opt;
        local_16 = _e2460.flags_near.z;
    } else {
        local_16 = 1f;
    }
    let _e2465 = local_16;
    contrast = _e2465;
    let _e2467 = opt;
    bright_off = _e2467.flags_near.w;
    let _e2471 = t_7;
    let _e2475 = contrast;
    let _e2478 = bright_off;
    t_7 = clamp((((_e2471 - vec3(0.5f)) * _e2475) + vec3((0.5f + _e2478))), vec3(0f), vec3(1f));
    let _e2487 = t_7;
    let _e2488 = p;
    l_1 = dot(_e2487, _e2488.desat.xyz);
    let _e2493 = l_1;
    let _e2495 = t_7;
    let _e2496 = p;
    t_7 = mix(vec3(_e2493), _e2495, vec3(_e2496.desat.w));
    let _e2501 = opt;
    if (_e2501.dof.w > 0.001f) {
        {
            let _e2506 = t_7;
            let _e2512 = t_7;
            let _e2518 = t_7;
            sep = clamp(vec3<f32>(dot(_e2506, vec3<f32>(0.393f, 0.769f, 0.189f)), dot(_e2512, vec3<f32>(0.349f, 0.686f, 0.168f)), dot(_e2518, vec3<f32>(0.272f, 0.534f, 0.131f))), vec3(0f), vec3(1f));
            let _e2531 = t_7;
            let _e2532 = sep;
            let _e2533 = opt;
            t_7 = mix(_e2531, _e2532, vec3(clamp(_e2533.dof.w, 0f, 1f)));
        }
    }
    let _e2541 = t_7;
    let _e2542 = p;
    t_7 = clamp((_e2541 * _e2542.balance.xyz), vec3(0f), vec3(1f));
    let _e2551 = opt;
    vm_alpha = clamp(_e2551.vig_bot_rot.w, 0f, 1f);
    let _e2558 = vm_alpha;
    if (_e2558 > 0.01f) {
        {
            let _e2563 = half_h;
            let _e2565 = aspect;
            half_w_1 = min((_e2563 * (3.6f / _e2565)), 0.24f);
            let _e2575 = v_uv_1;
            let _e2576 = m_center;
            let _e2578 = aspect;
            p_m = ((_e2575 - _e2576) * vec2<f32>(_e2578, 1f));
            let _e2583 = half_w_1;
            let _e2584 = aspect;
            let _e2586 = half_h;
            b_in = vec2<f32>((_e2583 * _e2584), _e2586);
            let _e2593 = p_m;
            let _e2595 = b_in;
            let _e2596 = r_in;
            q_in = (abs(_e2593) - (_e2595 - vec2(_e2596)));
            let _e2601 = q_in;
            let _e2606 = q_in;
            let _e2608 = q_in;
            let _e2614 = r_in;
            sd_in = ((length(max(_e2601, vec2(0f))) + min(max(_e2606.x, _e2608.y), 0f)) - _e2614);
            let _e2617 = sd_in;
            let _e2618 = bezel_w;
            sd_out = (_e2617 - _e2618);
            let _e2621 = sd_out;
            if (_e2621 < 0.02f) {
                {
                    let _e2624 = opt;
                    aa = max((_e2624.texel_size.y * 1.35f), 0.0008f);
                    let _e2635 = sd_out;
                    let _e2642 = vm_alpha;
                    shadow_a = (((1f - smoothstep(0f, 0.018f, max(_e2635, 0f))) * 0.45f) * _e2642);
                    let _e2645 = t_7;
                    let _e2647 = shadow_a;
                    t_7 = (_e2645 * (1f - _e2647));
                    let _e2651 = aa;
                    let _e2653 = aa;
                    let _e2654 = sd_out;
                    let _e2657 = vm_alpha;
                    bezel_cov = ((1f - smoothstep(-(_e2651), _e2653, _e2654)) * _e2657);
                    let _e2660 = bezel_cov;
                    if (_e2660 > 0.001f) {
                        {
                            let _e2664 = half_h;
                            let _e2666 = bezel_w;
                            let _e2668 = half_h;
                            let _e2669 = bezel_w;
                            let _e2671 = p_m;
                            top_sheen = ((1f - smoothstep((-(_e2664) - _e2666), (_e2668 + _e2669), _e2671.y)) * 0.025f);
                            let _e2681 = sd_in;
                            rim_hi = ((1f - smoothstep(0f, 0.0022f, abs(_e2681))) * 0.16f);
                            let _e2692 = top_sheen;
                            let _e2693 = rim_hi;
                            bezel_col = (vec3<f32>(0.026f, 0.03f, 0.038f) + vec3((_e2692 + _e2693)));
                            let _e2699 = aa;
                            let _e2701 = aa;
                            let _e2702 = sd_in;
                            glass_cov = (1f - smoothstep(-(_e2699), _e2701, _e2702));
                            let _e2706 = bezel_col;
                            mirror_col = _e2706;
                            let _e2708 = glass_cov;
                            if (_e2708 > 0.001f) {
                                {
                                    let _e2711 = v_uv_1;
                                    let _e2713 = m_center;
                                    let _e2715 = half_w_1;
                                    let _e2719 = half_w_1;
                                    local_u = clamp(((_e2711.x - (_e2713.x - _e2715)) / max((2f * _e2719), 0.0001f)), 0f, 1f);
                                    let _e2728 = v_uv_1;
                                    let _e2730 = m_center;
                                    let _e2732 = half_h;
                                    let _e2736 = half_h;
                                    local_v = clamp(((_e2728.y - (_e2730.y - _e2732)) / max((2f * _e2736), 0.0001f)), 0f, 1f);
                                    let _e2747 = local_u;
                                    let _e2751 = local_v;
                                    muv = vec2<f32>(mix(0.662f, 0.338f, _e2747), mix(0.02f, 0.98f, _e2751));
                                    let _e2755 = muv;
                                    let _e2756 = textureSample(virtual_mirror_tex_tex, virtual_mirror_tex_smp, _e2755);
                                    let _e2761 = exp_scale_1;
                                    m_lin = (max(_e2756.xyz, vec3(0f)) * _e2761);
                                    let _e2765 = tm_mode;
                                    if (_e2765 == 1i) {
                                        {
                                            let _e2768 = m_lin;
                                            let _e2771 = tonemap_agx((_e2768 * 2.5f));
                                            m_tm = _e2771;
                                        }
                                    } else {
                                        let _e2772 = tm_mode;
                                        if (_e2772 == 2i) {
                                            {
                                                let _e2775 = m_lin;
                                                let _e2778 = tonemap_gt_filmic((_e2775 * 2.3f));
                                                m_tm = _e2778;
                                            }
                                        } else {
                                            let _e2779 = tm_mode;
                                            if (_e2779 == 3i) {
                                                {
                                                    let _e2782 = m_lin;
                                                    let _e2785 = tonemap_pbr_neutral((_e2782 * 2.2f));
                                                    m_tm = _e2785;
                                                }
                                            } else {
                                                {
                                                    let _e2786 = p;
                                                    let _e2792 = hable(vec3(max(_e2786.abc.w, 0.05f)));
                                                    denom_1 = max(_e2792, vec3(0.0001f));
                                                    let _e2797 = m_lin;
                                                    let _e2798 = hable(_e2797);
                                                    let _e2799 = denom_1;
                                                    m_tm = clamp((_e2798 / _e2799), vec3(0f), vec3(1f));
                                                }
                                            }
                                        }
                                    }
                                    let _e2806 = flags_1;
                                    let _e2811 = opt;
                                    if (((_e2806 & 2u) != 0u) && (_e2811.modern_p.z > 0.001f)) {
                                        {
                                            let _e2817 = opt;
                                            n_1 = max(_e2817.modern_p.y, 2f);
                                            let _e2823 = opt;
                                            if (_e2823.vig_top_rot.w > 1.5f) {
                                                let _e2828 = opt;
                                                local_17 = _e2828.vig_top_rot.w;
                                            } else {
                                                let _e2831 = n_1;
                                                local_17 = _e2831;
                                            }
                                            let _e2833 = local_17;
                                            m_2 = _e2833;
                                            let _e2835 = m_tm;
                                            m_perc = sqrt(clamp(_e2835, vec3(0f), vec3(1f)));
                                            let _e2843 = m_perc;
                                            let _e2844 = n_1;
                                            let _e2847 = m_2;
                                            let _e2851 = m_2;
                                            uvw_1 = ((_e2843 * ((_e2844 - 1f) / _e2847)) + vec3((0.5f / _e2851)));
                                            let _e2856 = uvw_1;
                                            let _e2857 = textureSample(lut3d_tex, lut3d_smp, _e2856);
                                            lut_perc_1 = clamp(_e2857.xyz, vec3(0f), vec3(1f));
                                            let _e2865 = m_tm;
                                            let _e2866 = lut_perc_1;
                                            let _e2867 = lut_perc_1;
                                            let _e2869 = opt;
                                            m_tm = mix(_e2865, (_e2866 * _e2867), vec3(clamp(_e2869.modern_p.z, 0f, 1f)));
                                        }
                                    }
                                    let _e2877 = m_tm;
                                    let _e2881 = contrast;
                                    let _e2884 = bright_off;
                                    m_tm = clamp((((_e2877 - vec3(0.5f)) * _e2881) + vec3((0.5f + _e2884))), vec3(0f), vec3(1f));
                                    let _e2893 = m_tm;
                                    let _e2894 = p;
                                    ml = dot(_e2893, _e2894.desat.xyz);
                                    let _e2899 = ml;
                                    let _e2901 = m_tm;
                                    let _e2902 = p;
                                    m_tm = mix(vec3(_e2899), _e2901, vec3(_e2902.desat.w));
                                    let _e2907 = m_tm;
                                    let _e2908 = p;
                                    m_tm = clamp(((_e2907 * _e2908.balance.xyz) * vec3<f32>(0.95f, 0.97f, 0.99f)), vec3(0f), vec3(1f));
                                    let _e2924 = local_v;
                                    edge_vig = (1f - (0.14f * pow(abs(((_e2924 * 2f) - 1f)), 3f)));
                                    let _e2935 = bezel_col;
                                    let _e2936 = m_tm;
                                    let _e2937 = edge_vig;
                                    let _e2939 = glass_cov;
                                    mirror_col = mix(_e2935, (_e2936 * _e2937), vec3(_e2939));
                                }
                            }
                            let _e2942 = t_7;
                            let _e2943 = mirror_col;
                            let _e2944 = bezel_cov;
                            t_7 = mix(_e2942, _e2943, vec3(_e2944));
                        }
                    }
                }
            }
        }
    }
    let _e2947 = t_7;
    disp = sqrt(max(_e2947, vec3(0f)));
    let _e2953 = opt;
    if (abs(_e2953.display_p.x) > 0.00001f) {
        {
            let _e2959 = opt;
            g_1 = exp2((-(clamp(_e2959.display_p.x, -0.35f, 0.35f)) * 1.8f));
            let _e2971 = disp;
            let _e2972 = g_1;
            disp = clamp(pow(_e2971, vec3(_e2972)), vec3(0f), vec3(1f));
        }
    }
    let _e2980 = disp;
    let _e2981 = opt;
    out_color = vec4<f32>(_e2980.x, _e2980.y, _e2980.z, _e2981.modern_p.w);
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
