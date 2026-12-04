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

@id(0) override kPostCompositeOnly: bool = false;
@id(1) override kPostEnableSota: bool = true;
@id(2) override kPostHableOnly: bool = false;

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
    let _e81 = p;
    A = _e81.abc.x;
    let _e85 = p;
    B = _e85.abc.y;
    let _e89 = p;
    C = _e89.abc.z;
    let _e93 = p;
    D = _e93.def.x;
    let _e97 = p;
    E = _e97.def.y;
    let _e101 = p;
    F = _e101.def.z;
    let _e105 = x_1;
    let _e106 = A;
    let _e107 = x_1;
    let _e109 = C;
    let _e110 = B;
    let _e115 = D;
    let _e116 = E;
    let _e120 = x_1;
    let _e121 = A;
    let _e122 = x_1;
    let _e124 = B;
    let _e128 = D;
    let _e129 = F;
    let _e134 = E;
    let _e135 = F;
    return ((((_e105 * ((_e106 * _e107) + vec3((_e109 * _e110)))) + vec3((_e115 * _e116))) / ((_e120 * ((_e121 * _e122) + vec3(_e124))) + vec3((_e128 * _e129)))) - vec3((_e134 / _e135)));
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
    let _e81 = color_1;
    color_1 = max(_e81, vec3(0f));
    let _e119 = kAgxInset;
    let _e120 = color_1;
    v_8 = (_e119 * _e120);
    let _e128 = v_8;
    let _e133 = kMinEv;
    let _e135 = kMaxEv;
    v_8 = clamp(log2(max(_e128, vec3(0.000001f))), vec3(_e133), vec3(_e135));
    let _e138 = v_8;
    let _e139 = kMinEv;
    let _e142 = kMaxEv;
    let _e143 = kMinEv;
    v_8 = ((_e138 - vec3(_e139)) / vec3((_e142 - _e143)));
    let _e147 = v_8;
    let _e148 = v_8;
    v2_ = (_e147 * _e148);
    let _e151 = v2_;
    let _e152 = v2_;
    v4_ = (_e151 * _e152);
    let _e156 = v4_;
    let _e158 = v2_;
    let _e161 = v4_;
    let _e163 = v_8;
    let _e167 = v4_;
    let _e171 = v2_;
    let _e173 = v_8;
    let _e177 = v2_;
    let _e181 = v_8;
    v_8 = ((((((((15.5f * _e156) * _e158) - ((40.14f * _e161) * _e163)) + (31.96f * _e167)) - ((6.868f * _e171) * _e173)) + (0.4298f * _e177)) + (0.1191f * _e181)) - vec3(0.00232f));
    let _e187 = kAgxOutset;
    let _e188 = v_8;
    out_srgb = clamp((_e187 * _e188), vec3(0f), vec3(1f));
    let _e196 = out_srgb;
    return pow(_e196, vec3(2.2f));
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
    let _e93 = P;
    let _e94 = m;
    let _e96 = l;
    let _e98 = a;
    l0_ = (((_e93 - _e94) * _e96) / _e98);
    let _e101 = m;
    let _e102 = l0_;
    S0_ = (_e101 + _e102);
    let _e105 = m;
    let _e106 = a;
    let _e107 = l0_;
    S1_ = (_e105 + (_e106 * _e107));
    let _e111 = a;
    let _e112 = P;
    let _e114 = P;
    let _e115 = S1_;
    C2_ = ((_e111 * _e112) / (_e114 - _e115));
    let _e119 = C2_;
    let _e121 = P;
    CP = (-(_e119) / _e121);
    let _e124 = x_3;
    x_3 = max(_e124, 0f);
    let _e129 = m;
    let _e130 = x_3;
    w0_ = (1f - smoothstep(0f, _e129, _e130));
    let _e134 = m;
    let _e135 = l0_;
    let _e137 = x_3;
    w2_ = step((_e134 + _e135), _e137);
    let _e141 = w0_;
    let _e143 = w2_;
    w1_ = ((1f - _e141) - _e143);
    let _e146 = m;
    let _e147 = x_3;
    let _e148 = m;
    let _e150 = c;
    let _e153 = b;
    T = ((_e146 * pow((_e147 / _e148), _e150)) + _e153);
    let _e156 = P;
    let _e157 = P;
    let _e158 = S1_;
    let _e160 = CP;
    let _e161 = x_3;
    let _e162 = S0_;
    S = (_e156 - ((_e157 - _e158) * exp((_e160 * (_e161 - _e162)))));
    let _e169 = m;
    let _e170 = a;
    let _e171 = x_3;
    let _e172 = m;
    L = (_e169 + (_e170 * (_e171 - _e172)));
    let _e177 = T;
    let _e178 = w0_;
    let _e180 = L;
    let _e181 = w1_;
    let _e184 = S;
    let _e185 = w2_;
    return clamp((((_e177 * _e178) + (_e180 * _e181)) + (_e184 * _e185)), 0f, 1f);
}

fn tonemap_gt_filmic(color_2: vec3<f32>) -> vec3<f32> {
    var color_3: vec3<f32>;

    color_3 = color_2;
    let _e81 = color_3;
    let _e83 = gt_filmic_channel(_e81.x);
    let _e84 = color_3;
    let _e86 = gt_filmic_channel(_e84.y);
    let _e87 = color_3;
    let _e89 = gt_filmic_channel(_e87.z);
    return vec3<f32>(_e83, _e86, _e89);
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
    let _e81 = color_5;
    color_5 = max(_e81, vec3(0f));
    let _e91 = color_5;
    let _e93 = color_5;
    let _e95 = color_5;
    x_4 = min(_e91.x, min(_e93.y, _e95.z));
    let _e100 = x_4;
    if (_e100 < 0.08f) {
        let _e103 = x_4;
        let _e105 = x_4;
        let _e107 = x_4;
        local = (_e103 - ((6.25f * _e105) * _e107));
    } else {
        local = 0.04f;
    }
    let _e112 = local;
    offset = _e112;
    let _e114 = color_5;
    let _e115 = offset;
    color_5 = (_e114 - vec3(_e115));
    let _e118 = color_5;
    let _e120 = color_5;
    let _e122 = color_5;
    peak = max(_e118.x, max(_e120.y, _e122.z));
    let _e127 = peak;
    let _e128 = startCompression;
    if (_e127 < _e128) {
        let _e130 = color_5;
        return clamp(_e130, vec3(0f), vec3(1f));
    }
    let _e137 = startCompression;
    d = (1f - _e137);
    let _e141 = d;
    let _e142 = d;
    let _e144 = peak;
    let _e145 = d;
    let _e147 = startCompression;
    newPeak = (1f - ((_e141 * _e142) / ((_e144 + _e145) - _e147)));
    let _e152 = color_5;
    let _e153 = newPeak;
    let _e154 = peak;
    color_5 = (_e152 * (_e153 / max(_e154, 0.000001f)));
    let _e161 = desaturation;
    let _e162 = peak;
    let _e163 = newPeak;
    g = (1f - (1f / ((_e161 * (_e162 - _e163)) + 1f)));
    let _e171 = color_5;
    let _e172 = newPeak;
    let _e174 = g;
    return clamp(mix(_e171, vec3(_e172), vec3(_e174)), vec3(0f), vec3(1f));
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
    let _e84 = albedo_approx_1;
    a_1 = ((2.0404f * _e84) - vec3(0.3324f));
    let _e92 = albedo_approx_1;
    b_1 = ((-4.7951f * _e92) + vec3(0.6417f));
    let _e99 = albedo_approx_1;
    c_1 = ((2.7552f * _e99) + vec3(0.6903f));
    let _e105 = visibility_1;
    v_9 = clamp(_e105, 0f, 1f);
    let _e110 = v_9;
    let _e112 = v_9;
    let _e113 = a_1;
    let _e115 = b_1;
    let _e117 = v_9;
    let _e119 = c_1;
    let _e121 = v_9;
    return max(vec3(_e110), (((((_e112 * _e113) + _e115) * _e117) + _e119) * _e121));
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

    let _e79 = p;
    flags = u32((_e79.bloom_p.z + 0.5f));
    let _e86 = flags;
    if ((_e86 & 4u) == 0u) {
        let _e91 = p;
        return _e91.def.w;
    }
    let _e96 = textureSample(lum_adapt_tex, lum_adapt_smp, vec2(0.5f));
    raw_l = _e96.x;
    let _e99 = raw_l;
    let _e100 = wgsl_isnan(_e99);
    let _e101 = raw_l;
    let _e102 = wgsl_isinf(_e101);
    if (_e100 || _e102) {
        raw_l = 0.25f;
    }
    let _e105 = raw_l;
    L_1 = max(_e105, 0f);
    let _e109 = p;
    keys = (_e109.exp_keys * 0.003921569f);
    let _e116 = p;
    ev_curve = _e116.exp_ev.x;
    let _e120 = L_1;
    let _e121 = keys;
    if (_e120 <= _e121.x) {
        {
            let _e124 = p;
            ev_curve = _e124.exp_ev.x;
        }
    } else {
        let _e127 = L_1;
        let _e128 = keys;
        if (_e127 <= _e128.y) {
            {
                let _e131 = L_1;
                let _e132 = keys;
                let _e135 = keys;
                let _e137 = keys;
                t = clamp(((_e131 - _e132.x) / max((_e135.y - _e137.x), 0.000001f)), 0f, 1f);
                let _e147 = p;
                let _e150 = p;
                let _e153 = t;
                ev_curve = mix(_e147.exp_ev.x, _e150.exp_ev.y, _e153);
            }
        } else {
            let _e155 = L_1;
            let _e156 = keys;
            if (_e155 <= _e156.z) {
                {
                    let _e159 = L_1;
                    let _e160 = keys;
                    let _e163 = keys;
                    let _e165 = keys;
                    t_1 = clamp(((_e159 - _e160.y) / max((_e163.z - _e165.y), 0.000001f)), 0f, 1f);
                    let _e175 = p;
                    let _e178 = p;
                    let _e181 = t_1;
                    ev_curve = mix(_e175.exp_ev.y, _e178.exp_ev.z, _e181);
                }
            } else {
                let _e183 = L_1;
                let _e184 = keys;
                if (_e183 <= _e184.w) {
                    {
                        let _e187 = L_1;
                        let _e188 = keys;
                        let _e191 = keys;
                        let _e193 = keys;
                        t_2 = clamp(((_e187 - _e188.z) / max((_e191.w - _e193.z), 0.000001f)), 0f, 1f);
                        let _e203 = p;
                        let _e206 = p;
                        let _e209 = t_2;
                        ev_curve = mix(_e203.exp_ev.z, _e206.exp_ev.w, _e209);
                    }
                } else {
                    {
                        let _e211 = p;
                        ev_curve = _e211.exp_ev.w;
                    }
                }
            }
        }
    }
    let _e214 = ev_curve;
    let _e215 = p;
    ev_total = clamp((_e214 + _e215.def.w), -2f, 6f);
    let _e224 = ev_total;
    return exp2(_e224);
}

fn raw_scene(uv: vec2<f32>) -> vec3<f32> {
    var uv_1: vec2<f32>;
    var c_2: vec3<f32>;

    uv_1 = uv;
    let _e81 = uv_1;
    let _e87 = textureSample(src_tex, src_smp, clamp(_e81, vec2(0.001f), vec2(0.999f)));
    c_2 = _e87.xyz;
    let _e90 = c_2;
    let _e93 = c_2;
    let _e94 = wgsl_isnan_1(_e93);
    c_2 = select(_e90, vec3(0f), _e94);
    let _e96 = c_2;
    let _e99 = c_2;
    let _e100 = wgsl_isinf_1(_e99);
    c_2 = select(_e96, vec3(0f), _e100);
    let _e102 = c_2;
    return clamp(_e102, vec3(0f), vec3(64f));
}

fn is_sky_depth(z: f32, rev_z: bool) -> bool {
    var z_1: f32;
    var rev_z_1: bool;
    var local_1: bool;

    z_1 = z;
    rev_z_1 = rev_z;
    let _e83 = rev_z_1;
    if _e83 {
        let _e84 = z_1;
        local_1 = (_e84 <= 0.0001f);
    } else {
        let _e87 = z_1;
        local_1 = (_e87 >= 0.9999f);
    }
    let _e91 = local_1;
    return _e91;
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
    let _e83 = uv_3;
    let _e89 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e83, vec2(0.001f), vec2(0.999f)));
    z_2 = _e89.x;
    let _e92 = opt;
    near_p = max(_e92.flags_near.y, 0.05f);
    let _e98 = rev_z_3;
    if _e98 {
        {
            let _e99 = z_2;
            if (_e99 <= 0.00001f) {
                local_2 = 100000f;
            } else {
                let _e103 = near_p;
                let _e104 = z_2;
                local_2 = (_e103 / _e104);
            }
            let _e107 = local_2;
            return _e107;
        }
    }
    let _e110 = near_p;
    let _e111 = far_p;
    let _e113 = far_p;
    let _e114 = z_2;
    let _e115 = far_p;
    let _e116 = near_p;
    return ((_e110 * _e111) / max((_e113 - (_e114 * (_e115 - _e116))), 0.0001f));
}

