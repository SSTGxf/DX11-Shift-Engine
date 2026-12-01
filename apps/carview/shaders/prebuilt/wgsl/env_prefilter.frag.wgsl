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
    var N: vec3<f32>;
    var R: vec3<f32>;
    var V: vec3<f32>;
    var local_1: u32;
    var sample_count: u32;
    var a_1: f32;
    var a2_: f32;
    var base_res: f32;
    var sa_texel: f32;
    var acc: vec3<f32> = vec3(0f);
    var wsum: f32 = 0f;
    var i_2: u32 = 0u;
    var xi_2: vec2<f32>;
    var H: vec3<f32>;
    var L: vec3<f32>;
    var ndl: f32;
    var ndh: f32;
    var denom: f32;
    var pdf: f32;
    var sa_sample: f32;
    var local_2: f32;
    var spread: f32;
    var c: vec3<f32>;
    var local_3: vec3<f32>;
    var up_l: vec3<f32>;
    var t_l: vec3<f32>;
    var b_l: vec3<f32>;
    var c0_: vec3<f32>;
    var c1_: vec3<f32>;
    var c2_: vec3<f32>;
    var c3_: vec3<f32>;
    var peak: f32;
    var local_4: vec3<f32>;
    var col: vec3<f32>;

    let _e8 = p;
    face_2 = i32((_e8.params.x + 0.5f));
    let _e15 = p;
    roughness_2 = clamp(f32(_e15.params.y), 0.04f, 1f);
    let _e23 = face_2;
    let _e24 = v_uv_1;
    let _e25 = cube_dir(_e23, _e24);
    N = _e25;
    let _e27 = N;
    R = _e27;
    let _e29 = R;
    V = _e29;
    let _e31 = p;
    if (_e31.params.z >= 3.5f) {
        local_1 = 24u;
    } else {
        local_1 = 32u;
    }
    let _e39 = local_1;
    sample_count = _e39;
    let _e41 = roughness_2;
    let _e42 = roughness_2;
    a_1 = (_e41 * _e42);
    let _e45 = a_1;
    let _e46 = a_1;
    a2_ = (_e45 * _e46);
    let _e50 = p;
    let _e57 = p;
    base_res = max(((1f / max(f32(_e50.params.w), 0.0001f)) * exp2(f32(_e57.params.z))), 64f);
    let _e70 = base_res;
    let _e72 = base_res;
    sa_texel = (12.566371f / ((6f * _e70) * _e72));
    loop {
        let _e83 = i_2;
        let _e84 = sample_count;
        if !((_e83 < _e84)) {
            break;
        }
        {
            let _e90 = i_2;
            let _e91 = sample_count;
            let _e92 = hammersley(_e90, _e91);
            xi_2 = _e92;
            let _e94 = xi_2;
            let _e95 = N;
            let _e96 = roughness_2;
            let _e97 = importance_sample_ggx(_e94, _e95, _e96);
            H = _e97;
            let _e100 = V;
            let _e101 = H;
            let _e104 = H;
            let _e106 = V;
            L = normalize((((2f * dot(_e100, _e101)) * _e104) - _e106));
            let _e110 = N;
            let _e111 = L;
            ndl = max(dot(_e110, _e111), 0f);
            let _e116 = ndl;
            if (_e116 > 0f) {
                {
                    let _e119 = N;
                    let _e120 = H;
                    ndh = max(dot(_e119, _e120), 0f);
                    let _e125 = ndh;
                    let _e126 = ndh;
                    let _e128 = a2_;
                    denom = (((_e125 * _e126) * (_e128 - 1f)) + 1f);
                    let _e135 = a2_;
                    let _e136 = denom;
                    let _e138 = denom;
                    pdf = max(((_e135 / ((kPi * _e136) * _e138)) * 0.25f), 0.0001f);
                    let _e147 = sample_count;
                    let _e149 = pdf;
                    sa_sample = (1f / (f32(_e147) * _e149));
                    let _e153 = p;
                    if (_e153.params.z < 0.5f) {
                        local_2 = 0f;
                    } else {
                        let _e159 = sa_sample;
                        let _e160 = sa_texel;
                        let _e167 = base_res;
                        local_2 = clamp((f32(sqrt((_e159 / max(_e160, 0.0000001f)))) * (0.45f / f32(_e167))), 0f, 0.14f);
                    }
                    let _e175 = local_2;
                    spread = _e175;
                    let _e178 = spread;
                    if (_e178 > 0.0035f) {
                        {
                            let _e181 = L;
                            if (abs(_e181.y) < 0.95f) {
                                local_3 = vec3<f32>(0f, 1f, 0f);
                            } else {
                                local_3 = vec3<f32>(1f, 0f, 0f);
                            }
                            let _e195 = local_3;
                            up_l = _e195;
                            let _e197 = up_l;
                            let _e198 = L;
                            let _e201 = spread;
                            t_l = (normalize(cross(_e197, _e198)) * _e201);
                            let _e204 = L;
                            let _e205 = t_l;
                            let _e208 = spread;
                            b_l = (normalize(cross(_e204, _e205)) * _e208);
                            let _e211 = L;
                            let _e212 = t_l;
                            let _e216 = textureSampleLevel(src_cube_tex, src_cube_smp, normalize((_e211 + _e212)), 0f);
                            c0_ = max(_e216.xyz, vec3(0f));
                            let _e222 = L;
                            let _e223 = t_l;
                            let _e227 = textureSampleLevel(src_cube_tex, src_cube_smp, normalize((_e222 - _e223)), 0f);
                            c1_ = max(_e227.xyz, vec3(0f));
                            let _e233 = L;
                            let _e234 = b_l;
                            let _e238 = textureSampleLevel(src_cube_tex, src_cube_smp, normalize((_e233 + _e234)), 0f);
                            c2_ = max(_e238.xyz, vec3(0f));
                            let _e244 = L;
                            let _e245 = b_l;
                            let _e249 = textureSampleLevel(src_cube_tex, src_cube_smp, normalize((_e244 - _e245)), 0f);
                            c3_ = max(_e249.xyz, vec3(0f));
                            let _e256 = c0_;
                            let _e257 = c1_;
                            let _e259 = c2_;
                            let _e261 = c3_;
                            c = (0.25f * (((_e256 + _e257) + _e259) + _e261));
                        }
                    } else {
                        {
                            let _e264 = L;
                            let _e266 = textureSampleLevel(src_cube_tex, src_cube_smp, _e264, 0f);
                            c = max(_e266.xyz, vec3(0f));
                        }
                    }
                    let _e271 = c;
                    let _e273 = c;
                    let _e276 = c;
                    peak = max(max(_e271.x, _e273.y), _e276.z);
                    let _e280 = peak;
                    if (_e280 > 12f) {
                        {
                            let _e283 = c;
                            let _e285 = peak;
                            let _e289 = peak;
                            let _e297 = peak;
                            c = (_e283 * ((12f + ((_e285 - 12f) / (1f + ((_e289 - 12f) / 20f)))) / _e297));
                        }
                    }
                    let _e300 = acc;
                    let _e301 = c;
                    let _e302 = ndl;
                    acc = (_e300 + (_e301 * _e302));
                    let _e305 = wsum;
                    let _e306 = ndl;
                    wsum = (_e305 + _e306);
                }
            }
        }
        continuing {
            let _e87 = i_2;
            i_2 = (_e87 + 1u);
        }
    }
    let _e308 = wsum;
    if (_e308 > 0.0001f) {
        let _e311 = acc;
        let _e312 = wsum;
        local_4 = (_e311 / vec3(_e312));
    } else {
        let _e315 = N;
        let _e317 = textureSampleLevel(src_cube_tex, src_cube_smp, _e315, 0f);
        local_4 = _e317.xyz;
    }
    let _e320 = local_4;
    col = _e320;
    let _e322 = col;
    out_color = vec4<f32>(_e322.x, _e322.y, _e322.z, 1f);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e16 = out_color;
    return FragmentOutput(_e16);
}
