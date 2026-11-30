struct Push {
    inv_half: vec2<f32>,
    offset: vec2<f32>,
}

struct VertexOutput {
    @location(0) pix: vec2<f32>,
    @location(1) @interpolate(flat) rect: vec4<f32>,
    @location(2) @interpolate(flat) p: vec4<f32>,
    @location(3) @interpolate(flat) q: vec4<f32>,
    @location(4) @interpolate(flat) r: vec4<f32>,
    @location(5) @interpolate(flat) m: vec4<f32>,
    @location(6) @interpolate(flat) cw: vec4<u32>,
    @builtin(position) gl_Position: vec4<f32>,
}

const kCorner: array<vec2<f32>, 6> = array<vec2<f32>, 6>(vec2<f32>(0f, 0f), vec2<f32>(1f, 0f), vec2<f32>(1f, 1f), vec2<f32>(0f, 0f), vec2<f32>(1f, 1f), vec2<f32>(0f, 1f));

var<private> in_rect_1: vec4<f32>;
var<private> in_p_1: vec4<f32>;
var<private> in_q_1: vec4<f32>;
var<private> in_r_1: vec4<f32>;
var<private> in_m_1: vec4<f32>;
var<private> in_cw_1: vec4<u32>;
@group(2) @binding(0) 
var<uniform> pc: Push;
var<private> pix: vec2<f32>;
var<private> rect: vec4<f32>;
var<private> p: vec4<f32>;
var<private> q: vec4<f32>;
var<private> r: vec4<f32>;
var<private> m: vec4<f32>;
var<private> cw: vec4<u32>;
var<private> gl_VertexIndex_1: u32;
var<private> gl_Position: vec4<f32>;

fn main_1() {
    var local: array<vec2<f32>, 6> = kCorner;

    let _e20 = in_rect_1;
    let _e22 = in_rect_1;
    let _e24 = gl_VertexIndex_1;
    let _e28 = local[_e24];
    pix = mix(_e20.xy, _e22.zw, _e28);
    let _e30 = in_rect_1;
    rect = _e30;
    let _e31 = in_p_1;
    p = _e31;
    let _e32 = in_q_1;
    q = _e32;
    let _e33 = in_r_1;
    r = _e33;
    let _e34 = in_m_1;
    m = _e34;
    let _e35 = in_cw_1;
    cw = _e35;
    let _e37 = pix;
    let _e38 = pc;
    let _e41 = pc;
    let _e43 = ((_e37 * _e38.inv_half) + _e41.offset);
    gl_Position = vec4<f32>(_e43.x, _e43.y, 0f, 1f);
    return;
}

@vertex 
fn main(@location(0) in_rect: vec4<f32>, @location(1) in_p: vec4<f32>, @location(2) in_q: vec4<f32>, @location(3) in_r: vec4<f32>, @location(4) in_m: vec4<f32>, @location(5) in_cw: vec4<u32>, @builtin(vertex_index) gl_VertexIndex: u32) -> VertexOutput {
    in_rect_1 = in_rect;
    in_p_1 = in_p;
    in_q_1 = in_q;
    in_r_1 = in_r;
    in_m_1 = in_m;
    in_cw_1 = in_cw;
    gl_VertexIndex_1 = gl_VertexIndex;
    main_1();
    gl_Position.y = -(gl_Position.y);
    let _e48 = pix;
    let _e50 = rect;
    let _e52 = p;
    let _e54 = q;
    let _e56 = r;
    let _e58 = m;
    let _e60 = cw;
    let _e62 = gl_Position;
    return VertexOutput(_e48, _e50, _e52, _e54, _e56, _e58, _e60, _e62);
}
