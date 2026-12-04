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
    paint_two_tone: vec4<f32>,
    paint_finish: vec4<f32>,
    damage_dirt: vec4<f32>,
    damage_zones: vec4<f32>,
    car_sun_color: vec4<f32>,
    shadow_matrix_mid: mat4x4<f32>,
    shadow_mid_bias: vec4<f32>,
    phase_b_params: vec4<f32>,
    ambient_color: vec4<f32>,
    cockpit_mfd: vec4<f32>,
    cockpit_mfd_ext: vec4<f32>,
    damage_corners: vec4<f32>,
    paint_shader_a: vec4<f32>,
    paint_shader_b: vec4<f32>,
    paint_shader_c: vec4<f32>,
    paint_shader_d: vec4<f32>,
    region_two_tone: array<vec4<f32>, 3>,
    region_finish: array<vec4<f32>, 3>,
    rim_shader: vec4<f32>,
    rim_tint_dirt: vec4<f32>,
}

struct Draw {
    model: mat4x4<f32>,
    uv0_: vec4<f32>,
    uv1_: vec4<f32>,
    tint: vec4<f32>,
    params: vec4<f32>,
}

struct CarInstanceGpu {
    model: mat4x4<f32>,
    stripe: vec4<f32>,
    lamp_rgb: array<vec4<f32>, 30>,
    pad: vec4<f32>,
}

struct CarInstances {
    car_instances: array<CarInstanceGpu>,
}

struct VertexOutput {
    @location(0) v_position: vec3<f32>,
    @location(1) v_normal: vec3<f32>,
    @location(2) v_uv0_: vec2<f32>,
    @location(3) v_uv1_: vec2<f32>,
    @location(4) v_occlusion: f32,
    @location(5) @interpolate(flat) v_instance: u32,
    @location(6) v_tangent: vec3<f32>,
    @location(7) v_bitangent: vec3<f32>,
    @location(8) v_local_pos: vec3<f32>,
    @location(9) v_hub_radial: vec3<f32>,
    @builtin(position) gl_Position: vec4<f32>,
}

const kFlagInstanced: u32 = 8192u;

@id(10) override kCarVertMode: i32 = 0i;

var<private> in_position_1: vec3<f32>;
var<private> in_frame_1: vec4<f32>;
var<private> in_uv0_1: vec2<f32>;
var<private> in_uv1_1: vec2<f32>;
var<private> in_light_1: vec4<f32>;
@group(0) @binding(0) 
var<uniform> frame: Frame;
@group(2) @binding(0) 
var<uniform> draw: Draw;
@group(0) @binding(6) 
var<storage> global: CarInstances;
var<private> v_position: vec3<f32>;
var<private> v_normal: vec3<f32>;
var<private> v_uv0_: vec2<f32>;
var<private> v_uv1_: vec2<f32>;
var<private> v_occlusion: f32;
var<private> v_instance: u32;
var<private> v_tangent: vec3<f32>;
var<private> v_bitangent: vec3<f32>;
var<private> v_local_pos: vec3<f32>;
var<private> v_hub_radial: vec3<f32>;
var<private> gl_InstanceIndex_1: u32;
var<private> gl_Position: vec4<f32>;

fn rotate(q: vec4<f32>, v: vec3<f32>) -> vec3<f32> {
    var q_1: vec4<f32>;
    var v_1: vec3<f32>;

    q_1 = q;
    v_1 = v;
    let _e129 = v_1;
    let _e131 = q_1;
    let _e133 = q_1;
    let _e135 = v_1;
    let _e137 = q_1;
    let _e139 = v_1;
    return (_e129 + (2f * cross(_e131.xyz, (cross(_e133.xyz, _e135) + (_e137.w * _e139)))));
}

