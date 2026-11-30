struct StarPush {
    view_proj_rot: mat4x4<f32>,
    params: vec4<f32>,
    viewport_inv: vec4<f32>,
}

struct VertexOutput {
    @location(0) v_alpha: f32,
    @location(1) v_uv: vec2<f32>,
    @builtin(position) gl_Position: vec4<f32>,
}

@id(1) override kReverseZ: bool = false;

var<private> in_star_1: vec4<f32>;
@group(2) @binding(0) 
var<uniform> pc: StarPush;
var<private> v_alpha: f32;
var<private> v_uv: vec2<f32>;
var<private> gl_VertexIndex_1: u32;
var<private> gl_Position: vec4<f32>;

fn main_1() {
    var corners: array<vec2<f32>, 6> = array<vec2<f32>, 6>(vec2<f32>(-1f, -1f), vec2<f32>(1f, -1f), vec2<f32>(1f, 1f), vec2<f32>(-1f, -1f), vec2<f32>(1f, 1f), vec2<f32>(-1f, 1f));
    var corner: vec2<f32>;
    var c: f32;
    var s: f32;
    var dir: vec3<f32>;
    var t: f32;
    var horizon: f32;
    var clip: vec4<f32>;
    var res_scale: f32;
    var size_px: f32;
    var ndc: vec2<f32>;
    var offset_ndc: vec2<f32>;
    var local: f32;

    let _e38 = gl_VertexIndex_1;
    let _e43 = corners[(_e38 % 6u)];
    corner = _e43;
    let _e45 = corner;
    v_uv = ((_e45 * 0.5f) + vec2(0.5f));
    let _e51 = pc;
    c = cos(_e51.params.y);
    let _e56 = pc;
    s = sin(_e56.params.y);
    let _e61 = in_star_1;
    let _e63 = c;
    let _e65 = in_star_1;
    let _e67 = s;
    let _e70 = in_star_1;
    let _e72 = in_star_1;
    let _e74 = s;
    let _e76 = in_star_1;
    let _e78 = c;
    dir = vec3<f32>(((_e61.x * _e63) - (_e65.z * _e67)), _e70.y, ((_e72.x * _e74) + (_e76.z * _e78)));
    let _e83 = dir;
    let _e87 = pc;
    if ((_e83.y < 0f) || (_e87.params.x < 0.002f)) {
        {
            gl_Position = vec4<f32>(2f, 2f, 2f, 1f);
            v_alpha = 0f;
            return;
        }
    }
    let _e100 = in_star_1;
    t = clamp(((_e100.w - 0.05f) / 0.95f), 0f, 1f);
    let _e112 = dir;
    horizon = smoothstep(0f, 0.14f, _e112.y);
    let _e116 = pc;
    let _e119 = t;
    let _e123 = horizon;
    let _e125 = pc;
    v_alpha = (((_e116.params.x * pow(_e119, 1.8f)) * _e123) * _e125.params.w);
    let _e129 = pc;
    let _e131 = dir;
    clip = (_e129.view_proj_rot * vec4<f32>(_e131.x, _e131.y, _e131.z, 0f));
    let _e139 = clip;
    if (_e139.w <= 0.0001f) {
        {
            gl_Position = vec4<f32>(2f, 2f, 2f, 1f);
            v_alpha = 0f;
            return;
        }
    }
    let _e150 = pc;
    res_scale = clamp(((1f / max(_e150.viewport_inv.y, 0.00001f)) / 720f), 0.75f, 6f);
    let _e163 = pc;
    let _e166 = t;
    let _e168 = res_scale;
    size_px = (mix(1.2f, _e163.params.z, _e166) * _e168);
    let _e171 = clip;
    let _e173 = clip;
    ndc = (_e171.xy / vec2(_e173.w));
    let _e178 = corner;
    let _e179 = size_px;
    let _e180 = pc;
    offset_ndc = (_e178 * (_e179 * _e180.viewport_inv.xy));
    let _e186 = ndc;
    let _e187 = offset_ndc;
    let _e188 = (_e186 + _e187);
    if kReverseZ {
        local = 0f;
    } else {
        local = 1f;
    }
    let _e192 = local;
    gl_Position = vec4<f32>(_e188.x, _e188.y, _e192, 1f);
    return;
}

@vertex 
fn main(@location(0) in_star: vec4<f32>, @builtin(vertex_index) gl_VertexIndex: u32) -> VertexOutput {
    in_star_1 = in_star;
    gl_VertexIndex_1 = gl_VertexIndex;
    main_1();
    gl_Position.y = -(gl_Position.y);
    let _e20 = v_alpha;
    let _e22 = v_uv;
    let _e24 = gl_Position;
    return VertexOutput(_e20, _e22, _e24);
}
