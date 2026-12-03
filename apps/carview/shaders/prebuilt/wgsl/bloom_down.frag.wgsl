diagnostic(off, derivative_uniformity);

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
@group(0) @binding(3) 
var lum_adapt_tex: texture_2d<f32>;
@group(0) @binding(19) 
var lum_adapt_smp: sampler;
@group(2) @binding(0) 
var<uniform> p: Post;
var<private> v_uv_1: vec2<f32>;
var<private> out_color: vec4<f32>;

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

fn eval_auto_exposure() -> f32 {
    var flags: u32;
    var raw_l: f32;
    var L: f32;
    var ev_curve: f32;
    var t: f32;
    var t_1: f32;
    var t_2: f32;
    var ev_total: f32;

    let _e25 = p;
    flags = u32((_e25.bloom_p.z + 0.5f));
    let _e32 = flags;
    if ((_e32 & 4u) == 0u) {
        let _e37 = p;
        return _e37.def.w;
    }
    let _e42 = textureSample(lum_adapt_tex, lum_adapt_smp, vec2(0.5f));
    raw_l = _e42.x;
    let _e45 = raw_l;
    let _e46 = wgsl_isnan(_e45);
    let _e47 = raw_l;
    let _e48 = wgsl_isinf(_e47);
    if (_e46 || _e48) {
        raw_l = 0.25f;
    }
    let _e51 = raw_l;
    L = (max(_e51, 0f) * 255.75f);
    let _e57 = p;
    ev_curve = _e57.exp_ev.x;
    let _e61 = L;
    let _e62 = p;
    if (_e61 <= _e62.exp_keys.x) {
        {
            let _e66 = p;
            ev_curve = _e66.exp_ev.x;
        }
    } else {
        let _e69 = L;
        let _e70 = p;
        if (_e69 <= _e70.exp_keys.y) {
            {
                let _e74 = L;
                let _e75 = p;
                let _e79 = p;
                let _e82 = p;
                t = clamp(((_e74 - _e75.exp_keys.x) / max((_e79.exp_keys.y - _e82.exp_keys.x), 0.0001f)), 0f, 1f);
                let _e93 = p;
                let _e96 = p;
                let _e99 = t;
                ev_curve = mix(_e93.exp_ev.x, _e96.exp_ev.y, _e99);
            }
        } else {
            let _e101 = L;
            let _e102 = p;
            if (_e101 <= _e102.exp_keys.z) {
                {
                    let _e106 = L;
                    let _e107 = p;
                    let _e111 = p;
                    let _e114 = p;
                    t_1 = clamp(((_e106 - _e107.exp_keys.y) / max((_e111.exp_keys.z - _e114.exp_keys.y), 0.0001f)), 0f, 1f);
                    let _e125 = p;
                    let _e128 = p;
                    let _e131 = t_1;
                    ev_curve = mix(_e125.exp_ev.y, _e128.exp_ev.z, _e131);
                }
            } else {
                let _e133 = L;
                let _e134 = p;
                if (_e133 <= _e134.exp_keys.w) {
                    {
                        let _e138 = L;
                        let _e139 = p;
                        let _e143 = p;
                        let _e146 = p;
                        t_2 = clamp(((_e138 - _e139.exp_keys.z) / max((_e143.exp_keys.w - _e146.exp_keys.z), 0.0001f)), 0f, 1f);
                        let _e157 = p;
                        let _e160 = p;
                        let _e163 = t_2;
                        ev_curve = mix(_e157.exp_ev.z, _e160.exp_ev.w, _e163);
                    }
                } else {
                    {
                        let _e165 = p;
                        ev_curve = _e165.exp_ev.w;
                    }
                }
            }
        }
    }
    let _e168 = ev_curve;
    let _e169 = p;
    ev_total = clamp((_e168 + _e169.def.w), -2f, 6f);
    let _e178 = ev_total;
    return exp2(_e178);
}

