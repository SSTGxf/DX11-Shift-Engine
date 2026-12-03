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

fn sample_aux(uv: vec2<f32>) -> vec3<f32> {
    var uv_1: vec2<f32>;
    var c: vec3<f32>;

    uv_1 = uv;
    let _e25 = uv_1;
    let _e31 = textureSample(aux_tex, aux_smp, clamp(_e25, vec2(0.0005f), vec2(0.9995f)));
    c = _e31.xyz;
    let _e34 = c;
    let _e37 = c;
    let _e38 = wgsl_isnan_1(_e37);
    c = select(_e34, vec3(0f), _e38);
    let _e40 = c;
    let _e43 = c;
    let _e44 = wgsl_isinf_1(_e43);
    c = select(_e40, vec3(0f), _e44);
    let _e46 = c;
    return clamp(_e46, vec3(0f), vec3(16f));
}

fn main_1() {
    var d: vec2<f32>;
    var a: vec3<f32>;
    var b: vec3<f32>;
    var c_1: vec3<f32>;
    var dd: vec3<f32>;
    var ee: vec3<f32>;
    var ff: vec3<f32>;
    var g: vec3<f32>;
    var h: vec3<f32>;
    var i: vec3<f32>;
    var upsampled: vec3<f32>;
    var cur: vec3<f32>;

    let _e23 = p;
    d = _e23.mode.yz;
    let _e27 = v_uv_1;
    let _e28 = d;
    let _e31 = d;
    let _e35 = sample_aux((_e27 + vec2<f32>(-(_e28.x), _e31.y)));
    a = _e35;
    let _e37 = v_uv_1;
    let _e39 = d;
    let _e43 = sample_aux((_e37 + vec2<f32>(0f, _e39.y)));
    b = _e43;
    let _e45 = v_uv_1;
    let _e46 = d;
    let _e48 = d;
    let _e52 = sample_aux((_e45 + vec2<f32>(_e46.x, _e48.y)));
    c_1 = _e52;
    let _e54 = v_uv_1;
    let _e55 = d;
    let _e61 = sample_aux((_e54 + vec2<f32>(-(_e55.x), 0f)));
    dd = _e61;
    let _e63 = v_uv_1;
    let _e64 = sample_aux(_e63);
    ee = _e64;
    let _e66 = v_uv_1;
    let _e67 = d;
    let _e72 = sample_aux((_e66 + vec2<f32>(_e67.x, 0f)));
    ff = _e72;
    let _e74 = v_uv_1;
    let _e75 = d;
    let _e78 = d;
    let _e83 = sample_aux((_e74 + vec2<f32>(-(_e75.x), -(_e78.y))));
    g = _e83;
    let _e85 = v_uv_1;
    let _e87 = d;
    let _e92 = sample_aux((_e85 + vec2<f32>(0f, -(_e87.y))));
    h = _e92;
    let _e94 = v_uv_1;
    let _e95 = d;
    let _e97 = d;
    let _e102 = sample_aux((_e94 + vec2<f32>(_e95.x, -(_e97.y))));
    i = _e102;
    let _e104 = ee;
    let _e107 = b;
    let _e108 = dd;
    let _e110 = ff;
    let _e112 = h;
    let _e117 = a;
    let _e118 = c_1;
    let _e120 = g;
    let _e122 = i;
    upsampled = ((((_e104 * 4f) + ((((_e107 + _e108) + _e110) + _e112) * 2f)) + (((_e117 + _e118) + _e120) + _e122)) * 0.0625f);
    let _e130 = v_uv_1;
    let _e136 = textureSample(src_tex, src_smp, clamp(_e130, vec2(0.0005f), vec2(0.9995f)));
    cur = clamp(_e136.xyz, vec3(0f), vec3(16f));
    let _e144 = cur;
    let _e145 = p;
    let _e149 = upsampled;
    let _e150 = p;
    let _e154 = ((_e144 * _e145.mode.x) + (_e149 * _e150.mode.w));
    out_color = vec4<f32>(_e154.x, _e154.y, _e154.z, 1f);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e32 = out_color;
    return FragmentOutput(_e32);
}
