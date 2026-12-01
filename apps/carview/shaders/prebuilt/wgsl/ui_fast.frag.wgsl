diagnostic(off, derivative_uniformity);

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

var<private> v_uv_1: vec2<f32>;
var<private> v_color_1: vec4<f32>;
var<private> v_alpha_mul_1: f32;
@group(0) @binding(1) 
var atlas_tex: texture_2d<f32>;
@group(0) @binding(17) 
var atlas_smp: sampler;
var<private> out_color: vec4<f32>;

fn main_1() {
    var local: vec4<f32>;
    var c: vec4<f32>;

    let _e6 = v_uv_1;
    if (_e6.x >= 0f) {
        let _e10 = v_uv_1;
        let _e12 = textureSampleLevel(atlas_tex, atlas_smp, _e10, 0f);
        let _e13 = v_color_1;
        local = (_e12 * _e13);
    } else {
        let _e15 = v_color_1;
        local = _e15;
    }
    let _e17 = local;
    c = _e17;
    let _e19 = c;
    let _e21 = c;
    let _e23 = (_e19.xyz * _e21.w);
    let _e24 = c;
    let _e26 = v_alpha_mul_1;
    out_color = vec4<f32>(_e23.x, _e23.y, _e23.z, (_e24.w * _e26));
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>, @location(1) v_color: vec4<f32>, @location(2) @interpolate(flat) v_alpha_mul: f32) -> FragmentOutput {
    v_uv_1 = v_uv;
    v_color_1 = v_color;
    v_alpha_mul_1 = v_alpha_mul;
    main_1();
    let _e19 = out_color;
    return FragmentOutput(_e19);
}
