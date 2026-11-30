struct Frame {
    view_projection: mat4x4<f32>,
    eye: vec4<f32>,
    key_light: vec4<f32>,
    fill_light: vec4<f32>,
    options: vec4<f32>,
    tint_light: vec4<f32>,
    reflect_tint: vec4<f32>,
    transparent_view_projection: mat4x4<f32>,
    stripe: vec4<f32>,
    shadow_matrix: mat4x4<f32>,
    shadow: vec4<f32>,
    shadow_bias: vec4<f32>,
}

struct VertexOutput {
    @location(0) v_uv: vec2<f32>,
    @location(1) v_color: vec4<f32>,
    @location(2) @interpolate(flat) v_tex: i32,
    @location(3) @interpolate(flat) v_world_corona: f32,
    @builtin(position) gl_Position: vec4<f32>,
}

@group(0) @binding(0) 
var<uniform> frame: Frame;
var<private> in_pos_radius_1: vec4<f32>;
var<private> in_dir_inner_1: vec4<f32>;
var<private> in_color_outer_1: vec4<f32>;
var<private> in_extra_1: vec4<f32>;
var<private> v_uv: vec2<f32>;
var<private> v_color: vec4<f32>;
var<private> v_tex: i32;
var<private> v_world_corona: f32;
var<private> gl_VertexIndex_1: u32;
var<private> gl_Position: vec4<f32>;

