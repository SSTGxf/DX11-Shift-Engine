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
@id(7) override kWorldVertMode: i32 = 0i;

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
    var ulen: f32;
    var local: vec2<f32>;
    var b: vec2<f32>;
    var da: f32;

    t_sec_1 = t_sec;
    wind_spd_1 = wind_spd;
    let _e105 = frame;
    let _e108 = frame;
    ubo_dir = vec2<f32>(_e105.env_basis_y.w, _e108.env_basis_z.w);
    let _e113 = ubo_dir;
    ulen = length(_e113);
    let _e116 = ulen;
    if (_e116 > 0.0001f) {
        let _e119 = ubo_dir;
        let _e120 = ulen;
        local = (_e119 / vec2(_e120));
    } else {
        local = vec2<f32>(0.8f, 0.6f);
    }
    let _e127 = local;
    b = _e127;
    let _e130 = t_sec_1;
    let _e133 = wind_spd_1;
    let _e140 = t_sec_1;
    da = ((0.14f * sin(((_e130 * 0.075f) * max(_e133, 0.4f)))) + (0.06f * cos((_e140 * 0.19f))));
    let _e147 = b;
    let _e149 = b;
    let _e151 = da;
    let _e154 = b;
    let _e156 = b;
    let _e158 = da;
    return normalize(vec2<f32>((_e147.x - (_e149.y * _e151)), (_e154.y + (_e156.x * _e158))));
}

fn resolve_wind_params(wspd: ptr<function, f32>, wamp: ptr<function, f32>) {
    (*wspd) = 1.45f;
    (*wamp) = 0.2f;
    return;
}

fn crysis_wind_waves(t_sec_2: f32, phase: f32) -> vec4<f32> {
    var t_sec_3: f32;
    var phase_1: f32;
    var kFreq: vec4<f32> = vec4<f32>(0.375f, 0.193f, 0.793f, 1.975f);
    var t: vec4<f32>;
    var s: vec4<f32>;

    t_sec_3 = t_sec_2;
    phase_1 = phase;
    let _e111 = t_sec_3;
    let _e112 = kFreq;
    let _e114 = phase_1;
    t = ((_e111 * _e112) + vec4(_e114));
    let _e119 = t;
    s = abs(((2f * fract(_e119)) - vec4(1f)));
    let _e127 = s;
    let _e128 = s;
    let _e132 = s;
    return ((_e127 * _e128) * (vec4(3f) - (2f * _e132)));
}

