struct VertexOutput {
    @location(0) v_uv: vec2<f32>,
    @builtin(position) gl_Position: vec4<f32>,
}

var<private> v_uv: vec2<f32>;
var<private> gl_VertexIndex_1: u32;
var<private> gl_Position: vec4<f32>;

fn main_1() {
    var p: vec2<f32>;

    let _e2 = gl_VertexIndex_1;
    let _e10 = gl_VertexIndex_1;
    p = vec2<f32>(f32(((_e2 << 1u) & 2u)), f32((_e10 & 2u)));
    let _e17 = p;
    v_uv = _e17;
    let _e19 = p;
    let _e24 = ((_e19 * 2f) - vec2(1f));
    gl_Position = vec4<f32>(_e24.x, _e24.y, 0f, 1f);
    return;
}

@vertex 
fn main(@builtin(vertex_index) gl_VertexIndex: u32) -> VertexOutput {
    gl_VertexIndex_1 = gl_VertexIndex;
    main_1();
    gl_Position.y = -(gl_Position.y);
    let _e5 = v_uv;
    let _e7 = gl_Position;
    return VertexOutput(_e5, _e7);
}