fn main_1() {
    var corners: array<vec2<f32>, 6> = array<vec2<f32>, 6>(vec2<f32>(-1f, -1f), vec2<f32>(1f, -1f), vec2<f32>(1f, 1f), vec2<f32>(-1f, -1f), vec2<f32>(1f, 1f), vec2<f32>(-1f, 1f));
    var c: vec2<f32>;
    var pos: vec3<f32>;
    var radius: f32;
    var to_eye: vec3<f32>;
    var dist: f32;
    var view_dir: vec3<f32>;
    var cone: f32 = 1f;
    var dir_len2_: f32;
    var is_world_glow: bool;
    var local: f32;
    var lamp_dir: vec3<f32>;
    var cos_ang: f32;
    var max_d: f32;
    var dist_fade: f32;
    var cockpit_clip: f32;
    var local_1: f32;
    var cockpit_fade: f32;
    var alpha: f32;
    var center: vec3<f32>;
    var local_2: vec3<f32>;
    var up_ref: vec3<f32>;
    var right: vec3<f32>;
    var up: vec3<f32>;
    var local_3: f32;
    var dist_boost: f32;
    var r_eff: f32;
    var world_p: vec3<f32>;

    let _e60 = gl_VertexIndex_1;
    let _e65 = corners[(_e60 % 6u)];
    c = _e65;
    let _e67 = c;
    v_uv = ((_e67 * 0.5f) + vec2(0.5f));
    let _e73 = in_extra_1;
    v_tex = clamp(i32((_e73.x + 0.5f)), 0i, 6i);
    v_world_corona = 0f;
    let _e82 = in_pos_radius_1;
    pos = _e82.xyz;
    let _e85 = in_pos_radius_1;
    radius = _e85.w;
    let _e88 = frame;
    let _e91 = pos;
    to_eye = (_e88.eye.xyz - _e91);
    let _e94 = to_eye;
    dist = length(_e94);
    let _e97 = dist;
    let _e100 = radius;
    let _e104 = in_extra_1;
    if (((_e97 < 0.05f) || (_e100 <= 0.001f)) || (_e104.w <= 0.001f)) {
        {
            gl_Position = vec4<f32>(2f, 2f, 2f, 1f);
            v_color = vec4(0f);
            return;
        }
    }
    let _e117 = to_eye;
    let _e118 = dist;
    view_dir = (_e117 / vec3(_e118));
    let _e124 = in_dir_inner_1;
    let _e126 = in_dir_inner_1;
    dir_len2_ = dot(_e124.xyz, _e126.xyz);
    let _e130 = dir_len2_;
    is_world_glow = (_e130 <= 0.01f);
    let _e134 = is_world_glow;
    if _e134 {
        local = 1f;
    } else {
        local = 0f;
    }
    let _e138 = local;
    v_world_corona = _e138;
    let _e139 = is_world_glow;
    if !(_e139) {
        {
            let _e141 = in_dir_inner_1;
            let _e143 = dir_len2_;
            lamp_dir = (_e141.xyz * inverseSqrt(_e143));
            let _e147 = view_dir;
            let _e148 = lamp_dir;
            cos_ang = dot(_e147, _e148);
            let _e151 = in_color_outer_1;
            let _e153 = in_dir_inner_1;
            let _e155 = cos_ang;
            cone = smoothstep(_e151.w, _e153.w, _e155);
        }
    }
    let _e157 = in_extra_1;
    max_d = max(_e157.z, 10f);
    let _e163 = max_d;
    let _e166 = max_d;
    let _e167 = dist;
    dist_fade = (1f - smoothstep((_e163 * 0.65f), _e166, _e167));
    let _e171 = frame;
    cockpit_clip = _e171.shadow_bias.y;
    let _e175 = cockpit_clip;
    if (_e175 > 0.05f) {
        let _e178 = cockpit_clip;
        let _e181 = cockpit_clip;
        let _e182 = dist;
        local_1 = smoothstep((_e178 * 0.65f), _e181, _e182);
    } else {
        local_1 = 1f;
    }
    let _e186 = local_1;
    cockpit_fade = _e186;
    let _e188 = cone;
    let _e189 = dist_fade;
    let _e191 = cockpit_fade;
    let _e193 = in_extra_1;
    alpha = (((_e188 * _e189) * _e191) * _e193.w);
    let _e197 = alpha;
    if (_e197 <= 0.002f) {
        {
            gl_Position = vec4<f32>(2f, 2f, 2f, 1f);
            v_color = vec4(0f);
            return;
        }
    }
    let _e207 = pos;
    let _e208 = view_dir;
    let _e209 = in_extra_1;
    let _e211 = dist;
    center = (_e207 + (_e208 * min(_e209.y, (_e211 * 0.4f))));
    let _e218 = view_dir;
    if (abs(_e218.y) < 0.98f) {
        local_2 = vec3<f32>(0f, 1f, 0f);
    } else {
        local_2 = vec3<f32>(1f, 0f, 0f);
    }
    let _e232 = local_2;
    up_ref = _e232;
    let _e234 = up_ref;
    let _e235 = view_dir;
    right = normalize(cross(_e234, _e235));
    let _e239 = view_dir;
    let _e240 = right;
    up = cross(_e239, _e240);
    let _e243 = is_world_glow;
    if _e243 {
        let _e245 = dist;
        local_3 = (1f + clamp((_e245 * 0.001f), 0f, 0.35f));
    } else {
        let _e253 = dist;
        local_3 = (1f + clamp((_e253 * 0.003f), 0f, 1.2f));
    }
    let _e261 = local_3;
    dist_boost = _e261;
    let _e263 = radius;
    let _e264 = dist_boost;
    r_eff = (_e263 * _e264);
    let _e267 = center;
    let _e268 = right;
    let _e269 = c;
    let _e272 = up;
    let _e273 = c;
    let _e277 = r_eff;
    world_p = (_e267 + (((_e268 * _e269.x) + (_e272 * _e273.y)) * _e277));
    let _e281 = in_color_outer_1;
    let _e282 = _e281.xyz;
    let _e283 = alpha;
    v_color = vec4<f32>(_e282.x, _e282.y, _e282.z, _e283);
    let _e288 = frame;
    let _e290 = world_p;
    gl_Position = (_e288.view_projection * vec4<f32>(_e290.x, _e290.y, _e290.z, 1f));
    return;
}

@vertex 
fn main(@location(0) in_pos_radius: vec4<f32>, @location(1) in_dir_inner: vec4<f32>, @location(2) in_color_outer: vec4<f32>, @location(3) in_extra: vec4<f32>, @builtin(vertex_index) gl_VertexIndex: u32) -> VertexOutput {
    in_pos_radius_1 = in_pos_radius;
    in_dir_inner_1 = in_dir_inner;
    in_color_outer_1 = in_color_outer;
    in_extra_1 = in_extra;
    gl_VertexIndex_1 = gl_VertexIndex;
    main_1();
    gl_Position.y = -(gl_Position.y);
    let _e52 = v_uv;
    let _e54 = v_color;
    let _e56 = v_tex;
    let _e58 = v_world_corona;
    let _e60 = gl_Position;
    return VertexOutput(_e52, _e54, _e56, _e58, _e60);
}