fn ign_noise(px: vec2<f32>) -> f32 {
    var px_1: vec2<f32>;
    var k: vec2<f32> = vec2<f32>(0.06711056f, 0.00583715f);

    px_1 = px;
    let _e86 = px_1;
    let _e87 = k;
    return fract((52.982918f * fract(dot(_e86, _e87))));
}

fn soft_depth_compare(za: f32, zb: f32) -> f32 {
    var za_1: f32;
    var zb_1: f32;
    var soft_z: f32;

    za_1 = za;
    zb_1 = zb;
    let _e84 = za_1;
    let _e85 = zb_1;
    soft_z = max((0.06f * min(_e84, _e85)), 0.25f);
    let _e92 = za_1;
    let _e93 = zb_1;
    let _e95 = soft_z;
    return clamp((1f - ((_e92 - _e93) / _e95)), 0f, 1f);
}

fn cone_weight(d_1: f32, v_10: f32) -> f32 {
    var d_2: f32;
    var v_11: f32;

    d_2 = d_1;
    v_11 = v_10;
    let _e83 = v_11;
    if (_e83 <= 0.00001f) {
        return 0f;
    }
    let _e88 = d_2;
    let _e89 = v_11;
    return clamp((1f - (_e88 / _e89)), 0f, 1f);
}

fn cylinder_weight(d_3: f32, v_12: f32) -> f32 {
    var d_4: f32;
    var v_13: f32;

    d_4 = d_3;
    v_13 = v_12;
    let _e83 = v_13;
    if (_e83 <= 0.00001f) {
        return 0f;
    }
    let _e89 = v_13;
    let _e92 = v_13;
    let _e94 = d_4;
    return (1f - smoothstep((0.95f * _e89), (1.05f * _e92), _e94));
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
    let _e87 = uv_5;
    let _e88 = geom_1;
    d_5 = (_e87 - _e88.xy);
    let _e92 = rot_1;
    let _e94 = d_5;
    let _e97 = rot_1;
    let _e99 = d_5;
    let _e103 = rot_1;
    let _e106 = d_5;
    let _e109 = rot_1;
    let _e111 = d_5;
    r = vec2<f32>(((_e92.x * _e94.x) + (_e97.y * _e99.y)), ((-(_e103.y) * _e106.x) + (_e109.x * _e111.y)));
    let _e120 = r;
    let _e122 = half_sign_1;
    half_w = smoothstep(-0.04f, 0.04f, (_e120.y * _e122));
    let _e126 = geom_1;
    scale = max(_e126.zw, vec2(0f));
    let _e132 = r;
    let _e133 = scale;
    vp = (_e132 * _e133);
    let _e136 = rot_1;
    vig_power = max(_e136.z, 0.25f);
    let _e141 = vp;
    let _e142 = vp;
    let _e146 = vig_power;
    let _e151 = half_w;
    return (clamp(pow(max(dot(_e141, _e142), 0f), _e146), 0f, 1f) * _e151);
}

fn hash12_(q: vec2<f32>) -> f32 {
    var q_1: vec2<f32>;
    var p3_: vec3<f32>;

    q_1 = q;
    let _e81 = q_1;
    p3_ = fract((vec3<f32>(_e81.xyx) * 0.1031f));
    let _e88 = p3_;
    let _e89 = p3_;
    let _e90 = p3_;
    p3_ = (_e88 + vec3(dot(_e89, (_e90.yzx + vec3(33.33f)))));
    let _e98 = p3_;
    let _e100 = p3_;
    let _e103 = p3_;
    return fract(((_e98.x + _e100.y) * _e103.z));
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
    let _e81 = uv_7;
    g1_ = floor((_e81 * vec2<f32>(18f, 11f)));
    let _e88 = uv_7;
    f1_ = (fract((_e88 * vec2<f32>(18f, 11f))) - vec2(0.5f));
    let _e98 = g1_;
    let _e99 = hash12_(_e98);
    r1_ = _e99;
    let _e104 = f1_;
    let _e105 = g1_;
    let _e109 = hash12_((_e105 + vec2(7.1f)));
    let _e110 = g1_;
    let _e114 = hash12_((_e110 + vec2(19.3f)));
    let _e126 = r1_;
    speck1_ = ((1f - smoothstep(0.05f, 0.32f, length((_e104 - ((vec2<f32>(_e109, _e114) - vec2(0.5f)) * 0.45f))))) * step(0.74f, _e126));
    let _e130 = uv_7;
    g2_ = floor((_e130 * vec2<f32>(9f, 6f)));
    let _e137 = uv_7;
    f2_ = (fract((_e137 * vec2<f32>(9f, 6f))) - vec2(0.5f));
    let _e147 = g2_;
    let _e151 = hash12_((_e147 + vec2(41f)));
    r2_ = _e151;
    let _e156 = f2_;
    let _e161 = r2_;
    smudge = (((1f - smoothstep(0.05f, 0.45f, length(_e156))) * step(0.78f, _e161)) * 0.65f);
    let _e167 = speck1_;
    let _e170 = smudge;
    return clamp(((_e167 * 0.7f) + _e170), 0f, 1f);
}

