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
    var acc: vec3<f32> = vec3(0f);
    var wsum: f32 = 0f;
    var i_2: u32 = 0u;
    var xi_2: vec2<f32>;
    var H: vec3<f32>;
    var L: vec3<f32>;
    var ndl: f32;
    var c: vec3<f32>;
    var peak: f32;
    var local_2: vec3<f32>;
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
    if (_e31.params.z <= 1.5f) {
        local_1 = 12u;
    } else {
        local_1 = 16u;
    }
    let _e39 = local_1;
    sample_count = _e39;
    loop {
        let _e48 = i_2;
        let _e49 = sample_count;
        if !((_e48 < _e49)) {
            break;
        }
        {
            let _e55 = i_2;
            let _e56 = sample_count;
            let _e57 = hammersley(_e55, _e56);
            xi_2 = _e57;
            let _e59 = xi_2;
            let _e60 = N;
            let _e61 = roughness_2;
            let _e62 = importance_sample_ggx(_e59, _e60, _e61);
            H = _e62;
            let _e65 = V;
            let _e66 = H;
            let _e69 = H;
            let _e71 = V;
            L = normalize((((2f * dot(_e65, _e66)) * _e69) - _e71));
            let _e75 = N;
            let _e76 = L;
            ndl = max(dot(_e75, _e76), 0f);
            let _e81 = ndl;
            if (_e81 > 0f) {
                {
                    let _e84 = L;
                    let _e86 = textureSampleLevel(src_cube_tex, src_cube_smp, _e84, 0f);
                    c = max(_e86.xyz, vec3(0f));
                    let _e92 = c;
                    let _e94 = c;
                    let _e97 = c;
                    peak = max(max(_e92.x, _e94.y), _e97.z);
                    let _e101 = peak;
                    if (_e101 > 12f) {
                        {
                            let _e104 = c;
                            let _e106 = peak;
                            let _e110 = peak;
                            let _e118 = peak;
                            c = (_e104 * ((12f + ((_e106 - 12f) / (1f + ((_e110 - 12f) / 20f)))) / _e118));
                        }
                    }
                    let _e121 = acc;
                    let _e122 = c;
                    let _e123 = ndl;
                    acc = (_e121 + (_e122 * _e123));
                    let _e126 = wsum;
                    let _e127 = ndl;
                    wsum = (_e126 + _e127);
                }
            }
        }
        continuing {
            let _e52 = i_2;
            i_2 = (_e52 + 1u);
        }
    }
    let _e129 = wsum;
    if (_e129 > 0.0001f) {
        let _e132 = acc;
        let _e133 = wsum;
        local_2 = (_e132 / vec3(_e133));
    } else {
        let _e136 = N;
        let _e138 = textureSampleLevel(src_cube_tex, src_cube_smp, _e136, 0f);
        local_2 = _e138.xyz;
    }
    let _e141 = local_2;
    col = _e141;
    let _e143 = col;
    out_color = vec4<f32>(_e143.x, _e143.y, _e143.z, 1f);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e16 = out_color;
    return FragmentOutput(_e16);
}
