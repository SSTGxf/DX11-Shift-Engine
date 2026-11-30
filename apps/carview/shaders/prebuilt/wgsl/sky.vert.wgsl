struct VertexOutput {
    @location(0) v_ndc: vec2<f32>,
    @location(1) v_uv: vec2<f32>,
    @builtin(position) gl_Position: vec4<f32>,
}

@id(1) override kReverseZ: bool = false;

var<private> v_ndc: vec2<f32>;
var<private> v_uv: vec2<f32>;
var<private> gl_VertexIndex_1: u32;
var<private> gl_Position: vec4<f32>;

fn main_1() {
    var pos: array<vec2<f32>, 3> = array<vec2<f32>, 3>(vec2<f32>(-1f, -1f), vec2<f32>(3f, -1f), vec2<f32>(-1f, 3f));
    var p: vec2<f32>;
    var local: f32;

    let _e19 = gl_VertexIndex_1;
    let _e21 = pos[_e19];
    p = _e21;
    let _e23 = p;
    v_ndc = _e23;
    let _e24 = p;
    v_uv = ((_e24 * 0.5f) + vec2(0.5f));
    let _e31 = p;
    if kReverseZ {
        local = 0f;
    } else {
        local = 1f;
    }
    let _e35 = local;
    gl_Position = vec4<f32>(_e31.x, _e31.y, _e35, 1f);
    return;
}

@vertex 
fn main(@builtin(vertex_index) gl_VertexIndex: u32) -> VertexOutput {
    gl_VertexIndex_1 = gl_VertexIndex;
    main_1();
    gl_Position.y = -(gl_Position.y);
    let _e9 = v_ndc;
    let _e11 = v_uv;
    let _e13 = gl_Position;
    return VertexOutput(_e9, _e11, _e13);
}
