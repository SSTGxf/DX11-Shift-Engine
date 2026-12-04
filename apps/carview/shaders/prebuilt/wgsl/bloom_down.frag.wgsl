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

fn sample_src(uv: vec2<f32>, uv_lo: vec2<f32>, uv_hi: vec2<f32>) -> vec3<f32> {
    var uv_1: vec2<f32>;
    var uv_lo_1: vec2<f32>;
    var uv_hi_1: vec2<f32>;
    var c_4: vec3<f32>;

    uv_1 = uv;
    uv_lo_1 = uv_lo;
    uv_hi_1 = uv_hi;
    let _e31 = uv_1;
    let _e32 = uv_lo_1;
    let _e33 = uv_hi_1;
    let _e35 = textureSample(src_tex, src_smp, clamp(_e31, _e32, _e33));
    c_4 = _e35.xyz;
    let _e38 = c_4;
    let _e41 = c_4;
    let _e42 = wgsl_isnan_1(_e41);
    c_4 = select(_e38, vec3(0f), _e42);
    let _e44 = c_4;
    let _e47 = c_4;
    let _e48 = wgsl_isinf_1(_e47);
    c_4 = select(_e44, vec3(0f), _e48);
    let _e50 = c_4;
    return clamp(_e50, vec3(0f), vec3(64f));
}

