diagnostic(off, derivative_uniformity);

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

@id(0) override kLinearOut: bool = false;

var<private> v_alpha_1: f32;
var<private> v_uv_1: vec2<f32>;
var<private> out_color: vec4<f32>;

fn main_1() {
    var d: vec2<f32>;
    var r2_: f32;
    var soft: f32;
    var a: f32;
    var local: f32;
    var col: vec3<f32>;

    let _e4 = v_alpha_1;
    if (_e4 <= 0.001f) {
        discard;
    }
    let _e7 = v_uv_1;
    d = (_e7 - vec2(0.5f));
    let _e12 = d;
    let _e13 = d;
    r2_ = dot(_e12, _e13);
    let _e16 = r2_;
    if (_e16 > 0.25f) {
        discard;
    }
    let _e20 = r2_;
    soft = clamp((1f - (_e20 * 4f)), 0f, 1f);
    let _e28 = v_alpha_1;
    let _e29 = soft;
    let _e31 = soft;
    a = ((_e28 * _e29) * _e31);
    if kLinearOut {
        local = 1.8f;
    } else {
        local = 1f;
    }
    let _e41 = local;
    col = (vec3<f32>(0.92f, 0.96f, 1f) * _e41);
    let _e44 = col;
    let _e45 = a;
    let _e46 = (_e44 * _e45);
    let _e47 = a;
    out_color = vec4<f32>(_e46.x, _e46.y, _e46.z, _e47);
    return;
}

@fragment 
fn main(@location(0) v_alpha: f32, @location(1) v_uv: vec2<f32>) -> FragmentOutput {
    v_alpha_1 = v_alpha;
    v_uv_1 = v_uv;
    main_1();
    let _e13 = out_color;
    return FragmentOutput(_e13);
}
