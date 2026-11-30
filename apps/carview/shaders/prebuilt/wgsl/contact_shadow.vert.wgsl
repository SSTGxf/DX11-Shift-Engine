struct Frame {
    view_projection: mat4x4<f32>,
}

struct ShadowQuad {
    model: mat4x4<f32>,
    params: vec4<f32>,
    wheels_uv: vec4<f32>,
}

struct VertexOutput {
    @location(0) v_uv: vec2<f32>,
    @location(1) @interpolate(flat) v_params: vec4<f32>,
    @location(2) @interpolate(flat) v_wheels: vec4<f32>,
    @builtin(position) gl_Position: vec4<f32>,
}

@group(0) @binding(0) 
var<uniform> frame: Frame;
@group(2) @binding(0) 
var<uniform> q: ShadowQuad;
var<private> v_uv: vec2<f32>;
var<private> v_params: vec4<f32>;
var<private> v_wheels: vec4<f32>;
var<private> gl_VertexIndex_1: u32;
var<private> gl_Position: vec4<f32>;

fn main_1() {
    var corners: array<vec2<f32>, 6> = array<vec2<f32>, 6>(vec2<f32>(-1f, -1f), vec2<f32>(1f, -1f), vec2<f32>(1f, 1f), vec2<f32>(-1f, -1f), vec2<f32>(1f, 1f), vec2<f32>(-1f, 1f));
    var c: vec2<f32>;
    var world: vec4<f32>;

    let _e40 = gl_VertexIndex_1;
    let _e42 = corners[_e40];
    c = _e42;
    let _e44 = c;
    v_uv = _e44;
    let _e45 = q;
    v_params = _e45.params;
    let _e47 = q;
    v_wheels = _e47.wheels_uv;
    let _e49 = q;
    let _e51 = c;
    let _e54 = c;
    world = (_e49.model * vec4<f32>(_e51.x, 0f, _e54.y, 1f));
    let _e61 = frame;
    let _e63 = world;
    gl_Position = (_e61.view_projection * _e63);
    return;
}

@vertex 
fn main(@builtin(vertex_index) gl_VertexIndex: u32) -> VertexOutput {
    gl_VertexIndex_1 = gl_VertexIndex;
    main_1();
    gl_Position.y = -(gl_Position.y);
    let _e19 = v_uv;
    let _e21 = v_params;
    let _e23 = v_wheels;
    let _e25 = gl_Position;
    return VertexOutput(_e19, _e21, _e23, _e25);
}