fn main_1() {
    var d: vec2<f32>;
    var mip: i32;
    var local: f32;
    var uv_sc: f32;
    var base_uv: vec2<f32>;
    var uv_lo_2: vec2<f32>;
    var uv_hi_2: vec2<f32>;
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
    let _e36 = mip;
    let _e39 = p;
    if ((_e36 == 0i) && (_e39.abc.x < -0.1f)) {
        let _e46 = p;
        local = clamp(-(_e46.abc.x), 0.5f, 1f);
    } else {
        local = 1f;
    }
    let _e55 = local;
    uv_sc = _e55;
    let _e57 = v_uv_1;
    let _e58 = uv_sc;
    base_uv = (_e57 * _e58);
    let _e61 = d;
    uv_lo_2 = max((_e61 * 0.5f), vec2(0.0005f));
    let _e68 = uv_sc;
    let _e70 = uv_lo_2;
    let _e72 = uv_lo_2;
    uv_hi_2 = max((vec2(_e68) - _e70), _e72);
    let _e75 = base_uv;
    let _e78 = d;
    let _e82 = d;
    let _e87 = uv_lo_2;
    let _e88 = uv_hi_2;
    let _e89 = sample_src((_e75 + vec2<f32>((-2f * _e78.x), (2f * _e82.y))), _e87, _e88);
    a = _e89;
    let _e91 = base_uv;
    let _e94 = d;
    let _e99 = uv_lo_2;
    let _e100 = uv_hi_2;
    let _e101 = sample_src((_e91 + vec2<f32>(0f, (2f * _e94.y))), _e99, _e100);
    b = _e101;
    let _e103 = base_uv;
    let _e105 = d;
    let _e109 = d;
    let _e114 = uv_lo_2;
    let _e115 = uv_hi_2;
    let _e116 = sample_src((_e103 + vec2<f32>((2f * _e105.x), (2f * _e109.y))), _e114, _e115);
    c_5 = _e116;
    let _e118 = base_uv;
    let _e119 = d;
    let _e122 = d;
    let _e126 = uv_lo_2;
    let _e127 = uv_hi_2;
    let _e128 = sample_src((_e118 + vec2<f32>(-(_e119.x), _e122.y)), _e126, _e127);
    d_t = _e128;
    let _e130 = base_uv;
    let _e131 = d;
    let _e133 = d;
    let _e137 = uv_lo_2;
    let _e138 = uv_hi_2;
    let _e139 = sample_src((_e130 + vec2<f32>(_e131.x, _e133.y)), _e137, _e138);
    e_t = _e139;
    let _e141 = base_uv;
    let _e144 = d;
    let _e150 = uv_lo_2;
    let _e151 = uv_hi_2;
    let _e152 = sample_src((_e141 + vec2<f32>((-2f * _e144.x), 0f)), _e150, _e151);
    f = _e152;
    let _e154 = base_uv;
    let _e155 = uv_lo_2;
    let _e156 = uv_hi_2;
    let _e157 = sample_src(_e154, _e155, _e156);
    g = _e157;
    let _e159 = base_uv;
    let _e161 = d;
    let _e167 = uv_lo_2;
    let _e168 = uv_hi_2;
    let _e169 = sample_src((_e159 + vec2<f32>((2f * _e161.x), 0f)), _e167, _e168);
    h = _e169;
    let _e171 = base_uv;
    let _e172 = d;
    let _e175 = d;
    let _e180 = uv_lo_2;
    let _e181 = uv_hi_2;
    let _e182 = sample_src((_e171 + vec2<f32>(-(_e172.x), -(_e175.y))), _e180, _e181);
    i_t = _e182;
    let _e184 = base_uv;
    let _e185 = d;
    let _e187 = d;
    let _e192 = uv_lo_2;
    let _e193 = uv_hi_2;
    let _e194 = sample_src((_e184 + vec2<f32>(_e185.x, -(_e187.y))), _e192, _e193);
    j_t = _e194;
    let _e196 = base_uv;
    let _e199 = d;
    let _e204 = d;
    let _e209 = uv_lo_2;
    let _e210 = uv_hi_2;
    let _e211 = sample_src((_e196 + vec2<f32>((-2f * _e199.x), (-2f * _e204.y))), _e209, _e210);
    k = _e211;
    let _e213 = base_uv;
    let _e217 = d;
    let _e222 = uv_lo_2;
    let _e223 = uv_hi_2;
    let _e224 = sample_src((_e213 + vec2<f32>(0f, (-2f * _e217.y))), _e222, _e223);
    l = _e224;
    let _e226 = base_uv;
    let _e228 = d;
    let _e233 = d;
    let _e238 = uv_lo_2;
    let _e239 = uv_hi_2;
    let _e240 = sample_src((_e226 + vec2<f32>((2f * _e228.x), (-2f * _e233.y))), _e238, _e239);
    m = _e240;
    let _e242 = mip;
    if (_e242 == 0i) {
        {
            let _e245 = eval_auto_exposure();
            exp_scale_2 = _e245;
            let _e247 = a;
            let _e248 = exp_scale_2;
            let _e249 = soft_threshold(_e247, _e248);
            a = _e249;
            let _e250 = b;
            let _e251 = exp_scale_2;
            let _e252 = soft_threshold(_e250, _e251);
            b = _e252;
            let _e253 = c_5;
            let _e254 = exp_scale_2;
            let _e255 = soft_threshold(_e253, _e254);
            c_5 = _e255;
            let _e256 = d_t;
            let _e257 = exp_scale_2;
            let _e258 = soft_threshold(_e256, _e257);
            d_t = _e258;
            let _e259 = e_t;
            let _e260 = exp_scale_2;
            let _e261 = soft_threshold(_e259, _e260);
            e_t = _e261;
            let _e262 = f;
            let _e263 = exp_scale_2;
            let _e264 = soft_threshold(_e262, _e263);
            f = _e264;
            let _e265 = g;
            let _e266 = exp_scale_2;
            let _e267 = soft_threshold(_e265, _e266);
            g = _e267;
            let _e268 = h;
            let _e269 = exp_scale_2;
            let _e270 = soft_threshold(_e268, _e269);
            h = _e270;
            let _e271 = i_t;
            let _e272 = exp_scale_2;
            let _e273 = soft_threshold(_e271, _e272);
            i_t = _e273;
            let _e274 = j_t;
            let _e275 = exp_scale_2;
            let _e276 = soft_threshold(_e274, _e275);
            j_t = _e276;
            let _e277 = k;
            let _e278 = exp_scale_2;
            let _e279 = soft_threshold(_e277, _e278);
            k = _e279;
            let _e280 = l;
            let _e281 = exp_scale_2;
            let _e282 = soft_threshold(_e280, _e281);
            l = _e282;
            let _e283 = m;
            let _e284 = exp_scale_2;
            let _e285 = soft_threshold(_e283, _e284);
            m = _e285;
            let _e286 = d_t;
            let _e287 = e_t;
            let _e289 = i_t;
            let _e291 = j_t;
            g0_ = ((((_e286 + _e287) + _e289) + _e291) * 0.25f);
            let _e296 = a;
            let _e297 = b;
            let _e299 = f;
            let _e301 = g;
            g1_ = ((((_e296 + _e297) + _e299) + _e301) * 0.25f);
            let _e306 = b;
            let _e307 = c_5;
            let _e309 = g;
            let _e311 = h;
            g2_ = ((((_e306 + _e307) + _e309) + _e311) * 0.25f);
            let _e316 = f;
            let _e317 = g;
            let _e319 = k;
            let _e321 = l;
            g3_ = ((((_e316 + _e317) + _e319) + _e321) * 0.25f);
            let _e326 = g;
            let _e327 = h;
            let _e329 = l;
            let _e331 = m;
            g4_ = ((((_e326 + _e327) + _e329) + _e331) * 0.25f);
            let _e336 = g0_;
            let _e337 = karis_weight(_e336);
            w0_ = (_e337 * 0.5f);
            let _e341 = g1_;
            let _e342 = karis_weight(_e341);
            w1_ = (_e342 * 0.125f);
            let _e346 = g2_;
            let _e347 = karis_weight(_e346);
            w2_ = (_e347 * 0.125f);
            let _e351 = g3_;
            let _e352 = karis_weight(_e351);
            w3_ = (_e352 * 0.125f);
            let _e356 = g4_;
            let _e357 = karis_weight(_e356);
            w4_ = (_e357 * 0.125f);
            let _e361 = w0_;
            let _e362 = w1_;
            let _e364 = w2_;
            let _e366 = w3_;
            let _e368 = w4_;
            wsum = max(((((_e361 + _e362) + _e364) + _e366) + _e368), 0.00001f);
            let _e373 = g0_;
            let _e374 = w0_;
            let _e376 = g1_;
            let _e377 = w1_;
            let _e380 = g2_;
            let _e381 = w2_;
            let _e384 = g3_;
            let _e385 = w3_;
            let _e388 = g4_;
            let _e389 = w4_;
            let _e392 = wsum;
            bright = ((((((_e373 * _e374) + (_e376 * _e377)) + (_e380 * _e381)) + (_e384 * _e385)) + (_e388 * _e389)) / vec3(_e392));
            let _e396 = p;
            persist = clamp(_e396.mode.w, 0f, 0.35f);
            let _e403 = persist;
            if (_e403 > 0.0005f) {
                {
                    let _e406 = v_uv_1;
                    let _e412 = textureSample(aux_tex, aux_smp, clamp(_e406, vec2(0.0005f), vec2(0.9995f)));
                    prev = _e412.xyz;
                    let _e415 = prev;
                    let _e418 = prev;
                    let _e419 = wgsl_isnan_1(_e418);
                    prev = select(_e415, vec3(0f), _e419);
                    let _e421 = prev;
                    let _e424 = prev;
                    let _e425 = wgsl_isinf_1(_e424);
                    prev = select(_e421, vec3(0f), _e425);
                    let _e427 = prev;
                    prev = min(max(_e427, vec3(0f)), vec3(16f));
                    let _e436 = bright;
                    let _e437 = prev;
                    let _e438 = persist;
                    bright = max(vec3(0f), mix(_e436, _e437, vec3(_e438)));
                }
            }
            let _e442 = bright;
            out_color = vec4<f32>(_e442.x, _e442.y, _e442.z, 1f);
            return;
        }
    }
    let _e448 = g;
    res = (_e448 * 0.125f);
    let _e452 = res;
    let _e453 = a;
    let _e454 = c_5;
    let _e456 = k;
    let _e458 = m;
    res = (_e452 + ((((_e453 + _e454) + _e456) + _e458) * 0.03125f));
    let _e463 = res;
    let _e464 = b;
    let _e465 = f;
    let _e467 = h;
    let _e469 = l;
    res = (_e463 + ((((_e464 + _e465) + _e467) + _e469) * 0.0625f));
    let _e474 = res;
    let _e475 = d_t;
    let _e476 = e_t;
    let _e478 = i_t;
    let _e480 = j_t;
    res = (_e474 + ((((_e475 + _e476) + _e478) + _e480) * 0.125f));
    let _e485 = res;
    let _e488 = max(_e485, vec3(0f));
    out_color = vec4<f32>(_e488.x, _e488.y, _e488.z, 1f);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e36 = out_color;
    return FragmentOutput(_e36);
}
