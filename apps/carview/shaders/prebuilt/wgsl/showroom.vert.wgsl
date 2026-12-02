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
    let _e128 = v_1;
    let _e130 = q_1;
    let _e132 = q_1;
    let _e134 = v_1;
    let _e136 = q_1;
    let _e138 = v_1;
    return (_e128 + (2f * cross(_e130.xyz, (cross(_e132.xyz, _e134) + (_e136.w * _e138)))));
}

fn main_1() {
    var p: vec3<f32>;
    var q_2: vec4<f32>;
    var n: vec3<f32>;
    var t: vec3<f32>;
    var b: vec3<f32>;
    var flags: u32;
    var local: mat4x4<f32>;
    var model_mat: mat4x4<f32>;
    var world: vec4<f32>;
    var m3_: mat3x3<f32>;
    var cf0_: vec3<f32>;
    var cf1_: vec3<f32>;
    var cf2_: vec3<f32>;
    var local_1: f32;
    var det_sign: f32;
    var normal_matrix: mat3x3<f32>;
    var wn: vec3<f32>;
    var wt: vec3<f32>;
    var wb: vec3<f32>;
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
    var local_4: mat4x4<f32>;

    let _e124 = in_position_1;
    p = _e124;
    let _e126 = in_frame_1;
    q_2 = normalize(_e126);
    let _e129 = q_2;
    let _e134 = rotate(_e129, vec3<f32>(1f, 0f, 0f));
    n = _e134;
    let _e136 = q_2;
    let _e141 = rotate(_e136, vec3<f32>(0f, 1f, 0f));
    t = _e141;
    let _e143 = q_2;
    let _e149 = rotate(_e143, vec3<f32>(0f, 0f, -1f));
    b = _e149;
    let _e151 = draw;
    flags = u32(round(_e151.params.y));
    let _e158 = gl_InstanceIndex_1;
    v_instance = u32(_e158);
    let _e160 = flags;
    if ((_e160 & kFlagInstanced) != 0u) {
        let _e164 = v_instance;
        let _e166 = global.car_instances[_e164];
        let _e168 = draw;
        local = (_e166.model * _e168.model);
    } else {
        let _e171 = draw;
        local = _e171.model;
    }
    let _e174 = local;
    model_mat = _e174;
    let _e176 = model_mat;
    let _e177 = p;
    world = (_e176 * vec4<f32>(_e177.x, _e177.y, _e177.z, 1f));
    let _e185 = model_mat;
    m3_ = mat3x3<f32>(_e185[0].xyz, _e185[1].xyz, _e185[2].xyz);
    let _e198 = m3_[1];
    let _e201 = m3_[2];
    cf0_ = cross(_e198, _e201);
    let _e206 = m3_[2];
    let _e209 = m3_[0];
    cf1_ = cross(_e206, _e209);
    let _e214 = m3_[0];
    let _e217 = m3_[1];
    cf2_ = cross(_e214, _e217);
    let _e222 = m3_[0];
    let _e223 = cf0_;
    if (dot(_e222, _e223) < 0f) {
        local_1 = -1f;
    } else {
        local_1 = 1f;
    }
    let _e231 = local_1;
    det_sign = _e231;
    let _e233 = cf0_;
    let _e234 = det_sign;
    let _e235 = (_e233 * _e234);
    let _e236 = cf1_;
    let _e237 = det_sign;
    let _e238 = (_e236 * _e237);
    let _e239 = cf2_;
    let _e240 = det_sign;
    let _e241 = (_e239 * _e240);
    normal_matrix = mat3x3<f32>(vec3<f32>(_e235.x, _e235.y, _e235.z), vec3<f32>(_e238.x, _e238.y, _e238.z), vec3<f32>(_e241.x, _e241.y, _e241.z));
    let _e256 = normal_matrix;
    let _e257 = n;
    wn = normalize((_e256 * _e257));
    let _e261 = m3_;
    let _e262 = t;
    wt = normalize((_e261 * _e262));
    let _e266 = m3_;
    let _e267 = b;
    wb = normalize((_e266 * _e267));
    let _e271 = draw;
    klass = u32(round(_e271.params.x));
    let _e277 = klass;
    let _e280 = klass;
    let _e284 = klass;
    let _e288 = klass;
    let _e292 = klass;
    crushable_class = (((((_e277 == 0u) || (_e280 == 1u)) || (_e284 == 3u)) || (_e288 == 9u)) || (_e292 == 10u));
    let _e297 = flags;
    is_inst = ((_e297 & kFlagInstanced) != 0u);
    let _e302 = frame;
    dmg_zones = _e302.damage_zones;
    let _e305 = is_inst;
    if _e305 {
        {
            let _e306 = v_instance;
            let _e308 = global.car_instances[_e306];
            pk = u32(round(max(_e308.pad.y, 0f)));
            let _e316 = pk;
            let _e320 = pk;
            let _e326 = pk;
            let _e332 = pk;
            dmg_zones = (vec4<f32>(f32((_e316 & 63u)), f32(((_e320 >> 6u) & 63u)), f32(((_e326 >> 12u) & 63u)), f32(((_e332 >> 18u) & 63u))) * 0.015873017f);
        }
    }
    let _e343 = crushable_class;
    let _e344 = dmg_zones;
    let _e346 = dmg_zones;
    let _e349 = dmg_zones;
    let _e352 = dmg_zones;
    if (_e343 && ((((_e344.x + _e346.y) + _e349.z) + _e352.w) > 0.001f)) {
        {
            let _e363 = p;
            let _e367 = dmg_zones;
            z_front = ((1f - smoothstep(-1.95f, -0.75f, _e363.z)) * _e367.x);
            let _e373 = p;
            let _e376 = dmg_zones;
            z_rear = (smoothstep(0.75f, 1.95f, _e373.z) * _e376.y);
            let _e385 = p;
            let _e389 = dmg_zones;
            x_left = ((1f - smoothstep(-0.95f, -0.55f, _e385.x)) * _e389.z);
            let _e395 = p;
            let _e398 = dmg_zones;
            x_right = (smoothstep(0.55f, 0.95f, _e395.x) * _e398.w);
            let _e402 = is_inst;
            let _e404 = frame;
            has_car_crush = (!(_e402) && ((u32((max(_e404.rim_tint_dirt.w, 0f) + 0.5f)) & 2u) != 0u));
            let _e418 = in_light_1;
            if (_e418.w > 0.003f) {
                let _e422 = in_light_1;
                local_3 = _e422.w;
            } else {
                let _e424 = has_car_crush;
                if _e424 {
                    local_2 = 0f;
                } else {
                    local_2 = 0.65f;
                }
                let _e428 = local_2;
                local_3 = _e428;
            }
            let _e430 = local_3;
            crush_w = _e430;
            let _e432 = z_front;
            let _e433 = z_rear;
            let _e435 = x_left;
            let _e436 = x_right;
            let _e442 = crush_w;
            dent = (clamp(max(max(_e432, _e433), max(_e435, _e436)), 0f, 1f) * _e442);
            let _e445 = dent;
            if (_e445 > 0.005f) {
                {
                    let _e450 = p;
                    let _e454 = p;
                    let _e459 = p;
                    crumple = (0.72f + (0.28f * sin((((_e450.x * 11.3f) + (_e454.z * 9.7f)) + (_e459.y * 13.1f)))));
                    let _e468 = wn;
                    let _e470 = dent;
                    let _e473 = crumple;
                    push_in = (-(_e468) * ((_e470 * 0.026f) * _e473));
                    let _e477 = world;
                    let _e479 = world;
                    let _e481 = push_in;
                    let _e482 = (_e479.xyz + _e481);
                    world.x = _e482.x;
                    world.y = _e482.y;
                    world.z = _e482.z;
                    let _e489 = p;
                    let _e493 = p;
                    let _e499 = p;
                    let _e503 = p;
                    let _e509 = p;
                    let _e513 = p;
                    ripple = vec3<f32>(sin(((_e489.z * 14f) + (_e493.y * 10f))), cos(((_e499.x * 13f) + (_e503.z * 11f))), sin(((_e509.x * 15f) - (_e513.y * 10f))));
                    let _e521 = wn;
                    let _e522 = ripple;
                    let _e523 = dent;
                    wn = normalize((_e521 + (_e522 * (_e523 * 0.14f))));
                }
            }
        }
    }
    let _e529 = world;
    v_position = _e529.xyz;
    let _e531 = wn;
    v_normal = _e531;
    let _e532 = wt;
    v_tangent = _e532;
    let _e533 = wb;
    v_bitangent = _e533;
    let _e534 = p;
    v_local_pos = _e534;
    let _e535 = model_mat;
    let _e546 = p;
    let _e548 = p;
    v_hub_radial = (mat3x3<f32>(_e535[0].xyz, _e535[1].xyz, _e535[2].xyz) * vec3<f32>(0f, _e546.y, _e548.z));
    let _e552 = draw;
    let _e555 = draw;
    let _e558 = in_uv0_1;
    let _e562 = draw;
    let _e565 = draw;
    let _e568 = in_uv0_1;
    v_uv0_ = vec2<f32>((_e552.uv0_.x + (_e555.uv0_.y * _e558.x)), (_e562.uv0_.z + (_e565.uv0_.w * _e568.y)));
    let _e573 = draw;
    let _e576 = draw;
    let _e579 = in_uv1_1;
    let _e583 = draw;
    let _e586 = draw;
    let _e589 = in_uv1_1;
    v_uv1_ = vec2<f32>((_e573.uv1_.x + (_e576.uv1_.y * _e579.x)), (_e583.uv1_.z + (_e586.uv1_.w * _e589.y)));
    let _e594 = in_light_1;
    v_occlusion = clamp(((_e594.x * 255f) / 100f), 0f, 1f);
    let _e604 = klass;
    if (_e604 == 2u) {
        let _e607 = frame;
        local_4 = _e607.transparent_view_projection;
    } else {
        let _e609 = frame;
        local_4 = _e609.view_projection;
    }
    let _e612 = local_4;
    let _e613 = world;
    gl_Position = (_e612 * _e613);
    return;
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
    let _e153 = v_position;
    let _e155 = v_normal;
    let _e157 = v_uv0_;
    let _e159 = v_uv1_;
    let _e161 = v_occlusion;
    let _e163 = v_instance;
    let _e165 = v_tangent;
    let _e167 = v_bitangent;
    let _e169 = v_local_pos;
    let _e171 = v_hub_radial;
    let _e173 = gl_Position;
    return VertexOutput(_e153, _e155, _e157, _e159, _e161, _e163, _e165, _e167, _e169, _e171, _e173);
}
