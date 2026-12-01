struct Push {
    inv_half: vec2<f32>,
    offset: vec2<f32>,
}

struct VertexOutput {
    @location(0) v_uv: vec2<f32>,
    @location(1) v_color: vec4<f32>,
    @location(2) @interpolate(flat) v_alpha_mul: f32,
    @builtin(position) gl_Position: vec4<f32>,
}

const kCorner: array<vec2<f32>, 6> = array<vec2<f32>, 6>(vec2<f32>(0f, 0f), vec2<f32>(1f, 0f), vec2<f32>(1f, 1f), vec2<f32>(0f, 0f), vec2<f32>(1f, 1f), vec2<f32>(0f, 1f));

var<private> in_rect_1: vec4<f32>;
var<private> in_q_1: vec4<f32>;
var<private> in_cw_1: vec4<u32>;
@group(2) @binding(0) 
var<uniform> pc: Push;
var<private> v_uv: vec2<f32>;
var<private> v_color: vec4<f32>;
var<private> v_alpha_mul: f32;
var<private> gl_VertexIndex_1: u32;
var<private> gl_Position: vec4<f32>;

fn main_1() {
    var local: array<vec2<f32>, 6> = kCorner;
    var c: vec2<f32>;
    var pix: vec2<f32>;
    var is_tex: bool;
    var local_1: vec2<f32>;
    var c0_: vec4<f32>;
    var c1_: vec4<f32>;
    var local_2: vec4<f32>;
    var local_3: f32;

    let _e13 = gl_VertexIndex_1;
    let _e17 = local[_e13];
    c = _e17;
    let _e19 = in_rect_1;
    let _e21 = in_rect_1;
    let _e23 = c;
    pix = mix(_e19.xy, _e21.zw, _e23);
    let _e27 = pix;
    let _e28 = pc;
    let _e31 = pc;
    let _e33 = ((_e27 * _e28.inv_half) + _e31.offset);
    gl_Position = vec4<f32>(_e33.x, _e33.y, 0f, 1f);
    let _e39 = in_cw_1;
    is_tex = (_e39.z == 4u);
    let _e44 = is_tex;
    if _e44 {
        let _e45 = in_q_1;
        let _e47 = in_q_1;
        let _e49 = c;
        local_1 = mix(_e45.xy, _e47.zw, _e49);
    } else {
        local_1 = vec2(-1f);
    }
    let _e55 = local_1;
    v_uv = _e55;
    let _e56 = in_cw_1;
    c0_ = unpack4x8unorm(_e56.x).zyxw;
    let _e61 = in_cw_1;
    c1_ = unpack4x8unorm(_e61.y).zyxw;
    let _e66 = is_tex;
    if _e66 {
        let _e67 = c0_;
        local_2 = _e67;
    } else {
        let _e68 = c0_;
        let _e69 = c1_;
        let _e70 = c;
        local_2 = mix(_e68, _e69, vec4(_e70.y));
    }
    let _e75 = local_2;
    v_color = _e75;
    let _e76 = in_cw_1;
    if ((_e76.w & 32u) != 0u) {
        local_3 = 0f;
    } else {
        local_3 = 1f;
    }
    let _e85 = local_3;
    v_alpha_mul = _e85;
    return;
}

@vertex 
fn main(@location(0) in_rect: vec4<f32>, @location(1) in_q: vec4<f32>, @location(2) in_cw: vec4<u32>, @builtin(vertex_index) gl_VertexIndex: u32) -> VertexOutput {
    in_rect_1 = in_rect;
    in_q_1 = in_q;
    in_cw_1 = in_cw;
    gl_VertexIndex_1 = gl_VertexIndex;
    main_1();
    gl_Position.y = -(gl_Position.y);
    let _e28 = v_uv;
    let _e30 = v_color;
    let _e32 = v_alpha_mul;
    let _e34 = gl_Position;
    return VertexOutput(_e28, _e30, _e32, _e34);
}
