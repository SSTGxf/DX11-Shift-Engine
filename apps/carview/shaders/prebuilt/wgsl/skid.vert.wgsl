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
    world_fade: vec4<f32>,
    drive: vec4<f32>,
    sun_color: vec4<f32>,
    sky_color: vec4<f32>,
    ground_color: vec4<f32>,
    fog_color: vec4<f32>,
    fog_scatter: vec4<f32>,
    fog_params: vec4<f32>,
    car_light_top: vec4<f32>,
    car_light_bot: vec4<f32>,
    shadow_matrix_far: mat4x4<f32>,
    shadow_far_bias: vec4<f32>,
    env_basis_x: vec4<f32>,
    env_basis_y: vec4<f32>,
    env_basis_z: vec4<f32>,
}

struct SkidPush {
    model: mat4x4<f32>,
    sun_dir: vec4<f32>,
    up_dir: vec4<f32>,
}

struct VertexOutput {
    @location(0) v_world_pos: vec3<f32>,
    @location(1) v_normal: vec3<f32>,
    @location(2) v_uv: vec2<f32>,
    @location(3) v_color: vec4<f32>,
    @builtin(position) gl_Position: vec4<f32>,
}

@group(0) @binding(0) 
var<uniform> frame: Frame;
@group(2) @binding(0) 
var<uniform> push_c: SkidPush;
var<private> in_position_1: vec3<f32>;
var<private> in_normal_1: vec3<f32>;
var<private> in_uv_1: vec2<f32>;
var<private> in_color_1: vec4<f32>;
var<private> v_world_pos: vec3<f32>;
var<private> v_normal: vec3<f32>;
var<private> v_uv: vec2<f32>;
var<private> v_color: vec4<f32>;
var<private> gl_Position: vec4<f32>;

fn main_1() {
    var wp: vec4<f32>;

    let _e70 = push_c;
    let _e72 = in_position_1;
    wp = (_e70.model * vec4<f32>(_e72.x, _e72.y, _e72.z, 1f));
    let _e80 = wp;
    v_world_pos = _e80.xyz;
    let _e82 = push_c;
    let _e93 = in_normal_1;
    v_normal = normalize((mat3x3<f32>(_e82.model[0].xyz, _e82.model[1].xyz, _e82.model[2].xyz) * _e93));
    let _e96 = in_uv_1;
    v_uv = _e96;
    let _e97 = in_color_1;
    v_color = _e97;
    let _e99 = frame;
    let _e101 = wp;
    gl_Position = (_e99.view_projection * _e101);
    return;
}

@vertex 
fn main(@location(0) in_position: vec3<f32>, @location(1) in_normal: vec3<f32>, @location(2) in_uv: vec2<f32>, @location(3) in_color: vec4<f32>) -> VertexOutput {
    in_position_1 = in_position;
    in_normal_1 = in_normal;
    in_uv_1 = in_uv;
    in_color_1 = in_color;
    main_1();
    gl_Position.y = -(gl_Position.y);
    let _e87 = v_world_pos;
    let _e89 = v_normal;
    let _e91 = v_uv;
    let _e93 = v_color;
    let _e95 = gl_Position;
    return VertexOutput(_e87, _e89, _e91, _e93, _e95);
}
