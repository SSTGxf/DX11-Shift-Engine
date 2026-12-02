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
}

struct Draw {
    model: mat4x4<f32>,
    sun: vec4<f32>,
    up: vec4<f32>,
    tint: vec4<f32>,
    params: vec4<f32>,
}

struct VertexOutput {
    @location(0) v_position: vec3<f32>,
    @location(1) v_normal: vec3<f32>,
    @location(2) v_uv0_: vec2<f32>,
    @location(3) v_uv1_: vec2<f32>,
    @location(4) v_colour: vec4<f32>,
    @location(5) @interpolate(flat) v_fade: vec2<f32>,
    @location(7) v_uv2_: vec2<f32>,
    @location(8) @interpolate(flat) v_emissive_thresh: f32,
    @builtin(position) gl_Position: vec4<f32>,
}

const kFlagSky: u32 = 2u;
const kFlagBillboard: u32 = 32u;
const kFlagLodNear: u32 = 128u;
const kFlagLodFar: u32 = 256u;
const kFlagLodOne: u32 = 512u;
const kFlagWater: u32 = 32768u;
const kFlagVertexLit: u32 = 65536u;
const kFlagAnimFlag: u32 = 131072u;
const kFlagGrass: u32 = 262144u;
const kFarPush: f32 = 0.03f;

@id(1) override kReverseZ: bool = false;

var<private> in_position_1: vec3<f32>;
var<private> in_normal_1: vec4<f32>;
var<private> in_uv0_1: vec2<f32>;
var<private> in_uv1_1: vec2<f32>;
var<private> in_colour_1: vec4<f32>;
var<private> in_centre_1: vec4<i32>;
var<private> in_uv2_1: vec2<f32>;
@group(0) @binding(0) 
var<uniform> frame: Frame;
@group(2) @binding(0) 
var<uniform> draw: Draw;
var<private> v_position: vec3<f32>;
var<private> v_normal: vec3<f32>;
var<private> v_uv0_: vec2<f32>;
var<private> v_uv1_: vec2<f32>;
var<private> v_colour: vec4<f32>;
var<private> v_fade: vec2<f32>;
var<private> v_uv2_: vec2<f32>;
var<private> v_emissive_thresh: f32;
var<private> gl_Position: vec4<f32>;

fn dynamic_wind_xz(t_sec: f32, wind_spd: f32) -> vec2<f32> {
    var t_sec_1: f32;
    var wind_spd_1: f32;
    var ubo_dir: vec2<f32>;
    var local: f32;
    var base_ang: f32;
    var ang: f32;

    t_sec_1 = t_sec;
    wind_spd_1 = wind_spd;
    let _e104 = frame;
    let _e107 = frame;
    ubo_dir = vec2<f32>(_e104.env_basis_y.w, _e107.env_basis_z.w);
    let _e112 = ubo_dir;
    let _e113 = ubo_dir;
    if (dot(_e112, _e113) > 0.0001f) {
        let _e117 = ubo_dir;
        let _e119 = ubo_dir;
        local = atan2(_e117.y, _e119.x);
    } else {
        local = 0.6435f;
    }
    let _e124 = local;
    base_ang = _e124;
    let _e126 = base_ang;
    let _e128 = t_sec_1;
    let _e131 = wind_spd_1;
    let _e139 = t_sec_1;
    ang = ((_e126 + (0.14f * sin(((_e128 * 0.075f) * max(_e131, 0.4f))))) + (0.06f * cos((_e139 * 0.19f))));
    let _e146 = ang;
    let _e148 = ang;
    return vec2<f32>(cos(_e146), sin(_e148));
}

fn resolve_wind_params(wspd: ptr<function, f32>, wamp: ptr<function, f32>) {
    (*wspd) = 1.45f;
    (*wamp) = 0.2f;
    return;
}

