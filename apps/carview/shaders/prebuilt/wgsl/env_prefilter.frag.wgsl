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

fn cube_dir(face: i32, uv: vec2<f32>) -> vec3<f32> {
    var face_1: i32;
    var uv_1: vec2<f32>;
    var st: vec2<f32>;
    var u: f32;
    var v: f32;

    face_1 = face;
    uv_1 = uv;
    let _e12 = uv_1;
    st = vec2<f32>(((_e12 * 2f) - vec2(1f)));
    let _e20 = st;
    u = _e20.x;
    let _e23 = st;
    v = _e23.y;
    let _e26 = face_1;
    if (_e26 == 0i) {
        let _e30 = v;
        let _e32 = u;
        return normalize(vec3<f32>(1f, -(_e30), -(_e32)));
    }
    let _e36 = face_1;
    if (_e36 == 1i) {
        let _e41 = v;
        let _e43 = u;
        return normalize(vec3<f32>(-1f, -(_e41), _e43));
    }
    let _e46 = face_1;
    if (_e46 == 2i) {
        let _e49 = u;
        let _e51 = v;
        return normalize(vec3<f32>(_e49, 1f, _e51));
    }
    let _e54 = face_1;
    if (_e54 == 3i) {
        let _e57 = u;
        let _e60 = v;
        return normalize(vec3<f32>(_e57, -1f, -(_e60)));
    }
    let _e64 = face_1;
    if (_e64 == 4i) {
        let _e67 = u;
        let _e68 = v;
        return normalize(vec3<f32>(_e67, -(_e68), 1f));
    }
    let _e73 = u;
    let _e75 = v;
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
    var src_res: f32;
    var N: vec3<f32>;
    var R: vec3<f32>;
    var V: vec3<f32>;
    var local_1: u32;
    var local_2: u32;
    var local_3: u32;
    var sample_count: u32;
    var a_1: f32;
    var a2_: f32;
    var local_4: f32;
    var max_src_lod: f32;
    var local_5: f32;
    var omega_p: f32;
    var acc: vec3<f32> = vec3(0f);
    var wsum: f32 = 0f;
    var i_2: u32 = 0u;
    var xi_2: vec2<f32>;
    var H: vec3<f32>;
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
    var local_6: vec3<f32>;
    var col: vec3<f32>;

    let _e8 = p;
    face_2 = i32((_e8.params.x + 0.5f));
    let _e15 = p;
    roughness_2 = clamp(f32(_e15.params.y), 0.04f, 1f);
    let _e23 = p;
    mip_lvl = f32(_e23.params.z);
    let _e28 = p;
    src_res = f32(_e28.params.w);
    let _e33 = face_2;
    let _e34 = v_uv_1;
    let _e35 = cube_dir(_e33, _e34);
    N = _e35;
    let _e37 = N;
    R = _e37;
    let _e39 = R;
    V = _e39;
    let _e41 = mip_lvl;
    if (_e41 < 1.5f) {
        local_3 = 16u;
    } else {
        let _e45 = mip_lvl;
        if (_e45 < 2.5f) {
            local_2 = 24u;
        } else {
            let _e49 = mip_lvl;
            if (_e49 < 3.5f) {
                local_1 = 32u;
            } else {
                local_1 = 64u;
            }
            let _e55 = local_1;
            local_2 = _e55;
        }
        let _e57 = local_2;
        local_3 = _e57;
    }
    let _e59 = local_3;
    sample_count = _e59;
    let _e61 = roughness_2;
    let _e62 = roughness_2;
    a_1 = (_e61 * _e62);
    let _e65 = a_1;
    let _e66 = a_1;
    a2_ = (_e65 * _e66);
    let _e69 = src_res;
    if (_e69 > 1f) {
        let _e72 = src_res;
        local_4 = max((log2(_e72) - 1f), 0f);
    } else {
        local_4 = 0f;
    }
    let _e80 = local_4;
    max_src_lod = _e80;
    let _e82 = src_res;
    if (_e82 > 1f) {
        let _e89 = src_res;
        let _e91 = src_res;
        local_5 = (12.566371f / ((6f * _e89) * _e91));
    } else {
        local_5 = 1f;
    }
    let _e96 = local_5;
    omega_p = _e96;
    loop {
        let _e105 = i_2;
        let _e106 = sample_count;
        if !((_e105 < _e106)) {
            break;
        }
        {
            let _e112 = i_2;
            let _e113 = sample_count;
            let _e114 = hammersley(_e112, _e113);
            xi_2 = _e114;
            let _e116 = xi_2;
            let _e117 = N;
            let _e118 = roughness_2;
            let _e119 = importance_sample_ggx(_e116, _e117, _e118);
            H = _e119;
            let _e122 = V;
            let _e123 = H;
            let _e126 = H;
            let _e128 = V;
            L = normalize((((2f * dot(_e122, _e123)) * _e126) - _e128));
            let _e132 = N;
            let _e133 = L;
            ndl = max(dot(_e132, _e133), 0f);
            let _e138 = ndl;
            if (_e138 > 0f) {
                {
                    lod = 0f;
                    let _e143 = src_res;
                    if (_e143 > 1f) {
                        {
                            let _e146 = N;
                            let _e147 = H;
                            ndh = max(dot(_e146, _e147), 0f);
                            let _e152 = V;
                            let _e153 = H;
                            vdh = max(dot(_e152, _e153), 0f);
                            let _e158 = ndh;
                            let _e159 = ndh;
                            let _e161 = a2_;
                            d_denom = (((_e158 * _e159) * (_e161 - 1f)) + 1f);
                            let _e168 = a2_;
                            let _e169 = d_denom;
                            let _e171 = d_denom;
                            D = (_e168 / max(((kPi * _e169) * _e171), 0.000001f));
                            let _e177 = D;
                            let _e178 = ndh;
                            let _e181 = vdh;
                            pdf = max(((_e177 * _e178) / max((4f * _e181), 0.00001f)), 0.00001f);
                            let _e190 = sample_count;
                            let _e192 = pdf;
                            omega_s = (1f / (f32(_e190) * _e192));
                            let _e197 = omega_s;
                            let _e198 = omega_p;
                            let _e205 = max_src_lod;
                            lod = clamp(((0.5f * log2((_e197 / _e198))) + 0.5f), 0f, _e205);
                        }
                    }
                    let _e207 = L;
                    let _e208 = lod;
                    let _e209 = textureSampleLevel(src_cube_tex, src_cube_smp, _e207, _e208);
                    c = max(vec3<f32>(_e209.xyz), vec3(0f));
                    let _e216 = c;
                    let _e218 = c;
                    let _e221 = c;
                    peak = max(max(_e216.x, _e218.y), _e221.z);
                    let _e225 = peak;
                    if (_e225 > 12f) {
                        {
                            let _e228 = c;
                            let _e230 = peak;
                            let _e234 = peak;
                            let _e242 = peak;
                            c = (_e228 * ((12f + ((_e230 - 12f) / (1f + ((_e234 - 12f) / 20f)))) / _e242));
                        }
                    }
                    let _e245 = acc;
                    let _e246 = c;
                    let _e247 = ndl;
                    acc = (_e245 + (_e246 * _e247));
                    let _e250 = wsum;
                    let _e251 = ndl;
                    wsum = (_e250 + _e251);
                }
            }
        }
        continuing {
            let _e109 = i_2;
            i_2 = (_e109 + 1u);
        }
    }
    let _e253 = wsum;
    if (_e253 > 0.0001f) {
        let _e256 = acc;
        let _e257 = wsum;
        local_6 = (_e256 / vec3(_e257));
    } else {
        let _e260 = N;
        let _e261 = mip_lvl;
        let _e262 = max_src_lod;
        let _e264 = textureSampleLevel(src_cube_tex, src_cube_smp, _e260, min(_e261, _e262));
        local_6 = vec3<f32>(_e264.xyz);
    }
    let _e268 = local_6;
    col = _e268;
    let _e270 = col;
    out_color = vec4<f32>(_e270.x, _e270.y, _e270.z, 1f);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e16 = out_color;
    return FragmentOutput(_e16);
}