fn main_1() {
    var p: vec3<f32>;
    var flags: u32;
    var local: mat4x4<f32>;
    var model_mat: mat4x4<f32>;
    var world: vec4<f32>;
    var q_2: vec4<f32>;
    var n: vec3<f32>;
    var m3_: mat3x3<f32>;
    var cf0_: vec3<f32>;
    var cf1_: vec3<f32>;
    var cf2_: vec3<f32>;
    var local_1: f32;
    var det_sign: f32;
    var normal_matrix: mat3x3<f32>;
    var wn: vec3<f32>;
    var wt: vec3<f32> = vec3<f32>(1f, 0f, 0f);
    var wb: vec3<f32> = vec3<f32>(0f, 0f, 1f);
    var t: vec3<f32>;
    var b: vec3<f32>;
    var klass: u32;
    var crushable_class: bool;
    var is_inst: bool;
    var dmg_zones: vec4<f32>;
    var pk: u32;
    var z_front: f32;
    var z_rear: f32;
    var x_left: f32;
    var x_right: f32;
    var has_car_crush: bool;
    var local_2: f32;
    var local_3: f32;
    var crush_w: f32;
    var dent: f32;
    var crumple: f32;
    var push_in: vec3<f32>;
    var ripple: vec3<f32>;
    var local_4: vec3<f32>;
    var local_5: mat4x4<f32>;

    let _e125 = in_position_1;
    p = _e125;
    let _e127 = draw;
    flags = u32(round(_e127.params.y));
    let _e134 = gl_InstanceIndex_1;
    v_instance = u32(_e134);
    let _e136 = flags;
    if ((_e136 & kFlagInstanced) != 0u) {
        let _e140 = v_instance;
        let _e142 = global.car_instances[_e140];
        let _e144 = draw;
        local = (_e142.model * _e144.model);
    } else {
        let _e147 = draw;
        local = _e147.model;
    }
    let _e150 = local;
    model_mat = _e150;
    let _e152 = model_mat;
    let _e153 = p;
    world = (_e152 * vec4<f32>(_e153.x, _e153.y, _e153.z, 1f));
    if (kCarVertMode == 1i) {
        {
            v_position = vec3(0f);
            v_normal = vec3<f32>(0f, 1f, 0f);
            v_tangent = vec3<f32>(1f, 0f, 0f);
            v_bitangent = vec3<f32>(0f, 0f, 1f);
            v_local_pos = vec3(0f);
            v_hub_radial = vec3(0f);
            v_uv0_ = vec2(0f);
            v_uv1_ = vec2(0f);
            v_occlusion = 1f;
            let _e187 = frame;
            let _e189 = world;
            gl_Position = (_e187.view_projection * _e189);
            return;
        }
    } else {
        {
            let _e191 = in_frame_1;
            q_2 = normalize(_e191);
            let _e194 = q_2;
            let _e199 = rotate(_e194, vec3<f32>(1f, 0f, 0f));
            n = _e199;
            let _e201 = model_mat;
            m3_ = mat3x3<f32>(_e201[0].xyz, _e201[1].xyz, _e201[2].xyz);
            let _e214 = m3_[1];
            let _e217 = m3_[2];
            cf0_ = cross(_e214, _e217);
            let _e222 = m3_[2];
            let _e225 = m3_[0];
            cf1_ = cross(_e222, _e225);
            let _e230 = m3_[0];
            let _e233 = m3_[1];
            cf2_ = cross(_e230, _e233);
            let _e238 = m3_[0];
            let _e239 = cf0_;
            if (dot(_e238, _e239) < 0f) {
                local_1 = -1f;
            } else {
                local_1 = 1f;
            }
            let _e247 = local_1;
            det_sign = _e247;
            let _e249 = cf0_;
            let _e250 = det_sign;
            let _e251 = (_e249 * _e250);
            let _e252 = cf1_;
            let _e253 = det_sign;
            let _e254 = (_e252 * _e253);
            let _e255 = cf2_;
            let _e256 = det_sign;
            let _e257 = (_e255 * _e256);
            normal_matrix = mat3x3<f32>(vec3<f32>(_e251.x, _e251.y, _e251.z), vec3<f32>(_e254.x, _e254.y, _e254.z), vec3<f32>(_e257.x, _e257.y, _e257.z));
            let _e272 = normal_matrix;
            let _e273 = n;
            wn = normalize((_e272 * _e273));
            if (kCarVertMode != 2i) {
                {
                    let _e289 = q_2;
                    let _e294 = rotate(_e289, vec3<f32>(0f, 1f, 0f));
                    t = _e294;
                    let _e296 = q_2;
                    let _e302 = rotate(_e296, vec3<f32>(0f, 0f, -1f));
                    b = _e302;
                    let _e304 = m3_;
                    let _e305 = t;
                    wt = normalize((_e304 * _e305));
                    let _e308 = m3_;
                    let _e309 = b;
                    wb = normalize((_e308 * _e309));
                }
            }
            let _e312 = draw;
            klass = u32(round(_e312.params.x));
            let _e318 = klass;
            let _e321 = klass;
            let _e325 = klass;
            let _e329 = klass;
            let _e333 = klass;
            crushable_class = (((((_e318 == 0u) || (_e321 == 1u)) || (_e325 == 3u)) || (_e329 == 9u)) || (_e333 == 10u));
            let _e338 = flags;
            is_inst = ((_e338 & kFlagInstanced) != 0u);
            let _e343 = frame;
            dmg_zones = _e343.damage_zones;
            let _e346 = is_inst;
            if _e346 {
                {
                    let _e347 = v_instance;
                    let _e349 = global.car_instances[_e347];
                    pk = u32(round(max(_e349.pad.y, 0f)));
                    let _e357 = pk;
                    let _e361 = pk;
                    let _e367 = pk;
                    let _e373 = pk;
                    dmg_zones = (vec4<f32>(f32((_e357 & 63u)), f32(((_e361 >> 6u) & 63u)), f32(((_e367 >> 12u) & 63u)), f32(((_e373 >> 18u) & 63u))) * 0.015873017f);
                }
            }
            let _e384 = crushable_class;
            let _e385 = dmg_zones;
            let _e387 = dmg_zones;
            let _e390 = dmg_zones;
            let _e393 = dmg_zones;
            if (_e384 && ((((_e385.x + _e387.y) + _e390.z) + _e393.w) > 0.001f)) {
                {
                    let _e404 = p;
                    let _e408 = dmg_zones;
                    z_front = ((1f - smoothstep(-1.95f, -0.75f, _e404.z)) * _e408.x);
                    let _e414 = p;
                    let _e417 = dmg_zones;
                    z_rear = (smoothstep(0.75f, 1.95f, _e414.z) * _e417.y);
                    let _e426 = p;
                    let _e430 = dmg_zones;
                    x_left = ((1f - smoothstep(-0.95f, -0.55f, _e426.x)) * _e430.z);
                    let _e436 = p;
                    let _e439 = dmg_zones;
                    x_right = (smoothstep(0.55f, 0.95f, _e436.x) * _e439.w);
                    let _e443 = is_inst;
                    let _e445 = frame;
                    has_car_crush = (!(_e443) && ((u32((max(_e445.rim_tint_dirt.w, 0f) + 0.5f)) & 2u) != 0u));
                    let _e459 = in_light_1;
                    if (_e459.w > 0.003f) {
                        let _e463 = in_light_1;
                        local_3 = _e463.w;
                    } else {
                        let _e465 = has_car_crush;
                        if _e465 {
                            local_2 = 0f;
                        } else {
                            local_2 = 0.65f;
                        }
                        let _e469 = local_2;
                        local_3 = _e469;
                    }
                    let _e471 = local_3;
                    crush_w = _e471;
                    let _e473 = z_front;
                    let _e474 = z_rear;
                    let _e476 = x_left;
                    let _e477 = x_right;
                    let _e483 = crush_w;
                    dent = (clamp(max(max(_e473, _e474), max(_e476, _e477)), 0f, 1f) * _e483);
                    let _e486 = dent;
                    if (_e486 > 0.005f) {
                        {
                            let _e491 = p;
                            let _e495 = p;
                            let _e500 = p;
                            crumple = (0.72f + (0.28f * sin((((_e491.x * 11.3f) + (_e495.z * 9.7f)) + (_e500.y * 13.1f)))));
                            let _e509 = wn;
                            let _e511 = dent;
                            let _e514 = crumple;
                            push_in = (-(_e509) * ((_e511 * 0.026f) * _e514));
                            let _e518 = world;
                            let _e520 = world;
                            let _e522 = push_in;
                            let _e523 = (_e520.xyz + _e522);
                            world.x = _e523.x;
                            world.y = _e523.y;
                            world.z = _e523.z;
                            let _e530 = p;
                            let _e534 = p;
                            let _e540 = p;
                            let _e544 = p;
                            let _e550 = p;
                            let _e554 = p;
                            ripple = vec3<f32>(sin(((_e530.z * 14f) + (_e534.y * 10f))), cos(((_e540.x * 13f) + (_e544.z * 11f))), sin(((_e550.x * 15f) - (_e554.y * 10f))));
                            let _e562 = wn;
                            let _e563 = ripple;
                            let _e564 = dent;
                            wn = normalize((_e562 + (_e563 * (_e564 * 0.14f))));
                        }
                    }
                }
            }
            let _e570 = world;
            v_position = _e570.xyz;
            let _e572 = wn;
            v_normal = _e572;
            let _e573 = wt;
            v_tangent = _e573;
            let _e574 = wb;
            v_bitangent = _e574;
            let _e575 = p;
            v_local_pos = _e575;
            if (kCarVertMode == 2i) {
                local_4 = vec3(0f);
            } else {
                let _e580 = model_mat;
                let _e591 = p;
                let _e593 = p;
                local_4 = (mat3x3<f32>(_e580[0].xyz, _e580[1].xyz, _e580[2].xyz) * vec3<f32>(0f, _e591.y, _e593.z));
            }
            let _e598 = local_4;
            v_hub_radial = _e598;
            let _e599 = draw;
            let _e602 = draw;
            let _e605 = in_uv0_1;
            let _e609 = draw;
            let _e612 = draw;
            let _e615 = in_uv0_1;
            v_uv0_ = vec2<f32>((_e599.uv0_.x + (_e602.uv0_.y * _e605.x)), (_e609.uv0_.z + (_e612.uv0_.w * _e615.y)));
            let _e620 = draw;
            let _e623 = draw;
            let _e626 = in_uv1_1;
            let _e630 = draw;
            let _e633 = draw;
            let _e636 = in_uv1_1;
            v_uv1_ = vec2<f32>((_e620.uv1_.x + (_e623.uv1_.y * _e626.x)), (_e630.uv1_.z + (_e633.uv1_.w * _e636.y)));
            let _e641 = in_light_1;
            v_occlusion = clamp(((_e641.x * 255f) / 100f), 0f, 1f);
            let _e650 = klass;
            if (_e650 == 2u) {
                let _e653 = frame;
                local_5 = _e653.transparent_view_projection;
            } else {
                let _e655 = frame;
                local_5 = _e655.view_projection;
            }
            let _e658 = local_5;
            let _e659 = world;
            gl_Position = (_e658 * _e659);
            return;
        }
    }
}

@vertex 
fn main(@location(0) in_position: vec3<f32>, @location(1) in_frame: vec4<f32>, @location(2) in_uv0_: vec2<f32>, @location(3) in_uv1_: vec2<f32>, @location(4) in_light: vec4<f32>, @builtin(instance_index) gl_InstanceIndex: u32) -> VertexOutput {
    in_position_1 = in_position;
    in_frame_1 = in_frame;
    in_uv0_1 = in_uv0_;
    in_uv1_1 = in_uv1_;
    in_light_1 = in_light;
    gl_InstanceIndex_1 = gl_InstanceIndex;
    main_1();
    gl_Position.y = -(gl_Position.y);
    let _e155 = v_position;
    let _e157 = v_normal;
    let _e159 = v_uv0_;
    let _e161 = v_uv1_;
    let _e163 = v_occlusion;
    let _e165 = v_instance;
    let _e167 = v_tangent;
    let _e169 = v_bitangent;
    let _e171 = v_local_pos;
    let _e173 = v_hub_radial;
    let _e175 = gl_Position;
    return VertexOutput(_e155, _e157, _e159, _e161, _e163, _e165, _e167, _e169, _e171, _e173, _e175);
}