fn main_1() {
    var in_pos: vec3<f32>;
    var flags: u32;
    var sh_world: vec4<f32>;
    var sh_hidden: bool = false;
    var centre: vec3<f32>;
    var d: f32;
    var s_1: f32;
    var e: f32;
    var local_1: bool;
    var local_2: vec4<f32>;
    var local_3: vec2<f32>;
    var prop_id: vec3<f32>;
    var dir: vec3<f32>;
    var local_4: f32;
    var has_water_attr: bool;
    var kPiW: f32 = 3.1415927f;
    var phase_2: f32;
    var world: vec4<f32>;
    var normal_matrix: mat3x3<f32>;
    var centre_1: vec3<f32>;
    var d_1: f32;
    var s_2: f32;
    var e_1: f32;
    var local_5: bool;
    var hidden: bool;
    var u: vec3<f32>;
    var to_eye: vec3<f32>;
    var eye_dist: f32;
    var is_distant_proxy: bool;
    var local_6: f32;
    var near_start: f32;
    var local_7: f32;
    var near_end: f32;
    var s_3: f32;
    var far_end: f32;
    var far_start: f32;
    var e_2: f32;
    var r: vec3<f32>;
    var len: f32;
    var local_8: vec3<f32>;
    var bb_sway: vec3<f32> = vec3(0f);
    var t_bb: f32;
    var wspd_raw: f32;
    var wamp_raw: f32;
    var wspd_bb: f32;
    var wamp_bb: f32;
    var w_xz: vec2<f32>;
    var wind_world: vec3<f32>;
    var wlen: f32;
    var local_9: vec3<f32>;
    var wind_dir: vec3<f32>;
    var wind_side: vec3<f32>;
    var phase_3: f32;
    var gust: f32;
    var cross_gust: f32;
    var amp: f32;
    var local_10: vec3<f32>;
    var blend_v: u32;
    var is_tree_sway: bool;
    var sway_to_eye: vec3<f32>;
    var rel_y: f32;
    var wspd_raw_1: f32;
    var wamp_raw_1: f32;
    var wamp_1: f32;
    var t_1: f32;
    var wspd_1: f32;
    var up_v: vec3<f32>;
    var sun_h: vec3<f32>;
    var sh_len: f32;
    var w_xz_1: vec2<f32>;
    var local_11: vec3<f32>;
    var wind_dir_1: vec3<f32>;
    var prop_base: vec3<f32>;
    var tree_phase: f32;
    var w_trunk: vec4<f32>;
    var w_leaf: vec4<f32>;
    var height_w: f32;
    var w_scale: f32;
    var bend_sig: f32;
    var bend_amp: f32;
    var rel_world: vec3<f32>;
    var orig_len: f32;
    var bent_rel: vec3<f32>;
    var pivot_world: vec3<f32>;
    var leaf_w: f32;
    var local_12: vec3<f32>;
    var n_dir: vec3<f32>;
    var flutter_n: f32;
    var flutter_y: f32;
    var t_2: f32;
    var wspd_raw_2: f32;
    var wamp_raw_2: f32;
    var wspd_2: f32;
    var wamp_2: f32;
    var w_xz_2: vec2<f32>;
    var pin: f32;
    var phase_4: f32;
    var wave: f32;
    var horiz_n: vec3<f32>;
    var fallback_dir: vec3<f32>;
    var local_13: vec3<f32>;
    var wave_dir: vec3<f32>;
    var d_grass: f32;
    var local_14: f32;
    var grass_end: f32;
    var local_15: vec2<f32>;
    var placed: vec4<f32>;
    var ray: vec3<f32>;
    var dist: f32;
    var local_16: f32;
    var far_push: f32;
    var local_17: f32;
    var min_dist: f32;
    var scale: f32;

    let _e109 = in_position_1;
    in_pos = _e109;
    let _e111 = draw;
    flags = u32(round(_e111.params.y));
    if (kWorldVertMode != 0i) {
        {
            let _e119 = draw;
            let _e121 = in_pos;
            sh_world = (_e119.model * vec4<f32>(_e121.x, _e121.y, _e121.z, 1f));
            let _e131 = flags;
            let _e140 = flags;
            let _e145 = frame;
            if ((((_e131 & 896u) != 0u) && ((_e140 & kFlagBillboard) == 0u)) && (_e145.world_fade.y > 0f)) {
                {
                    let _e151 = sh_world;
                    let _e153 = draw;
                    let _e164 = in_centre_1;
                    centre = (_e151.xyz + (mat3x3<f32>(_e153.model[0].xyz, _e153.model[1].xyz, _e153.model[2].xyz) * (vec3<f32>(_e164.xyz) * 0.1f)));
                    let _e172 = centre;
                    let _e173 = frame;
                    d = length((_e172 - _e173.eye.xyz));
                    let _e179 = frame;
                    let _e182 = frame;
                    let _e185 = frame;
                    let _e189 = d;
                    s_1 = smoothstep(_e179.world_fade.x, (_e182.world_fade.x + _e185.world_fade.y), _e189);
                    let _e192 = frame;
                    let _e195 = frame;
                    let _e198 = d;
                    e = smoothstep(_e192.world_fade.z, _e195.world_fade.w, _e198);
                    let _e201 = flags;
                    if ((_e201 & kFlagLodNear) != 0u) {
                        let _e205 = s_1;
                        local_1 = (_e205 >= 1f);
                    } else {
                        let _e208 = e;
                        let _e211 = flags;
                        let _e215 = s_1;
                        local_1 = ((_e208 >= 1f) || (((_e211 & kFlagLodFar) != 0u) && (_e215 <= 0f)));
                    }
                    let _e221 = local_1;
                    sh_hidden = _e221;
                }
            }
            let _e223 = sh_hidden;
            if _e223 {
                local_2 = vec4<f32>(2f, 2f, 2f, 1f);
            } else {
                let _e229 = frame;
                let _e231 = sh_world;
                local_2 = (_e229.view_projection * _e231);
            }
            let _e234 = local_2;
            gl_Position = _e234;
            if (kWorldVertMode == 2i) {
                let _e237 = in_uv0_1;
                local_3 = _e237;
            } else {
                local_3 = vec2(0f);
            }
            let _e241 = local_3;
            v_uv0_ = _e241;
            v_position = vec3(0f);
            v_normal = vec3(0f);
            v_uv1_ = vec2(0f);
            v_uv2_ = vec2(0f);
            v_colour = vec4(1f);
            v_fade = vec2(0f);
            v_emissive_thresh = 0.06f;
            return;
        }
    } else {
        {
            v_fade = vec2(0f);
            let _e257 = flags;
            if ((_e257 & 8388608u) != 0u) {
                {
                    let _e263 = in_centre_1;
                    let _e267 = in_centre_1;
                    let _e272 = in_centre_1;
                    if (((_e263.x != 0i) || (_e267.y != 0i)) || (_e272.z != 0i)) {
                        {
                            let _e277 = in_pos;
                            let _e278 = in_centre_1;
                            prop_id = floor((((_e277 + (vec3<f32>(_e278.xyz) * 0.1f)) * 0.5f) + vec3(0.5f)));
                        }
                    } else {
                        {
                            let _e290 = in_pos;
                            let _e298 = in_pos;
                            prop_id = vec3<f32>(floor(((_e290.x * 0.0625f) + 0.5f)), 0f, floor(((_e298.z * 0.0625f) + 0.5f)));
                        }
                    }
                    let _e308 = prop_id;
                    v_emissive_thresh = (0.06f + (0.88f * fract((sin(dot(_e308, vec3<f32>(12.9898f, 78.233f, 37.719f))) * 43758.547f))));
                }
            } else {
                {
                    v_emissive_thresh = 0.06f;
                }
            }
            let _e321 = flags;
            if ((_e321 & kFlagSky) != 0u) {
                {
                    let _e325 = draw;
                    let _e336 = in_position_1;
                    dir = (mat3x3<f32>(_e325.model[0].xyz, _e325.model[1].xyz, _e325.model[2].xyz) * _e336);
                    let _e339 = dir;
                    v_position = _e339;
                    v_normal = vec3(0f);
                    v_uv0_ = vec2(0f);
                    v_uv1_ = vec2(0f);
                    v_uv2_ = vec2(0f);
                    v_colour = vec4(1f);
                    let _e350 = frame;
                    let _e352 = frame;
                    let _e355 = dir;
                    let _e356 = (_e352.eye.xyz + _e355);
                    gl_Position = (_e350.view_projection * vec4<f32>(_e356.x, _e356.y, _e356.z, 1f));
                    if kReverseZ {
                        local_4 = 0f;
                    } else {
                        let _e365 = gl_Position;
                        local_4 = (_e365.w * 0.9999999f);
                    }
                    let _e370 = local_4;
                    gl_Position.z = _e370;
                    return;
                }
            }
            let _e371 = flags;
            let _e375 = draw;
            let _e381 = in_colour_1;
            let _e386 = in_colour_1;
            let _e391 = frame;
            if ((((((_e371 & kFlagVertexLit) != 0u) && (_e375.params.w > 0.75f)) && (_e381.w > 0.01f)) && (_e386.w < 0.22f)) && (_e391.sky_color.w < 0.08f)) {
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
            let _e414 = flags;
            if ((_e414 & kFlagWater) != 0u) {
                {
                    let _e418 = in_colour_1;
                    let _e422 = in_colour_1;
                    let _e427 = in_colour_1;
                    let _e432 = in_colour_1;
                    let _e437 = in_uv0_1;
                    let _e438 = in_uv0_1;
                    has_water_attr = (((((_e418.x < 0.995f) || (_e422.y < 0.995f)) || (_e427.z < 0.995f)) || (_e432.w < 0.995f)) || (dot(_e437, _e438) > 0.000001f));
                    let _e444 = has_water_attr;
                    let _e445 = in_colour_1;
                    if (_e444 && (_e445.x > 0.001f)) {
                        {
                            let _e453 = in_colour_1;
                            let _e458 = frame;
                            let _e462 = kPiW;
                            let _e463 = ((((10f * _e453.w) - 5f) + _e458.env_basis_x.w) + _e462);
                            let _e465 = kPiW;
                            let _e466 = (2f * _e465);
                            let _e471 = kPiW;
                            phase_2 = ((_e463 - (floor((_e463 / _e466)) * _e466)) - _e471);
                            let _e475 = in_pos;
                            let _e478 = in_colour_1;
                            let _e481 = phase_2;
                            in_pos.y = (_e475.y + ((0.05f * _e478.x) * sin(_e481)));
                        }
                    }
                }
            }
            let _e485 = draw;
            let _e487 = in_pos;
            world = (_e485.model * vec4<f32>(_e487.x, _e487.y, _e487.z, 1f));
            let _e495 = draw;
            normal_matrix = mat3x3<f32>(_e495.model[0].xyz, _e495.model[1].xyz, _e495.model[2].xyz);
            let _e507 = flags;
            let _e516 = flags;
            let _e521 = frame;
            if ((((_e507 & 896u) != 0u) && ((_e516 & kFlagBillboard) == 0u)) && (_e521.world_fade.y > 0f)) {
                {
                    let _e527 = world;
                    let _e529 = normal_matrix;
                    let _e530 = in_centre_1;
                    centre_1 = (_e527.xyz + (_e529 * (vec3<f32>(_e530.xyz) * 0.1f)));
                    let _e538 = centre_1;
                    let _e539 = frame;
                    d_1 = length((_e538 - _e539.eye.xyz));
                    let _e545 = frame;
                    let _e548 = frame;
                    let _e551 = frame;
                    let _e555 = d_1;
                    s_2 = smoothstep(_e545.world_fade.x, (_e548.world_fade.x + _e551.world_fade.y), _e555);
                    let _e558 = frame;
                    let _e561 = frame;
                    let _e564 = d_1;
                    e_1 = smoothstep(_e558.world_fade.z, _e561.world_fade.w, _e564);
                    let _e567 = s_2;
                    let _e568 = e_1;
                    v_fade = vec2<f32>(_e567, _e568);
                    let _e570 = flags;
                    if ((_e570 & kFlagLodNear) != 0u) {
                        let _e574 = s_2;
                        local_5 = (_e574 >= 1f);
                    } else {
                        let _e577 = e_1;
                        let _e580 = flags;
                        let _e584 = s_2;
                        local_5 = ((_e577 >= 1f) || (((_e580 & kFlagLodFar) != 0u) && (_e584 <= 0f)));
                    }
                    let _e590 = local_5;
                    hidden = _e590;
                    let _e592 = hidden;
                    if _e592 {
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
            let _e610 = flags;
            if ((_e610 & kFlagBillboard) != 0u) {
                {
                    let _e614 = normal_matrix;
                    let _e615 = in_normal_1;
                    u = normalize((_e614 * _e615.xyz));
                    let _e620 = frame;
                    let _e623 = world;
                    to_eye = (_e620.eye.xyz - _e623.xyz);
                    let _e627 = to_eye;
                    eye_dist = length(_e627);
                    v_fade = vec2<f32>(1f, 0f);
                    let _e633 = frame;
                    if (_e633.world_fade.y > 0f) {
                        {
                            let _e638 = flags;
                            is_distant_proxy = ((_e638 & kFlagLodFar) != 0u);
                            let _e643 = is_distant_proxy;
                            if _e643 {
                                let _e644 = frame;
                                local_6 = _e644.world_fade.z;
                            } else {
                                local_6 = 8f;
                            }
                            let _e649 = local_6;
                            near_start = _e649;
                            let _e651 = is_distant_proxy;
                            if _e651 {
                                let _e652 = frame;
                                let _e655 = frame;
                                local_7 = max(_e652.world_fade.w, (_e655.world_fade.z + 1f));
                            } else {
                                let _e661 = near_start;
                                let _e662 = frame;
                                local_7 = (_e661 + min(max(_e662.world_fade.y, 12f), 18f));
                            }
                            let _e671 = local_7;
                            near_end = _e671;
                            let _e673 = near_start;
                            let _e674 = near_end;
                            let _e675 = eye_dist;
                            s_3 = smoothstep(_e673, _e674, _e675);
                            let _e678 = frame;
                            far_end = clamp((_e678.world_fade.w * 3.1f), 820f, 2400f);
                            let _e687 = far_end;
                            let _e688 = frame;
                            far_start = (_e687 - max((_e688.world_fade.y * 8f), 180f));
                            let _e697 = far_start;
                            let _e698 = far_end;
                            let _e699 = eye_dist;
                            e_2 = smoothstep(_e697, _e698, _e699);
                            let _e702 = s_3;
                            let _e703 = e_2;
                            v_fade = vec2<f32>(_e702, _e703);
                            let _e705 = s_3;
                            let _e708 = e_2;
                            if ((_e705 <= 0.001f) || (_e708 >= 0.999f)) {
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
                    let _e729 = u;
                    let _e730 = to_eye;
                    r = cross(_e729, _e730);
                    let _e733 = r;
                    len = length(_e733);
                    let _e736 = len;
                    if (_e736 > 0.0001f) {
                        let _e739 = r;
                        let _e740 = len;
                        local_8 = (_e739 / vec3(_e740));
                    } else {
                        local_8 = vec3<f32>(1f, 0f, 0f);
                    }
                    let _e748 = local_8;
                    r = _e748;
                    let _e752 = frame;
                    t_bb = _e752.env_basis_x.w;
                    resolve_wind_params((&wspd_raw), (&wamp_raw));
                    let _e762 = wspd_raw;
                    wspd_bb = max(_e762, 0.4f);
                    let _e766 = wamp_raw;
                    wamp_bb = clamp(_e766, 0f, 0.85f);
                    let _e771 = in_uv1_1;
                    let _e775 = wamp_bb;
                    let _e779 = eye_dist;
                    if (((_e771.y > 0.01f) && (_e775 > 0.001f)) && (_e779 < 260f)) {
                        {
                            let _e783 = t_bb;
                            let _e784 = wspd_bb;
                            let _e785 = dynamic_wind_xz(_e783, _e784);
                            w_xz = _e785;
                            let _e787 = frame;
                            let _e790 = w_xz;
                            let _e793 = frame;
                            let _e796 = w_xz;
                            wind_world = ((_e787.env_basis_x.xyz * _e790.x) + (_e793.env_basis_z.xyz * _e796.y));
                            let _e801 = wind_world;
                            let _e802 = u;
                            let _e803 = wind_world;
                            let _e804 = u;
                            wind_world = (_e801 - (_e802 * dot(_e803, _e804)));
                            let _e808 = wind_world;
                            wlen = length(_e808);
                            let _e811 = wlen;
                            if (_e811 > 0.0001f) {
                                let _e814 = wind_world;
                                let _e815 = wlen;
                                local_9 = (_e814 / vec3(_e815));
                            } else {
                                let _e818 = r;
                                local_9 = _e818;
                            }
                            let _e820 = local_9;
                            wind_dir = _e820;
                            let _e822 = u;
                            let _e823 = wind_dir;
                            wind_side = cross(_e822, _e823);
                            let _e826 = in_pos;
                            let _e828 = w_xz;
                            let _e832 = t_bb;
                            let _e833 = wspd_bb;
                            phase_3 = (dot(_e826.xz, (_e828 * 0.2f)) - ((_e832 * _e833) * 1.15f));
                            let _e839 = phase_3;
                            let _e842 = phase_3;
                            gust = (sin(_e839) + (0.35f * sin(((_e842 * 2.3f) + 1.1f))));
                            let _e851 = phase_3;
                            cross_gust = (sin(((_e851 * 1.47f) + 2.4f)) * 0.22f);
                            let _e860 = wamp_bb;
                            let _e861 = in_uv1_1;
                            amp = (_e860 * min((_e861.y * 0.045f), 0.4f));
                            let _e869 = wind_dir;
                            let _e870 = gust;
                            let _e872 = wind_side;
                            let _e873 = cross_gust;
                            let _e876 = amp;
                            bb_sway = (((_e869 * _e870) + (_e872 * _e873)) * _e876);
                        }
                    }
                    let _e878 = world;
                    let _e880 = world;
                    let _e882 = r;
                    let _e883 = in_uv1_1;
                    let _e886 = u;
                    let _e887 = in_uv1_1;
                    let _e891 = bb_sway;
                    let _e893 = (_e880.xyz + (((_e882 * _e883.x) + (_e886 * _e887.y)) + _e891));
                    world.x = _e893.x;
                    world.y = _e893.y;
                    world.z = _e893.z;
                    let _e900 = world;
                    v_position = _e900.xyz;
                    let _e902 = u;
                    let _e905 = to_eye;
                    v_normal = normalize(((_e902 * 0.65f) + (normalize((_e905 + vec3<f32>(0f, 0.001f, 0f))) * 0.35f)));
                    let _e916 = in_uv0_1;
                    v_uv0_ = _e916;
                    let _e917 = in_uv1_1;
                    v_uv1_ = _e917;
                    v_uv2_ = vec2(0f);
                    let _e920 = in_colour_1;
                    v_colour = _e920;
                    let _e921 = frame;
                    let _e923 = world;
                    gl_Position = (_e921.view_projection * _e923);
                    return;
                }
            }
            let _e925 = world;
            v_position = _e925.xyz;
            let _e927 = in_normal_1;
            let _e929 = in_normal_1;
            if (dot(_e927.xyz, _e929.xyz) > 0.01f) {
                let _e934 = normal_matrix;
                let _e935 = in_normal_1;
                local_10 = (_e934 * _e935.xyz);
            } else {
                local_10 = vec3(0f);
            }
            let _e941 = local_10;
            v_normal = _e941;
            let _e942 = draw;
            blend_v = u32((_e942.params.x + 0.5f));
            let _e949 = flags;
            is_tree_sway = ((_e949 & 393216u) == 393216u);
            let _e959 = is_tree_sway;
            let _e960 = flags;
            if (_e959 && ((_e960 & kFlagWater) == 0u)) {
                {
                    let _e965 = world;
                    let _e967 = frame;
                    sway_to_eye = (_e965.xyz - _e967.eye.xyz);
                    let _e972 = in_centre_1;
                    rel_y = (-(f32(_e972.y)) * 0.1f);
                    resolve_wind_params((&wspd_raw_1), (&wamp_raw_1));
                    let _e985 = wamp_raw_1;
                    wamp_1 = clamp(_e985, 0f, 0.65f);
                    let _e990 = sway_to_eye;
                    let _e991 = sway_to_eye;
                    let _e997 = rel_y;
                    let _e1001 = wamp_1;
                    if (((dot(_e990, _e991) < 9025f) && (_e997 > 1.2f)) && (_e1001 > 0.001f)) {
                        {
                            let _e1005 = frame;
                            t_1 = _e1005.env_basis_x.w;
                            let _e1009 = wspd_raw_1;
                            wspd_1 = max(_e1009, 0.5f);
                            let _e1013 = draw;
                            up_v = normalize(_e1013.up.xyz);
                            let _e1018 = draw;
                            let _e1022 = up_v;
                            let _e1023 = draw;
                            let _e1027 = up_v;
                            sun_h = (-(_e1018.sun.xyz) - (_e1022 * dot(-(_e1023.sun.xyz), _e1027)));
                            let _e1032 = sun_h;
                            sh_len = length(_e1032);
                            let _e1035 = t_1;
                            let _e1036 = wspd_1;
                            let _e1037 = dynamic_wind_xz(_e1035, _e1036);
                            w_xz_1 = _e1037;
                            let _e1039 = sh_len;
                            if (_e1039 > 0.08f) {
                                let _e1042 = sun_h;
                                let _e1043 = sh_len;
                                local_11 = (_e1042 / vec3(_e1043));
                            } else {
                                let _e1046 = frame;
                                let _e1049 = w_xz_1;
                                let _e1052 = frame;
                                let _e1055 = w_xz_1;
                                local_11 = normalize(((_e1046.env_basis_x.xyz * _e1049.x) + (_e1052.env_basis_z.xyz * _e1055.y)));
                            }
                            let _e1061 = local_11;
                            wind_dir_1 = _e1061;
                            let _e1063 = in_pos;
                            let _e1064 = in_centre_1;
                            prop_base = (_e1063 + (vec3<f32>(_e1064.xyz) * 0.1f));
                            let _e1071 = prop_base;
                            let _e1073 = prop_base;
                            tree_phase = ((_e1071.x + _e1073.z) * 0.12f);
                            let _e1079 = t_1;
                            let _e1081 = wspd_1;
                            let _e1084 = tree_phase;
                            let _e1085 = crysis_wind_waves((_e1079 * (0.45f * _e1081)), _e1084);
                            w_trunk = _e1085;
                            let _e1087 = t_1;
                            let _e1089 = wspd_1;
                            let _e1092 = tree_phase;
                            let _e1093 = in_pos;
                            let _e1101 = crysis_wind_waves((_e1087 * (0.65f * _e1089)), (_e1092 + dot(_e1093.xyz, vec3<f32>(0.37f, 0.23f, 0.41f))));
                            w_leaf = _e1101;
                            let _e1105 = rel_y;
                            height_w = smoothstep(1.2f, 8.5f, _e1105);
                            let _e1108 = height_w;
                            let _e1109 = wamp_1;
                            w_scale = (_e1108 * min(_e1109, 0.55f));
                            let _e1114 = w_trunk;
                            let _e1117 = w_trunk;
                            bend_sig = ((((_e1114.x + (0.5f * _e1117.y)) / 1.5f) * 2f) - 1f);
                            let _e1128 = bend_sig;
                            let _e1129 = rel_y;
                            let _e1135 = w_scale;
                            bend_amp = ((_e1128 * min((_e1129 * 0.028f), 0.24f)) * _e1135);
                            let _e1138 = normal_matrix;
                            let _e1139 = in_centre_1;
                            rel_world = -((_e1138 * (vec3<f32>(_e1139.xyz) * 0.1f)));
                            let _e1147 = rel_world;
                            orig_len = length(_e1147);
                            let _e1150 = orig_len;
                            if (_e1150 > 0.05f) {
                                {
                                    let _e1153 = rel_world;
                                    let _e1154 = wind_dir_1;
                                    let _e1155 = bend_amp;
                                    bent_rel = (_e1153 + (_e1154 * _e1155));
                                    let _e1159 = world;
                                    let _e1161 = rel_world;
                                    pivot_world = (_e1159.xyz - _e1161);
                                    let _e1164 = world;
                                    let _e1166 = pivot_world;
                                    let _e1167 = bent_rel;
                                    let _e1169 = orig_len;
                                    let _e1171 = (_e1166 + (normalize(_e1167) * _e1169));
                                    world.x = _e1171.x;
                                    world.y = _e1171.y;
                                    world.z = _e1171.z;
                                }
                            } else {
                                {
                                    let _e1178 = world;
                                    let _e1180 = world;
                                    let _e1182 = wind_dir_1;
                                    let _e1183 = bend_amp;
                                    let _e1185 = (_e1180.xyz + (_e1182 * _e1183));
                                    world.x = _e1185.x;
                                    world.y = _e1185.y;
                                    world.z = _e1185.z;
                                }
                            }
                            let _e1192 = in_colour_1;
                            leaf_w = dot(_e1192.xyz, vec3(0.3333f));
                            let _e1198 = v_normal;
                            let _e1199 = v_normal;
                            if (dot(_e1198, _e1199) > 0.0001f) {
                                let _e1203 = v_normal;
                                local_12 = normalize(_e1203);
                            } else {
                                let _e1205 = wind_dir_1;
                                local_12 = _e1205;
                            }
                            let _e1207 = local_12;
                            n_dir = _e1207;
                            let _e1209 = w_leaf;
                            let _e1217 = w_scale;
                            flutter_n = ((((_e1209.z * 2f) - 1f) * 0.026f) * _e1217);
                            let _e1220 = w_leaf;
                            let _e1228 = w_scale;
                            flutter_y = ((((_e1220.w * 2f) - 1f) * 0.018f) * _e1228);
                            let _e1231 = world;
                            let _e1233 = world;
                            let _e1235 = n_dir;
                            let _e1236 = flutter_n;
                            let _e1238 = up_v;
                            let _e1239 = flutter_y;
                            let _e1242 = leaf_w;
                            let _e1244 = (_e1233.xyz + (((_e1235 * _e1236) + (_e1238 * _e1239)) * _e1242));
                            world.x = _e1244.x;
                            world.y = _e1244.y;
                            world.z = _e1244.z;
                            let _e1251 = world;
                            v_position = _e1251.xyz;
                        }
                    }
                }
            } else {
                let _e1253 = flags;
                if ((_e1253 & kFlagAnimFlag) != 0u) {
                    {
                        let _e1257 = frame;
                        t_2 = _e1257.env_basis_x.w;
                        resolve_wind_params((&wspd_raw_2), (&wamp_raw_2));
                        let _e1267 = wspd_raw_2;
                        wspd_2 = clamp(max(_e1267, 0.8f), 0.8f, 2.2f);
                        let _e1274 = wamp_raw_2;
                        wamp_2 = clamp(_e1274, 0.05f, 0.45f);
                        let _e1279 = t_2;
                        let _e1280 = wspd_2;
                        let _e1281 = dynamic_wind_xz(_e1279, _e1280);
                        w_xz_2 = _e1281;
                        let _e1283 = in_uv0_1;
                        let _e1290 = in_colour_1;
                        let _e1292 = in_uv0_1;
                        pin = (clamp(_e1283.x, 0f, 1f) * smoothstep(0f, 0.25f, max(_e1290.w, _e1292.x)));
                        let _e1298 = in_pos;
                        let _e1300 = w_xz_2;
                        let _e1305 = w_xz_2;
                        phase_4 = dot(_e1298.xyz, vec3<f32>((_e1300.x * 1.35f), 0.65f, (_e1305.y * 1.35f)));
                        let _e1312 = t_2;
                        let _e1314 = wspd_2;
                        let _e1319 = phase_4;
                        let _e1323 = t_2;
                        let _e1326 = phase_4;
                        wave = (sin(((_e1312 * (2.6f + (_e1314 * 1.4f))) - _e1319)) + (0.25f * sin(((_e1323 * 5.4f) - (_e1326 * 1.6f)))));
                        let _e1334 = v_normal;
                        let _e1337 = v_normal;
                        horiz_n = vec3<f32>(_e1334.x, 0f, _e1337.z);
                        let _e1341 = frame;
                        let _e1344 = w_xz_2;
                        let _e1347 = frame;
                        let _e1350 = w_xz_2;
                        fallback_dir = normalize(((_e1341.env_basis_x.xyz * _e1344.x) + (_e1347.env_basis_z.xyz * _e1350.y)));
                        let _e1356 = horiz_n;
                        if (length(_e1356) > 0.15f) {
                            let _e1360 = horiz_n;
                            local_13 = normalize(_e1360);
                        } else {
                            let _e1362 = fallback_dir;
                            local_13 = _e1362;
                        }
                        let _e1364 = local_13;
                        wave_dir = _e1364;
                        let _e1366 = world;
                        let _e1368 = world;
                        let _e1370 = wave_dir;
                        let _e1371 = wave;
                        let _e1372 = pin;
                        let _e1375 = wamp_2;
                        let _e1381 = (_e1368.xyz + (_e1370 * ((_e1371 * _e1372) * (0.04f + (_e1375 * 0.12f)))));
                        world.x = _e1381.x;
                        world.y = _e1381.y;
                        world.z = _e1381.z;
                        let _e1388 = world;
                        v_position = _e1388.xyz;
                    }
                } else {
                    let _e1390 = flags;
                    if ((_e1390 & kFlagGrass) != 0u) {
                        {
                            let _e1394 = world;
                            let _e1396 = frame;
                            d_grass = length((_e1394.xyz - _e1396.eye.xyz));
                            let _e1402 = frame;
                            if (_e1402.world_fade.y > 0f) {
                                let _e1407 = frame;
                                local_14 = min(_e1407.world_fade.w, 150f);
                            } else {
                                local_14 = 150f;
                            }
                            let _e1414 = local_14;
                            grass_end = _e1414;
                            let _e1416 = d_grass;
                            let _e1417 = grass_end;
                            if (_e1416 >= _e1417) {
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
                }
            }
            let _e1436 = in_uv0_1;
            v_uv0_ = _e1436;
            let _e1437 = flags;
            if ((_e1437 & kFlagWater) != 0u) {
                {
                    let _e1441 = in_uv1_1;
                    let _e1442 = in_uv1_1;
                    if (dot(_e1441, _e1442) > 0.000001f) {
                        let _e1446 = in_uv1_1;
                        local_15 = _e1446;
                    } else {
                        let _e1447 = in_pos;
                        local_15 = _e1447.xz;
                    }
                    let _e1450 = local_15;
                    v_uv1_ = _e1450;
                    let _e1451 = in_pos;
                    v_uv2_ = _e1451.xz;
                }
            } else {
                {
                    let _e1453 = in_uv1_1;
                    v_uv1_ = _e1453;
                    let _e1454 = in_uv2_1;
                    v_uv2_ = _e1454;
                }
            }
            let _e1455 = in_colour_1;
            v_colour = _e1455;
            let _e1456 = world;
            placed = _e1456;
            let _e1458 = draw;
            if (_e1458.params.z > 0.5f) {
                {
                    let _e1463 = world;
                    let _e1465 = frame;
                    ray = (_e1463.xyz - _e1465.eye.xyz);
                    let _e1470 = ray;
                    dist = length(_e1470);
                    let _e1473 = draw;
                    if (_e1473.params.z > 1.5f) {
                        local_16 = 0.08f;
                    } else {
                        let _e1483 = dist;
                        local_16 = mix(0.02f, 0.008f, smoothstep(250f, 500f, _e1483));
                    }
                    let _e1487 = local_16;
                    far_push = _e1487;
                    let _e1489 = draw;
                    if (_e1489.params.z > 1.5f) {
                        local_17 = 500f;
                    } else {
                        local_17 = 0f;
                    }
                    let _e1497 = local_17;
                    min_dist = _e1497;
                    let _e1500 = far_push;
                    let _e1502 = min_dist;
                    let _e1503 = dist;
                    scale = max((1f + _e1500), (_e1502 / max(_e1503, 0.5f)));
                    let _e1509 = placed;
                    let _e1511 = frame;
                    let _e1514 = ray;
                    let _e1515 = scale;
                    let _e1517 = (_e1511.eye.xyz + (_e1514 * _e1515));
                    placed.x = _e1517.x;
                    placed.y = _e1517.y;
                    placed.z = _e1517.z;
                }
            }
            let _e1524 = frame;
            let _e1526 = placed;
            gl_Position = (_e1524.view_projection * _e1526);
            return;
        }
    }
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
    let _e151 = v_position;
    let _e153 = v_normal;
    let _e155 = v_uv0_;
    let _e157 = v_uv1_;
    let _e159 = v_colour;
    let _e161 = v_fade;
    let _e163 = v_uv2_;
    let _e165 = v_emissive_thresh;
    let _e167 = gl_Position;
    return VertexOutput(_e151, _e153, _e155, _e157, _e159, _e161, _e163, _e165, _e167);
}
