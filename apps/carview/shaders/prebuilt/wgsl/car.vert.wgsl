struct Constants {
    view_projection: mat4x4<f32>,
    light_direction: vec4<f32>,
    paint: vec4<f32>,
    eye: vec4<f32>,
}

struct VertexOutput {
    @location(0) v_position: vec3<f32>,
    @location(1) v_normal: vec3<f32>,
    @location(2) v_uv: vec2<f32>,
    @location(3) v_extra: vec2<f32>,
    @builtin(position) gl_Position: vec4<f32>,
}

var<private> in_position_1: vec3<f32>;
var<private> in_normal_1: vec3<f32>;
var<private> in_uv_1: vec2<f32>;
var<private> in_extra_1: vec2<f32>;
@group(2) @binding(0) 
var<uniform> pc: Constants;
var<private> v_position: vec3<f32>;
var<private> v_normal: vec3<f32>;
var<private> v_uv: vec2<f32>;
var<private> v_extra: vec2<f32>;
var<private> gl_Position: vec4<f32>;

fn main_1() {
    let _e17 = in_position_1;
    v_position = _e17;
    let _e18 = in_normal_1;
    v_normal = _e18;
    let _e19 = in_uv_1;
    v_uv = _e19;
    let _e20 = in_extra_1;
    v_extra = _e20;
    let _e22 = pc;
    let _e24 = in_position_1;
    gl_Position = (_e22.view_projection * vec4<f32>(_e24.x, _e24.y, _e24.z, 1f));
    return;
}

@vertex 
fn main(@location(0) in_position: vec3<f32>, @location(1) in_normal: vec3<f32>, @location(2) in_uv: vec2<f32>, @location(3) in_extra: vec2<f32>) -> VertexOutput {
    in_position_1 = in_position;
    in_normal_1 = in_normal;
    in_uv_1 = in_uv;
    in_extra_1 = in_extra;
    main_1();
    gl_Position.y = -(gl_Position.y);
    let _e34 = v_position;
    let _e36 = v_normal;
    let _e38 = v_uv;
    let _e40 = v_extra;
    let _e42 = gl_Position;
    return VertexOutput(_e34, _e36, _e38, _e40, _e42);
}
