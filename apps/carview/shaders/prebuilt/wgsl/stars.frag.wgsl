diagnostic(off, derivative_uniformity);

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

@id(0) override kLinearOut: bool = false;

var<private> v_alpha_1: f32;
var<private> v_uv_1: vec2<f32>;
var<private> out_color: vec4<f32>;

fn main_1() {
    var a: f32;
    var local: f32;
    var out_a: f32;

    let _e4 = v_alpha_1;
    if (_e4 <= 0.0005f) {
        discard;
    }
    let _e7 = v_alpha_1;
    a = clamp(_e7, 0f, 1f);
    if kLinearOut {
        let _e12 = a;
        local = _e12;
    } else {
        let _e13 = a;
        local = pow(_e13, 0.45454544f);
    }
    let _e19 = local;
    out_a = _e19;
    let _e21 = out_a;
    let _e22 = vec3(_e21);
    let _e23 = out_a;
    out_color = vec4<f32>(_e22.x, _e22.y, _e22.z, _e23);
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
