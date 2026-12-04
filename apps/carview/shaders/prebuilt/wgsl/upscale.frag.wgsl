diagnostic(off, derivative_uniformity);

struct UpscalePush {
    src_size: vec4<f32>,
    dst_size: vec4<f32>,
    params: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

@id(0) override kFastCas: bool = false;

@group(0) @binding(0) 
var src_tex_tex: texture_2d<f32>;
@group(0) @binding(16) 
var src_tex_smp: sampler;
@group(2) @binding(0) 
var<uniform> pc: UpscalePush;
var<private> v_uv_1: vec2<f32>;
var<private> out_color: vec4<f32>;

fn luma_g(c: vec3<f32>) -> f32 {
    var c_1: vec3<f32>;

    c_1 = c;
    let _e14 = c_1;
    let _e18 = c_1;
    let _e22 = c_1;
    return ((_e14.y * 0.5f) + ((_e18.x * 0.25f) + (_e22.z * 0.25f)));
}

fn cas_filter(uv: vec2<f32>, sharp: f32) -> vec3<f32> {
    var uv_1: vec2<f32>;
    var sharp_1: f32;
    var d: vec2<f32>;
    var b: vec3<f32>;
    var d0_: vec3<f32>;
    var e: vec3<f32>;
    var f: vec3<f32>;
    var h: vec3<f32>;
    var mn: vec3<f32>;
    var mx: vec3<f32>;
    var a: vec3<f32>;
    var c_2: vec3<f32>;
    var g: vec3<f32>;
    var i: vec3<f32>;
    var rcpM: vec3<f32>;
    var amp: vec3<f32>;
    var peak: f32;
    var w: vec3<f32>;
    var rcpW: vec3<f32>;

    uv_1 = uv;
    sharp_1 = sharp;
    let _e16 = pc;
    d = _e16.src_size.zw;
    let _e20 = uv_1;
    let _e22 = d;
    let _e27 = textureSample(src_tex_tex, src_tex_smp, (_e20 + vec2<f32>(0f, -(_e22.y))));
    b = _e27.xyz;
    let _e30 = uv_1;
    let _e31 = d;
    let _e37 = textureSample(src_tex_tex, src_tex_smp, (_e30 + vec2<f32>(-(_e31.x), 0f)));
    d0_ = _e37.xyz;
    let _e40 = uv_1;
    let _e41 = textureSample(src_tex_tex, src_tex_smp, _e40);
    e = _e41.xyz;
    let _e44 = uv_1;
    let _e45 = d;
    let _e50 = textureSample(src_tex_tex, src_tex_smp, (_e44 + vec2<f32>(_e45.x, 0f)));
    f = _e50.xyz;
    let _e53 = uv_1;
    let _e55 = d;
    let _e59 = textureSample(src_tex_tex, src_tex_smp, (_e53 + vec2<f32>(0f, _e55.y)));
    h = _e59.xyz;
    let _e62 = d0_;
    let _e63 = e;
    let _e65 = f;
    let _e66 = b;
    let _e69 = h;
    mn = min(min(min(_e62, _e63), min(_e65, _e66)), _e69);
    let _e72 = d0_;
    let _e73 = e;
    let _e75 = f;
    let _e76 = b;
    let _e79 = h;
    mx = max(max(max(_e72, _e73), max(_e75, _e76)), _e79);
    if !(kFastCas) {
        {
            let _e83 = uv_1;
            let _e84 = d;
            let _e87 = d;
            let _e92 = textureSample(src_tex_tex, src_tex_smp, (_e83 + vec2<f32>(-(_e84.x), -(_e87.y))));
            a = _e92.xyz;
            let _e95 = uv_1;
            let _e96 = d;
            let _e98 = d;
            let _e103 = textureSample(src_tex_tex, src_tex_smp, (_e95 + vec2<f32>(_e96.x, -(_e98.y))));
            c_2 = _e103.xyz;
            let _e106 = uv_1;
            let _e107 = d;
            let _e110 = d;
            let _e114 = textureSample(src_tex_tex, src_tex_smp, (_e106 + vec2<f32>(-(_e107.x), _e110.y)));
            g = _e114.xyz;
            let _e117 = uv_1;
            let _e118 = d;
            let _e120 = d;
            let _e124 = textureSample(src_tex_tex, src_tex_smp, (_e117 + vec2<f32>(_e118.x, _e120.y)));
            i = _e124.xyz;
            let _e127 = mn;
            let _e128 = mn;
            let _e129 = a;
            let _e130 = c_2;
            let _e132 = g;
            let _e133 = i;
            mn = (_e127 + min(_e128, min(min(_e129, _e130), min(_e132, _e133))));
            let _e138 = mx;
            let _e139 = mx;
            let _e140 = a;
            let _e141 = c_2;
            let _e143 = g;
            let _e144 = i;
            mx = (_e138 + max(_e139, max(max(_e140, _e141), max(_e143, _e144))));
        }
    } else {
        {
            let _e149 = mn;
            mn = (_e149 * 2f);
            let _e152 = mx;
            mx = (_e152 * 2f);
        }
    }
    let _e156 = mx;
    rcpM = (vec3(1f) / max(_e156, vec3(0.0001f)));
    let _e163 = mn;
    let _e165 = mx;
    let _e169 = rcpM;
    amp = clamp((min(_e163, (vec3(2f) - _e165)) * _e169), vec3(0f), vec3(1f));
    let _e177 = amp;
    amp = sqrt(_e177);
    let _e183 = sharp_1;
    peak = (-1f / mix(8f, 5f, clamp(_e183, 0f, 1f)));
    let _e190 = amp;
    let _e191 = peak;
    w = (_e190 * _e191);
    let _e197 = w;
    rcpW = (vec3(1f) / (vec3(1f) + (4f * _e197)));
    let _e204 = b;
    let _e205 = d0_;
    let _e207 = f;
    let _e209 = h;
    let _e211 = w;
    let _e213 = e;
    let _e215 = rcpW;
    return clamp(((((((_e204 + _e205) + _e207) + _e209) * _e211) + _e213) * _e215), vec3(0f), vec3(1f));
}

fn easu_set(dir: ptr<function, vec2<f32>>, len: ptr<function, f32>, pp: vec2<f32>, biS: bool, biT: bool, biU: bool, biV: bool, lA: f32, lB: f32, lC: f32, lD: f32, lE: f32) {
    var pp_1: vec2<f32>;
    var biS_1: bool;
    var biT_1: bool;
    var biU_1: bool;
    var biV_1: bool;
    var lA_1: f32;
    var lB_1: f32;
    var lC_1: f32;
    var lD_1: f32;
    var lE_1: f32;
    var w_1: f32 = 0f;
    var dc: f32;
    var cb: f32;
    var lenX: f32;
    var local: f32;
    var dirX: f32;
    var ec: f32;
    var ca: f32;
    var lenY: f32;
    var local_1: f32;
    var dirY: f32;

    pp_1 = pp;
    biS_1 = biS;
    biT_1 = biT;
    biU_1 = biU;
    biV_1 = biV;
    lA_1 = lA;
    lB_1 = lB;
    lC_1 = lC;
    lD_1 = lD;
    lE_1 = lE;
    let _e36 = biS_1;
    if _e36 {
        let _e38 = pp_1;
        let _e42 = pp_1;
        w_1 = ((1f - _e38.x) * (1f - _e42.y));
    }
    let _e46 = biT_1;
    if _e46 {
        let _e47 = pp_1;
        let _e50 = pp_1;
        w_1 = (_e47.x * (1f - _e50.y));
    }
    let _e54 = biU_1;
    if _e54 {
        let _e56 = pp_1;
        let _e59 = pp_1;
        w_1 = ((1f - _e56.x) * _e59.y);
    }
    let _e62 = biV_1;
    if _e62 {
        let _e63 = pp_1;
        let _e65 = pp_1;
        w_1 = (_e63.x * _e65.y);
    }
    let _e68 = lD_1;
    let _e69 = lC_1;
    dc = (_e68 - _e69);
    let _e72 = lC_1;
    let _e73 = lB_1;
    cb = (_e72 - _e73);
    let _e76 = dc;
    let _e78 = cb;
    lenX = max(abs(_e76), abs(_e78));
    let _e82 = lenX;
    if (_e82 > 0.0001f) {
        let _e86 = lenX;
        local = (1f / _e86);
    } else {
        local = 0f;
    }
    let _e90 = local;
    lenX = _e90;
    let _e91 = lD_1;
    let _e92 = lB_1;
    dirX = (_e91 - _e92);
    let _e96 = (*dir);
    let _e98 = dirX;
    let _e99 = w_1;
    (*dir).x = (_e96.x + (_e98 * _e99));
    let _e102 = dirX;
    let _e104 = lenX;
    lenX = clamp((abs(_e102) * _e104), 0f, 1f);
    let _e109 = lenX;
    let _e110 = lenX;
    lenX = (_e109 * _e110);
    let _e112 = (*len);
    let _e113 = lenX;
    let _e114 = w_1;
    (*len) = (_e112 + (_e113 * _e114));
    let _e117 = lE_1;
    let _e118 = lC_1;
    ec = (_e117 - _e118);
    let _e121 = lC_1;
    let _e122 = lA_1;
    ca = (_e121 - _e122);
    let _e125 = ec;
    let _e127 = ca;
    lenY = max(abs(_e125), abs(_e127));
    let _e131 = lenY;
    if (_e131 > 0.0001f) {
        let _e135 = lenY;
        local_1 = (1f / _e135);
    } else {
        local_1 = 0f;
    }
    let _e139 = local_1;
    lenY = _e139;
    let _e140 = lE_1;
    let _e141 = lA_1;
    dirY = (_e140 - _e141);
    let _e145 = (*dir);
    let _e147 = dirY;
    let _e148 = w_1;
    (*dir).y = (_e145.y + (_e147 * _e148));
    let _e151 = dirY;
    let _e153 = lenY;
    lenY = clamp((abs(_e151) * _e153), 0f, 1f);
    let _e158 = lenY;
    let _e159 = lenY;
    lenY = (_e158 * _e159);
    let _e161 = (*len);
    let _e162 = lenY;
    let _e163 = w_1;
    (*len) = (_e161 + (_e162 * _e163));
    return;
}

fn easu_tap(aC: ptr<function, vec3<f32>>, aW: ptr<function, f32>, off: vec2<f32>, dir_1: vec2<f32>, len2_: vec2<f32>, lob: f32, clp: f32, c_3: vec3<f32>) {
    var off_1: vec2<f32>;
    var dir_2: vec2<f32>;
    var len2_1: vec2<f32>;
    var lob_1: f32;
    var clp_1: f32;
    var c_4: vec3<f32>;
    var v: vec2<f32>;
    var d2_: f32;
    var wB: f32;
    var wA: f32;
    var w_2: f32;

    off_1 = off;
    dir_2 = dir_1;
    len2_1 = len2_;
    lob_1 = lob;
    clp_1 = clp;
    c_4 = c_3;
    let _e28 = off_1;
    let _e30 = dir_2;
    let _e33 = off_1;
    let _e35 = dir_2;
    v.x = ((_e28.x * _e30.x) + (_e33.y * _e35.y));
    let _e40 = off_1;
    let _e42 = dir_2;
    let _e46 = off_1;
    let _e48 = dir_2;
    v.y = ((_e40.x * -(_e42.y)) + (_e46.y * _e48.x));
    let _e52 = v;
    let _e53 = len2_1;
    v = (_e52 * _e53);
    let _e55 = v;
    let _e56 = v;
    let _e58 = clp_1;
    d2_ = min(dot(_e55, _e56), _e58);
    let _e62 = d2_;
    wB = ((0.4f * _e62) - 1f);
    let _e67 = lob_1;
    let _e68 = d2_;
    wA = ((_e67 * _e68) - 1f);
    let _e73 = wB;
    let _e74 = wB;
    wB = (_e73 * _e74);
    let _e76 = wA;
    let _e77 = wA;
    wA = (_e76 * _e77);
    let _e80 = wB;
    wB = ((1.5625f * _e80) - 0.5625f);
    let _e84 = wB;
    let _e85 = wA;
    w_2 = (_e84 * _e85);
    let _e88 = (*aC);
    let _e89 = c_4;
    let _e90 = w_2;
    (*aC) = (_e88 + (_e89 * _e90));
    let _e93 = (*aW);
    let _e94 = w_2;
    (*aW) = (_e93 + _e94);
    return;
}

fn fsr1_easu(dst_uv: vec2<f32>) -> vec3<f32> {
    var dst_uv_1: vec2<f32>;
    var ip: vec2<f32>;
    var fp: vec2<f32>;
    var pp_2: vec2<f32>;
    var p0_: vec2<f32>;
    var d_1: vec2<f32>;
    var b_1: vec3<f32>;
    var c_5: vec3<f32>;
    var e_1: vec3<f32>;
    var f_1: vec3<f32>;
    var g_1: vec3<f32>;
    var h_1: vec3<f32>;
    var i_1: vec3<f32>;
    var j: vec3<f32>;
    var k: vec3<f32>;
    var l: vec3<f32>;
    var n: vec3<f32>;
    var o: vec3<f32>;
    var lb: f32;
    var lc: f32;
    var le: f32;
    var lf: f32;
    var lg: f32;
    var lh: f32;
    var li: f32;
    var lj: f32;
    var lk: f32;
    var ll: f32;
    var ln: f32;
    var lo: f32;
    var dir_3: vec2<f32> = vec2(0f);
    var len_1: f32 = 0f;
    var dirR: f32;
    var stretch: f32;
    var len2_2: vec2<f32>;
    var lob_2: f32;
    var clp_2: f32;
    var min4_: vec3<f32>;
    var max4_: vec3<f32>;
    var aC_1: vec3<f32> = vec3(0f);
    var aW_1: f32 = 0f;

    dst_uv_1 = dst_uv;
    let _e14 = dst_uv_1;
    let _e15 = pc;
    ip = ((_e14 * _e15.src_size.xy) - vec2(0.5f));
    let _e23 = ip;
    fp = floor(_e23);
    let _e26 = ip;
    let _e27 = fp;
    pp_2 = (_e26 - _e27);
    let _e30 = fp;
    let _e34 = pc;
    p0_ = ((_e30 + vec2(0.5f)) * _e34.src_size.zw);
    let _e39 = pc;
    d_1 = _e39.src_size.zw;
    let _e43 = p0_;
    let _e45 = d_1;
    let _e50 = textureSample(src_tex_tex, src_tex_smp, (_e43 + vec2<f32>(0f, -(_e45.y))));
    b_1 = _e50.xyz;
    let _e53 = p0_;
    let _e54 = d_1;
    let _e56 = d_1;
    let _e61 = textureSample(src_tex_tex, src_tex_smp, (_e53 + vec2<f32>(_e54.x, -(_e56.y))));
    c_5 = _e61.xyz;
    let _e64 = p0_;
    let _e65 = d_1;
    let _e71 = textureSample(src_tex_tex, src_tex_smp, (_e64 + vec2<f32>(-(_e65.x), 0f)));
    e_1 = _e71.xyz;
    let _e74 = p0_;
    let _e75 = textureSample(src_tex_tex, src_tex_smp, _e74);
    f_1 = _e75.xyz;
    let _e78 = p0_;
    let _e79 = d_1;
    let _e84 = textureSample(src_tex_tex, src_tex_smp, (_e78 + vec2<f32>(_e79.x, 0f)));
    g_1 = _e84.xyz;
    let _e87 = p0_;
    let _e89 = d_1;
    let _e95 = textureSample(src_tex_tex, src_tex_smp, (_e87 + vec2<f32>((2f * _e89.x), 0f)));
    h_1 = _e95.xyz;
    let _e98 = p0_;
    let _e99 = d_1;
    let _e102 = d_1;
    let _e106 = textureSample(src_tex_tex, src_tex_smp, (_e98 + vec2<f32>(-(_e99.x), _e102.y)));
    i_1 = _e106.xyz;
    let _e109 = p0_;
    let _e111 = d_1;
    let _e115 = textureSample(src_tex_tex, src_tex_smp, (_e109 + vec2<f32>(0f, _e111.y)));
    j = _e115.xyz;
    let _e118 = p0_;
    let _e119 = d_1;
    let _e121 = d_1;
    let _e125 = textureSample(src_tex_tex, src_tex_smp, (_e118 + vec2<f32>(_e119.x, _e121.y)));
    k = _e125.xyz;
    let _e128 = p0_;
    let _e130 = d_1;
    let _e133 = d_1;
    let _e137 = textureSample(src_tex_tex, src_tex_smp, (_e128 + vec2<f32>((2f * _e130.x), _e133.y)));
    l = _e137.xyz;
    let _e140 = p0_;
    let _e143 = d_1;
    let _e148 = textureSample(src_tex_tex, src_tex_smp, (_e140 + vec2<f32>(0f, (2f * _e143.y))));
    n = _e148.xyz;
    let _e151 = p0_;
    let _e152 = d_1;
    let _e155 = d_1;
    let _e160 = textureSample(src_tex_tex, src_tex_smp, (_e151 + vec2<f32>(_e152.x, (2f * _e155.y))));
    o = _e160.xyz;
    let _e163 = b_1;
    let _e164 = luma_g(_e163);
    lb = _e164;
    let _e166 = c_5;
    let _e167 = luma_g(_e166);
    lc = _e167;
    let _e169 = e_1;
    let _e170 = luma_g(_e169);
    le = _e170;
    let _e172 = f_1;
    let _e173 = luma_g(_e172);
    lf = _e173;
    let _e175 = g_1;
    let _e176 = luma_g(_e175);
    lg = _e176;
    let _e178 = h_1;
    let _e179 = luma_g(_e178);
    lh = _e179;
    let _e181 = i_1;
    let _e182 = luma_g(_e181);
    li = _e182;
    let _e184 = j;
    let _e185 = luma_g(_e184);
    lj = _e185;
    let _e187 = k;
    let _e188 = luma_g(_e187);
    lk = _e188;
    let _e190 = l;
    let _e191 = luma_g(_e190);
    ll = _e191;
    let _e193 = n;
    let _e194 = luma_g(_e193);
    ln = _e194;
    let _e196 = o;
    let _e197 = luma_g(_e196);
    lo = _e197;
    let _e206 = pp_2;
    let _e211 = lb;
    let _e212 = le;
    let _e213 = lf;
    let _e214 = lg;
    let _e215 = lj;
    easu_set((&dir_3), (&len_1), _e206, true, false, false, false, _e211, _e212, _e213, _e214, _e215);
    let _e220 = pp_2;
    let _e225 = lc;
    let _e226 = lf;
    let _e227 = lg;
    let _e228 = lh;
    let _e229 = lk;
    easu_set((&dir_3), (&len_1), _e220, false, true, false, false, _e225, _e226, _e227, _e228, _e229);
    let _e234 = pp_2;
    let _e239 = lf;
    let _e240 = li;
    let _e241 = lj;
    let _e242 = lk;
    let _e243 = ln;
    easu_set((&dir_3), (&len_1), _e234, false, false, true, false, _e239, _e240, _e241, _e242, _e243);
    let _e248 = pp_2;
    let _e253 = lg;
    let _e254 = lj;
    let _e255 = lk;
    let _e256 = ll;
    let _e257 = lo;
    easu_set((&dir_3), (&len_1), _e248, false, false, false, true, _e253, _e254, _e255, _e256, _e257);
    let _e260 = dir_3;
    let _e262 = dir_3;
    dirR = dot(vec2<f32>(_e260), vec2<f32>(_e262));
    let _e266 = dirR;
    if (_e266 < 0.0001f) {
        dir_3 = vec2<f32>(1f, 0f);
    } else {
        let _e272 = dir_3;
        let _e274 = dirR;
        dir_3 = vec2<f32>((vec2<f32>(_e272) * inverseSqrt(_e274)));
    }
    let _e278 = len_1;
    len_1 = (_e278 * 0.5f);
    let _e281 = len_1;
    let _e282 = len_1;
    len_1 = (_e281 * _e282);
    let _e284 = dir_3;
    let _e285 = dir_3;
    let _e287 = dir_3;
    let _e290 = dir_3;
    stretch = (dot(_e284, _e285) / max(abs(_e287.x), abs(_e290.y)));
    let _e297 = stretch;
    let _e300 = len_1;
    let _e305 = len_1;
    len2_2 = vec2<f32>((1f + ((_e297 - 1f) * _e300)), (1f - (0.5f * _e305)));
    let _e316 = len_1;
    lob_2 = (0.5f + (-0.29f * _e316));
    let _e321 = lob_2;
    clp_2 = (1f / _e321);
    let _e324 = f_1;
    let _e325 = g_1;
    let _e327 = j;
    let _e328 = k;
    min4_ = min(min(_e324, _e325), min(_e327, _e328));
    let _e332 = f_1;
    let _e333 = g_1;
    let _e335 = j;
    let _e336 = k;
    max4_ = max(max(_e332, _e333), max(_e335, _e336));
    let _e351 = pp_2;
    let _e353 = dir_3;
    let _e354 = len2_2;
    let _e355 = lob_2;
    let _e356 = clp_2;
    let _e357 = b_1;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(0f, -1f) - _e351), _e353, _e354, _e355, _e356, _e357);
    let _e366 = pp_2;
    let _e368 = dir_3;
    let _e369 = len2_2;
    let _e370 = lob_2;
    let _e371 = clp_2;
    let _e372 = c_5;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(1f, -1f) - _e366), _e368, _e369, _e370, _e371, _e372);
    let _e381 = pp_2;
    let _e383 = dir_3;
    let _e384 = len2_2;
    let _e385 = lob_2;
    let _e386 = clp_2;
    let _e387 = e_1;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(-1f, 0f) - _e381), _e383, _e384, _e385, _e386, _e387);
    let _e395 = pp_2;
    let _e397 = dir_3;
    let _e398 = len2_2;
    let _e399 = lob_2;
    let _e400 = clp_2;
    let _e401 = f_1;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(0f, 0f) - _e395), _e397, _e398, _e399, _e400, _e401);
    let _e409 = pp_2;
    let _e411 = dir_3;
    let _e412 = len2_2;
    let _e413 = lob_2;
    let _e414 = clp_2;
    let _e415 = g_1;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(1f, 0f) - _e409), _e411, _e412, _e413, _e414, _e415);
    let _e423 = pp_2;
    let _e425 = dir_3;
    let _e426 = len2_2;
    let _e427 = lob_2;
    let _e428 = clp_2;
    let _e429 = h_1;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(2f, 0f) - _e423), _e425, _e426, _e427, _e428, _e429);
    let _e438 = pp_2;
    let _e440 = dir_3;
    let _e441 = len2_2;
    let _e442 = lob_2;
    let _e443 = clp_2;
    let _e444 = i_1;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(-1f, 1f) - _e438), _e440, _e441, _e442, _e443, _e444);
    let _e452 = pp_2;
    let _e454 = dir_3;
    let _e455 = len2_2;
    let _e456 = lob_2;
    let _e457 = clp_2;
    let _e458 = j;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(0f, 1f) - _e452), _e454, _e455, _e456, _e457, _e458);
    let _e466 = pp_2;
    let _e468 = dir_3;
    let _e469 = len2_2;
    let _e470 = lob_2;
    let _e471 = clp_2;
    let _e472 = k;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(1f, 1f) - _e466), _e468, _e469, _e470, _e471, _e472);
    let _e480 = pp_2;
    let _e482 = dir_3;
    let _e483 = len2_2;
    let _e484 = lob_2;
    let _e485 = clp_2;
    let _e486 = l;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(2f, 1f) - _e480), _e482, _e483, _e484, _e485, _e486);
    let _e494 = pp_2;
    let _e496 = dir_3;
    let _e497 = len2_2;
    let _e498 = lob_2;
    let _e499 = clp_2;
    let _e500 = n;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(0f, 2f) - _e494), _e496, _e497, _e498, _e499, _e500);
    let _e508 = pp_2;
    let _e510 = dir_3;
    let _e511 = len2_2;
    let _e512 = lob_2;
    let _e513 = clp_2;
    let _e514 = o;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(1f, 2f) - _e508), _e510, _e511, _e512, _e513, _e514);
    let _e517 = aC_1;
    let _e518 = aW_1;
    let _e523 = min4_;
    let _e524 = max4_;
    return clamp((_e517 / vec3(max(_e518, 0.0001f))), _e523, _e524);
}