fn karis_weight(c: vec3<f32>) -> f32 {
    var c_1: vec3<f32>;
    var luma: f32;

    c_1 = c;
    let _e27 = c_1;
    luma = dot(_e27, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e36 = luma;
    return (1f / (1f + (max(_e36, 0f) * 0.45f)));
}

fn soft_threshold(c_2: vec3<f32>, exp_scale: f32) -> vec3<f32> {
    var c_3: vec3<f32>;
    var exp_scale_1: f32;
    var ch: vec3<f32>;
    var lum: f32;
    var cutoff: f32;
    var knee: f32;
    var lo_g: f32;
    var hi_g: f32;
    var rq: f32;
    var excess: f32;
    var gain: f32;

    c_3 = c_2;
    exp_scale_1 = exp_scale;
    let _e29 = c_3;
    let _e36 = exp_scale_1;
    ch = (min(max(_e29, vec3(0f)), vec3(64f)) * _e36);
    let _e39 = ch;
    lum = dot(_e39, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e46 = p;
    cutoff = max(_e46.bloom_p.x, 0.01f);
    let _e52 = cutoff;
    knee = (_e52 * 0.45f);
    let _e56 = p;
    lo_g = max(_e56.bloom_p.w, 0f);
    let _e62 = p;
    hi_g = max(_e62.balance.w, 0.01f);
    let _e68 = lum;
    let _e69 = cutoff;
    let _e71 = knee;
    let _e75 = knee;
    rq = clamp(((_e68 - _e69) + _e71), 0f, (2f * _e75));
    let _e79 = rq;
    let _e80 = rq;
    let _e83 = knee;
    rq = ((_e79 * _e80) / max((4f * _e83), 0.00001f));
    let _e88 = rq;
    let _e89 = lum;
    let _e90 = cutoff;
    excess = max(_e88, (_e89 - _e90));
    let _e94 = lo_g;
    let _e95 = hi_g;
    let _e96 = cutoff;
    let _e97 = knee;
    let _e99 = cutoff;
    let _e100 = knee;
    let _e102 = lum;
    gain = mix(_e94, _e95, smoothstep((_e96 - _e97), (_e99 + _e100), _e102));
    let _e106 = ch;
    let _e107 = excess;
    let _e110 = gain;
    let _e112 = lum;
    return vec3<f32>((_e106 * ((max(_e107, 0f) * _e110) / max(_e112, 0.0001f))));
}

fn sample_src(uv: vec2<f32>) -> vec3<f32> {
    var uv_1: vec2<f32>;
    var c_4: vec3<f32>;

    uv_1 = uv;
    let _e27 = uv_1;
    let _e33 = textureSample(src_tex, src_smp, clamp(_e27, vec2(0.0005f), vec2(0.9995f)));
    c_4 = _e33.xyz;
    let _e36 = c_4;
    let _e39 = c_4;
    let _e40 = wgsl_isnan_1(_e39);
    c_4 = select(_e36, vec3(0f), _e40);
    let _e42 = c_4;
    let _e45 = c_4;
    let _e46 = wgsl_isinf_1(_e45);
    c_4 = select(_e42, vec3(0f), _e46);
    let _e48 = c_4;
    return clamp(_e48, vec3(0f), vec3(64f));
}

fn main_1() {
    var d: vec2<f32>;
    var mip: i32;
    var a: vec3<f32>;
    var b: vec3<f32>;
    var c_5: vec3<f32>;
    var d_t: vec3<f32>;
    var e_t: vec3<f32>;
    var f: vec3<f32>;
    var g: vec3<f32>;
    var h: vec3<f32>;
    var i_t: vec3<f32>;
    var j_t: vec3<f32>;
    var k: vec3<f32>;
    var l: vec3<f32>;
    var m: vec3<f32>;
    var exp_scale_2: f32;
    var g0_: vec3<f32>;
    var g1_: vec3<f32>;
    var g2_: vec3<f32>;
    var g3_: vec3<f32>;
    var g4_: vec3<f32>;
    var w0_: f32;
    var w1_: f32;
    var w2_: f32;
    var w3_: f32;
    var w4_: f32;
    var wsum: f32;
    var bright: vec3<f32>;
    var persist: f32;
    var prev: vec3<f32>;
    var res: vec3<f32>;

    let _e25 = p;
    d = _e25.mode.yz;
    let _e29 = p;
    mip = i32((_e29.mode.x + 0.5f));
    let _e36 = v_uv_1;
    let _e39 = d;
    let _e43 = d;
    let _e48 = sample_src((_e36 + vec2<f32>((-2f * _e39.x), (2f * _e43.y))));
    a = _e48;
    let _e50 = v_uv_1;
    let _e53 = d;
    let _e58 = sample_src((_e50 + vec2<f32>(0f, (2f * _e53.y))));
    b = _e58;
    let _e60 = v_uv_1;
    let _e62 = d;
    let _e66 = d;
    let _e71 = sample_src((_e60 + vec2<f32>((2f * _e62.x), (2f * _e66.y))));
    c_5 = _e71;
    let _e73 = v_uv_1;
    let _e74 = d;
    let _e77 = d;
    let _e81 = sample_src((_e73 + vec2<f32>(-(_e74.x), _e77.y)));
    d_t = _e81;
    let _e83 = v_uv_1;
    let _e84 = d;
    let _e86 = d;
    let _e90 = sample_src((_e83 + vec2<f32>(_e84.x, _e86.y)));
    e_t = _e90;
    let _e92 = v_uv_1;
    let _e95 = d;
    let _e101 = sample_src((_e92 + vec2<f32>((-2f * _e95.x), 0f)));
    f = _e101;
    let _e103 = v_uv_1;
    let _e104 = sample_src(_e103);
    g = _e104;
    let _e106 = v_uv_1;
    let _e108 = d;
    let _e114 = sample_src((_e106 + vec2<f32>((2f * _e108.x), 0f)));
    h = _e114;
    let _e116 = v_uv_1;
    let _e117 = d;
    let _e120 = d;
    let _e125 = sample_src((_e116 + vec2<f32>(-(_e117.x), -(_e120.y))));
    i_t = _e125;
    let _e127 = v_uv_1;
    let _e128 = d;
    let _e130 = d;
    let _e135 = sample_src((_e127 + vec2<f32>(_e128.x, -(_e130.y))));
    j_t = _e135;
    let _e137 = v_uv_1;
    let _e140 = d;
    let _e145 = d;
    let _e150 = sample_src((_e137 + vec2<f32>((-2f * _e140.x), (-2f * _e145.y))));
    k = _e150;
    let _e152 = v_uv_1;
    let _e156 = d;
    let _e161 = sample_src((_e152 + vec2<f32>(0f, (-2f * _e156.y))));
    l = _e161;
    let _e163 = v_uv_1;
    let _e165 = d;
    let _e170 = d;
    let _e175 = sample_src((_e163 + vec2<f32>((2f * _e165.x), (-2f * _e170.y))));
    m = _e175;
    let _e177 = mip;
    if (_e177 == 0i) {
        {
            let _e180 = eval_auto_exposure();
            exp_scale_2 = _e180;
            let _e182 = a;
            let _e183 = exp_scale_2;
            let _e184 = soft_threshold(_e182, _e183);
            a = _e184;
            let _e185 = b;
            let _e186 = exp_scale_2;
            let _e187 = soft_threshold(_e185, _e186);
            b = _e187;
            let _e188 = c_5;
            let _e189 = exp_scale_2;
            let _e190 = soft_threshold(_e188, _e189);
            c_5 = _e190;
            let _e191 = d_t;
            let _e192 = exp_scale_2;
            let _e193 = soft_threshold(_e191, _e192);
            d_t = _e193;
            let _e194 = e_t;
            let _e195 = exp_scale_2;
            let _e196 = soft_threshold(_e194, _e195);
            e_t = _e196;
            let _e197 = f;
            let _e198 = exp_scale_2;
            let _e199 = soft_threshold(_e197, _e198);
            f = _e199;
            let _e200 = g;
            let _e201 = exp_scale_2;
            let _e202 = soft_threshold(_e200, _e201);
            g = _e202;
            let _e203 = h;
            let _e204 = exp_scale_2;
            let _e205 = soft_threshold(_e203, _e204);
            h = _e205;
            let _e206 = i_t;
            let _e207 = exp_scale_2;
            let _e208 = soft_threshold(_e206, _e207);
            i_t = _e208;
            let _e209 = j_t;
            let _e210 = exp_scale_2;
            let _e211 = soft_threshold(_e209, _e210);
            j_t = _e211;
            let _e212 = k;
            let _e213 = exp_scale_2;
            let _e214 = soft_threshold(_e212, _e213);
            k = _e214;
            let _e215 = l;
            let _e216 = exp_scale_2;
            let _e217 = soft_threshold(_e215, _e216);
            l = _e217;
            let _e218 = m;
            let _e219 = exp_scale_2;
            let _e220 = soft_threshold(_e218, _e219);
            m = _e220;
            let _e221 = d_t;
            let _e222 = e_t;
            let _e224 = i_t;
            let _e226 = j_t;
            g0_ = ((((_e221 + _e222) + _e224) + _e226) * 0.25f);
            let _e231 = a;
            let _e232 = b;
            let _e234 = f;
            let _e236 = g;
            g1_ = ((((_e231 + _e232) + _e234) + _e236) * 0.25f);
            let _e241 = b;
            let _e242 = c_5;
            let _e244 = g;
            let _e246 = h;
            g2_ = ((((_e241 + _e242) + _e244) + _e246) * 0.25f);
            let _e251 = f;
            let _e252 = g;
            let _e254 = k;
            let _e256 = l;
            g3_ = ((((_e251 + _e252) + _e254) + _e256) * 0.25f);
            let _e261 = g;
            let _e262 = h;
            let _e264 = l;
            let _e266 = m;
            g4_ = ((((_e261 + _e262) + _e264) + _e266) * 0.25f);
            let _e271 = g0_;
            let _e272 = karis_weight(_e271);
            w0_ = (_e272 * 0.5f);
            let _e276 = g1_;
            let _e277 = karis_weight(_e276);
            w1_ = (_e277 * 0.125f);
            let _e281 = g2_;
            let _e282 = karis_weight(_e281);
            w2_ = (_e282 * 0.125f);
            let _e286 = g3_;
            let _e287 = karis_weight(_e286);
            w3_ = (_e287 * 0.125f);
            let _e291 = g4_;
            let _e292 = karis_weight(_e291);
            w4_ = (_e292 * 0.125f);
            let _e296 = w0_;
            let _e297 = w1_;
            let _e299 = w2_;
            let _e301 = w3_;
            let _e303 = w4_;
            wsum = max(((((_e296 + _e297) + _e299) + _e301) + _e303), 0.00001f);
            let _e308 = g0_;
            let _e309 = w0_;
            let _e311 = g1_;
            let _e312 = w1_;
            let _e315 = g2_;
            let _e316 = w2_;
            let _e319 = g3_;
            let _e320 = w3_;
            let _e323 = g4_;
            let _e324 = w4_;
            let _e327 = wsum;
            bright = ((((((_e308 * _e309) + (_e311 * _e312)) + (_e315 * _e316)) + (_e319 * _e320)) + (_e323 * _e324)) / vec3(_e327));
            let _e331 = p;
            persist = clamp(_e331.mode.w, 0f, 0.35f);
            let _e338 = persist;
            if (_e338 > 0.0005f) {
                {
                    let _e341 = v_uv_1;
                    let _e347 = textureSample(aux_tex, aux_smp, clamp(_e341, vec2(0.0005f), vec2(0.9995f)));
                    prev = _e347.xyz;
                    let _e350 = prev;
                    let _e353 = prev;
                    let _e354 = wgsl_isnan_1(_e353);
                    prev = select(_e350, vec3(0f), _e354);
                    let _e356 = prev;
                    let _e359 = prev;
                    let _e360 = wgsl_isinf_1(_e359);
                    prev = select(_e356, vec3(0f), _e360);
                    let _e362 = prev;
                    prev = min(max(_e362, vec3(0f)), vec3(16f));
                    let _e371 = bright;
                    let _e372 = prev;
                    let _e373 = persist;
                    bright = max(vec3(0f), mix(_e371, _e372, vec3(_e373)));
                }
            }
            let _e377 = bright;
            out_color = vec4<f32>(_e377.x, _e377.y, _e377.z, 1f);
            return;
        }
    }
    let _e383 = g;
    res = (_e383 * 0.125f);
    let _e387 = res;
    let _e388 = a;
    let _e389 = c_5;
    let _e391 = k;
    let _e393 = m;
    res = (_e387 + ((((_e388 + _e389) + _e391) + _e393) * 0.03125f));
    let _e398 = res;
    let _e399 = b;
    let _e400 = f;
    let _e402 = h;
    let _e404 = l;
    res = (_e398 + ((((_e399 + _e400) + _e402) + _e404) * 0.0625f));
    let _e409 = res;
    let _e410 = d_t;
    let _e411 = e_t;
    let _e413 = i_t;
    let _e415 = j_t;
    res = (_e409 + ((((_e410 + _e411) + _e413) + _e415) * 0.125f));
    let _e420 = res;
    let _e423 = max(_e420, vec3(0f));
    out_color = vec4<f32>(_e423.x, _e423.y, _e423.z, 1f);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e36 = out_color;
    return FragmentOutput(_e36);
}
