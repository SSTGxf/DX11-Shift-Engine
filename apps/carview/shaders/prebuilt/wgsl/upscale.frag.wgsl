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
@id(1) override kCasOnly: bool = false;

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
    let _e15 = c_1;
    let _e19 = c_1;
    let _e23 = c_1;
    return ((_e15.y * 0.5f) + ((_e19.x * 0.25f) + (_e23.z * 0.25f)));
}

fn cas_filter(uv: vec2<f32>, sharp: f32) -> vec3<f32> {
    var uv_1: vec2<f32>;
    var sharp_1: f32;
    var d: vec2<f32>;
    var uv_sc: vec2<f32>;
    var suv: vec2<f32>;
    var uv_lo: vec2<f32>;
    var uv_hi: vec2<f32>;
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
    let _e17 = pc;
    d = _e17.src_size.zw;
    let _e21 = pc;
    let _e24 = d;
    uv_sc = (_e21.src_size.xy * _e24);
    let _e27 = uv_1;
    let _e28 = uv_sc;
    suv = (_e27 * _e28);
    let _e31 = uv_sc;
    let _e35 = uv_sc;
    if ((_e31.x < 0.999f) || (_e35.y < 0.999f)) {
        {
            let _e40 = d;
            uv_lo = (_e40 * 1.5f);
            let _e44 = uv_sc;
            let _e45 = uv_lo;
            let _e47 = uv_lo;
            uv_hi = max((_e44 - _e45), _e47);
            let _e50 = suv;
            let _e51 = uv_lo;
            let _e52 = uv_hi;
            suv = clamp(_e50, _e51, _e52);
        }
    }
    let _e54 = suv;
    let _e56 = d;
    let _e61 = textureSample(src_tex_tex, src_tex_smp, (_e54 + vec2<f32>(0f, -(_e56.y))));
    b = _e61.xyz;
    let _e64 = suv;
    let _e65 = d;
    let _e71 = textureSample(src_tex_tex, src_tex_smp, (_e64 + vec2<f32>(-(_e65.x), 0f)));
    d0_ = _e71.xyz;
    let _e74 = suv;
    let _e75 = textureSample(src_tex_tex, src_tex_smp, _e74);
    e = _e75.xyz;
    let _e78 = suv;
    let _e79 = d;
    let _e84 = textureSample(src_tex_tex, src_tex_smp, (_e78 + vec2<f32>(_e79.x, 0f)));
    f = _e84.xyz;
    let _e87 = suv;
    let _e89 = d;
    let _e93 = textureSample(src_tex_tex, src_tex_smp, (_e87 + vec2<f32>(0f, _e89.y)));
    h = _e93.xyz;
    let _e96 = d0_;
    let _e97 = e;
    let _e99 = f;
    let _e100 = b;
    let _e103 = h;
    mn = min(min(min(_e96, _e97), min(_e99, _e100)), _e103);
    let _e106 = d0_;
    let _e107 = e;
    let _e109 = f;
    let _e110 = b;
    let _e113 = h;
    mx = max(max(max(_e106, _e107), max(_e109, _e110)), _e113);
    if !(kFastCas) {
        {
            let _e117 = suv;
            let _e118 = d;
            let _e121 = d;
            let _e126 = textureSample(src_tex_tex, src_tex_smp, (_e117 + vec2<f32>(-(_e118.x), -(_e121.y))));
            a = _e126.xyz;
            let _e129 = suv;
            let _e130 = d;
            let _e132 = d;
            let _e137 = textureSample(src_tex_tex, src_tex_smp, (_e129 + vec2<f32>(_e130.x, -(_e132.y))));
            c_2 = _e137.xyz;
            let _e140 = suv;
            let _e141 = d;
            let _e144 = d;
            let _e148 = textureSample(src_tex_tex, src_tex_smp, (_e140 + vec2<f32>(-(_e141.x), _e144.y)));
            g = _e148.xyz;
            let _e151 = suv;
            let _e152 = d;
            let _e154 = d;
            let _e158 = textureSample(src_tex_tex, src_tex_smp, (_e151 + vec2<f32>(_e152.x, _e154.y)));
            i = _e158.xyz;
            let _e161 = mn;
            let _e162 = mn;
            let _e163 = a;
            let _e164 = c_2;
            let _e166 = g;
            let _e167 = i;
            mn = (_e161 + min(_e162, min(min(_e163, _e164), min(_e166, _e167))));
            let _e172 = mx;
            let _e173 = mx;
            let _e174 = a;
            let _e175 = c_2;
            let _e177 = g;
            let _e178 = i;
            mx = (_e172 + max(_e173, max(max(_e174, _e175), max(_e177, _e178))));
        }
    } else {
        {
            let _e183 = mn;
            mn = (_e183 * 2f);
            let _e186 = mx;
            mx = (_e186 * 2f);
        }
    }
    let _e190 = mx;
    rcpM = (vec3(1f) / max(_e190, vec3(0.0001f)));
    let _e197 = mn;
    let _e199 = mx;
    let _e203 = rcpM;
    amp = clamp((min(_e197, (vec3(2f) - _e199)) * _e203), vec3(0f), vec3(1f));
    let _e211 = amp;
    amp = sqrt(_e211);
    let _e217 = sharp_1;
    peak = (-1f / mix(8f, 5f, clamp(_e217, 0f, 1f)));
    let _e224 = amp;
    let _e225 = peak;
    w = (_e224 * _e225);
    let _e231 = w;
    rcpW = (vec3(1f) / (vec3(1f) + (4f * _e231)));
    let _e238 = b;
    let _e239 = d0_;
    let _e241 = f;
    let _e243 = h;
    let _e245 = w;
    let _e247 = e;
    let _e249 = rcpW;
    return clamp(((((((_e238 + _e239) + _e241) + _e243) * _e245) + _e247) * _e249), vec3(0f), vec3(1f));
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
    let _e37 = biS_1;
    if _e37 {
        let _e39 = pp_1;
        let _e43 = pp_1;
        w_1 = ((1f - _e39.x) * (1f - _e43.y));
    }
    let _e47 = biT_1;
    if _e47 {
        let _e48 = pp_1;
        let _e51 = pp_1;
        w_1 = (_e48.x * (1f - _e51.y));
    }
    let _e55 = biU_1;
    if _e55 {
        let _e57 = pp_1;
        let _e60 = pp_1;
        w_1 = ((1f - _e57.x) * _e60.y);
    }
    let _e63 = biV_1;
    if _e63 {
        let _e64 = pp_1;
        let _e66 = pp_1;
        w_1 = (_e64.x * _e66.y);
    }
    let _e69 = lD_1;
    let _e70 = lC_1;
    dc = (_e69 - _e70);
    let _e73 = lC_1;
    let _e74 = lB_1;
    cb = (_e73 - _e74);
    let _e77 = dc;
    let _e79 = cb;
    lenX = max(abs(_e77), abs(_e79));
    let _e83 = lenX;
    if (_e83 > 0.0001f) {
        let _e87 = lenX;
        local = (1f / _e87);
    } else {
        local = 0f;
    }
    let _e91 = local;
    lenX = _e91;
    let _e92 = lD_1;
    let _e93 = lB_1;
    dirX = (_e92 - _e93);
    let _e97 = (*dir);
    let _e99 = dirX;
    let _e100 = w_1;
    (*dir).x = (_e97.x + (_e99 * _e100));
    let _e103 = dirX;
    let _e105 = lenX;
    lenX = clamp((abs(_e103) * _e105), 0f, 1f);
    let _e110 = lenX;
    let _e111 = lenX;
    lenX = (_e110 * _e111);
    let _e113 = (*len);
    let _e114 = lenX;
    let _e115 = w_1;
    (*len) = (_e113 + (_e114 * _e115));
    let _e118 = lE_1;
    let _e119 = lC_1;
    ec = (_e118 - _e119);
    let _e122 = lC_1;
    let _e123 = lA_1;
    ca = (_e122 - _e123);
    let _e126 = ec;
    let _e128 = ca;
    lenY = max(abs(_e126), abs(_e128));
    let _e132 = lenY;
    if (_e132 > 0.0001f) {
        let _e136 = lenY;
        local_1 = (1f / _e136);
    } else {
        local_1 = 0f;
    }
    let _e140 = local_1;
    lenY = _e140;
    let _e141 = lE_1;
    let _e142 = lA_1;
    dirY = (_e141 - _e142);
    let _e146 = (*dir);
    let _e148 = dirY;
    let _e149 = w_1;
    (*dir).y = (_e146.y + (_e148 * _e149));
    let _e152 = dirY;
    let _e154 = lenY;
    lenY = clamp((abs(_e152) * _e154), 0f, 1f);
    let _e159 = lenY;
    let _e160 = lenY;
    lenY = (_e159 * _e160);
    let _e162 = (*len);
    let _e163 = lenY;
    let _e164 = w_1;
    (*len) = (_e162 + (_e163 * _e164));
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
    let _e29 = off_1;
    let _e31 = dir_2;
    let _e34 = off_1;
    let _e36 = dir_2;
    v.x = ((_e29.x * _e31.x) + (_e34.y * _e36.y));
    let _e41 = off_1;
    let _e43 = dir_2;
    let _e47 = off_1;
    let _e49 = dir_2;
    v.y = ((_e41.x * -(_e43.y)) + (_e47.y * _e49.x));
    let _e53 = v;
    let _e54 = len2_1;
    v = (_e53 * _e54);
    let _e56 = v;
    let _e57 = v;
    let _e59 = clp_1;
    d2_ = min(dot(_e56, _e57), _e59);
    let _e63 = d2_;
    wB = ((0.4f * _e63) - 1f);
    let _e68 = lob_1;
    let _e69 = d2_;
    wA = ((_e68 * _e69) - 1f);
    let _e74 = wB;
    let _e75 = wB;
    wB = (_e74 * _e75);
    let _e77 = wA;
    let _e78 = wA;
    wA = (_e77 * _e78);
    let _e81 = wB;
    wB = ((1.5625f * _e81) - 0.5625f);
    let _e85 = wB;
    let _e86 = wA;
    w_2 = (_e85 * _e86);
    let _e89 = (*aC);
    let _e90 = c_4;
    let _e91 = w_2;
    (*aC) = (_e89 + (_e90 * _e91));
    let _e94 = (*aW);
    let _e95 = w_2;
    (*aW) = (_e94 + _e95);
    return;
}