fn fsr1_rcas(uv_2: vec2<f32>, sharp_2: f32) -> vec3<f32> {
    var uv_3: vec2<f32>;
    var sharp_3: f32;
    var d_2: vec2<f32>;
    var b_2: vec3<f32>;
    var d0_1: vec3<f32>;
    var e_2: vec3<f32>;
    var f_2: vec3<f32>;
    var h_2: vec3<f32>;
    var bL: f32;
    var dL: f32;
    var eL: f32;
    var fL: f32;
    var hL: f32;
    var nz: f32;
    var mxL: f32;
    var mnL: f32;
    var mn4_: vec3<f32>;
    var mx4_: vec3<f32>;
    var hitMin: vec3<f32>;
    var hitMax: vec3<f32>;
    var lobeRGB: vec3<f32>;
    var lobe: f32;
    var atten: f32;
    var w_3: f32;

    uv_3 = uv_2;
    sharp_3 = sharp_2;
    let _e16 = pc;
    d_2 = _e16.src_size.zw;
    let _e20 = uv_3;
    let _e22 = d_2;
    let _e27 = textureSample(src_tex_tex, src_tex_smp, (_e20 + vec2<f32>(0f, -(_e22.y))));
    b_2 = _e27.xyz;
    let _e30 = uv_3;
    let _e31 = d_2;
    let _e37 = textureSample(src_tex_tex, src_tex_smp, (_e30 + vec2<f32>(-(_e31.x), 0f)));
    d0_1 = _e37.xyz;
    let _e40 = uv_3;
    let _e41 = textureSample(src_tex_tex, src_tex_smp, _e40);
    e_2 = _e41.xyz;
    let _e44 = uv_3;
    let _e45 = d_2;
    let _e50 = textureSample(src_tex_tex, src_tex_smp, (_e44 + vec2<f32>(_e45.x, 0f)));
    f_2 = _e50.xyz;
    let _e53 = uv_3;
    let _e55 = d_2;
    let _e59 = textureSample(src_tex_tex, src_tex_smp, (_e53 + vec2<f32>(0f, _e55.y)));
    h_2 = _e59.xyz;
    let _e62 = b_2;
    let _e63 = luma_g(_e62);
    bL = _e63;
    let _e65 = d0_1;
    let _e66 = luma_g(_e65);
    dL = _e66;
    let _e68 = e_2;
    let _e69 = luma_g(_e68);
    eL = _e69;
    let _e71 = f_2;
    let _e72 = luma_g(_e71);
    fL = _e72;
    let _e74 = h_2;
    let _e75 = luma_g(_e74);
    hL = _e75;
    let _e78 = bL;
    let _e79 = dL;
    let _e81 = fL;
    let _e83 = hL;
    let _e86 = eL;
    nz = ((0.25f * (((_e78 + _e79) + _e81) + _e83)) - _e86);
    let _e89 = bL;
    let _e90 = dL;
    let _e92 = fL;
    let _e93 = hL;
    let _e94 = eL;
    mxL = max(max(_e89, _e90), max(_e92, max(_e93, _e94)));
    let _e99 = bL;
    let _e100 = dL;
    let _e102 = fL;
    let _e103 = hL;
    let _e104 = eL;
    mnL = min(min(_e99, _e100), min(_e102, min(_e103, _e104)));
    let _e109 = nz;
    let _e111 = mxL;
    let _e112 = mnL;
    nz = clamp((abs(_e109) / max((_e111 - _e112), 0.0001f)), 0f, 1f);
    let _e122 = nz;
    nz = ((-0.5f * _e122) + 1f);
    let _e126 = b_2;
    let _e127 = d0_1;
    let _e129 = f_2;
    let _e130 = h_2;
    mn4_ = min(min(_e126, _e127), min(_e129, _e130));
    let _e134 = b_2;
    let _e135 = d0_1;
    let _e137 = f_2;
    let _e138 = h_2;
    mx4_ = max(max(_e134, _e135), max(_e137, _e138));
    let _e142 = mn4_;
    let _e144 = mx4_;
    hitMin = (_e142 / max((4f * _e144), vec3(0.0001f)));
    let _e152 = mx4_;
    let _e156 = mn4_;
    hitMax = ((vec3(1f) - _e152) / min(((4f * _e156) - vec3(4f)), vec3(-0.0001f)));
    let _e167 = hitMin;
    let _e169 = hitMax;
    lobeRGB = max(-(_e167), _e169);
    let _e174 = lobeRGB;
    let _e176 = lobeRGB;
    let _e178 = lobeRGB;
    lobe = max(-0.1875f, min(max(_e174.x, max(_e176.y, _e178.z)), 0f));
    let _e187 = sharp_3;
    atten = exp2((-(clamp((1f - _e187), 0f, 1f)) * 2f));
    let _e197 = lobe;
    let _e198 = nz;
    let _e200 = atten;
    w_3 = ((_e197 * _e198) * _e200);
    let _e203 = b_2;
    let _e204 = d0_1;
    let _e206 = f_2;
    let _e208 = h_2;
    let _e210 = w_3;
    let _e212 = e_2;
    let _e215 = w_3;
    return clamp(((((((_e203 + _e204) + _e206) + _e208) * _e210) + _e212) / vec3(((4f * _e215) + 1f))), vec3(0f), vec3(1f));
}

