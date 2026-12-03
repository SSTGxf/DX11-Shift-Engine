diagnostic(off, derivative_uniformity);

struct Prefilter {
    params: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

const kPi: f32 = 3.1415927f;

@group(0) @binding(0) 
var src_cube_tex: texture_cube<f32>;
@group(0) @binding(16) 
var src_cube_smp: sampler;
@group(2) @binding(0) 
var<uniform> p: Prefilter;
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

fn cube_dir(face: i32, uv: vec2<f32>) -> vec3<f32> {
    var face_1: i32;
    var uv_1: vec2<f32>;
    var st: vec2<f32>;
    var u: f32;
    var v_8: f32;

    face_1 = face;
    uv_1 = uv;
    let _e12 = uv_1;
    st = vec2<f32>(((_e12 * 2f) - vec2(1f)));
    let _e20 = st;
    u = _e20.x;
    let _e23 = st;
    v_8 = _e23.y;
    let _e26 = face_1;
    if (_e26 == 0i) {
        let _e30 = v_8;
        let _e32 = u;
        return normalize(vec3<f32>(1f, -(_e30), -(_e32)));
    }
    let _e36 = face_1;
    if (_e36 == 1i) {
        let _e41 = v_8;
        let _e43 = u;
        return normalize(vec3<f32>(-1f, -(_e41), _e43));
    }
    let _e46 = face_1;
    if (_e46 == 2i) {
        let _e49 = u;
        let _e51 = v_8;
        return normalize(vec3<f32>(_e49, 1f, _e51));
    }
    let _e54 = face_1;
    if (_e54 == 3i) {
        let _e57 = u;
        let _e60 = v_8;
        return normalize(vec3<f32>(_e57, -1f, -(_e60)));
    }
    let _e64 = face_1;
    if (_e64 == 4i) {
        let _e67 = u;
        let _e68 = v_8;
        return normalize(vec3<f32>(_e67, -(_e68), 1f));
    }
    let _e73 = u;
    let _e75 = v_8;
    return normalize(vec3<f32>(-(_e73), -(_e75), -1f));
}

fn radical_inverse_vdc(bits: u32) -> f32 {
    var bits_1: u32;
    var bits_f: f32;

    bits_1 = bits;
    let _e10 = bits_1;
    let _e13 = bits_1;
    bits_1 = ((_e10 << 16u) | (_e13 >> 16u));
    let _e17 = bits_1;
    let _e22 = bits_1;
    bits_1 = (((_e17 & 1431655765u) << 1u) | ((_e22 & 2863311530u) >> 1u));
    let _e28 = bits_1;
    let _e33 = bits_1;
    bits_1 = (((_e28 & 858993459u) << 2u) | ((_e33 & 3435973836u) >> 2u));
    let _e39 = bits_1;
    let _e44 = bits_1;
    bits_1 = (((_e39 & 252645135u) << 4u) | ((_e44 & 4042322160u) >> 4u));
    let _e50 = bits_1;
    let _e55 = bits_1;
    bits_1 = (((_e50 & 16711935u) << 8u) | ((_e55 & 4278255360u) >> 8u));
    let _e61 = bits_1;
    bits_f = f32(_e61);
    let _e64 = bits_f;
    return (_e64 * 0.00000000023283064f);
}

fn hammersley(i: u32, n: u32) -> vec2<f32> {
    var i_1: u32;
    var n_1: u32;
    var fi: f32;
    var fn_: f32;

    i_1 = i;
    n_1 = n;
    let _e12 = i_1;
    fi = f32(_e12);
    let _e15 = n_1;
    fn_ = f32(_e15);
    let _e18 = fi;
    let _e19 = fn_;
    let _e21 = i_1;
    let _e22 = radical_inverse_vdc(_e21);
    return vec2<f32>((_e18 / _e19), _e22);
}

fn importance_sample_ggx(xi: vec2<f32>, n_2: vec3<f32>, roughness: f32) -> vec3<f32> {
    var xi_1: vec2<f32>;
    var n_3: vec3<f32>;
    var roughness_1: f32;
    var a: f32;
    var phi: f32;
    var cos_theta: f32;
    var sin_theta: f32;
    var h: vec3<f32>;
    var local: vec3<f32>;
    var up: vec3<f32>;
    var t: vec3<f32>;
    var b: vec3<f32>;

    xi_1 = xi;
    n_3 = n_2;
    roughness_1 = roughness;
    let _e14 = roughness_1;
    let _e15 = roughness_1;
    a = (_e14 * _e15);
    let _e21 = xi_1;
    phi = (6.2831855f * _e21.x);
    let _e26 = xi_1;
    let _e30 = a;
    let _e31 = a;
    let _e35 = xi_1;
    cos_theta = sqrt(((1f - _e26.y) / max((1f + (((_e30 * _e31) - 1f) * _e35.y)), 0.00001f)));
    let _e45 = cos_theta;
    let _e46 = cos_theta;
    sin_theta = sqrt(max((1f - (_e45 * _e46)), 0f));
    let _e53 = phi;
    let _e55 = sin_theta;
    let _e58 = phi;
    let _e60 = sin_theta;
    let _e63 = cos_theta;
    h = vec3<f32>(f32((cos(_e53) * _e55)), f32((sin(_e58) * _e60)), f32(_e63));
    let _e67 = n_3;
    if (abs(_e67.z) < 0.999f) {
        local = vec3<f32>(0f, 0f, 1f);
    } else {
        local = vec3<f32>(1f, 0f, 0f);
    }
    let _e81 = local;
    up = _e81;
    let _e83 = up;
    let _e84 = n_3;
    t = normalize(cross(_e83, _e84));
    let _e88 = n_3;
    let _e89 = t;
    b = cross(_e88, _e89);
    let _e92 = t;
    let _e93 = h;
    let _e96 = b;
    let _e97 = h;
    let _e101 = n_3;
    let _e102 = h;
    return normalize((((_e92 * _e93.x) + (_e96 * _e97.y)) + (_e101 * _e102.z)));
}

fn main_1() {
    var face_2: i32;
    var roughness_2: f32;
    var mip_lvl: f32;
    var mobile_fast: bool;
    var src_res: f32;
    var N: vec3<f32>;
    var R: vec3<f32>;
    var V: vec3<f32>;
    var local_1: u32;
    var local_2: u32;
    var local_3: u32;
    var local_4: u32;
    var local_5: u32;
    var local_6: u32;
    var local_7: u32;
    var sample_count: u32;
    var a_1: f32;
    var a2_: f32;
    var local_8: f32;
    var max_src_lod: f32;
    var local_9: f32;
    var omega_p: f32;
    var acc: vec3<f32> = vec3(0f);
    var wsum: f32 = 0f;
    var i_2: u32 = 0u;
    var xi_2: vec2<f32>;
    var H: vec3<f32>;
    var l_raw: vec3<f32>;
    var l2_: f32;
    var L: vec3<f32>;
    var ndl: f32;
    var lod: f32;
    var ndh: f32;
    var vdh: f32;
    var d_denom: f32;
    var D: f32;
    var pdf: f32;
    var omega_s: f32;
    var c: vec3<f32>;
    var peak: f32;
    var local_10: vec3<f32>;
    var col: vec3<f32>;

    let _e8 = p;
    face_2 = i32((_e8.params.x + 0.5f));
    let _e15 = p;
    roughness_2 = clamp(f32(_e15.params.y), 0.04f, 1f);
    let _e23 = p;
    mip_lvl = f32(_e23.params.z);
    let _e28 = p;
    mobile_fast = (_e28.params.w < -0.5f);
    let _e35 = p;
    src_res = abs(f32(_e35.params.w));
    let _e41 = face_2;
    let _e42 = v_uv_1;
    let _e43 = cube_dir(_e41, _e42);
    N = _e43;
    let _e45 = N;
    R = _e45;
    let _e47 = R;
    V = _e47;
    let _e49 = mobile_fast;
    if _e49 {
        let _e50 = mip_lvl;
        if (_e50 < 1.5f) {
            local_3 = 8u;
        } else {
            let _e54 = mip_lvl;
            if (_e54 < 2.5f) {
                local_2 = 12u;
            } else {
                let _e58 = mip_lvl;
                if (_e58 < 3.5f) {
                    local_1 = 16u;
                } else {
                    local_1 = 24u;
                }
                let _e64 = local_1;
                local_2 = _e64;
            }
            let _e66 = local_2;
            local_3 = _e66;
        }
        let _e68 = local_3;
        local_7 = _e68;
    } else {
        let _e69 = mip_lvl;
        if (_e69 < 1.5f) {
            local_6 = 16u;
        } else {
            let _e73 = mip_lvl;
            if (_e73 < 2.5f) {
                local_5 = 24u;
            } else {
                let _e77 = mip_lvl;
                if (_e77 < 3.5f) {
                    local_4 = 32u;
                } else {
                    local_4 = 64u;
                }
                let _e83 = local_4;
                local_5 = _e83;
            }
            let _e85 = local_5;
            local_6 = _e85;
        }
        let _e87 = local_6;
        local_7 = _e87;
    }
    let _e89 = local_7;
    sample_count = _e89;
    let _e91 = roughness_2;
    let _e92 = roughness_2;
    a_1 = (_e91 * _e92);
    let _e95 = a_1;
    let _e96 = a_1;
    a2_ = (_e95 * _e96);
    let _e99 = src_res;
    if (_e99 > 1f) {
        let _e102 = src_res;
        local_8 = max((log2(_e102) - 1f), 0f);
    } else {
        local_8 = 0f;
    }
    let _e110 = local_8;
    max_src_lod = _e110;
    let _e112 = src_res;
    if (_e112 > 1f) {
        let _e119 = src_res;
        let _e121 = src_res;
        local_9 = (12.566371f / ((6f * _e119) * _e121));
    } else {
        local_9 = 1f;
    }
    let _e126 = local_9;
    omega_p = _e126;
    loop {
        let _e135 = i_2;
        let _e136 = sample_count;
        if !((_e135 < _e136)) {
            break;
        }
        {
            let _e142 = i_2;
            let _e143 = sample_count;
            let _e144 = hammersley(_e142, _e143);
            xi_2 = _e144;
            let _e146 = xi_2;
            let _e147 = N;
            let _e148 = roughness_2;
            let _e149 = importance_sample_ggx(_e146, _e147, _e148);
            H = _e149;
            let _e152 = V;
            let _e154 = H;
            let _e158 = H;
            let _e161 = V;
            l_raw = (((2f * dot(vec3<f32>(_e152), vec3<f32>(_e154))) * vec3<f32>(_e158)) - vec3<f32>(_e161));
            let _e165 = l_raw;
            let _e166 = l_raw;
            l2_ = dot(_e165, _e166);
            let _e169 = l2_;
            if (_e169 <= 0.000001f) {
                continue;
            }
            let _e172 = l_raw;
            let _e173 = l2_;
            L = vec3<f32>((_e172 * inverseSqrt(_e173)));
            let _e178 = N;
            let _e179 = L;
            ndl = clamp(dot(_e178, _e179), 0f, 1f);
            let _e185 = ndl;
            if (_e185 > 0f) {
                {
                    lod = 0f;
                    let _e190 = src_res;
                    if (_e190 > 1f) {
                        {
                            let _e193 = N;
                            let _e194 = H;
                            ndh = clamp(dot(_e193, _e194), 0f, 1f);
                            let _e200 = V;
                            let _e201 = H;
                            vdh = clamp(dot(_e200, _e201), 0f, 1f);
                            let _e207 = ndh;
                            let _e208 = ndh;
                            let _e210 = a2_;
                            d_denom = (((_e207 * _e208) * (_e210 - 1f)) + 1f);
                            let _e217 = a2_;
                            let _e218 = d_denom;
                            let _e220 = d_denom;
                            D = (_e217 / max(((kPi * _e218) * _e220), 0.000001f));
                            let _e226 = D;
                            let _e227 = ndh;
                            let _e230 = vdh;
                            pdf = max(((_e226 * _e227) / max((4f * _e230), 0.00001f)), 0.00001f);
                            let _e239 = sample_count;
                            let _e241 = pdf;
                            omega_s = (1f / (f32(_e239) * _e241));
                            let _e246 = omega_s;
                            let _e247 = omega_p;
                            let _e254 = max_src_lod;
                            lod = clamp(((0.5f * log2((_e246 / _e247))) + 0.5f), 0f, _e254);
                        }
                    }
                    let _e256 = L;
                    let _e257 = lod;
                    let _e258 = textureSampleLevel(src_cube_tex, src_cube_smp, _e256, _e257);
                    c = vec3<f32>(_e258.xyz);
                    let _e262 = c;
                    let _e265 = c;
                    let _e266 = wgsl_isnan_1(_e265);
                    c = select(_e262, vec3(0f), _e266);
                    let _e268 = c;
                    let _e271 = c;
                    let _e272 = wgsl_isinf_1(_e271);
                    c = select(_e268, vec3(0f), _e272);
                    let _e274 = c;
                    c = max(_e274, vec3(0f));
                    let _e278 = c;
                    let _e280 = c;
                    let _e283 = c;
                    peak = max(max(_e278.x, _e280.y), _e283.z);
                    let _e287 = peak;
                    if (_e287 > 12f) {
                        {
                            let _e290 = c;
                            let _e292 = peak;
                            let _e296 = peak;
                            let _e304 = peak;
                            c = (_e290 * ((12f + ((_e292 - 12f) / (1f + ((_e296 - 12f) / 20f)))) / _e304));
                        }
                    }
                    let _e307 = acc;
                    let _e308 = c;
                    let _e309 = ndl;
                    acc = (_e307 + (_e308 * _e309));
                    let _e312 = wsum;
                    let _e313 = ndl;
                    wsum = (_e312 + _e313);
                }
            }
        }
        continuing {
            let _e139 = i_2;
            i_2 = (_e139 + 1u);
        }
    }
    let _e315 = wsum;
    if (_e315 > 0.0001f) {
        let _e318 = acc;
        let _e319 = wsum;
        local_10 = (_e318 / vec3(_e319));
    } else {
        let _e322 = N;
        let _e323 = mip_lvl;
        let _e324 = max_src_lod;
        let _e326 = textureSampleLevel(src_cube_tex, src_cube_smp, _e322, min(_e323, _e324));
        local_10 = vec3<f32>(_e326.xyz);
    }
    let _e330 = local_10;
    col = _e330;
    let _e332 = col;
    let _e335 = col;
    let _e336 = wgsl_isnan_1(_e335);
    col = select(_e332, vec3(0f), _e336);
    let _e338 = col;
    let _e341 = col;
    let _e342 = wgsl_isinf_1(_e341);
    col = select(_e338, vec3(0f), _e342);
    let _e344 = col;
    let _e349 = clamp(_e344, vec3(0f), vec3(32f));
    out_color = vec4<f32>(_e349.x, _e349.y, _e349.z, 1f);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e16 = out_color;
    return FragmentOutput(_e16);
}
