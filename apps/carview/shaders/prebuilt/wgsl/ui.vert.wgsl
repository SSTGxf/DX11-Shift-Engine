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
    @location(7) v_t: vec2<f32>,
    @location(8) @interpolate(flat) v_c0_: vec4<f32>,
    @location(9) @interpolate(flat) v_c1_: vec4<f32>,
    @location(10) @interpolate(flat) v_rot: vec2<f32>,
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
var<private> v_t: vec2<f32>;
var<private> v_c0_: vec4<f32>;
var<private> v_c1_: vec4<f32>;
var<private> v_rot: vec2<f32>;
var<private> gl_VertexIndex_1: u32;
var<private> gl_Position: vec4<f32>;

fn main_1() {
    var local: array<vec2<f32>, 6> = kCorner;
    var c: vec2<f32>;
    var is_rot: bool;
    var local_1: vec2<f32>;

    let _e24 = gl_VertexIndex_1;
    let _e28 = local[_e24];
    c = _e28;
    let _e30 = in_rect_1;
    let _e32 = in_rect_1;
    let _e34 = c;
    pix = mix(_e30.xy, _e32.zw, _e34);
    let _e36 = in_rect_1;
    rect = _e36;
    let _e37 = in_p_1;
    p = _e37;
    let _e38 = in_q_1;
    q = _e38;
    let _e39 = in_r_1;
    r = _e39;
    let _e40 = in_m_1;
    m = _e40;
    let _e41 = in_cw_1;
    cw = _e41;
    let _e42 = c;
    v_t = _e42;
    let _e43 = in_cw_1;
    v_c0_ = unpack4x8unorm(_e43.x).zyxw;
    let _e47 = in_cw_1;
    v_c1_ = unpack4x8unorm(_e47.y).zyxw;
    let _e51 = in_cw_1;
    let _e55 = in_cw_1;
    let _e60 = in_p_1;
    is_rot = (((_e51.z == 4u) || (_e55.z == 5u)) && (_e60.y > 0f));
    let _e66 = is_rot;
    if _e66 {
        let _e67 = in_p_1;
        let _e70 = in_p_1;
        local_1 = vec2<f32>(cos(_e67.w), sin(_e70.w));
    } else {
        local_1 = vec2<f32>(1f, 0f);
    }
    let _e78 = local_1;
    v_rot = _e78;
    let _e80 = pix;
    let _e81 = pc;
    let _e84 = pc;
    let _e86 = ((_e80 * _e81.inv_half) + _e84.offset);
    gl_Position = vec4<f32>(_e86.x, _e86.y, 0f, 1f);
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
    let _e56 = pix;
    let _e58 = rect;
    let _e60 = p;
    let _e62 = q;
    let _e64 = r;
    let _e66 = m;
    let _e68 = cw;
    let _e70 = v_t;
    let _e72 = v_c0_;
    let _e74 = v_c1_;
    let _e76 = v_rot;
    let _e78 = gl_Position;
    return VertexOutput(_e56, _e58, _e60, _e62, _e64, _e66, _e68, _e70, _e72, _e74, _e76, _e78);
}