fn fsr1_easu(dst_uv: vec2<f32>) -> vec3<f32> {
    var dst_uv_1: vec2<f32>;
    var ip: vec2<f32>;
    var fp: vec2<f32>;
    var pp_2: vec2<f32>;
    var uv_sc_1: vec2<f32>;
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
    let _e15 = dst_uv_1;
    let _e16 = pc;
    ip = ((_e15 * _e16.src_size.xy) - vec2(0.5f));
    let _e24 = ip;
    fp = floor(_e24);
    let _e27 = ip;
    let _e28 = fp;
    pp_2 = (_e27 - _e28);
    let _e31 = pc;
    let _e34 = pc;
    uv_sc_1 = (_e31.src_size.xy * _e34.src_size.zw);
    let _e39 = uv_sc_1;
    let _e43 = uv_sc_1;
    if ((_e39.x < 0.999f) || (_e43.y < 0.999f)) {
        {
            let _e48 = fp;
            let _e51 = pc;
            fp = clamp(_e48, vec2(1f), max((_e51.src_size.xy - vec2(3f)), vec2(1f)));
        }
    }
    let _e61 = fp;
    let _e65 = pc;
    p0_ = ((_e61 + vec2(0.5f)) * _e65.src_size.zw);
    let _e70 = pc;
    d_1 = _e70.src_size.zw;
    let _e74 = p0_;
    let _e76 = d_1;
    let _e81 = textureSample(src_tex_tex, src_tex_smp, (_e74 + vec2<f32>(0f, -(_e76.y))));
    b_1 = _e81.xyz;
    let _e84 = p0_;
    let _e85 = d_1;
    let _e87 = d_1;
    let _e92 = textureSample(src_tex_tex, src_tex_smp, (_e84 + vec2<f32>(_e85.x, -(_e87.y))));
    c_5 = _e92.xyz;
    let _e95 = p0_;
    let _e96 = d_1;
    let _e102 = textureSample(src_tex_tex, src_tex_smp, (_e95 + vec2<f32>(-(_e96.x), 0f)));
    e_1 = _e102.xyz;
    let _e105 = p0_;
    let _e106 = textureSample(src_tex_tex, src_tex_smp, _e105);
    f_1 = _e106.xyz;
    let _e109 = p0_;
    let _e110 = d_1;
    let _e115 = textureSample(src_tex_tex, src_tex_smp, (_e109 + vec2<f32>(_e110.x, 0f)));
    g_1 = _e115.xyz;
    let _e118 = p0_;
    let _e120 = d_1;
    let _e126 = textureSample(src_tex_tex, src_tex_smp, (_e118 + vec2<f32>((2f * _e120.x), 0f)));
    h_1 = _e126.xyz;
    let _e129 = p0_;
    let _e130 = d_1;
    let _e133 = d_1;
    let _e137 = textureSample(src_tex_tex, src_tex_smp, (_e129 + vec2<f32>(-(_e130.x), _e133.y)));
    i_1 = _e137.xyz;
    let _e140 = p0_;
    let _e142 = d_1;
    let _e146 = textureSample(src_tex_tex, src_tex_smp, (_e140 + vec2<f32>(0f, _e142.y)));
    j = _e146.xyz;
    let _e149 = p0_;
    let _e150 = d_1;
    let _e152 = d_1;
    let _e156 = textureSample(src_tex_tex, src_tex_smp, (_e149 + vec2<f32>(_e150.x, _e152.y)));
    k = _e156.xyz;
    let _e159 = p0_;
    let _e161 = d_1;
    let _e164 = d_1;
    let _e168 = textureSample(src_tex_tex, src_tex_smp, (_e159 + vec2<f32>((2f * _e161.x), _e164.y)));
    l = _e168.xyz;
    let _e171 = p0_;
    let _e174 = d_1;
    let _e179 = textureSample(src_tex_tex, src_tex_smp, (_e171 + vec2<f32>(0f, (2f * _e174.y))));
    n = _e179.xyz;
    let _e182 = p0_;
    let _e183 = d_1;
    let _e186 = d_1;
    let _e191 = textureSample(src_tex_tex, src_tex_smp, (_e182 + vec2<f32>(_e183.x, (2f * _e186.y))));
    o = _e191.xyz;
    let _e194 = b_1;
    let _e195 = luma_g(_e194);
    lb = _e195;
    let _e197 = c_5;
    let _e198 = luma_g(_e197);
    lc = _e198;
    let _e200 = e_1;
    let _e201 = luma_g(_e200);
    le = _e201;
    let _e203 = f_1;
    let _e204 = luma_g(_e203);
    lf = _e204;
    let _e206 = g_1;
    let _e207 = luma_g(_e206);
    lg = _e207;
    let _e209 = h_1;
    let _e210 = luma_g(_e209);
    lh = _e210;
    let _e212 = i_1;
    let _e213 = luma_g(_e212);
    li = _e213;
    let _e215 = j;
    let _e216 = luma_g(_e215);
    lj = _e216;
    let _e218 = k;
    let _e219 = luma_g(_e218);
    lk = _e219;
    let _e221 = l;
    let _e222 = luma_g(_e221);
    ll = _e222;
    let _e224 = n;
    let _e225 = luma_g(_e224);
    ln = _e225;
    let _e227 = o;
    let _e228 = luma_g(_e227);
    lo = _e228;
    let _e237 = pp_2;
    let _e242 = lb;
    let _e243 = le;
    let _e244 = lf;
    let _e245 = lg;
    let _e246 = lj;
    easu_set((&dir_3), (&len_1), _e237, true, false, false, false, _e242, _e243, _e244, _e245, _e246);
    let _e251 = pp_2;
    let _e256 = lc;
    let _e257 = lf;
    let _e258 = lg;
    let _e259 = lh;
    let _e260 = lk;
    easu_set((&dir_3), (&len_1), _e251, false, true, false, false, _e256, _e257, _e258, _e259, _e260);
    let _e265 = pp_2;
    let _e270 = lf;
    let _e271 = li;
    let _e272 = lj;
    let _e273 = lk;
    let _e274 = ln;
    easu_set((&dir_3), (&len_1), _e265, false, false, true, false, _e270, _e271, _e272, _e273, _e274);
    let _e279 = pp_2;
    let _e284 = lg;
    let _e285 = lj;
    let _e286 = lk;
    let _e287 = ll;
    let _e288 = lo;
    easu_set((&dir_3), (&len_1), _e279, false, false, false, true, _e284, _e285, _e286, _e287, _e288);
    let _e291 = dir_3;
    let _e293 = dir_3;
    dirR = dot(vec2<f32>(_e291), vec2<f32>(_e293));
    let _e297 = dirR;
    if (_e297 < 0.0001f) {
        dir_3 = vec2<f32>(1f, 0f);
    } else {
        let _e303 = dir_3;
        let _e305 = dirR;
        dir_3 = vec2<f32>((vec2<f32>(_e303) * inverseSqrt(_e305)));
    }
    let _e309 = len_1;
    len_1 = (_e309 * 0.5f);
    let _e312 = len_1;
    let _e313 = len_1;
    len_1 = (_e312 * _e313);
    let _e315 = dir_3;
    let _e316 = dir_3;
    let _e318 = dir_3;
    let _e321 = dir_3;
    stretch = (dot(_e315, _e316) / max(abs(_e318.x), abs(_e321.y)));
    let _e328 = stretch;
    let _e331 = len_1;
    let _e336 = len_1;
    len2_2 = vec2<f32>((1f + ((_e328 - 1f) * _e331)), (1f - (0.5f * _e336)));
    let _e347 = len_1;
    lob_2 = (0.5f + (-0.29f * _e347));
    let _e352 = lob_2;
    clp_2 = (1f / _e352);
    let _e355 = f_1;
    let _e356 = g_1;
    let _e358 = j;
    let _e359 = k;
    min4_ = min(min(_e355, _e356), min(_e358, _e359));
    let _e363 = f_1;
    let _e364 = g_1;
    let _e366 = j;
    let _e367 = k;
    max4_ = max(max(_e363, _e364), max(_e366, _e367));
    let _e382 = pp_2;
    let _e384 = dir_3;
    let _e385 = len2_2;
    let _e386 = lob_2;
    let _e387 = clp_2;
    let _e388 = b_1;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(0f, -1f) - _e382), _e384, _e385, _e386, _e387, _e388);
    let _e397 = pp_2;
    let _e399 = dir_3;
    let _e400 = len2_2;
    let _e401 = lob_2;
    let _e402 = clp_2;
    let _e403 = c_5;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(1f, -1f) - _e397), _e399, _e400, _e401, _e402, _e403);
    let _e412 = pp_2;
    let _e414 = dir_3;
    let _e415 = len2_2;
    let _e416 = lob_2;
    let _e417 = clp_2;
    let _e418 = e_1;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(-1f, 0f) - _e412), _e414, _e415, _e416, _e417, _e418);
    let _e426 = pp_2;
    let _e428 = dir_3;
    let _e429 = len2_2;
    let _e430 = lob_2;
    let _e431 = clp_2;
    let _e432 = f_1;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(0f, 0f) - _e426), _e428, _e429, _e430, _e431, _e432);
    let _e440 = pp_2;
    let _e442 = dir_3;
    let _e443 = len2_2;
    let _e444 = lob_2;
    let _e445 = clp_2;
    let _e446 = g_1;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(1f, 0f) - _e440), _e442, _e443, _e444, _e445, _e446);
    let _e454 = pp_2;
    let _e456 = dir_3;
    let _e457 = len2_2;
    let _e458 = lob_2;
    let _e459 = clp_2;
    let _e460 = h_1;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(2f, 0f) - _e454), _e456, _e457, _e458, _e459, _e460);
    let _e469 = pp_2;
    let _e471 = dir_3;
    let _e472 = len2_2;
    let _e473 = lob_2;
    let _e474 = clp_2;
    let _e475 = i_1;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(-1f, 1f) - _e469), _e471, _e472, _e473, _e474, _e475);
    let _e483 = pp_2;
    let _e485 = dir_3;
    let _e486 = len2_2;
    let _e487 = lob_2;
    let _e488 = clp_2;
    let _e489 = j;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(0f, 1f) - _e483), _e485, _e486, _e487, _e488, _e489);
    let _e497 = pp_2;
    let _e499 = dir_3;
    let _e500 = len2_2;
    let _e501 = lob_2;
    let _e502 = clp_2;
    let _e503 = k;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(1f, 1f) - _e497), _e499, _e500, _e501, _e502, _e503);
    let _e511 = pp_2;
    let _e513 = dir_3;
    let _e514 = len2_2;
    let _e515 = lob_2;
    let _e516 = clp_2;
    let _e517 = l;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(2f, 1f) - _e511), _e513, _e514, _e515, _e516, _e517);
    let _e525 = pp_2;
    let _e527 = dir_3;
    let _e528 = len2_2;
    let _e529 = lob_2;
    let _e530 = clp_2;
    let _e531 = n;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(0f, 2f) - _e525), _e527, _e528, _e529, _e530, _e531);
    let _e539 = pp_2;
    let _e541 = dir_3;
    let _e542 = len2_2;
    let _e543 = lob_2;
    let _e544 = clp_2;
    let _e545 = o;
    easu_tap((&aC_1), (&aW_1), (vec2<f32>(1f, 2f) - _e539), _e541, _e542, _e543, _e544, _e545);
    let _e548 = aC_1;
    let _e549 = aW_1;
    let _e554 = min4_;
    let _e555 = max4_;
    return clamp((_e548 / vec3(max(_e549, 0.0001f))), _e554, _e555);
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
    let _e17 = pc;
    d_2 = _e17.src_size.zw;
    let _e21 = uv_3;
    let _e23 = d_2;
    let _e28 = textureSample(src_tex_tex, src_tex_smp, (_e21 + vec2<f32>(0f, -(_e23.y))));
    b_2 = _e28.xyz;
    let _e31 = uv_3;
    let _e32 = d_2;
    let _e38 = textureSample(src_tex_tex, src_tex_smp, (_e31 + vec2<f32>(-(_e32.x), 0f)));
    d0_1 = _e38.xyz;
    let _e41 = uv_3;
    let _e42 = textureSample(src_tex_tex, src_tex_smp, _e41);
    e_2 = _e42.xyz;
    let _e45 = uv_3;
    let _e46 = d_2;
    let _e51 = textureSample(src_tex_tex, src_tex_smp, (_e45 + vec2<f32>(_e46.x, 0f)));
    f_2 = _e51.xyz;
    let _e54 = uv_3;
    let _e56 = d_2;
    let _e60 = textureSample(src_tex_tex, src_tex_smp, (_e54 + vec2<f32>(0f, _e56.y)));
    h_2 = _e60.xyz;
    let _e63 = b_2;
    let _e64 = luma_g(_e63);
    bL = _e64;
    let _e66 = d0_1;
    let _e67 = luma_g(_e66);
    dL = _e67;
    let _e69 = e_2;
    let _e70 = luma_g(_e69);
    eL = _e70;
    let _e72 = f_2;
    let _e73 = luma_g(_e72);
    fL = _e73;
    let _e75 = h_2;
    let _e76 = luma_g(_e75);
    hL = _e76;
    let _e79 = bL;
    let _e80 = dL;
    let _e82 = fL;
    let _e84 = hL;
    let _e87 = eL;
    nz = ((0.25f * (((_e79 + _e80) + _e82) + _e84)) - _e87);
    let _e90 = bL;
    let _e91 = dL;
    let _e93 = fL;
    let _e94 = hL;
    let _e95 = eL;
    mxL = max(max(_e90, _e91), max(_e93, max(_e94, _e95)));
    let _e100 = bL;
    let _e101 = dL;
    let _e103 = fL;
    let _e104 = hL;
    let _e105 = eL;
    mnL = min(min(_e100, _e101), min(_e103, min(_e104, _e105)));
    let _e110 = nz;
    let _e112 = mxL;
    let _e113 = mnL;
    nz = clamp((abs(_e110) / max((_e112 - _e113), 0.0001f)), 0f, 1f);
    let _e123 = nz;
    nz = ((-0.5f * _e123) + 1f);
    let _e127 = b_2;
    let _e128 = d0_1;
    let _e130 = f_2;
    let _e131 = h_2;
    mn4_ = min(min(_e127, _e128), min(_e130, _e131));
    let _e135 = b_2;
    let _e136 = d0_1;
    let _e138 = f_2;
    let _e139 = h_2;
    mx4_ = max(max(_e135, _e136), max(_e138, _e139));
    let _e143 = mn4_;
    let _e145 = mx4_;
    hitMin = (_e143 / max((4f * _e145), vec3(0.0001f)));
    let _e153 = mx4_;
    let _e157 = mn4_;
    hitMax = ((vec3(1f) - _e153) / min(((4f * _e157) - vec3(4f)), vec3(-0.0001f)));
    let _e168 = hitMin;
    let _e170 = hitMax;
    lobeRGB = max(-(_e168), _e170);
    let _e175 = lobeRGB;
    let _e177 = lobeRGB;
    let _e179 = lobeRGB;
    lobe = max(-0.1875f, min(max(_e175.x, max(_e177.y, _e179.z)), 0f));
    let _e188 = sharp_3;
    atten = exp2((-(clamp((1f - _e188), 0f, 1f)) * 2f));
    let _e198 = lobe;
    let _e199 = nz;
    let _e201 = atten;
    w_3 = ((_e198 * _e199) * _e201);
    let _e204 = b_2;
    let _e205 = d0_1;
    let _e207 = f_2;
    let _e209 = h_2;
    let _e211 = w_3;
    let _e213 = e_2;
    let _e216 = w_3;
    return clamp(((((((_e204 + _e205) + _e207) + _e209) * _e211) + _e213) / vec3(((4f * _e216) + 1f))), vec3(0f), vec3(1f));
}