fn main_1() {
    var local_3: i32;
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
    var local_4: f32;
    var pix_dist: f32;
    var local_5: vec2<i32>;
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
    var local_6: vec4<f32>;
    var w_ssr: f32;
    var diff_floor: vec3<f32>;
    var res_scale: f32;
    var aspect: f32;
    var focal_d: f32;
    var focal_rng: f32;
    var local_7: f32;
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
    var local_8: f32;
    var w_3: f32;
    var local_9: i32;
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
    var local_10: f32;
    var car_mask: f32;
    var span: vec2<f32>;
    var acc_4: vec3<f32> = vec3(0f);
    var k_1: i32 = 0i;
    var t_6: f32;
    var to_edge: vec2<f32>;
    var r_1: f32;
    var protect_m_1: f32;
    var local_11: f32;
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
    var local_12: vec4<f32>;
    var ao_vis: f32;
    var albedo_est: vec3<f32>;
    var ao_mb: vec3<f32>;
    var bn_raw: vec3<f32>;
    var bn_len: f32;
    var local_13: vec3<f32>;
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
    var local_14: vec4<f32>;
    var vol_s: vec4<f32>;
    var sun_uv: vec2<f32>;
    var sun_dist: f32;
    var radial_falloff: f32;
    var ray_weight: f32;
    var local_15: i32;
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
    var local_16: f32;
    var sky_w: f32;
    var local_17: vec3<f32>;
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
    var local_18: f32;
    var local_19: f32;
    var local_20: f32;
    var local_21: f32;
    var local_22: f32;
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
    var local_23: i32;
    var tm_mode: i32;
    var t_7: vec3<f32>;
    var denom: vec3<f32>;
    var n: f32;
    var local_24: f32;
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
    var local_25: f32;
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
    var local_26: f32;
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

    if kPostCompositeOnly {
        local_3 = 2i;
    } else {
        let _e80 = p;
        local_3 = i32((_e80.mode.x + 0.5f));
    }
    let _e87 = local_3;
    mode = _e87;
    let _e90 = mode;
    if (!(kPostCompositeOnly) && (_e90 == 3i)) {
        {
            let _e94 = p;
            t_3 = _e94.mode.yz;
            let _e98 = v_uv_1;
            let _e99 = t_3;
            let _e102 = t_3;
            let _e107 = raw_scene((_e98 + vec2<f32>(-(_e99.x), -(_e102.y))));
            s0_ = sqrt(min(max(vec3<f32>(_e107), vec3(0f)), vec3(16f)));
            let _e117 = v_uv_1;
            let _e118 = t_3;
            let _e120 = t_3;
            let _e125 = raw_scene((_e117 + vec2<f32>(_e118.x, -(_e120.y))));
            s1_ = sqrt(min(max(vec3<f32>(_e125), vec3(0f)), vec3(16f)));
            let _e135 = v_uv_1;
            let _e136 = t_3;
            let _e139 = t_3;
            let _e143 = raw_scene((_e135 + vec2<f32>(-(_e136.x), _e139.y)));
            s2_ = sqrt(min(max(vec3<f32>(_e143), vec3(0f)), vec3(16f)));
            let _e153 = v_uv_1;
            let _e154 = t_3;
            let _e156 = t_3;
            let _e160 = raw_scene((_e153 + vec2<f32>(_e154.x, _e156.y)));
            s3_ = sqrt(min(max(vec3<f32>(_e160), vec3(0f)), vec3(16f)));
            let _e171 = s0_;
            let _e172 = s1_;
            let _e174 = s2_;
            let _e176 = s3_;
            avg_sqrt = (0.25f * (((_e171 + _e172) + _e174) + _e176));
            let _e180 = avg_sqrt;
            let _e181 = avg_sqrt;
            c_3 = (_e180 * _e181);
            let _e184 = c_3;
            lum = dot(_e184, vec3<f32>(0.2125f, 0.7154f, 0.0721f));
            let _e191 = opt;
            w_inner = _e191.display_p.y;
            let _e195 = opt;
            w_outer = _e195.display_p.z;
            let _e201 = w_outer;
            let _e202 = w_inner;
            if (_e201 > (_e202 + 0.0001f)) {
                {
                    let _e207 = v_uv_1;
                    dv = (0.5f - abs((_e207.y - 0.5f)));
                    let _e214 = dv;
                    let _e215 = w_inner;
                    let _e217 = w_outer;
                    let _e218 = w_inner;
                    u = clamp(((_e214 - _e215) / (_e217 - _e218)), 0f, 1f);
                    let _e225 = u;
                    let _e226 = u;
                    let _e230 = u;
                    w = ((_e225 * _e226) * (3f - (2f * _e230)));
                }
            }
            let _e234 = lum;
            let _e235 = w;
            let _e237 = w;
            out_color = vec4<f32>((_e234 * _e235), _e237, 0f, 1f);
            return;
        }
    }
    let _e242 = mode;
    if (!(kPostCompositeOnly) && (_e242 == 4i)) {
        {
            loop {
                let _e252 = y;
                if !((_e252 < 8i)) {
                    break;
                }
                {
                    x_5 = 0i;
                    loop {
                        let _e261 = x_5;
                        if !((_e261 < 8i)) {
                            break;
                        }
                        {
                            let _e268 = x_5;
                            let _e270 = y;
                            uv_8 = ((vec2<f32>(f32(_e268), f32(_e270)) + vec2(0.5f)) / vec2(8f));
                            let _e280 = uv_8;
                            let _e281 = textureSample(src_tex, src_smp, _e280);
                            s = _e281.xy;
                            let _e284 = sum_l;
                            let _e285 = s;
                            sum_l = (_e284 + _e285.x);
                            let _e288 = sum_w;
                            let _e289 = s;
                            sum_w = (_e288 + _e289.y);
                        }
                        continuing {
                            let _e265 = x_5;
                            x_5 = (_e265 + 1i);
                        }
                    }
                }
                continuing {
                    let _e256 = y;
                    y = (_e256 + 1i);
                }
            }
            let _e292 = sum_l;
            let _e293 = sum_w;
            l_frame = (_e292 / max(_e293, 0.0001f));
            let _e298 = l_frame;
            let _e299 = wgsl_isnan(_e298);
            let _e300 = l_frame;
            let _e301 = wgsl_isinf(_e300);
            if (_e299 || _e301) {
                l_frame = 0.25f;
            }
            let _e304 = l_frame;
            l_frame = clamp(_e304, 0.0001f, 16f);
            let _e310 = textureSample(aux_tex, aux_smp, vec2(0.5f));
            l_prev = _e310.x;
            let _e313 = l_prev;
            let _e314 = wgsl_isnan(_e313);
            let _e315 = l_prev;
            let _e316 = wgsl_isinf(_e315);
            let _e318 = l_prev;
            if ((_e314 || _e316) || (_e318 <= 0f)) {
                let _e322 = l_frame;
                l_prev = _e322;
            }
            let _e323 = l_prev;
            l_prev = clamp(_e323, 0.0001f, 16f);
            let _e327 = p;
            alpha = clamp(_e327.mode.w, 0f, 1f);
            let _e334 = l_prev;
            let _e335 = l_frame;
            let _e336 = alpha;
            l_adapt = clamp(mix(_e334, _e335, _e336), 0.0001f, 16f);
            let _e342 = l_adapt;
            let _e343 = l_frame;
            out_color = vec4<f32>(_e342, _e343, 0f, 1f);
            return;
        }
    }
    let _e348 = mode;
    if (!(kPostCompositeOnly) && (_e348 == 0i)) {
        {
            let _e352 = eval_auto_exposure();
            exp_scale = _e352;
            let _e354 = p;
            t_4 = _e354.mode.yz;
            let _e359 = v_uv_1;
            let _e360 = t_4;
            let _e363 = t_4;
            let _e368 = raw_scene((_e359 + vec2<f32>(-(_e360.x), -(_e363.y))));
            let _e369 = v_uv_1;
            let _e370 = t_4;
            let _e372 = t_4;
            let _e377 = raw_scene((_e369 + vec2<f32>(_e370.x, -(_e372.y))));
            let _e379 = v_uv_1;
            let _e380 = t_4;
            let _e383 = t_4;
            let _e387 = raw_scene((_e379 + vec2<f32>(-(_e380.x), _e383.y)));
            let _e389 = v_uv_1;
            let _e390 = t_4;
            let _e392 = t_4;
            let _e396 = raw_scene((_e389 + vec2<f32>(_e390.x, _e392.y)));
            let _e399 = exp_scale;
            c_4 = ((0.25f * (((_e368 + _e377) + _e387) + _e396)) * _e399);
            let _e402 = c_4;
            lum_1 = dot(_e402, vec3<f32>(0.2125f, 0.7154f, 0.0721f));
            let _e409 = p;
            cutoff = max(_e409.bloom_p.x, 0.01f);
            let _e415 = p;
            lo_g = max(_e415.bloom_p.w, 0f);
            let _e421 = p;
            hi_g = max(_e421.balance.w, 0.01f);
            let _e427 = lo_g;
            let _e428 = lum_1;
            let _e430 = hi_g;
            let _e431 = lum_1;
            let _e432 = cutoff;
            let _e435 = lo_g;
            let _e436 = cutoff;
            mapped = max((_e427 * _e428), ((_e430 * (_e431 - _e432)) + (_e435 * _e436)));
            let _e441 = c_4;
            let _e442 = mapped;
            let _e443 = lum_1;
            let _e448 = cutoff;
            bright = max(((_e441 * (_e442 / max(_e443, 0.0001f))) - vec3(_e448)), vec3(0f));
            let _e455 = bright;
            out_color = vec4<f32>(_e455.x, _e455.y, _e455.z, 1f);
            return;
        }
    }
    let _e462 = mode;
    if (!(kPostCompositeOnly) && (_e462 == 1i)) {
        {
            let _e476 = v_uv_1;
            let _e477 = textureSample(src_tex, src_smp, _e476);
            let _e481 = w_1[0];
            c_5 = (_e477.xyz * _e481);
            loop {
                let _e486 = i;
                if !((_e486 < 3i)) {
                    break;
                }
                {
                    let _e493 = c_5;
                    let _e494 = v_uv_1;
                    let _e495 = p;
                    let _e498 = i;
                    let _e500 = o[_e498];
                    let _e503 = textureSample(src_tex, src_smp, (_e494 + (_e495.mode.yz * _e500)));
                    let _e505 = i;
                    let _e507 = w_1[_e505];
                    c_5 = (_e493 + (_e503.xyz * _e507));
                    let _e510 = c_5;
                    let _e511 = v_uv_1;
                    let _e512 = p;
                    let _e515 = i;
                    let _e517 = o[_e515];
                    let _e520 = textureSample(src_tex, src_smp, (_e511 - (_e512.mode.yz * _e517)));
                    let _e522 = i;
                    let _e524 = w_1[_e522];
                    c_5 = (_e510 + (_e520.xyz * _e524));
                }
                continuing {
                    let _e490 = i;
                    i = (_e490 + 1i);
                }
            }
            let _e527 = c_5;
            out_color = vec4<f32>(_e527.x, _e527.y, _e527.z, 1f);
            return;
        }
    }
    let _e534 = mode;
    if (!(kPostCompositeOnly) && (_e534 == 5i)) {
        {
            let _e538 = v_uv_1;
            let _e539 = textureSample(src_tex, src_smp, _e538);
            let _e541 = p;
            cur = (_e539.xyz * _e541.mode.y);
            let _e546 = v_uv_1;
            let _e547 = textureSample(aux_tex, aux_smp, _e546);
            let _e549 = p;
            prev = (_e547.xyz * _e549.mode.z);
            let _e554 = cur;
            let _e555 = prev;
            let _e556 = (_e554 + _e555);
            out_color = vec4<f32>(_e556.x, _e556.y, _e556.z, 1f);
            return;
        }
    }
    let _e562 = p;
    flags_1 = u32((_e562.bloom_p.z + 0.5f));
    let _e569 = opt;
    oflags = u32((_e569.flags_near.x + 0.5f));
    let _e576 = oflags;
    rev_z_4 = ((_e576 & 16u) != 0u);
    let _e582 = eval_auto_exposure();
    exp_scale_1 = _e582;
    let _e584 = v_uv_1;
    let _e590 = textureSample(src_tex, src_smp, clamp(_e584, vec2(0.001f), vec2(0.999f)));
    scene_rgba = _e590;
    let _e592 = scene_rgba;
    scene_raw = min(max(_e592.xyz, vec3(0f)), vec3(64f));
    let _e601 = scene_rgba;
    scene_gloss = clamp(_e601.w, 0f, 1f);
    let _e607 = oflags;
    let _e612 = opt;
    let _e617 = opt;
    let _e623 = opt;
    let _e629 = opt;
    if (((_e607 & 11u) != 0u) || (kPostEnableSota && ((((_e612.phase_b.x > 0.001f) || (_e617.phase_b.y > 0.5f)) || (_e623.modern_p.x > 0.001f)) || (_e629.sota_p.y > 0.001f)))) {
        let _e637 = v_uv_1;
        let _e638 = rev_z_4;
        let _e639 = linear_depth_m(_e637, _e638);
        local_4 = _e639;
    } else {
        local_4 = 100f;
    }
    let _e642 = local_4;
    pix_dist = _e642;
    if kPostEnableSota {
        let _e645 = textureDimensions(depth_tex_tex, 0i);
        local_5 = vec2<i32>(_e645);
    } else {
        local_5 = vec2(1i);
    }
    let _e650 = local_5;
    depth_sz = _e650;
    let _e652 = opt;
    if (kPostEnableSota && (_e652.phase_b.x > 0.001f)) {
        {
            let _e659 = textureDimensions(ssr_tex_tex, 0i);
            ssr_sz = vec2<i32>(_e659);
            let _e663 = ssr_sz;
            let _e667 = ssr_sz;
            let _e669 = depth_sz;
            if ((_e663.x > 1i) && (_e667.x < _e669.x)) {
                {
                    let _e673 = ssr_sz;
                    lr_size = vec2<f32>(_e673);
                    let _e677 = lr_size;
                    lr_inv = (vec2(1f) / max(_e677, vec2(1f)));
                    let _e684 = v_uv_1;
                    let _e685 = lr_size;
                    lr_coord = ((_e684 * _e685) - vec2(0.5f));
                    let _e691 = lr_coord;
                    lr_base = floor(_e691);
                    let _e694 = lr_coord;
                    let _e695 = lr_base;
                    f = clamp((_e694 - _e695), vec2(0f), vec2(1f));
                    let _e718 = f;
                    let _e722 = f;
                    let _e726 = f;
                    let _e729 = f;
                    let _e734 = f;
                    let _e737 = f;
                    let _e740 = f;
                    let _e742 = f;
                    sp_w = array<f32, 4>(((1f - _e718.x) * (1f - _e722.y)), (_e726.x * (1f - _e729.y)), ((1f - _e734.x) * _e737.y), (_e740.x * _e742.y));
                    let _e747 = pix_dist;
                    z_tol = max((_e747 * 0.06f), 0.35f);
                    loop {
                        let _e765 = i_1;
                        if !((_e765 < 4i)) {
                            break;
                        }
                        {
                            let _e772 = lr_base;
                            let _e773 = i_1;
                            let _e775 = kTapOff[_e773];
                            let _e777 = lr_inv;
                            suv = clamp(((_e772 + _e775) * _e777), vec2(0.001f), vec2(0.999f));
                            let _e785 = suv;
                            let _e786 = rev_z_4;
                            let _e787 = linear_depth_m(_e785, _e786);
                            sd = _e787;
                            let _e789 = sd;
                            let _e790 = pix_dist;
                            dz = abs((_e789 - _e790));
                            let _e794 = suv;
                            let _e795 = textureSample(ssr_tex_tex, ssr_tex_smp, _e794);
                            sv = _e795;
                            let _e797 = dz;
                            let _e798 = best_dz;
                            if (_e797 < _e798) {
                                {
                                    let _e800 = dz;
                                    best_dz = _e800;
                                    let _e801 = sv;
                                    best_s = _e801;
                                }
                            }
                            let _e802 = i_1;
                            let _e804 = sp_w[_e802];
                            let _e805 = dz;
                            let _e807 = z_tol;
                            w_2 = (_e804 * exp((-(_e805) / _e807)));
                            let _e812 = acc;
                            let _e813 = sv;
                            let _e814 = w_2;
                            acc = (_e812 + (_e813 * f32(_e814)));
                            let _e818 = w_sum;
                            let _e819 = w_2;
                            w_sum = (_e818 + _e819);
                        }
                        continuing {
                            let _e769 = i_1;
                            i_1 = (_e769 + 1i);
                        }
                    }
                    let _e821 = w_sum;
                    if (_e821 > 0.0001f) {
                        let _e824 = acc;
                        let _e825 = w_sum;
                        local_6 = (_e824 / vec4(f32(_e825)));
                    } else {
                        let _e829 = best_s;
                        local_6 = _e829;
                    }
                    let _e831 = local_6;
                    ssr = _e831;
                }
            } else {
                {
                    let _e832 = v_uv_1;
                    let _e838 = textureSample(ssr_tex_tex, ssr_tex_smp, clamp(_e832, vec2(0.001f), vec2(0.999f)));
                    ssr = _e838;
                }
            }
            let _e839 = ssr;
            if (_e839.w > 0.002f) {
                {
                    let _e843 = ssr;
                    let _e845 = opt;
                    w_ssr = clamp((_e843.w * _e845.phase_b.x), 0f, 0.85f);
                    let _e853 = scene_raw;
                    let _e856 = w_ssr;
                    diff_floor = (_e853 * (1f - (0.38f * _e856)));
                    let _e861 = scene_raw;
                    let _e862 = ssr;
                    let _e864 = diff_floor;
                    let _e866 = w_ssr;
                    scene_raw = mix(_e861, max(_e862.xyz, _e864), vec3(_e866));
                }
            }
        }
    }
    let _e870 = opt;
    res_scale = clamp(((1f / max(_e870.texel_size.y, 0.00001f)) / 720f), 0.5f, 6f);
    let _e882 = opt;
    let _e885 = opt;
    aspect = clamp((_e882.texel_size.y / max(_e885.texel_size.x, 0.000001f)), 0.5f, 5f);
    let _e895 = oflags;
    let _e900 = opt;
    if (((_e895 & 2u) != 0u) && (_e900.dof.z > 0.005f)) {
        {
            let _e906 = opt;
            focal_d = max(_e906.dof.x, 2f);
            let _e912 = opt;
            focal_rng = max(_e912.dof.y, 6f);
            let _e918 = oflags;
            if ((_e918 & 128u) != 0u) {
                let _e923 = opt;
                local_7 = _e923.dof.z;
            } else {
                let _e926 = pix_dist;
                let _e927 = focal_d;
                let _e932 = focal_rng;
                let _e938 = opt;
                local_7 = (f32(clamp(((abs((_e926 - _e927)) - 4f) / _e932), 0f, 1f)) * _e938.dof.z);
            }
            let _e943 = local_7;
            coc = _e943;
            let _e945 = coc;
            if (_e945 > 0.02f) {
                {
                    let _e948 = oflags;
                    if ((_e948 & 128u) != 0u) {
                        {
                            let _e953 = opt;
                            let _e956 = coc;
                            let _e959 = res_scale;
                            rad = (_e953.texel_size.xy * ((_e956 * 5f) * _e959));
                            let _e963 = scene_raw;
                            acc_1 = _e963;
                            let _e965 = acc_1;
                            let _e966 = v_uv_1;
                            let _e972 = rad;
                            let _e980 = raw_scene(clamp((_e966 + (vec2<f32>(-0.707f, -0.707f) * _e972)), vec2(0.001f), vec2(0.999f)));
                            acc_1 = (_e965 + _e980);
                            let _e982 = acc_1;
                            let _e983 = v_uv_1;
                            let _e988 = rad;
                            let _e996 = raw_scene(clamp((_e983 + (vec2<f32>(0.707f, -0.707f) * _e988)), vec2(0.001f), vec2(0.999f)));
                            acc_1 = (_e982 + _e996);
                            let _e998 = acc_1;
                            let _e999 = v_uv_1;
                            let _e1004 = rad;
                            let _e1012 = raw_scene(clamp((_e999 + (vec2<f32>(-0.707f, 0.707f) * _e1004)), vec2(0.001f), vec2(0.999f)));
                            acc_1 = (_e998 + _e1012);
                            let _e1014 = acc_1;
                            let _e1015 = v_uv_1;
                            let _e1019 = rad;
                            let _e1027 = raw_scene(clamp((_e1015 + (vec2<f32>(0.707f, 0.707f) * _e1019)), vec2(0.001f), vec2(0.999f)));
                            acc_1 = (_e1014 + _e1027);
                            let _e1029 = scene_raw;
                            let _e1030 = acc_1;
                            let _e1033 = coc;
                            scene_raw = mix(_e1029, (_e1030 * 0.2f), vec3(_e1033));
                        }
                    } else {
                        {
                            let _e1068 = opt;
                            let _e1071 = coc;
                            let _e1074 = res_scale;
                            rad_1 = (_e1068.texel_size.xy * ((_e1071 * 5.5f) * _e1074));
                            let _e1078 = scene_raw;
                            acc_2 = _e1078;
                            loop {
                                let _e1084 = i_2;
                                if !((_e1084 < 8i)) {
                                    break;
                                }
                                {
                                    let _e1091 = v_uv_1;
                                    let _e1092 = i_2;
                                    let _e1094 = poisson[_e1092];
                                    let _e1095 = rad_1;
                                    suv_1 = clamp((_e1091 + (_e1094 * _e1095)), vec2(0.001f), vec2(0.999f));
                                    let _e1104 = suv_1;
                                    let _e1105 = rev_z_4;
                                    let _e1106 = linear_depth_m(_e1104, _e1105);
                                    sd_1 = _e1106;
                                    let _e1108 = sd_1;
                                    let _e1111 = pix_dist;
                                    let _e1113 = pix_dist;
                                    let _e1114 = focal_d;
                                    if (((_e1108 + 1.5f) < _e1111) && (_e1113 > _e1114)) {
                                        local_8 = 0.15f;
                                    } else {
                                        local_8 = 1f;
                                    }
                                    let _e1120 = local_8;
                                    w_3 = _e1120;
                                    let _e1122 = acc_2;
                                    let _e1123 = suv_1;
                                    let _e1124 = raw_scene(_e1123);
                                    let _e1125 = w_3;
                                    acc_2 = (_e1122 + (_e1124 * _e1125));
                                    let _e1128 = wsum;
                                    let _e1129 = w_3;
                                    wsum = (_e1128 + _e1129);
                                }
                                continuing {
                                    let _e1088 = i_2;
                                    i_2 = (_e1088 + 1i);
                                }
                            }
                            let _e1131 = scene_raw;
                            let _e1132 = acc_2;
                            let _e1133 = wsum;
                            let _e1136 = coc;
                            scene_raw = mix(_e1131, (_e1132 / vec3(_e1133)), vec3(_e1136));
                        }
                    }
                }
            }
        }
    }
    let _e1139 = oflags;
    let _e1144 = opt;
    if (((_e1139 & 1u) != 0u) && (_e1144.mblur.z > 0.005f)) {
        {
            if kPostEnableSota {
                let _e1150 = opt;
                local_9 = i32((_e1150.sota_p.z + 0.5f));
            } else {
                local_9 = 0i;
            }
            let _e1158 = local_9;
            mcguire_taps = _e1158;
            let _e1160 = mcguire_taps;
            if (kPostEnableSota && (_e1160 >= 7i)) {
                {
                    let _e1164 = v_uv_1;
                    let _e1170 = textureSample(mblur_neighbor_tex_tex, mblur_neighbor_tex_smp, clamp(_e1164, vec2(0.001f), vec2(0.999f)));
                    vn = _e1170.xy;
                    let _e1173 = opt;
                    shutter = clamp(((_e1173.mblur.z * 0.85f) + 0.2f), 0.15f, 1.15f);
                    let _e1184 = vn;
                    let _e1185 = shutter;
                    vn = (_e1184 * _e1185);
                    let _e1188 = opt;
                    inv_texel = (vec2(1f) / max(_e1188.texel_size.xy, vec2(0.000001f)));
                    let _e1198 = res_scale;
                    max_px = (24f * _e1198);
                    let _e1201 = vn;
                    let _e1202 = inv_texel;
                    vn_px = length((_e1201 * _e1202));
                    let _e1206 = vn_px;
                    let _e1207 = max_px;
                    if (_e1206 > _e1207) {
                        {
                            let _e1209 = vn;
                            let _e1210 = max_px;
                            let _e1211 = vn_px;
                            vn = (_e1209 * (_e1210 / _e1211));
                            let _e1214 = max_px;
                            vn_px = _e1214;
                        }
                    }
                    let _e1215 = vn_px;
                    if (_e1215 > 0.6f) {
                        {
                            let _e1218 = v_uv_1;
                            let _e1219 = textureSample(motion_tex_tex, motion_tex_smp, _e1218);
                            mv_c = _e1219;
                            let _e1221 = mv_c;
                            let _e1223 = shutter;
                            vc = (_e1221.xy * _e1223);
                            let _e1226 = vc;
                            let _e1227 = inv_texel;
                            let _e1230 = max_px;
                            vc_px = min(length((_e1226 * _e1227)), _e1230);
                            let _e1234 = gl_FragCoord_1;
                            let _e1236 = ign_noise(_e1234.xy);
                            let _e1237 = opt;
                            jitter = (fract((_e1236 + (_e1237.texel_size.w * 0.618034f))) - 0.5f);
                            let _e1248 = vc_px;
                            wsum_1 = (1f / max((_e1248 * 0.5f), 0.5f));
                            let _e1255 = scene_raw;
                            acc_3 = _e1255;
                            let _e1257 = acc_3;
                            let _e1258 = wsum_1;
                            acc_3 = (_e1257 * _e1258);
                            let _e1260 = mcguire_taps;
                            n_taps = clamp(_e1260, 7i, 15i);
                            loop {
                                let _e1267 = i_3;
                                let _e1268 = n_taps;
                                if !((_e1267 < _e1268)) {
                                    break;
                                }
                                {
                                    let _e1274 = i_3;
                                    let _e1278 = jitter;
                                    let _e1280 = n_taps;
                                    t_5 = (((((f32(_e1274) + 0.5f) + _e1278) / f32(_e1280)) - 0.5f) * 2f);
                                    let _e1288 = v_uv_1;
                                    let _e1289 = vn;
                                    let _e1290 = t_5;
                                    suv_2 = clamp((_e1288 + (_e1289 * _e1290)), vec2(0.001f), vec2(0.999f));
                                    let _e1299 = suv_2;
                                    let _e1300 = textureSample(motion_tex_tex, motion_tex_smp, _e1299);
                                    mv_s = _e1300;
                                    let _e1302 = mv_s;
                                    ds = _e1302.w;
                                    let _e1305 = mv_s;
                                    let _e1307 = shutter;
                                    vs = (_e1305.xy * _e1307);
                                    let _e1310 = vs;
                                    let _e1311 = inv_texel;
                                    let _e1314 = max_px;
                                    vs_px = min(length((_e1310 * _e1311)), _e1314);
                                    let _e1317 = t_5;
                                    let _e1319 = vn_px;
                                    sample_d_px = (abs(_e1317) * _e1319);
                                    let _e1322 = ds;
                                    let _e1323 = pix_dist;
                                    let _e1324 = soft_depth_compare(_e1322, _e1323);
                                    f_1 = _e1324;
                                    let _e1326 = pix_dist;
                                    let _e1327 = ds;
                                    let _e1328 = soft_depth_compare(_e1326, _e1327);
                                    b_2 = _e1328;
                                    let _e1330 = f_1;
                                    let _e1331 = sample_d_px;
                                    let _e1332 = vs_px;
                                    let _e1333 = cone_weight(_e1331, _e1332);
                                    let _e1335 = b_2;
                                    let _e1336 = sample_d_px;
                                    let _e1337 = vc_px;
                                    let _e1338 = cone_weight(_e1336, _e1337);
                                    let _e1341 = sample_d_px;
                                    let _e1342 = vs_px;
                                    let _e1343 = cylinder_weight(_e1341, _e1342);
                                    let _e1344 = sample_d_px;
                                    let _e1345 = vc_px;
                                    let _e1346 = cylinder_weight(_e1344, _e1345);
                                    ay = (((_e1330 * _e1333) + (_e1335 * _e1338)) + ((_e1343 * _e1346) * 2f));
                                    let _e1352 = suv_2;
                                    let _e1353 = raw_scene(_e1352);
                                    s_col = _e1353;
                                    let _e1355 = acc_3;
                                    let _e1356 = s_col;
                                    let _e1357 = ay;
                                    acc_3 = (_e1355 + (_e1356 * _e1357));
                                    let _e1360 = wsum_1;
                                    let _e1361 = ay;
                                    wsum_1 = (_e1360 + _e1361);
                                }
                                continuing {
                                    let _e1271 = i_3;
                                    i_3 = (_e1271 + 1i);
                                }
                            }
                            let _e1363 = acc_3;
                            let _e1364 = wsum_1;
                            scene_raw = vec3<f32>((_e1363 / vec3(max(_e1364, 0.0001f))));
                        }
                    }
                }
            } else {
                let _e1370 = oflags;
                if ((_e1370 & 64u) != 0u) {
                    {
                        let _e1375 = opt;
                        protect_m = max(_e1375.mblur.w, 0f);
                        let _e1381 = protect_m;
                        if (_e1381 > 0.05f) {
                            let _e1384 = protect_m;
                            let _e1387 = protect_m;
                            let _e1390 = pix_dist;
                            local_10 = f32(smoothstep((_e1384 * 0.75f), (_e1387 * 1.45f), _e1390));
                        } else {
                            local_10 = 1f;
                        }
                        let _e1395 = local_10;
                        car_mask = _e1395;
                        let _e1397 = opt;
                        let _e1400 = opt;
                        let _e1403 = car_mask;
                        span = (_e1397.mblur.xy * (_e1400.mblur.z * _e1403));
                        let _e1407 = span;
                        let _e1408 = span;
                        let _e1410 = opt;
                        let _e1413 = opt;
                        if (dot(_e1407, _e1408) > (dot(_e1410.texel_size.xy, _e1413.texel_size.xy) * 0.25f)) {
                            {
                                loop {
                                    let _e1425 = k_1;
                                    if !((_e1425 < 6i)) {
                                        break;
                                    }
                                    {
                                        let _e1432 = k_1;
                                        t_6 = (((f32(_e1432) + 0.5f) / 6f) - 0.5f);
                                        let _e1441 = acc_4;
                                        let _e1442 = v_uv_1;
                                        let _e1443 = span;
                                        let _e1444 = t_6;
                                        let _e1452 = raw_scene(clamp((_e1442 - (_e1443 * _e1444)), vec2(0.001f), vec2(0.999f)));
                                        acc_4 = (_e1441 + _e1452);
                                    }
                                    continuing {
                                        let _e1429 = k_1;
                                        k_1 = (_e1429 + 1i);
                                    }
                                }
                                let _e1454 = acc_4;
                                scene_raw = (_e1454 / vec3(6f));
                            }
                        }
                    }
                } else {
                    {
                        let _e1458 = v_uv_1;
                        let _e1459 = opt;
                        to_edge = (_e1458 - _e1459.mblur.xy);
                        let _e1464 = to_edge;
                        r_1 = f32(length(_e1464));
                        let _e1468 = opt;
                        protect_m_1 = max(_e1468.mblur.w, 0f);
                        let _e1474 = protect_m_1;
                        if (_e1474 > 0.05f) {
                            let _e1477 = protect_m_1;
                            let _e1480 = protect_m_1;
                            let _e1483 = pix_dist;
                            local_11 = f32(smoothstep((_e1477 * 0.75f), (_e1480 * 1.45f), _e1483));
                        } else {
                            local_11 = 1f;
                        }
                        let _e1488 = local_11;
                        car_mask_1 = _e1488;
                        let _e1492 = r_1;
                        let _e1494 = opt;
                        let _e1498 = car_mask_1;
                        blur_w = ((smoothstep(0.1f, 0.85f, _e1492) * _e1494.mblur.z) * _e1498);
                        let _e1501 = blur_w;
                        if (_e1501 > 0.005f) {
                            {
                                let _e1504 = to_edge;
                                let _e1505 = blur_w;
                                step_uv = (_e1504 * (_e1505 * 0.032f));
                                let _e1510 = scene_raw;
                                acc_5 = (_e1510 * 0.28f);
                                loop {
                                    let _e1518 = k_2;
                                    if !((_e1518 <= 5i)) {
                                        break;
                                    }
                                    {
                                        let _e1525 = k_2;
                                        fk = (f32(_e1525) / 5f);
                                        let _e1533 = fk;
                                        wt = (0.18f * (1f - (0.55f * _e1533)));
                                        let _e1538 = acc_5;
                                        let _e1539 = v_uv_1;
                                        let _e1540 = step_uv;
                                        let _e1541 = fk;
                                        let _e1544 = raw_scene((_e1539 - (_e1540 * _e1541)));
                                        let _e1545 = wt;
                                        acc_5 = (_e1538 + (_e1544 * _e1545));
                                        let _e1548 = wsum_2;
                                        let _e1549 = wt;
                                        wsum_2 = (_e1548 + _e1549);
                                    }
                                    continuing {
                                        let _e1522 = k_2;
                                        k_2 = (_e1522 + 1i);
                                    }
                                }
                                let _e1551 = acc_5;
                                let _e1552 = wsum_2;
                                scene_raw = (_e1551 / vec3(_e1552));
                            }
                        }
                    }
                }
            }
        }
    }
    let _e1555 = scene_raw;
    let _e1556 = exp_scale_1;
    c_lin = (_e1555 * _e1556);
    let _e1559 = opt;
    if (kPostEnableSota && (_e1559.modern_p.x > 0.001f)) {
        {
            let _e1566 = textureDimensions(ao_tex_tex, 0i);
            ao_sz = vec2<i32>(_e1566);
            let _e1570 = ao_sz;
            let _e1574 = ao_sz;
            let _e1576 = depth_sz;
            if ((_e1570.x > 1i) && (_e1574.x < _e1576.x)) {
                {
                    let _e1580 = ao_sz;
                    lr_size_1 = vec2<f32>(_e1580);
                    let _e1584 = lr_size_1;
                    lr_inv_1 = (vec2(1f) / max(_e1584, vec2(1f)));
                    let _e1591 = v_uv_1;
                    let _e1592 = lr_size_1;
                    lr_coord_1 = ((_e1591 * _e1592) - vec2(0.5f));
                    let _e1598 = lr_coord_1;
                    lr_base_1 = floor(_e1598);
                    let _e1601 = lr_coord_1;
                    let _e1602 = lr_base_1;
                    f_2 = clamp((_e1601 - _e1602), vec2(0f), vec2(1f));
                    let _e1625 = f_2;
                    let _e1629 = f_2;
                    let _e1633 = f_2;
                    let _e1636 = f_2;
                    let _e1641 = f_2;
                    let _e1644 = f_2;
                    let _e1647 = f_2;
                    let _e1649 = f_2;
                    sp_w_1 = array<f32, 4>(((1f - _e1625.x) * (1f - _e1629.y)), (_e1633.x * (1f - _e1636.y)), ((1f - _e1641.x) * _e1644.y), (_e1647.x * _e1649.y));
                    let _e1654 = pix_dist;
                    z_tol_1 = max((_e1654 * 0.06f), 0.35f);
                    loop {
                        let _e1675 = i_4;
                        if !((_e1675 < 4i)) {
                            break;
                        }
                        {
                            let _e1682 = lr_base_1;
                            let _e1683 = i_4;
                            let _e1685 = kTapOff_1[_e1683];
                            let _e1687 = lr_inv_1;
                            suv_3 = clamp(((_e1682 + _e1685) * _e1687), vec2(0.001f), vec2(0.999f));
                            let _e1695 = suv_3;
                            let _e1696 = rev_z_4;
                            let _e1697 = linear_depth_m(_e1695, _e1696);
                            sd_2 = _e1697;
                            let _e1699 = sd_2;
                            let _e1700 = pix_dist;
                            dz_1 = abs((_e1699 - _e1700));
                            let _e1704 = suv_3;
                            let _e1705 = textureSample(ao_tex_tex, ao_tex_smp, _e1704);
                            sv_1 = _e1705;
                            let _e1707 = dz_1;
                            let _e1708 = best_dz_1;
                            if (_e1707 < _e1708) {
                                {
                                    let _e1710 = dz_1;
                                    best_dz_1 = _e1710;
                                    let _e1711 = sv_1;
                                    best_a = _e1711;
                                }
                            }
                            let _e1712 = i_4;
                            let _e1714 = sp_w_1[_e1712];
                            let _e1715 = dz_1;
                            let _e1717 = z_tol_1;
                            w_4 = (_e1714 * exp((-(_e1715) / _e1717)));
                            let _e1722 = acc_6;
                            let _e1723 = sv_1;
                            let _e1724 = w_4;
                            acc_6 = (_e1722 + (_e1723 * f32(_e1724)));
                            let _e1728 = w_sum_1;
                            let _e1729 = w_4;
                            w_sum_1 = (_e1728 + _e1729);
                        }
                        continuing {
                            let _e1679 = i_4;
                            i_4 = (_e1679 + 1i);
                        }
                    }
                    let _e1731 = w_sum_1;
                    if (_e1731 > 0.0001f) {
                        let _e1734 = acc_6;
                        let _e1735 = w_sum_1;
                        local_12 = (_e1734 / vec4(f32(_e1735)));
                    } else {
                        let _e1739 = best_a;
                        local_12 = _e1739;
                    }
                    let _e1741 = local_12;
                    gtao = _e1741;
                }
            } else {
                {
                    let _e1742 = v_uv_1;
                    let _e1748 = textureSample(ao_tex_tex, ao_tex_smp, clamp(_e1742, vec2(0.001f), vec2(0.999f)));
                    gtao = _e1748;
                }
            }
            let _e1749 = gtao;
            ao_vis = clamp(_e1749.x, 0f, 1f);
            let _e1755 = c_lin;
            let _e1756 = c_lin;
            albedo_est = clamp((_e1755 / (_e1756 + vec3(0.45f))), vec3(0.02f), vec3(0.92f));
            let _e1767 = ao_vis;
            let _e1768 = albedo_est;
            let _e1769 = gtao_multi_bounce(_e1767, _e1768);
            ao_mb = _e1769;
            let _e1771 = gtao;
            bn_raw = ((vec3<f32>(_e1771.yzw) * 2f) - vec3(1f));
            let _e1780 = bn_raw;
            bn_len = length(_e1780);
            let _e1783 = bn_len;
            if (_e1783 > 0.0001f) {
                let _e1786 = bn_raw;
                let _e1787 = bn_len;
                local_13 = vec3<f32>((_e1786 / vec3(_e1787)));
            } else {
                local_13 = vec3<f32>(0f, 0f, 1f);
            }
            let _e1796 = local_13;
            bent_n = _e1796;
            let _e1798 = bent_n;
            bn_open = clamp(((_e1798.z * 0.5f) + 0.5f), 0.25f, 1f);
            let _e1809 = bn_open;
            let _e1811 = ao_vis;
            let _e1813 = opt;
            bn_mod = mix(1f, mix(_e1809, 1f, _e1811), (clamp(_e1813.sota_p.w, 0f, 1f) * 0.35f));
            let _e1823 = c_lin;
            lum_lin = dot(_e1823, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1834 = lum_lin;
            direct_fade = (1f - (0.65f * smoothstep(0.25f, 1.15f, _e1834)));
            let _e1841 = scene_gloss;
            let _e1845 = lum_lin;
            spec_keep = (1f - ((0.35f * _e1841) * smoothstep(0.2f, 0.85f, _e1845)));
            let _e1852 = lum_lin;
            emissive_keep = (1f / (1f + (max((_e1852 - 1.2f), 0f) * 1.6f)));
            let _e1862 = opt;
            let _e1868 = direct_fade;
            let _e1870 = spec_keep;
            let _e1872 = emissive_keep;
            ao_amt = (((clamp(_e1862.modern_p.x, 0f, 1f) * _e1868) * _e1870) * _e1872);
            let _e1875 = c_lin;
            let _e1878 = ao_mb;
            let _e1879 = bn_mod;
            let _e1881 = ao_amt;
            c_lin = (_e1875 * mix(vec3(1f), (_e1878 * _e1879), vec3(_e1881)));
        }
    }
    let _e1885 = opt;
    if (kPostEnableSota && (_e1885.sota_p.y > 0.001f)) {
        {
            let _e1891 = opt;
            sstep = (_e1891.texel_size.xy * 1.5f);
            let _e1897 = v_uv_1;
            let _e1903 = textureSample(sscs_tex_tex, sscs_tex_smp, clamp(_e1897, vec2(0.001f), vec2(0.999f)));
            sscs_c = _e1903.x;
            let _e1906 = sscs_c;
            sscs_acc = (_e1906 * 2f);
            let _e1912 = pix_dist;
            z_tol_s = max((_e1912 * 0.06f), 0.35f);
            loop {
                let _e1936 = i_5;
                if !((_e1936 < 4i)) {
                    break;
                }
                {
                    let _e1943 = v_uv_1;
                    let _e1944 = i_5;
                    let _e1946 = soffs[_e1944];
                    let _e1947 = sstep;
                    suv_4 = clamp((_e1943 + (_e1946 * _e1947)), vec2(0.001f), vec2(0.999f));
                    let _e1956 = suv_4;
                    let _e1957 = rev_z_4;
                    let _e1958 = linear_depth_m(_e1956, _e1957);
                    sd_3 = _e1958;
                    let _e1960 = sd_3;
                    let _e1961 = pix_dist;
                    let _e1965 = z_tol_s;
                    w_5 = f32(exp((-(abs((_e1960 - _e1961))) / _e1965)));
                    let _e1970 = sscs_acc;
                    let _e1971 = suv_4;
                    let _e1972 = textureSample(sscs_tex_tex, sscs_tex_smp, _e1971);
                    let _e1974 = w_5;
                    sscs_acc = (_e1970 + (_e1972.x * _e1974));
                    let _e1977 = sscs_w;
                    let _e1978 = w_5;
                    sscs_w = (_e1977 + _e1978);
                }
                continuing {
                    let _e1940 = i_5;
                    i_5 = (_e1940 + 1i);
                }
            }
            let _e1980 = sscs_acc;
            let _e1981 = sscs_w;
            sscs = clamp((_e1980 / _e1981), 0f, 1f);
            let _e1987 = c_lin;
            lum_lin_1 = dot(_e1987, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1998 = lum_lin_1;
            shadow_floor = mix(0.65f, 0f, smoothstep(0.04f, 0.22f, _e1998));
            let _e2002 = sscs;
            let _e2003 = shadow_floor;
            sscs_eff = max(_e2002, _e2003);
            let _e2008 = lum_lin_1;
            emissive_keep_1 = (1f / (1f + (max((_e2008 - 1.4f), 0f) * 1.2f)));
            let _e2018 = c_lin;
            let _e2020 = sscs_eff;
            let _e2021 = opt;
            let _e2027 = emissive_keep_1;
            c_lin = (_e2018 * mix(1f, _e2020, (clamp(_e2021.sota_p.y, 0f, 1f) * _e2027)));
        }
    }
    let _e2031 = opt;
    if (kPostEnableSota && (_e2031.phase_b.y > 0.5f)) {
        {
            let _e2037 = opt;
            let _e2040 = opt;
            vstep = max(_e2037.phase_b.zw, (_e2040.texel_size.xy * 2f));
            let _e2078 = pix_dist;
            z_tol_2 = max((_e2078 * 0.06f), 0.35f);
            loop {
                let _e2086 = i_6;
                if !((_e2086 < 4i)) {
                    break;
                }
                {
                    let _e2093 = v_uv_1;
                    let _e2094 = i_6;
                    let _e2096 = boffs[_e2094];
                    let _e2097 = vstep;
                    suv_5 = clamp((_e2093 + (_e2096 * _e2097)), vec2(0.001f), vec2(0.999f));
                    let _e2106 = suv_5;
                    let _e2107 = rev_z_4;
                    let _e2108 = linear_depth_m(_e2106, _e2107);
                    sd_4 = _e2108;
                    let _e2110 = sd_4;
                    let _e2111 = pix_dist;
                    dz_2 = abs((_e2110 - _e2111));
                    let _e2115 = suv_5;
                    let _e2116 = textureSample(vol_tex_tex, vol_tex_smp, _e2115);
                    sv_2 = _e2116;
                    let _e2118 = dz_2;
                    let _e2119 = best_dz_2;
                    if (_e2118 < _e2119) {
                        {
                            let _e2121 = dz_2;
                            best_dz_2 = _e2121;
                            let _e2122 = sv_2;
                            best_v = _e2122;
                        }
                    }
                    let _e2123 = dz_2;
                    let _e2125 = z_tol_2;
                    w_6 = exp((-(_e2123) / _e2125));
                    let _e2129 = vol_acc;
                    let _e2130 = sv_2;
                    let _e2131 = w_6;
                    vol_acc = (_e2129 + (_e2130 * f32(_e2131)));
                    let _e2135 = w_sum_2;
                    let _e2136 = w_6;
                    w_sum_2 = (_e2135 + _e2136);
                }
                continuing {
                    let _e2090 = i_6;
                    i_6 = (_e2090 + 1i);
                }
            }
            let _e2138 = w_sum_2;
            if (_e2138 > 0.0001f) {
                let _e2141 = vol_acc;
                let _e2142 = w_sum_2;
                local_14 = (_e2141 / vec4(f32(_e2142)));
            } else {
                let _e2146 = best_v;
                local_14 = _e2146;
            }
            let _e2148 = local_14;
            vol_s = _e2148;
            let _e2150 = c_lin;
            let _e2151 = vol_s;
            let _e2157 = vol_s;
            let _e2162 = exp_scale_1;
            c_lin = ((_e2150 * clamp(_e2151.w, 0.55f, 1f)) + (max(_e2157.xyz, vec3(0f)) * _e2162));
        }
    } else {
        let _e2165 = oflags;
        let _e2170 = opt;
        let _e2176 = opt;
        if ((((_e2165 & 4u) != 0u) && (_e2170.sun.z > 0.01f)) && (_e2176.sun.w > 0.005f)) {
            {
                let _e2182 = opt;
                sun_uv = _e2182.sun.xy;
                let _e2186 = v_uv_1;
                let _e2187 = sun_uv;
                let _e2189 = aspect;
                sun_dist = length(((_e2186 - _e2187) * vec2<f32>(_e2189, 1f)));
                let _e2195 = sun_dist;
                let _e2203 = sun_dist;
                radial_falloff = (exp((-(_e2195) * 2.15f)) * (1f - smoothstep(0.65f, 1.35f, _e2203)));
                let _e2208 = radial_falloff;
                let _e2209 = opt;
                let _e2213 = opt;
                ray_weight = (((_e2208 * _e2209.sun.z) * _e2213.sun.w) * 0.9f);
                let _e2220 = ray_weight;
                if (_e2220 > 0.003f) {
                    {
                        let _e2223 = opt;
                        if (_e2223.texel_size.y > 0.0012f) {
                            local_15 = 12i;
                        } else {
                            local_15 = 20i;
                        }
                        let _e2231 = local_15;
                        ray_taps = _e2231;
                        let _e2233 = sun_uv;
                        let _e2234 = v_uv_1;
                        to_sun = ((_e2233 - _e2234) * 0.5f);
                        let _e2239 = to_sun;
                        ray_len = length(_e2239);
                        let _e2242 = ray_len;
                        if (_e2242 > 0.42f) {
                            let _e2245 = to_sun;
                            let _e2247 = ray_len;
                            to_sun = (_e2245 * (0.42f / _e2247));
                        }
                        let _e2250 = to_sun;
                        let _e2252 = ray_taps;
                        delta = (_e2250 * (1f / f32(_e2252)));
                        let _e2257 = gl_FragCoord_1;
                        let _e2259 = ign_noise(_e2257.xy);
                        let _e2260 = opt;
                        sub = fract((_e2259 + (_e2260.texel_size.w * 0.618034f)));
                        let _e2268 = v_uv_1;
                        let _e2269 = delta;
                        let _e2270 = sub;
                        sample_uv = (_e2268 + (_e2269 * _e2270));
                        let _e2274 = flags_1;
                        use_bloom_aux = ((_e2274 & 1u) != 0u);
                        loop {
                            let _e2289 = i_7;
                            let _e2290 = ray_taps;
                            if !((_e2289 < _e2290)) {
                                break;
                            }
                            {
                                let _e2296 = sample_uv;
                                let _e2300 = sample_uv;
                                let _e2305 = sample_uv;
                                let _e2310 = sample_uv;
                                if ((((_e2296.x < 0.001f) || (_e2300.x > 0.999f)) || (_e2305.y < 0.001f)) || (_e2310.y > 0.999f)) {
                                    break;
                                }
                                let _e2315 = sample_uv;
                                let _e2316 = textureSample(depth_tex_tex, depth_tex_smp, _e2315);
                                sz = _e2316.x;
                                let _e2319 = rev_z_4;
                                if _e2319 {
                                    let _e2323 = sz;
                                    local_16 = (1f - smoothstep(0.00004f, 0.00035f, _e2323));
                                } else {
                                    let _e2328 = sz;
                                    local_16 = smoothstep(0.99965f, 0.99996f, _e2328);
                                }
                                let _e2331 = local_16;
                                sky_w = _e2331;
                                let _e2333 = sky_w;
                                if (_e2333 > 0.005f) {
                                    {
                                        let _e2336 = use_bloom_aux;
                                        if _e2336 {
                                            let _e2337 = sample_uv;
                                            let _e2338 = textureSample(aux_tex, aux_smp, _e2337);
                                            local_17 = _e2338.xyz;
                                        } else {
                                            let _e2340 = sample_uv;
                                            let _e2341 = raw_scene(_e2340);
                                            local_17 = _e2341;
                                        }
                                        let _e2343 = local_17;
                                        sky_s = _e2343;
                                        let _e2345 = sky_s;
                                        s_lum = clamp(dot(_e2345, vec3<f32>(0.2125f, 0.7154f, 0.0721f)), 0f, 2f);
                                        let _e2355 = illum;
                                        let _e2356 = opt;
                                        let _e2361 = s_lum;
                                        let _e2365 = sky_w;
                                        let _e2366 = decay;
                                        illum = (_e2355 + ((_e2356.sun_color.xyz * (0.45f + (0.55f * _e2361))) * (_e2365 * _e2366)));
                                    }
                                }
                                let _e2370 = w_norm;
                                let _e2371 = decay;
                                w_norm = (_e2370 + _e2371);
                                let _e2373 = decay;
                                decay = (_e2373 * 0.92f);
                                let _e2376 = sample_uv;
                                let _e2377 = delta;
                                sample_uv = (_e2376 + _e2377);
                            }
                            continuing {
                                let _e2293 = i_7;
                                i_7 = (_e2293 + 1i);
                            }
                        }
                        let _e2379 = illum;
                        let _e2380 = w_norm;
                        illum = (_e2379 / vec3(max(_e2380, 1f)));
                        let _e2385 = c_lin;
                        let _e2386 = illum;
                        let _e2387 = ray_weight;
                        c_lin = (_e2385 + (_e2386 * _e2387));
                    }
                }
            }
        }
    }
    let _e2390 = oflags;
    let _e2395 = opt;
    let _e2401 = opt;
    if ((((_e2390 & 8u) != 0u) && (_e2395.sun.z > 0.01f)) && (_e2401.sun_color.w > 0.005f)) {
        {
            let _e2407 = opt;
            sun_uv_1 = _e2407.sun.xy;
            let _e2411 = sun_uv_1;
            let _e2416 = sun_uv_1;
            let _e2421 = sun_uv_1;
            let _e2427 = sun_uv_1;
            if ((((_e2411.x > -0.15f) && (_e2416.x < 1.15f)) && (_e2421.y > -0.15f)) && (_e2427.y < 1.15f)) {
                {
                    let _e2432 = aspect;
                    asp = vec2<f32>(_e2432, 1f);
                    let _e2436 = v_uv_1;
                    let _e2437 = sun_uv_1;
                    let _e2439 = asp;
                    d_sun = ((_e2436 - _e2437) * _e2439);
                    let _e2442 = d_sun;
                    r_sun = length(_e2442);
                    let _e2447 = sun_uv_1;
                    axis = (vec2(0.5f) - _e2447);
                    let _e2450 = v_uv_1;
                    let _e2453 = axis;
                    let _e2458 = asp;
                    g_dist0_ = length(((_e2450 - (vec2(0.5f) + (_e2453 * 0.45f))) * _e2458));
                    let _e2462 = v_uv_1;
                    let _e2465 = axis;
                    let _e2470 = asp;
                    g_dist1_ = length(((_e2462 - (vec2(0.5f) + (_e2465 * 0.92f))) * _e2470));
                    let _e2474 = v_uv_1;
                    let _e2477 = axis;
                    let _e2482 = asp;
                    g_dist2_ = length(((_e2474 - (vec2(0.5f) + (_e2477 * 1.48f))) * _e2482));
                    let _e2486 = r_sun;
                    let _e2489 = g_dist0_;
                    let _e2490 = g_dist1_;
                    let _e2491 = g_dist2_;
                    if ((_e2486 < 0.75f) || (min(_e2489, min(_e2490, _e2491)) < 0.085f)) {
                        {
                            let _e2499 = opt;
                            let _e2503 = res_scale;
                            o_1 = (_e2499.texel_size.xy * (5f * _e2503));
                            let _e2507 = unocc;
                            let _e2508 = sun_uv_1;
                            let _e2514 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e2508, vec2(0.002f), vec2(0.998f)));
                            let _e2516 = rev_z_4;
                            let _e2517 = is_sky_depth(_e2514.x, _e2516);
                            if _e2517 {
                                local_18 = 0.4f;
                            } else {
                                local_18 = 0f;
                            }
                            let _e2521 = local_18;
                            unocc = (_e2507 + _e2521);
                            let _e2523 = unocc;
                            let _e2524 = sun_uv_1;
                            let _e2525 = o_1;
                            let _e2535 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2524 + vec2<f32>(_e2525.x, 0f)), vec2(0.002f), vec2(0.998f)));
                            let _e2537 = rev_z_4;
                            let _e2538 = is_sky_depth(_e2535.x, _e2537);
                            if _e2538 {
                                local_19 = 0.15f;
                            } else {
                                local_19 = 0f;
                            }
                            let _e2542 = local_19;
                            unocc = (_e2523 + _e2542);
                            let _e2544 = unocc;
                            let _e2545 = sun_uv_1;
                            let _e2546 = o_1;
                            let _e2556 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2545 - vec2<f32>(_e2546.x, 0f)), vec2(0.002f), vec2(0.998f)));
                            let _e2558 = rev_z_4;
                            let _e2559 = is_sky_depth(_e2556.x, _e2558);
                            if _e2559 {
                                local_20 = 0.15f;
                            } else {
                                local_20 = 0f;
                            }
                            let _e2563 = local_20;
                            unocc = (_e2544 + _e2563);
                            let _e2565 = unocc;
                            let _e2566 = sun_uv_1;
                            let _e2568 = o_1;
                            let _e2577 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2566 + vec2<f32>(0f, _e2568.y)), vec2(0.002f), vec2(0.998f)));
                            let _e2579 = rev_z_4;
                            let _e2580 = is_sky_depth(_e2577.x, _e2579);
                            if _e2580 {
                                local_21 = 0.15f;
                            } else {
                                local_21 = 0f;
                            }
                            let _e2584 = local_21;
                            unocc = (_e2565 + _e2584);
                            let _e2586 = unocc;
                            let _e2587 = sun_uv_1;
                            let _e2589 = o_1;
                            let _e2598 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e2587 - vec2<f32>(0f, _e2589.y)), vec2(0.002f), vec2(0.998f)));
                            let _e2600 = rev_z_4;
                            let _e2601 = is_sky_depth(_e2598.x, _e2600);
                            if _e2601 {
                                local_22 = 0.15f;
                            } else {
                                local_22 = 0f;
                            }
                            let _e2605 = local_22;
                            unocc = (_e2586 + _e2605);
                            let _e2609 = unocc;
                            let _e2611 = opt;
                            let _e2615 = opt;
                            flare_vis = ((smoothstep(0.35f, 0.9f, _e2609) * _e2611.sun.z) * _e2615.sun_color.w);
                            let _e2620 = flare_vis;
                            if (_e2620 > 0.005f) {
                                {
                                    let _e2623 = r_sun;
                                    let _e2630 = r_sun;
                                    halo = ((exp((-(_e2623) * 4.2f)) * 0.34f) + (exp((-(_e2630) * 11f)) * 0.24f));
                                    let _e2639 = d_sun;
                                    let _e2646 = d_sun;
                                    streak = ((exp((-(abs(_e2639.y)) * 72f)) * exp((-(abs(_e2646.x)) * 2.8f))) * 0.26f);
                                    let _e2657 = opt;
                                    let _e2660 = halo;
                                    let _e2661 = streak;
                                    flare = (_e2657.sun_color.xyz * (_e2660 + _e2661));
                                    let _e2667 = pix_dist;
                                    fg_atten = smoothstep(2.5f, 9.5f, _e2667);
                                    let _e2670 = fg_atten;
                                    if (_e2670 > 0.01f) {
                                        {
                                            let _e2678 = g_dist0_;
                                            let _e2679 = g_dist1_;
                                            let _e2680 = g_dist2_;
                                            g_d = array<f32, 3>(_e2678, _e2679, _e2680);
                                            loop {
                                                let _e2699 = i_8;
                                                if !((_e2699 < 3i)) {
                                                    break;
                                                }
                                                {
                                                    let _e2706 = i_8;
                                                    let _e2708 = g_d[_e2706];
                                                    gd = _e2708;
                                                    let _e2710 = i_8;
                                                    let _e2712 = g_rad[_e2710];
                                                    w_r = (_e2712 * 0.2f);
                                                    let _e2716 = gd;
                                                    let _e2717 = i_8;
                                                    let _e2719 = g_rad[_e2717];
                                                    let _e2723 = w_r;
                                                    ring_r = exp(-(pow(((_e2716 - (_e2719 * 0.96f)) / _e2723), 2f)));
                                                    let _e2730 = gd;
                                                    let _e2731 = i_8;
                                                    let _e2733 = g_rad[_e2731];
                                                    let _e2735 = w_r;
                                                    ring_g = exp(-(pow(((_e2730 - _e2733) / _e2735), 2f)));
                                                    let _e2742 = gd;
                                                    let _e2743 = i_8;
                                                    let _e2745 = g_rad[_e2743];
                                                    let _e2749 = w_r;
                                                    ring_b = exp(-(pow(((_e2742 - (_e2745 * 1.04f)) / _e2749), 2f)));
                                                    let _e2756 = flare;
                                                    let _e2757 = i_8;
                                                    let _e2759 = g_col[_e2757];
                                                    let _e2760 = ring_r;
                                                    let _e2761 = ring_g;
                                                    let _e2762 = ring_b;
                                                    let _e2766 = fg_atten;
                                                    flare = (_e2756 + ((_e2759 * vec3<f32>(_e2760, _e2761, _e2762)) * (0.045f * _e2766)));
                                                }
                                                continuing {
                                                    let _e2703 = i_8;
                                                    i_8 = (_e2703 + 1i);
                                                }
                                            }
                                            let _e2770 = v_uv_1;
                                            let _e2771 = procedural_lens_dirt(_e2770);
                                            let _e2772 = r_sun;
                                            let _e2780 = fg_atten;
                                            dirt = (((_e2771 * exp((-(_e2772) * 2.4f))) * 0.045f) * _e2780);
                                            let _e2783 = flare;
                                            let _e2784 = opt;
                                            let _e2787 = dirt;
                                            flare = (_e2783 + (_e2784.sun_color.xyz * _e2787));
                                        }
                                    }
                                    let _e2790 = c_lin;
                                    let _e2791 = flare;
                                    let _e2792 = flare_vis;
                                    c_lin = (_e2790 + (_e2791 * _e2792));
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    let _e2795 = flags_1;
    if ((_e2795 & 1u) != 0u) {
        {
            let _e2800 = v_uv_1;
            let _e2806 = textureSample(aux_tex, aux_smp, clamp(_e2800, vec2(0.001f), vec2(0.999f)));
            bloom_rgb = _e2806.xyz;
            let _e2809 = bloom_rgb;
            let _e2812 = bloom_rgb;
            let _e2813 = wgsl_isnan_1(_e2812);
            bloom_rgb = select(_e2809, vec3(0f), _e2813);
            let _e2815 = bloom_rgb;
            let _e2818 = bloom_rgb;
            let _e2819 = wgsl_isinf_1(_e2818);
            bloom_rgb = select(_e2815, vec3(0f), _e2819);
            let _e2821 = bloom_rgb;
            bloom_rgb = clamp(_e2821, vec3(0f), vec3(8f));
            let _e2827 = c_lin;
            let _e2828 = bloom_rgb;
            let _e2829 = p;
            c_lin = (_e2827 + (_e2828 * _e2829.bloom_p.y));
        }
    }
    if kPostHableOnly {
        local_23 = 0i;
    } else {
        let _e2835 = opt;
        local_23 = i32((_e2835.sota_p.x + 0.5f));
    }
    let _e2842 = local_23;
    tm_mode = _e2842;
    let _e2846 = tm_mode;
    if (!(kPostHableOnly) && (_e2846 == 1i)) {
        {
            let _e2850 = c_lin;
            let _e2853 = tonemap_agx((_e2850 * 2.5f));
            t_7 = _e2853;
        }
    } else {
        let _e2855 = tm_mode;
        if (!(kPostHableOnly) && (_e2855 == 2i)) {
            {
                let _e2859 = c_lin;
                let _e2862 = tonemap_gt_filmic((_e2859 * 2.3f));
                t_7 = _e2862;
            }
        } else {
            let _e2864 = tm_mode;
            if (!(kPostHableOnly) && (_e2864 == 3i)) {
                {
                    let _e2868 = c_lin;
                    let _e2871 = tonemap_pbr_neutral((_e2868 * 2.2f));
                    t_7 = _e2871;
                }
            } else {
                {
                    let _e2872 = p;
                    let _e2878 = hable(vec3(max(_e2872.abc.w, 0.05f)));
                    denom = max(_e2878, vec3(0.0001f));
                    let _e2883 = c_lin;
                    let _e2884 = hable(_e2883);
                    let _e2885 = denom;
                    t_7 = clamp((_e2884 / _e2885), vec3(0f), vec3(1f));
                }
            }
        }
    }
    let _e2892 = flags_1;
    let _e2897 = opt;
    if (((_e2892 & 2u) != 0u) && (_e2897.modern_p.z > 0.001f)) {
        {
            let _e2903 = opt;
            n = max(_e2903.modern_p.y, 2f);
            let _e2909 = opt;
            if (_e2909.vig_top_rot.w > 1.5f) {
                let _e2914 = opt;
                local_24 = _e2914.vig_top_rot.w;
            } else {
                let _e2917 = n;
                local_24 = _e2917;
            }
            let _e2919 = local_24;
            m_1 = _e2919;
            let _e2921 = t_7;
            c_clamped = clamp(_e2921, vec3(0f), vec3(1f));
            let _e2928 = flags_1;
            if ((_e2928 & 8u) != 0u) {
                {
                    let _e2933 = c_clamped;
                    t_perc = sqrt(_e2933);
                    let _e2936 = t_perc;
                    let _e2937 = n;
                    let _e2940 = m_1;
                    let _e2944 = m_1;
                    uvw = ((_e2936 * ((_e2937 - 1f) / _e2940)) + vec3((0.5f / _e2944)));
                    let _e2949 = uvw;
                    let _e2950 = textureSample(lut3d_tex, lut3d_smp, _e2949);
                    lut_perc = clamp(_e2950.xyz, vec3(0f), vec3(1f));
                    let _e2958 = t_7;
                    let _e2959 = lut_perc;
                    let _e2960 = lut_perc;
                    let _e2962 = opt;
                    t_7 = mix(_e2958, (_e2959 * _e2960), vec3(clamp(_e2962.modern_p.z, 0f, 1f)));
                }
            } else {
                {
                    let _e2970 = c_clamped;
                    let _e2971 = n;
                    let _e2974 = m_1;
                    let _e2978 = m_1;
                    uvw_1 = ((_e2970 * ((_e2971 - 1f) / _e2974)) + vec3((0.5f / _e2978)));
                    let _e2983 = uvw_1;
                    let _e2984 = textureSample(lut3d_tex, lut3d_smp, _e2983);
                    lut_lin = clamp(_e2984.xyz, vec3(0f), vec3(1f));
                    let _e2992 = t_7;
                    let _e2993 = lut_lin;
                    let _e2994 = opt;
                    t_7 = mix(_e2992, _e2993, vec3(clamp(_e2994.modern_p.z, 0f, 1f)));
                }
            }
        }
    }
    let _e3002 = p;
    vig_scale = clamp(_e3002.mode.w, 0f, 1f);
    let _e3009 = oflags;
    let _e3014 = vig_scale;
    if (((_e3009 & 32u) != 0u) && (_e3014 > 0.001f)) {
        {
            let _e3018 = t_7;
            s_1 = sqrt(max(_e3018, vec3(0f)));
            let _e3024 = opt;
            if (_e3024.vig_top_col.w > 0.001f) {
                {
                    let _e3029 = v_uv_1;
                    let _e3030 = opt;
                    let _e3032 = opt;
                    let _e3036 = eval_rotated_vignette(_e3029, _e3030.vig_top_geom, _e3032.vig_top_rot, -1f);
                    m_top = _e3036;
                    let _e3038 = m_top;
                    let _e3039 = opt;
                    let _e3043 = vig_scale;
                    a_top = clamp(((_e3038 * _e3039.vig_top_col.w) * _e3043), 0f, 1f);
                    let _e3049 = s_1;
                    let _e3053 = opt;
                    target_top = clamp(((_e3049 - vec3(1f)) + _e3053.vig_top_col.xyz), vec3(0f), vec3(1f));
                    let _e3063 = s_1;
                    let _e3064 = target_top;
                    let _e3065 = a_top;
                    s_1 = mix(_e3063, _e3064, vec3(_e3065));
                }
            }
            let _e3068 = opt;
            if (_e3068.vig_bot_col.w > 0.001f) {
                {
                    let _e3073 = v_uv_1;
                    let _e3074 = opt;
                    let _e3076 = opt;
                    let _e3079 = eval_rotated_vignette(_e3073, _e3074.vig_bot_geom, _e3076.vig_bot_rot, 1f);
                    m_bot = _e3079;
                    let _e3081 = m_bot;
                    let _e3082 = opt;
                    let _e3086 = vig_scale;
                    a_bot = clamp(((_e3081 * _e3082.vig_bot_col.w) * _e3086), 0f, 1f);
                    let _e3092 = s_1;
                    let _e3096 = opt;
                    target_bot = clamp(((_e3092 - vec3(1f)) + _e3096.vig_bot_col.xyz), vec3(0f), vec3(1f));
                    let _e3106 = s_1;
                    let _e3107 = target_bot;
                    let _e3108 = a_bot;
                    s_1 = mix(_e3106, _e3107, vec3(_e3108));
                }
            }
            let _e3111 = s_1;
            let _e3112 = s_1;
            t_7 = (_e3111 * _e3112);
        }
    }
    let _e3114 = opt;
    if (_e3114.flags_near.z > 0.01f) {
        let _e3119 = opt;
        local_25 = _e3119.flags_near.z;
    } else {
        local_25 = 1f;
    }
    let _e3124 = local_25;
    contrast = _e3124;
    let _e3126 = opt;
    bright_off = _e3126.flags_near.w;
    let _e3130 = t_7;
    let _e3134 = contrast;
    let _e3137 = bright_off;
    t_7 = clamp((((_e3130 - vec3(0.5f)) * _e3134) + vec3((0.5f + _e3137))), vec3(0f), vec3(1f));
    let _e3146 = t_7;
    let _e3147 = p;
    l_1 = dot(_e3146, _e3147.desat.xyz);
    let _e3152 = l_1;
    let _e3154 = t_7;
    let _e3155 = p;
    t_7 = mix(vec3(_e3152), _e3154, vec3(_e3155.desat.w));
    let _e3160 = opt;
    if (_e3160.dof.w > 0.001f) {
        {
            let _e3165 = t_7;
            let _e3171 = t_7;
            let _e3177 = t_7;
            sep = clamp(vec3<f32>(dot(_e3165, vec3<f32>(0.393f, 0.769f, 0.189f)), dot(_e3171, vec3<f32>(0.349f, 0.686f, 0.168f)), dot(_e3177, vec3<f32>(0.272f, 0.534f, 0.131f))), vec3(0f), vec3(1f));
            let _e3190 = t_7;
            let _e3191 = sep;
            let _e3192 = opt;
            t_7 = mix(_e3190, _e3191, vec3(clamp(_e3192.dof.w, 0f, 1f)));
        }
    }
    let _e3200 = t_7;
    let _e3201 = p;
    t_7 = clamp((_e3200 * _e3201.balance.xyz), vec3(0f), vec3(1f));
    let _e3210 = opt;
    vm_alpha = clamp(_e3210.vig_bot_rot.w, 0f, 1f);
    let _e3217 = vm_alpha;
    if (_e3217 > 0.01f) {
        {
            let _e3222 = half_h;
            let _e3224 = aspect;
            half_w_1 = min((_e3222 * (3.6f / _e3224)), 0.24f);
            let _e3234 = v_uv_1;
            let _e3235 = m_center;
            let _e3237 = aspect;
            p_m = ((_e3234 - _e3235) * vec2<f32>(_e3237, 1f));
            let _e3242 = half_w_1;
            let _e3243 = aspect;
            let _e3245 = half_h;
            b_in = vec2<f32>((_e3242 * _e3243), _e3245);
            let _e3252 = p_m;
            let _e3254 = b_in;
            let _e3255 = r_in;
            q_in = (abs(_e3252) - (_e3254 - vec2(_e3255)));
            let _e3260 = q_in;
            let _e3265 = q_in;
            let _e3267 = q_in;
            let _e3273 = r_in;
            sd_in = ((length(max(_e3260, vec2(0f))) + min(max(_e3265.x, _e3267.y), 0f)) - _e3273);
            let _e3276 = sd_in;
            let _e3277 = bezel_w;
            sd_out = (_e3276 - _e3277);
            let _e3280 = sd_out;
            if (_e3280 < 0.02f) {
                {
                    let _e3283 = opt;
                    aa = max((_e3283.texel_size.y * 1.35f), 0.0008f);
                    let _e3294 = sd_out;
                    let _e3301 = vm_alpha;
                    shadow_a = (((1f - smoothstep(0f, 0.018f, max(_e3294, 0f))) * 0.45f) * _e3301);
                    let _e3304 = t_7;
                    let _e3306 = shadow_a;
                    t_7 = (_e3304 * (1f - _e3306));
                    let _e3310 = aa;
                    let _e3312 = aa;
                    let _e3313 = sd_out;
                    let _e3316 = vm_alpha;
                    bezel_cov = ((1f - smoothstep(-(_e3310), _e3312, _e3313)) * _e3316);
                    let _e3319 = bezel_cov;
                    if (_e3319 > 0.001f) {
                        {
                            let _e3323 = half_h;
                            let _e3325 = bezel_w;
                            let _e3327 = half_h;
                            let _e3328 = bezel_w;
                            let _e3330 = p_m;
                            top_sheen = ((1f - smoothstep((-(_e3323) - _e3325), (_e3327 + _e3328), _e3330.y)) * 0.025f);
                            let _e3340 = sd_in;
                            rim_hi = ((1f - smoothstep(0f, 0.0022f, abs(_e3340))) * 0.16f);
                            let _e3351 = top_sheen;
                            let _e3352 = rim_hi;
                            bezel_col = (vec3<f32>(0.026f, 0.03f, 0.038f) + vec3((_e3351 + _e3352)));
                            let _e3358 = aa;
                            let _e3360 = aa;
                            let _e3361 = sd_in;
                            glass_cov = (1f - smoothstep(-(_e3358), _e3360, _e3361));
                            let _e3365 = bezel_col;
                            mirror_col = _e3365;
                            let _e3367 = glass_cov;
                            if (_e3367 > 0.001f) {
                                {
                                    let _e3370 = v_uv_1;
                                    let _e3372 = m_center;
                                    let _e3374 = half_w_1;
                                    let _e3378 = half_w_1;
                                    local_u = clamp(((_e3370.x - (_e3372.x - _e3374)) / max((2f * _e3378), 0.0001f)), 0f, 1f);
                                    let _e3387 = v_uv_1;
                                    let _e3389 = m_center;
                                    let _e3391 = half_h;
                                    let _e3395 = half_h;
                                    local_v = clamp(((_e3387.y - (_e3389.y - _e3391)) / max((2f * _e3395), 0.0001f)), 0f, 1f);
                                    let _e3406 = local_u;
                                    let _e3410 = local_v;
                                    muv = vec2<f32>(mix(0.662f, 0.338f, _e3406), mix(0.02f, 0.98f, _e3410));
                                    let _e3414 = muv;
                                    let _e3415 = textureSample(virtual_mirror_tex_tex, virtual_mirror_tex_smp, _e3414);
                                    m_raw = _e3415.xyz;
                                    let _e3418 = m_raw;
                                    let _e3421 = m_raw;
                                    let _e3422 = wgsl_isnan_1(_e3421);
                                    m_raw = select(_e3418, vec3(0f), _e3422);
                                    let _e3424 = m_raw;
                                    let _e3427 = m_raw;
                                    let _e3428 = wgsl_isinf_1(_e3427);
                                    m_raw = select(_e3424, vec3(0f), _e3428);
                                    let _e3430 = m_raw;
                                    let _e3437 = exp_scale_1;
                                    m_lin = (min(max(_e3430, vec3(0f)), vec3(64f)) * _e3437);
                                    let _e3441 = tm_mode;
                                    if (_e3441 == 1i) {
                                        {
                                            let _e3444 = m_lin;
                                            let _e3447 = tonemap_agx((_e3444 * 2.5f));
                                            m_tm = _e3447;
                                        }
                                    } else {
                                        let _e3448 = tm_mode;
                                        if (_e3448 == 2i) {
                                            {
                                                let _e3451 = m_lin;
                                                let _e3454 = tonemap_gt_filmic((_e3451 * 2.3f));
                                                m_tm = _e3454;
                                            }
                                        } else {
                                            let _e3455 = tm_mode;
                                            if (_e3455 == 3i) {
                                                {
                                                    let _e3458 = m_lin;
                                                    let _e3461 = tonemap_pbr_neutral((_e3458 * 2.2f));
                                                    m_tm = _e3461;
                                                }
                                            } else {
                                                {
                                                    let _e3462 = p;
                                                    let _e3468 = hable(vec3(max(_e3462.abc.w, 0.05f)));
                                                    denom_1 = max(_e3468, vec3(0.0001f));
                                                    let _e3473 = m_lin;
                                                    let _e3474 = hable(_e3473);
                                                    let _e3475 = denom_1;
                                                    m_tm = clamp((_e3474 / _e3475), vec3(0f), vec3(1f));
                                                }
                                            }
                                        }
                                    }
                                    let _e3482 = flags_1;
                                    let _e3487 = opt;
                                    if (((_e3482 & 2u) != 0u) && (_e3487.modern_p.z > 0.001f)) {
                                        {
                                            let _e3493 = opt;
                                            n_1 = max(_e3493.modern_p.y, 2f);
                                            let _e3499 = opt;
                                            if (_e3499.vig_top_rot.w > 1.5f) {
                                                let _e3504 = opt;
                                                local_26 = _e3504.vig_top_rot.w;
                                            } else {
                                                let _e3507 = n_1;
                                                local_26 = _e3507;
                                            }
                                            let _e3509 = local_26;
                                            m_2 = _e3509;
                                            let _e3511 = m_tm;
                                            m_clamped = clamp(_e3511, vec3(0f), vec3(1f));
                                            let _e3518 = flags_1;
                                            if ((_e3518 & 8u) != 0u) {
                                                {
                                                    let _e3523 = m_clamped;
                                                    m_perc = sqrt(_e3523);
                                                    let _e3526 = m_perc;
                                                    let _e3527 = n_1;
                                                    let _e3530 = m_2;
                                                    let _e3534 = m_2;
                                                    uvw_2 = ((_e3526 * ((_e3527 - 1f) / _e3530)) + vec3((0.5f / _e3534)));
                                                    let _e3539 = uvw_2;
                                                    let _e3540 = textureSample(lut3d_tex, lut3d_smp, _e3539);
                                                    lut_perc_1 = clamp(_e3540.xyz, vec3(0f), vec3(1f));
                                                    let _e3548 = m_tm;
                                                    let _e3549 = lut_perc_1;
                                                    let _e3550 = lut_perc_1;
                                                    let _e3552 = opt;
                                                    m_tm = mix(_e3548, (_e3549 * _e3550), vec3(clamp(_e3552.modern_p.z, 0f, 1f)));
                                                }
                                            } else {
                                                {
                                                    let _e3560 = m_clamped;
                                                    let _e3561 = n_1;
                                                    let _e3564 = m_2;
                                                    let _e3568 = m_2;
                                                    uvw_3 = ((_e3560 * ((_e3561 - 1f) / _e3564)) + vec3((0.5f / _e3568)));
                                                    let _e3573 = uvw_3;
                                                    let _e3574 = textureSample(lut3d_tex, lut3d_smp, _e3573);
                                                    lut_lin_1 = clamp(_e3574.xyz, vec3(0f), vec3(1f));
                                                    let _e3582 = m_tm;
                                                    let _e3583 = lut_lin_1;
                                                    let _e3584 = opt;
                                                    m_tm = mix(_e3582, _e3583, vec3(clamp(_e3584.modern_p.z, 0f, 1f)));
                                                }
                                            }
                                        }
                                    }
                                    let _e3592 = m_tm;
                                    let _e3596 = contrast;
                                    let _e3599 = bright_off;
                                    m_tm = clamp((((_e3592 - vec3(0.5f)) * _e3596) + vec3((0.5f + _e3599))), vec3(0f), vec3(1f));
                                    let _e3608 = m_tm;
                                    let _e3609 = p;
                                    ml = dot(_e3608, _e3609.desat.xyz);
                                    let _e3614 = ml;
                                    let _e3616 = m_tm;
                                    let _e3617 = p;
                                    m_tm = mix(vec3(_e3614), _e3616, vec3(_e3617.desat.w));
                                    let _e3622 = m_tm;
                                    let _e3623 = p;
                                    m_tm = clamp(((_e3622 * _e3623.balance.xyz) * vec3<f32>(0.95f, 0.97f, 0.99f)), vec3(0f), vec3(1f));
                                    let _e3639 = local_v;
                                    edge_vig = (1f - (0.14f * pow(abs(((_e3639 * 2f) - 1f)), 3f)));
                                    let _e3650 = bezel_col;
                                    let _e3651 = m_tm;
                                    let _e3652 = edge_vig;
                                    let _e3654 = glass_cov;
                                    mirror_col = mix(_e3650, (_e3651 * _e3652), vec3(_e3654));
                                }
                            }
                            let _e3657 = t_7;
                            let _e3658 = mirror_col;
                            let _e3659 = bezel_cov;
                            t_7 = mix(_e3657, _e3658, vec3(_e3659));
                        }
                    }
                }
            }
        }
    }
    let _e3662 = t_7;
    disp = sqrt(max(_e3662, vec3(0f)));
    let _e3668 = opt;
    if (abs(_e3668.display_p.x) > 0.00001f) {
        {
            let _e3674 = opt;
            g_1 = exp2((-(clamp(_e3674.display_p.x, -0.35f, 0.35f)) * 1.8f));
            let _e3686 = disp;
            let _e3687 = g_1;
            disp = clamp(pow(_e3686, vec3(_e3687)), vec3(0f), vec3(1f));
        }
    }
    let _e3695 = gl_FragCoord_1;
    let _e3697 = opt;
    let _e3704 = ign_noise((_e3695.xy + vec2((_e3697.texel_size.w * 5.588238f))));
    r0_ = f32(_e3704);
    let _e3707 = gl_FragCoord_1;
    let _e3713 = opt;
    let _e3720 = ign_noise(((_e3707.xy + vec2<f32>(17f, 59.4f)) + vec2((_e3713.texel_size.w * 5.588238f))));
    r1_1 = f32(_e3720);
    let _e3723 = r0_;
    let _e3724 = r1_1;
    tpdf = ((_e3723 - _e3724) * 0.003921569f);
    let _e3731 = disp;
    let _e3732 = tpdf;
    let _e3736 = disp;
    disp = clamp((_e3731 + (vec3(_e3732) * step(vec3(0.00001f), _e3736))), vec3(0f), vec3(1f));
    let _e3745 = disp;
    let _e3746 = opt;
    out_color = vec4<f32>(_e3745.x, _e3745.y, _e3745.z, _e3746.modern_p.w);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e113 = out_color;
    return FragmentOutput(_e113);
}