fn main_1() {
    var in_pos: vec3<f32>;
    var flags: u32;
    var prop_id: vec3<f32>;
    var centre: vec3<f32>;
    var d: f32;
    var s: f32;
    var e: f32;
    var local_1: bool;
    var hidden: bool;
    var dir: vec3<f32>;
    var local_2: f32;
    var world: vec4<f32>;
    var normal_matrix: mat3x3<f32>;
    var u: vec3<f32>;
    var to_eye: vec3<f32>;
    var eye_dist: f32;
    var is_distant_proxy: bool;
    var local_3: f32;
    var near_start: f32;
    var local_4: f32;
    var near_end: f32;
    var s_1: f32;
    var far_end: f32;
    var far_start: f32;
    var e_1: f32;
    var r: vec3<f32>;
    var len: f32;
    var local_5: vec3<f32>;
    var bb_sway: vec3<f32> = vec3(0f);
    var t_bb: f32;
    var wspd_raw: f32;
    var wamp_raw: f32;
    var wspd_bb: f32;
    var wamp_bb: f32;
    var w_xz: vec2<f32>;
    var wind_world: vec3<f32>;
    var wlen: f32;
    var local_6: vec3<f32>;
    var wind_dir: vec3<f32>;
    var wind_side: vec3<f32>;
    var phase: f32;
    var gust: f32;
    var cross_gust: f32;
    var amp: f32;
    var local_7: vec3<f32>;
    var blend_v: u32;
    var t: f32;
    var wspd_raw_1: f32;
    var wamp_raw_1: f32;
    var wspd_1: f32;
    var wamp_1: f32;
    var w_xz_1: vec2<f32>;
    var pin: f32;
    var phase_1: f32;
    var wave: f32;
    var horiz_n: vec3<f32>;
    var fallback_dir: vec3<f32>;
    var local_8: vec3<f32>;
    var wave_dir: vec3<f32>;
    var t_1: f32;
    var wspd_raw_2: f32;
    var wamp_raw_2: f32;
    var wspd_2: f32;
    var wamp_2: f32;
    var w_xz_2: vec2<f32>;
    var w_perp: vec2<f32>;
    var tip: f32;
    var phase_2: f32;
    var gust_1: f32;
    var cross_sway: f32;
    var amp_1: f32;
    var wind_main: vec3<f32>;
    var wind_cross: vec3<f32>;
    var rel_y: f32;
    var wspd_raw_3: f32;
    var wamp_raw_3: f32;
    var wamp_3: f32;
    var t_2: f32;
    var wspd_3: f32;
    var w_xz_3: vec2<f32>;
    var w_perp_1: vec2<f32>;
    var height_w: f32;
    var prop_base: vec3<f32>;
    var trunk_phase: f32;
    var leaf_phase: f32;
    var main_sway: f32;
    var leaf_flutter: f32;
    var wind_main_1: vec3<f32>;
    var wind_cross_1: vec3<f32>;
    var local_9: vec2<f32>;
    var placed: vec4<f32>;
    var ray: vec3<f32>;
    var dist: f32;
    var local_10: f32;
    var far_push: f32;
    var local_11: f32;
    var min_dist: f32;
    var scale: f32;

    let _e108 = in_position_1;
    in_pos = _e108;
    let _e110 = draw;
    flags = u32(round(_e110.params.y));
    v_fade = vec2(0f);
    let _e118 = flags;
    if ((_e118 & 8388608u) != 0u) {
        {
            let _e124 = in_centre_1;
            let _e128 = in_centre_1;
            let _e133 = in_centre_1;
            if (((_e124.x != 0i) || (_e128.y != 0i)) || (_e133.z != 0i)) {
                {
                    let _e138 = in_pos;
                    let _e139 = in_centre_1;
                    prop_id = floor((((_e138 + (vec3<f32>(_e139.xyz) * 0.1f)) * 0.5f) + vec3(0.5f)));
                }
            } else {
                {
                    let _e151 = in_pos;
                    let _e159 = in_pos;
                    prop_id = vec3<f32>(floor(((_e151.x * 0.0625f) + 0.5f)), 0f, floor(((_e159.z * 0.0625f) + 0.5f)));
                }
            }
            let _e169 = prop_id;
            v_emissive_thresh = (0.06f + (0.88f * fract((sin(dot(_e169, vec3<f32>(12.9898f, 78.233f, 37.719f))) * 43758.547f))));
        }
    } else {
        {
            v_emissive_thresh = 0.06f;
        }
    }
    let _e182 = flags;
    let _e191 = flags;
    let _e196 = frame;
    if ((((_e182 & 896u) != 0u) && ((_e191 & kFlagBillboard) == 0u)) && (_e196.world_fade.y > 0f)) {
        {
            let _e202 = draw;
            let _e204 = in_pos;
            let _e212 = draw;
            let _e223 = in_centre_1;
            centre = ((_e202.model * vec4<f32>(_e204.x, _e204.y, _e204.z, 1f)).xyz + (mat3x3<f32>(_e212.model[0].xyz, _e212.model[1].xyz, _e212.model[2].xyz) * (vec3<f32>(_e223.xyz) * 0.1f)));
            let _e231 = centre;
            let _e232 = frame;
            d = length((_e231 - _e232.eye.xyz));
            let _e238 = frame;
            let _e241 = frame;
            let _e244 = frame;
            let _e248 = d;
            s = smoothstep(_e238.world_fade.x, (_e241.world_fade.x + _e244.world_fade.y), _e248);
            let _e251 = frame;
            let _e254 = frame;
            let _e257 = d;
            e = smoothstep(_e251.world_fade.z, _e254.world_fade.w, _e257);
            let _e260 = s;
            let _e261 = e;
            v_fade = vec2<f32>(_e260, _e261);
            let _e263 = flags;
            if ((_e263 & kFlagLodNear) != 0u) {
                let _e267 = s;
                local_1 = (_e267 >= 1f);
            } else {
                let _e270 = e;
                let _e273 = flags;
                let _e277 = s;
                local_1 = ((_e270 >= 1f) || (((_e273 & kFlagLodFar) != 0u) && (_e277 <= 0f)));
            }
            let _e283 = local_1;
            hidden = _e283;
            let _e285 = hidden;
            if _e285 {
                {
                    gl_Position = vec4<f32>(2f, 2f, 2f, 1f);
                    v_position = vec3(0f);
                    v_normal = vec3(0f);
                    v_uv0_ = vec2(0f);
                    v_uv1_ = vec2(0f);
                    v_uv2_ = vec2(0f);
                    v_colour = vec4(0f);
                    return;
                }
            }
        }
    }
    let _e304 = flags;
    if ((_e304 & kFlagSky) != 0u) {
        {
            let _e308 = draw;
            let _e319 = in_position_1;
            dir = (mat3x3<f32>(_e308.model[0].xyz, _e308.model[1].xyz, _e308.model[2].xyz) * _e319);
            let _e322 = dir;
            v_position = _e322;
            v_normal = vec3(0f);
            v_uv0_ = vec2(0f);
            v_uv1_ = vec2(0f);
            v_uv2_ = vec2(0f);
            v_colour = vec4(1f);
            let _e333 = frame;
            let _e335 = frame;
            let _e338 = dir;
            let _e339 = (_e335.eye.xyz + _e338);
            gl_Position = (_e333.view_projection * vec4<f32>(_e339.x, _e339.y, _e339.z, 1f));
            if kReverseZ {
                local_2 = 0f;
            } else {
                let _e348 = gl_Position;
                local_2 = (_e348.w * 0.9999999f);
            }
            let _e353 = local_2;
            gl_Position.z = _e353;
            return;
        }
    }
    let _e354 = flags;
    let _e358 = draw;
    let _e364 = in_colour_1;
    let _e369 = in_colour_1;
    let _e374 = frame;
    if ((((((_e354 & kFlagVertexLit) != 0u) && (_e358.params.w > 0.75f)) && (_e364.w > 0.01f)) && (_e369.w < 0.22f)) && (_e374.sky_color.w < 0.08f)) {
        {
            gl_Position = vec4<f32>(2f, 2f, 2f, 1f);
            v_position = vec3(0f);
            v_normal = vec3(0f);
            v_uv0_ = vec2(0f);
            v_uv1_ = vec2(0f);
            v_uv2_ = vec2(0f);
            v_colour = vec4(0f);
            return;
        }
    }
    let _e397 = draw;
    let _e399 = in_pos;
    world = (_e397.model * vec4<f32>(_e399.x, _e399.y, _e399.z, 1f));
    let _e407 = draw;
    normal_matrix = mat3x3<f32>(_e407.model[0].xyz, _e407.model[1].xyz, _e407.model[2].xyz);
    let _e419 = flags;
    if ((_e419 & kFlagBillboard) != 0u) {
        {
            let _e423 = normal_matrix;
            let _e424 = in_normal_1;
            u = normalize((_e423 * _e424.xyz));
            let _e429 = frame;
            let _e432 = world;
            to_eye = (_e429.eye.xyz - _e432.xyz);
            let _e436 = to_eye;
            eye_dist = length(_e436);
            v_fade = vec2<f32>(1f, 0f);
            let _e442 = frame;
            if (_e442.world_fade.y > 0f) {
                {
                    let _e447 = flags;
                    is_distant_proxy = ((_e447 & kFlagLodFar) != 0u);
                    let _e452 = is_distant_proxy;
                    if _e452 {
                        let _e453 = frame;
                        local_3 = _e453.world_fade.z;
                    } else {
                        local_3 = 8f;
                    }
                    let _e458 = local_3;
                    near_start = _e458;
                    let _e460 = is_distant_proxy;
                    if _e460 {
                        let _e461 = frame;
                        let _e464 = frame;
                        local_4 = max(_e461.world_fade.w, (_e464.world_fade.z + 1f));
                    } else {
                        let _e470 = near_start;
                        let _e471 = frame;
                        local_4 = (_e470 + min(max(_e471.world_fade.y, 12f), 18f));
                    }
                    let _e480 = local_4;
                    near_end = _e480;
                    let _e482 = near_start;
                    let _e483 = near_end;
                    let _e484 = eye_dist;
                    s_1 = smoothstep(_e482, _e483, _e484);
                    let _e487 = frame;
                    far_end = clamp((_e487.world_fade.w * 3.1f), 820f, 2400f);
                    let _e496 = far_end;
                    let _e497 = frame;
                    far_start = (_e496 - max((_e497.world_fade.y * 8f), 180f));
                    let _e506 = far_start;
                    let _e507 = far_end;
                    let _e508 = eye_dist;
                    e_1 = smoothstep(_e506, _e507, _e508);
                    let _e511 = s_1;
                    let _e512 = e_1;
                    v_fade = vec2<f32>(_e511, _e512);
                    let _e514 = s_1;
                    let _e517 = e_1;
                    if ((_e514 <= 0.001f) || (_e517 >= 0.999f)) {
                        {
                            gl_Position = vec4<f32>(2f, 2f, 2f, 1f);
                            v_position = vec3(0f);
                            v_normal = vec3(0f);
                            v_uv0_ = vec2(0f);
                            v_uv1_ = vec2(0f);
                            v_uv2_ = vec2(0f);
                            v_colour = vec4(0f);
                            return;
                        }
                    }
                }
            }
            let _e538 = u;
            let _e539 = to_eye;
            r = cross(_e538, _e539);
            let _e542 = r;
            len = length(_e542);
            let _e545 = len;
            if (_e545 > 0.0001f) {
                let _e548 = r;
                let _e549 = len;
                local_5 = (_e548 / vec3(_e549));
            } else {
                local_5 = vec3<f32>(1f, 0f, 0f);
            }
            let _e557 = local_5;
            r = _e557;
            let _e561 = frame;
            t_bb = _e561.env_basis_x.w;
            resolve_wind_params((&wspd_raw), (&wamp_raw));
            let _e571 = wspd_raw;
            wspd_bb = max(_e571, 0.4f);
            let _e575 = wamp_raw;
            wamp_bb = clamp(_e575, 0f, 0.85f);
            let _e580 = in_uv1_1;
            let _e584 = wamp_bb;
            if ((_e580.y > 0.01f) && (_e584 > 0.001f)) {
                {
                    let _e588 = t_bb;
                    let _e589 = wspd_bb;
                    let _e590 = dynamic_wind_xz(_e588, _e589);
                    w_xz = _e590;
                    let _e592 = frame;
                    let _e595 = w_xz;
                    let _e598 = frame;
                    let _e601 = w_xz;
                    wind_world = ((_e592.env_basis_x.xyz * _e595.x) + (_e598.env_basis_z.xyz * _e601.y));
                    let _e606 = wind_world;
                    let _e607 = u;
                    let _e608 = wind_world;
                    let _e609 = u;
                    wind_world = (_e606 - (_e607 * dot(_e608, _e609)));
                    let _e613 = wind_world;
                    wlen = length(_e613);
                    let _e616 = wlen;
                    if (_e616 > 0.0001f) {
                        let _e619 = wind_world;
                        let _e620 = wlen;
                        local_6 = (_e619 / vec3(_e620));
                    } else {
                        let _e623 = r;
                        local_6 = _e623;
                    }
                    let _e625 = local_6;
                    wind_dir = _e625;
                    let _e627 = u;
                    let _e628 = wind_dir;
                    wind_side = cross(_e627, _e628);
                    let _e631 = in_pos;
                    let _e633 = w_xz;
                    let _e637 = t_bb;
                    let _e638 = wspd_bb;
                    phase = (dot(_e631.xz, (_e633 * 0.2f)) - ((_e637 * _e638) * 1.15f));
                    let _e644 = phase;
                    let _e647 = phase;
                    gust = (sin(_e644) + (0.35f * sin(((_e647 * 2.3f) + 1.1f))));
                    let _e656 = phase;
                    cross_gust = (sin(((_e656 * 1.47f) + 2.4f)) * 0.22f);
                    let _e665 = wamp_bb;
                    let _e666 = in_uv1_1;
                    amp = (_e665 * min((_e666.y * 0.045f), 0.4f));
                    let _e674 = wind_dir;
                    let _e675 = gust;
                    let _e677 = wind_side;
                    let _e678 = cross_gust;
                    let _e681 = amp;
                    bb_sway = (((_e674 * _e675) + (_e677 * _e678)) * _e681);
                }
            }
            let _e683 = world;
            let _e685 = world;
            let _e687 = r;
            let _e688 = in_uv1_1;
            let _e691 = u;
            let _e692 = in_uv1_1;
            let _e696 = bb_sway;
            let _e698 = (_e685.xyz + (((_e687 * _e688.x) + (_e691 * _e692.y)) + _e696));
            world.x = _e698.x;
            world.y = _e698.y;
            world.z = _e698.z;
            let _e705 = world;
            v_position = _e705.xyz;
            let _e707 = u;
            let _e710 = to_eye;
            v_normal = normalize(((_e707 * 0.65f) + (normalize((_e710 + vec3<f32>(0f, 0.001f, 0f))) * 0.35f)));
            let _e721 = in_uv0_1;
            v_uv0_ = _e721;
            let _e722 = in_uv1_1;
            v_uv1_ = _e722;
            v_uv2_ = vec2(0f);
            let _e725 = in_colour_1;
            v_colour = _e725;
            let _e726 = frame;
            let _e728 = world;
            gl_Position = (_e726.view_projection * _e728);
            return;
        }
    }
    let _e730 = world;
    v_position = _e730.xyz;
    let _e732 = in_normal_1;
    let _e734 = in_normal_1;
    if (dot(_e732.xyz, _e734.xyz) > 0.01f) {
        let _e739 = normal_matrix;
        let _e740 = in_normal_1;
        local_7 = (_e739 * _e740.xyz);
    } else {
        local_7 = vec3(0f);
    }
    let _e746 = local_7;
    v_normal = _e746;
    let _e747 = draw;
    blend_v = u32((_e747.params.x + 0.5f));
    let _e754 = flags;
    if ((_e754 & kFlagAnimFlag) != 0u) {
        {
            let _e758 = frame;
            t = _e758.env_basis_x.w;
            resolve_wind_params((&wspd_raw_1), (&wamp_raw_1));
            let _e768 = wspd_raw_1;
            wspd_1 = clamp(max(_e768, 0.8f), 0.8f, 2.2f);
            let _e775 = wamp_raw_1;
            wamp_1 = clamp(_e775, 0.05f, 0.45f);
            let _e780 = t;
            let _e781 = wspd_1;
            let _e782 = dynamic_wind_xz(_e780, _e781);
            w_xz_1 = _e782;
            let _e784 = in_uv0_1;
            let _e791 = in_colour_1;
            let _e793 = in_uv0_1;
            pin = (clamp(_e784.x, 0f, 1f) * smoothstep(0f, 0.25f, max(_e791.w, _e793.x)));
            let _e799 = in_pos;
            let _e801 = w_xz_1;
            let _e806 = w_xz_1;
            phase_1 = dot(_e799.xyz, vec3<f32>((_e801.x * 1.35f), 0.65f, (_e806.y * 1.35f)));
            let _e813 = t;
            let _e815 = wspd_1;
            let _e820 = phase_1;
            let _e824 = t;
            let _e827 = phase_1;
            wave = (sin(((_e813 * (2.6f + (_e815 * 1.4f))) - _e820)) + (0.25f * sin(((_e824 * 5.4f) - (_e827 * 1.6f)))));
            let _e835 = v_normal;
            let _e838 = v_normal;
            horiz_n = vec3<f32>(_e835.x, 0f, _e838.z);
            let _e842 = frame;
            let _e845 = w_xz_1;
            let _e848 = frame;
            let _e851 = w_xz_1;
            fallback_dir = normalize(((_e842.env_basis_x.xyz * _e845.x) + (_e848.env_basis_z.xyz * _e851.y)));
            let _e857 = horiz_n;
            if (length(_e857) > 0.15f) {
                let _e861 = horiz_n;
                local_8 = normalize(_e861);
            } else {
                let _e863 = fallback_dir;
                local_8 = _e863;
            }
            let _e865 = local_8;
            wave_dir = _e865;
            let _e867 = world;
            let _e869 = world;
            let _e871 = wave_dir;
            let _e872 = wave;
            let _e873 = pin;
            let _e876 = wamp_1;
            let _e882 = (_e869.xyz + (_e871 * ((_e872 * _e873) * (0.04f + (_e876 * 0.12f)))));
            world.x = _e882.x;
            world.y = _e882.y;
            world.z = _e882.z;
            let _e889 = world;
            v_position = _e889.xyz;
        }
    } else {
        let _e891 = flags;
        if ((_e891 & kFlagGrass) != 0u) {
            {
                let _e895 = frame;
                t_1 = _e895.env_basis_x.w;
                resolve_wind_params((&wspd_raw_2), (&wamp_raw_2));
                let _e905 = wspd_raw_2;
                wspd_2 = max(_e905, 0.8f);
                let _e909 = wamp_raw_2;
                wamp_2 = clamp(_e909, 0.05f, 0.5f);
                let _e914 = t_1;
                let _e915 = wspd_2;
                let _e916 = dynamic_wind_xz(_e914, _e915);
                w_xz_2 = _e916;
                let _e918 = w_xz_2;
                let _e921 = w_xz_2;
                w_perp = vec2<f32>(-(_e918.y), _e921.x);
                let _e926 = in_uv0_1;
                tip = clamp((1f - _e926.y), 0f, 1f);
                let _e933 = in_pos;
                let _e935 = w_xz_2;
                let _e938 = w_perp;
                let _e943 = t_1;
                let _e945 = wspd_2;
                phase_2 = (dot(_e933.xz, ((_e935 * 0.42f) + (_e938 * 0.11f))) - (_e943 * (1.8f + _e945)));
                let _e950 = phase_2;
                let _e953 = phase_2;
                gust_1 = (sin(_e950) + (0.3f * sin(((_e953 * 2.1f) + 1.3f))));
                let _e962 = phase_2;
                cross_sway = (sin(((_e962 * 1.55f) + 2.1f)) * 0.25f);
                let _e972 = wamp_2;
                let _e976 = tip;
                amp_1 = ((0.06f + (_e972 * 0.25f)) * _e976);
                let _e979 = frame;
                let _e982 = w_xz_2;
                let _e985 = frame;
                let _e988 = w_xz_2;
                wind_main = ((_e979.env_basis_x.xyz * _e982.x) + (_e985.env_basis_z.xyz * _e988.y));
                let _e993 = frame;
                let _e996 = w_perp;
                let _e999 = frame;
                let _e1002 = w_perp;
                wind_cross = ((_e993.env_basis_x.xyz * _e996.x) + (_e999.env_basis_z.xyz * _e1002.y));
                let _e1007 = world;
                let _e1009 = world;
                let _e1011 = wind_main;
                let _e1012 = gust_1;
                let _e1014 = wind_cross;
                let _e1015 = cross_sway;
                let _e1018 = amp_1;
                let _e1020 = (_e1009.xyz + (((_e1011 * _e1012) + (_e1014 * _e1015)) * _e1018));
                world.x = _e1020.x;
                world.y = _e1020.y;
                world.z = _e1020.z;
                let _e1027 = world;
                v_position = _e1027.xyz;
            }
        } else {
            let _e1029 = blend_v;
            let _e1032 = flags;
            let _e1042 = flags;
            if (((_e1029 == 1u) && ((_e1032 & 896u) != 0u)) && ((_e1042 & kFlagWater) == 0u)) {
                {
                    let _e1047 = in_centre_1;
                    rel_y = (-(f32(_e1047.y)) * 0.1f);
                    resolve_wind_params((&wspd_raw_3), (&wamp_raw_3));
                    let _e1060 = wamp_raw_3;
                    wamp_3 = clamp(_e1060, 0f, 0.65f);
                    let _e1065 = rel_y;
                    let _e1068 = wamp_3;
                    if ((_e1065 > 1.2f) && (_e1068 > 0.001f)) {
                        {
                            let _e1072 = frame;
                            t_2 = _e1072.env_basis_x.w;
                            let _e1076 = wspd_raw_3;
                            wspd_3 = max(_e1076, 0.5f);
                            let _e1080 = t_2;
                            let _e1081 = wspd_3;
                            let _e1082 = dynamic_wind_xz(_e1080, _e1081);
                            w_xz_3 = _e1082;
                            let _e1084 = w_xz_3;
                            let _e1087 = w_xz_3;
                            w_perp_1 = vec2<f32>(-(_e1084.y), _e1087.x);
                            let _e1093 = rel_y;
                            height_w = smoothstep(1.2f, 8.5f, _e1093);
                            let _e1096 = in_pos;
                            let _e1097 = in_centre_1;
                            prop_base = (_e1096 + (vec3<f32>(_e1097.xyz) * 0.1f));
                            let _e1104 = prop_base;
                            let _e1106 = w_xz_3;
                            let _e1110 = t_2;
                            let _e1111 = wspd_3;
                            trunk_phase = (dot(_e1104.xz, (_e1106 * 0.18f)) - ((_e1110 * _e1111) * 1.1f));
                            let _e1117 = in_pos;
                            let _e1124 = t_2;
                            let _e1126 = wspd_3;
                            leaf_phase = (dot(_e1117.xyz, vec3<f32>(1.9f, 1.3f, 1.7f)) - (_e1124 * (2.8f + (_e1126 * 1.6f))));
                            let _e1133 = trunk_phase;
                            let _e1136 = trunk_phase;
                            let _e1144 = rel_y;
                            main_sway = ((sin(_e1133) + (0.3f * sin(((_e1136 * 2.17f) + 0.9f)))) * min((_e1144 * 0.024f), 0.22f));
                            let _e1151 = leaf_phase;
                            leaf_flutter = (sin(_e1151) * 0.032f);
                            let _e1156 = frame;
                            let _e1159 = w_xz_3;
                            let _e1162 = frame;
                            let _e1165 = w_xz_3;
                            wind_main_1 = ((_e1156.env_basis_x.xyz * _e1159.x) + (_e1162.env_basis_z.xyz * _e1165.y));
                            let _e1170 = frame;
                            let _e1173 = w_perp_1;
                            let _e1176 = frame;
                            let _e1179 = w_perp_1;
                            wind_cross_1 = ((_e1170.env_basis_x.xyz * _e1173.x) + (_e1176.env_basis_z.xyz * _e1179.y));
                            let _e1184 = world;
                            let _e1186 = world;
                            let _e1188 = wind_main_1;
                            let _e1189 = main_sway;
                            let _e1191 = wind_cross_1;
                            let _e1192 = leaf_flutter;
                            let _e1195 = height_w;
                            let _e1196 = wamp_3;
                            let _e1201 = (_e1186.xyz + (((_e1188 * _e1189) + (_e1191 * _e1192)) * (_e1195 * min(_e1196, 0.55f))));
                            world.x = _e1201.x;
                            world.y = _e1201.y;
                            world.z = _e1201.z;
                            let _e1208 = world;
                            v_position = _e1208.xyz;
                        }
                    }
                }
            }
        }
    }
    let _e1210 = in_uv0_1;
    v_uv0_ = _e1210;
    let _e1211 = flags;
    if ((_e1211 & kFlagWater) != 0u) {
        {
            let _e1215 = in_uv1_1;
            let _e1216 = in_uv1_1;
            if (dot(_e1215, _e1216) > 0.000001f) {
                let _e1220 = in_uv1_1;
                local_9 = _e1220;
            } else {
                let _e1221 = in_pos;
                local_9 = _e1221.xz;
            }
            let _e1224 = local_9;
            v_uv1_ = _e1224;
            let _e1225 = in_pos;
            v_uv2_ = _e1225.xz;
        }
    } else {
        {
            let _e1227 = in_uv1_1;
            v_uv1_ = _e1227;
            let _e1228 = in_uv2_1;
            v_uv2_ = _e1228;
        }
    }
    let _e1229 = in_colour_1;
    v_colour = _e1229;
    let _e1230 = world;
    placed = _e1230;
    let _e1232 = draw;
    if (_e1232.params.z > 0.5f) {
        {
            let _e1237 = world;
            let _e1239 = frame;
            ray = (_e1237.xyz - _e1239.eye.xyz);
            let _e1244 = ray;
            dist = length(_e1244);
            let _e1247 = draw;
            if (_e1247.params.z > 1.5f) {
                local_10 = 0.08f;
            } else {
                let _e1257 = dist;
                local_10 = mix(0.02f, 0.008f, smoothstep(250f, 500f, _e1257));
            }
            let _e1261 = local_10;
            far_push = _e1261;
            let _e1263 = draw;
            if (_e1263.params.z > 1.5f) {
                local_11 = 500f;
            } else {
                local_11 = 0f;
            }
            let _e1271 = local_11;
            min_dist = _e1271;
            let _e1274 = far_push;
            let _e1276 = min_dist;
            let _e1277 = dist;
            scale = max((1f + _e1274), (_e1276 / max(_e1277, 0.5f)));
            let _e1283 = placed;
            let _e1285 = frame;
            let _e1288 = ray;
            let _e1289 = scale;
            let _e1291 = (_e1285.eye.xyz + (_e1288 * _e1289));
            placed.x = _e1291.x;
            placed.y = _e1291.y;
            placed.z = _e1291.z;
        }
    }
    let _e1298 = frame;
    let _e1300 = placed;
    gl_Position = (_e1298.view_projection * _e1300);
    return;
}

@vertex 
fn main(@location(0) in_position: vec3<f32>, @location(1) in_normal: vec4<f32>, @location(2) in_uv0_: vec2<f32>, @location(3) in_uv1_: vec2<f32>, @location(4) in_colour: vec4<f32>, @location(5) in_centre: vec4<i32>, @location(6) in_uv2_: vec2<f32>) -> VertexOutput {
    in_position_1 = in_position;
    in_normal_1 = in_normal;
    in_uv0_1 = in_uv0_;
    in_uv1_1 = in_uv1_;
    in_colour_1 = in_colour;
    in_centre_1 = in_centre;
    in_uv2_1 = in_uv2_;
    main_1();
    gl_Position.y = -(gl_Position.y);
    let _e149 = v_position;
    let _e151 = v_normal;
    let _e153 = v_uv0_;
    let _e155 = v_uv1_;
    let _e157 = v_colour;
    let _e159 = v_fade;
    let _e161 = v_uv2_;
    let _e163 = v_emissive_thresh;
    let _e165 = gl_Position;
    return VertexOutput(_e149, _e151, _e153, _e155, _e157, _e159, _e161, _e163, _e165);
}