fn main_1() {
    var mode: i32;
    var col: vec3<f32>;
    var g_2: f32;

    let _e12 = pc;
    mode = i32((_e12.params.x + 0.5f));
    let _e20 = mode;
    if (_e20 == 1i) {
        let _e23 = v_uv_1;
        let _e24 = pc;
        let _e27 = cas_filter(_e23, _e24.params.y);
        col = _e27;
    } else {
        let _e28 = mode;
        if (_e28 == 2i) {
            let _e31 = v_uv_1;
            let _e32 = fsr1_easu(_e31);
            col = _e32;
        } else {
            let _e33 = mode;
            if (_e33 == 3i) {
                let _e36 = v_uv_1;
                let _e37 = pc;
                let _e40 = fsr1_rcas(_e36, _e37.params.y);
                col = _e40;
            } else {
                let _e41 = v_uv_1;
                let _e42 = textureSample(src_tex_tex, src_tex_smp, _e41);
                col = _e42.xyz;
            }
        }
    }
    let _e44 = pc;
    if (abs(_e44.params.w) > 0.00001f) {
        {
            let _e50 = pc;
            g_2 = exp2((-(clamp(_e50.params.w, -0.35f, 0.35f)) * 1.8f));
            let _e62 = col;
            let _e66 = g_2;
            col = clamp(pow(max(_e62, vec3(0f)), vec3(_e66)), vec3(0f), vec3(1f));
        }
    }
    let _e74 = col;
    let _e75 = pc;
    out_color = vec4<f32>(_e74.x, _e74.y, _e74.z, _e75.params.z);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e20 = out_color;
    return FragmentOutput(_e20);
}