fn main_1() {
    var col: vec3<f32>;
    var mode: i32;
    var g_2: f32;

    if kCasOnly {
        {
            let _e14 = v_uv_1;
            let _e15 = pc;
            let _e18 = cas_filter(_e14, _e15.params.y);
            col = _e18;
        }
    } else {
        {
            let _e19 = pc;
            mode = i32((_e19.params.x + 0.5f));
            let _e26 = mode;
            if (_e26 == 1i) {
                let _e29 = v_uv_1;
                let _e30 = pc;
                let _e33 = cas_filter(_e29, _e30.params.y);
                col = _e33;
            } else {
                let _e34 = mode;
                if (_e34 == 2i) {
                    let _e37 = v_uv_1;
                    let _e38 = fsr1_easu(_e37);
                    col = _e38;
                } else {
                    let _e39 = mode;
                    if (_e39 == 3i) {
                        let _e42 = v_uv_1;
                        let _e43 = pc;
                        let _e46 = fsr1_rcas(_e42, _e43.params.y);
                        col = _e46;
                    } else {
                        let _e47 = v_uv_1;
                        let _e48 = pc;
                        let _e51 = pc;
                        let _e56 = pc;
                        let _e61 = pc;
                        let _e64 = pc;
                        let _e68 = pc;
                        let _e74 = pc;
                        let _e81 = textureSample(src_tex_tex, src_tex_smp, clamp((_e47 * (_e48.src_size.xy * _e51.src_size.zw)), (_e56.src_size.zw * 0.5f), max(((_e61.src_size.xy * _e64.src_size.zw) - (_e68.src_size.zw * 0.5f)), (_e74.src_size.zw * 0.5f))));
                        col = _e81.xyz;
                    }
                }
            }
        }
    }
    let _e83 = pc;
    if (abs(_e83.params.w) > 0.00001f) {
        {
            let _e89 = pc;
            g_2 = exp2((-(clamp(_e89.params.w, -0.35f, 0.35f)) * 1.8f));
            let _e101 = col;
            let _e105 = g_2;
            col = clamp(pow(max(_e101, vec3(0f)), vec3(_e105)), vec3(0f), vec3(1f));
        }
    }
    let _e113 = col;
    let _e114 = pc;
    out_color = vec4<f32>(_e113.x, _e113.y, _e113.z, _e114.params.z);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e22 = out_color;
    return FragmentOutput(_e22);
}
