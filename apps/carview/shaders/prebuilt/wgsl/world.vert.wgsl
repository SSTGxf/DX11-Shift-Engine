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
    var ang: f32;

    t_sec_1 = t_sec;
    wind_spd_1 = wind_spd;
    let _e106 = t_sec_1;
    let _e109 = wind_spd_1;
    let _e117 = t_sec_1;
    ang = ((0.6435f + (0.38f * sin(((_e106 * 0.075f) * max(_e109, 0.4f))))) + (0.16f * cos((_e117 * 0.19f))));
    let _e124 = ang;
    let _e126 = ang;
    return vec2<f32>(cos(_e124), sin(_e126));
}

fn main_1() {
    var in_pos: vec3<f32>;
    var flags: u32;
    var prop_cell: vec3<f32>;
    var centre: vec3<f32>;
    var d: f32;
    var s: f32;
    var e: f32;
    var local: bool;
    var hidden: bool;
    var dir: vec3<f32>;
    var local_1: f32;
    var world: vec4<f32>;
    var normal_matrix: mat3x3<f32>;
    var u: vec3<f32>;
    var to_eye: vec3<f32>;
    var eye_dist: f32;
    var is_distant_proxy: bool;
    var local_2: f32;
    var near_start: f32;
    var local_3: f32;
    var near_end: f32;
    var s_1: f32;
    var far_end: f32;
    var far_start: f32;
    var e_1: f32;
    var r: vec3<f32>;
    var len: f32;
    var local_4: vec3<f32>;
    var bb_sway: vec3<f32> = vec3(0f);
    var t_bb: f32;
    var wspd_bb: f32;
    var wamp_bb: f32;
    var w_xz: vec2<f32>;
    var wind_world: vec3<f32>;
    var wlen: f32;
    var local_5: vec3<f32>;
    var wind_dir: vec3<f32>;
    var wind_side: vec3<f32>;
    var phase: f32;
    var gust: f32;
    var cross_gust: f32;
    var amp: f32;
    var local_6: vec3<f32>;
    var blend_v: u32;
    var t: f32;
    var wspd: f32;
    var wamp: f32;
    var w_xz_1: vec2<f32>;
    var pin: f32;
    var phase_1: f32;
    var wave: f32;
    var horiz_n: vec3<f32>;
    var fallback_dir: vec3<f32>;
    var local_7: vec3<f32>;
    var wave_dir: vec3<f32>;
    var t_1: f32;
    var wspd_1: f32;
    var wamp_1: f32;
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
    var wamp_2: f32;
    var t_2: f32;
    var wspd_2: f32;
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
    var local_8: vec2<f32>;
    var placed: vec4<f32>;
    var ray: vec3<f32>;
    var dist: f32;
    var local_9: f32;
    var far_push: f32;
    var local_10: f32;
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
            let _e123 = in_pos;
            let _e124 = in_centre_1;
            prop_cell = floor(((_e123 + (vec3<f32>(_e124.xyz) * 0.1f)) * 0.25f));
            let _e136 = prop_cell;
            v_emissive_thresh = (0.06f + (0.88f * fract((sin(dot(_e136, vec3<f32>(12.9898f, 78.233f, 37.719f))) * 43758.547f))));
        }
    } else {
        {
            v_emissive_thresh = 0.06f;
        }
    }
    let _e149 = flags;
    let _e158 = flags;
    let _e163 = frame;
    if ((((_e149 & 896u) != 0u) && ((_e158 & kFlagBillboard) == 0u)) && (_e163.world_fade.y > 0f)) {
        {
            let _e169 = draw;
            let _e171 = in_pos;
            let _e179 = draw;
            let _e190 = in_centre_1;
            centre = ((_e169.model * vec4<f32>(_e171.x, _e171.y, _e171.z, 1f)).xyz + (mat3x3<f32>(_e179.model[0].xyz, _e179.model[1].xyz, _e179.model[2].xyz) * (vec3<f32>(_e190.xyz) * 0.1f)));
            let _e198 = centre;
            let _e199 = frame;
            d = length((_e198 - _e199.eye.xyz));
            let _e205 = frame;
            let _e208 = frame;
            let _e211 = frame;
            let _e215 = d;
            s = smoothstep(_e205.world_fade.x, (_e208.world_fade.x + _e211.world_fade.y), _e215);
            let _e218 = frame;
            let _e221 = frame;
            let _e224 = d;
            e = smoothstep(_e218.world_fade.z, _e221.world_fade.w, _e224);
            let _e227 = s;
            let _e228 = e;
            v_fade = vec2<f32>(_e227, _e228);
            let _e230 = flags;
            if ((_e230 & kFlagLodNear) != 0u) {
                let _e234 = s;
                local = (_e234 >= 1f);
            } else {
                let _e237 = e;
                let _e240 = flags;
                let _e244 = s;
                local = ((_e237 >= 1f) || (((_e240 & kFlagLodFar) != 0u) && (_e244 <= 0f)));
            }
            let _e250 = local;
            hidden = _e250;
            let _e252 = hidden;
            if _e252 {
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
    let _e271 = flags;
    if ((_e271 & kFlagSky) != 0u) {
        {
            let _e275 = draw;
            let _e286 = in_position_1;
            dir = (mat3x3<f32>(_e275.model[0].xyz, _e275.model[1].xyz, _e275.model[2].xyz) * _e286);
            let _e289 = dir;
            v_position = _e289;
            v_normal = vec3(0f);
            v_uv0_ = vec2(0f);
            v_uv1_ = vec2(0f);
            v_uv2_ = vec2(0f);
            v_colour = vec4(1f);
            let _e300 = frame;
            let _e302 = frame;
            let _e305 = dir;
            let _e306 = (_e302.eye.xyz + _e305);
            gl_Position = (_e300.view_projection * vec4<f32>(_e306.x, _e306.y, _e306.z, 1f));
            if kReverseZ {
                local_1 = 0f;
            } else {
                let _e315 = gl_Position;
                local_1 = (_e315.w * 0.9999999f);
            }
            let _e320 = local_1;
            gl_Position.z = _e320;
            return;
        }
    }
    let _e321 = flags;
    let _e325 = draw;
    let _e331 = in_colour_1;
    let _e336 = in_colour_1;
    let _e341 = frame;
    if ((((((_e321 & kFlagVertexLit) != 0u) && (_e325.params.w > 0.75f)) && (_e331.w > 0.01f)) && (_e336.w < 0.22f)) && (_e341.sky_color.w < 0.08f)) {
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
    let _e364 = draw;
    let _e366 = in_pos;
    world = (_e364.model * vec4<f32>(_e366.x, _e366.y, _e366.z, 1f));
    let _e374 = draw;
    normal_matrix = mat3x3<f32>(_e374.model[0].xyz, _e374.model[1].xyz, _e374.model[2].xyz);
    let _e386 = flags;
    if ((_e386 & kFlagBillboard) != 0u) {
        {
            let _e390 = normal_matrix;
            let _e391 = in_normal_1;
            u = normalize((_e390 * _e391.xyz));
            let _e396 = frame;
            let _e399 = world;
            to_eye = (_e396.eye.xyz - _e399.xyz);
            let _e403 = to_eye;
            eye_dist = length(_e403);
            v_fade = vec2<f32>(1f, 0f);
            let _e409 = frame;
            if (_e409.world_fade.y > 0f) {
                {
                    let _e414 = flags;
                    is_distant_proxy = ((_e414 & kFlagLodFar) != 0u);
                    let _e419 = is_distant_proxy;
                    if _e419 {
                        let _e420 = frame;
                        local_2 = _e420.world_fade.z;
                    } else {
                        local_2 = 8f;
                    }
                    let _e425 = local_2;
                    near_start = _e425;
                    let _e427 = is_distant_proxy;
                    if _e427 {
                        let _e428 = frame;
                        let _e431 = frame;
                        local_3 = max(_e428.world_fade.w, (_e431.world_fade.z + 1f));
                    } else {
                        let _e437 = near_start;
                        let _e438 = frame;
                        local_3 = (_e437 + min(max(_e438.world_fade.y, 12f), 18f));
                    }
                    let _e447 = local_3;
                    near_end = _e447;
                    let _e449 = near_start;
                    let _e450 = near_end;
                    let _e451 = eye_dist;
                    s_1 = smoothstep(_e449, _e450, _e451);
                    let _e454 = frame;
                    far_end = clamp((_e454.world_fade.w * 3.1f), 820f, 2400f);
                    let _e463 = far_end;
                    let _e464 = frame;
                    far_start = (_e463 - max((_e464.world_fade.y * 8f), 180f));
                    let _e473 = far_start;
                    let _e474 = far_end;
                    let _e475 = eye_dist;
                    e_1 = smoothstep(_e473, _e474, _e475);
                    let _e478 = s_1;
                    let _e479 = e_1;
                    v_fade = vec2<f32>(_e478, _e479);
                    let _e481 = s_1;
                    let _e484 = e_1;
                    if ((_e481 <= 0.001f) || (_e484 >= 0.999f)) {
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
            let _e505 = u;
            let _e506 = to_eye;
            r = cross(_e505, _e506);
            let _e509 = r;
            len = length(_e509);
            let _e512 = len;
            if (_e512 > 0.0001f) {
                let _e515 = r;
                let _e516 = len;
                local_4 = (_e515 / vec3(_e516));
            } else {
                local_4 = vec3<f32>(1f, 0f, 0f);
            }
            let _e524 = local_4;
            r = _e524;
            let _e528 = frame;
            t_bb = _e528.env_basis_x.w;
            let _e532 = frame;
            wspd_bb = max(_e532.env_basis_y.w, 0.4f);
            let _e538 = frame;
            wamp_bb = clamp(_e538.env_basis_z.w, 0f, 0.85f);
            let _e545 = in_uv1_1;
            let _e549 = wamp_bb;
            if ((_e545.y > 0.01f) && (_e549 > 0.001f)) {
                {
                    let _e553 = t_bb;
                    let _e554 = wspd_bb;
                    let _e555 = dynamic_wind_xz(_e553, _e554);
                    w_xz = _e555;
                    let _e557 = frame;
                    let _e560 = w_xz;
                    let _e563 = frame;
                    let _e566 = w_xz;
                    wind_world = ((_e557.env_basis_x.xyz * _e560.x) + (_e563.env_basis_z.xyz * _e566.y));
                    let _e571 = wind_world;
                    let _e572 = u;
                    let _e573 = wind_world;
                    let _e574 = u;
                    wind_world = (_e571 - (_e572 * dot(_e573, _e574)));
                    let _e578 = wind_world;
                    wlen = length(_e578);
                    let _e581 = wlen;
                    if (_e581 > 0.0001f) {
                        let _e584 = wind_world;
                        let _e585 = wlen;
                        local_5 = (_e584 / vec3(_e585));
                    } else {
                        let _e588 = r;
                        local_5 = _e588;
                    }
                    let _e590 = local_5;
                    wind_dir = _e590;
                    let _e592 = u;
                    let _e593 = wind_dir;
                    wind_side = cross(_e592, _e593);
                    let _e596 = in_pos;
                    let _e598 = w_xz;
                    let _e602 = t_bb;
                    let _e603 = wspd_bb;
                    phase = (dot(_e596.xz, (_e598 * 0.2f)) - ((_e602 * _e603) * 1.15f));
                    let _e609 = phase;
                    let _e612 = phase;
                    gust = (sin(_e609) + (0.35f * sin(((_e612 * 2.3f) + 1.1f))));
                    let _e621 = phase;
                    cross_gust = (sin(((_e621 * 1.47f) + 2.4f)) * 0.22f);
                    let _e630 = wamp_bb;
                    let _e631 = in_uv1_1;
                    amp = (_e630 * min((_e631.y * 0.045f), 0.4f));
                    let _e639 = wind_dir;
                    let _e640 = gust;
                    let _e642 = wind_side;
                    let _e643 = cross_gust;
                    let _e646 = amp;
                    bb_sway = (((_e639 * _e640) + (_e642 * _e643)) * _e646);
                }
            }
            let _e648 = world;
            let _e650 = world;
            let _e652 = r;
            let _e653 = in_uv1_1;
            let _e656 = u;
            let _e657 = in_uv1_1;
            let _e661 = bb_sway;
            let _e663 = (_e650.xyz + (((_e652 * _e653.x) + (_e656 * _e657.y)) + _e661));
            world.x = _e663.x;
            world.y = _e663.y;
            world.z = _e663.z;
            let _e670 = world;
            v_position = _e670.xyz;
            let _e672 = u;
            let _e675 = to_eye;
            v_normal = normalize(((_e672 * 0.65f) + (normalize((_e675 + vec3<f32>(0f, 0.001f, 0f))) * 0.35f)));
            let _e686 = in_uv0_1;
            v_uv0_ = _e686;
            let _e687 = in_uv1_1;
            v_uv1_ = _e687;
            v_uv2_ = vec2(0f);
            let _e690 = in_colour_1;
            v_colour = _e690;
            let _e691 = frame;
            let _e693 = world;
            gl_Position = (_e691.view_projection * _e693);
            return;
        }
    }
    let _e695 = world;
    v_position = _e695.xyz;
    let _e697 = in_normal_1;
    let _e699 = in_normal_1;
    if (dot(_e697.xyz, _e699.xyz) > 0.01f) {
        let _e704 = normal_matrix;
        let _e705 = in_normal_1;
        local_6 = (_e704 * _e705.xyz);
    } else {
        local_6 = vec3(0f);
    }
    let _e711 = local_6;
    v_normal = _e711;
    let _e712 = draw;
    blend_v = u32((_e712.params.x + 0.5f));
    let _e719 = flags;
    if ((_e719 & kFlagAnimFlag) != 0u) {
        {
            let _e723 = frame;
            t = _e723.env_basis_x.w;
            let _e727 = frame;
            wspd = clamp(max(_e727.env_basis_y.w, 0.8f), 0.8f, 2.2f);
            let _e736 = frame;
            wamp = clamp(_e736.env_basis_z.w, 0.05f, 0.45f);
            let _e743 = t;
            let _e744 = wspd;
            let _e745 = dynamic_wind_xz(_e743, _e744);
            w_xz_1 = _e745;
            let _e747 = in_uv0_1;
            let _e754 = in_colour_1;
            let _e756 = in_uv0_1;
            pin = (clamp(_e747.x, 0f, 1f) * smoothstep(0f, 0.25f, max(_e754.w, _e756.x)));
            let _e762 = in_pos;
            let _e764 = w_xz_1;
            let _e769 = w_xz_1;
            phase_1 = dot(_e762.xyz, vec3<f32>((_e764.x * 1.35f), 0.65f, (_e769.y * 1.35f)));
            let _e776 = t;
            let _e778 = wspd;
            let _e783 = phase_1;
            let _e787 = t;
            let _e790 = phase_1;
            wave = (sin(((_e776 * (2.6f + (_e778 * 1.4f))) - _e783)) + (0.25f * sin(((_e787 * 5.4f) - (_e790 * 1.6f)))));
            let _e798 = v_normal;
            let _e801 = v_normal;
            horiz_n = vec3<f32>(_e798.x, 0f, _e801.z);
            let _e805 = frame;
            let _e808 = w_xz_1;
            let _e811 = frame;
            let _e814 = w_xz_1;
            fallback_dir = normalize(((_e805.env_basis_x.xyz * _e808.x) + (_e811.env_basis_z.xyz * _e814.y)));
            let _e820 = horiz_n;
            if (length(_e820) > 0.15f) {
                let _e824 = horiz_n;
                local_7 = normalize(_e824);
            } else {
                let _e826 = fallback_dir;
                local_7 = _e826;
            }
            let _e828 = local_7;
            wave_dir = _e828;
            let _e830 = world;
            let _e832 = world;
            let _e834 = wave_dir;
            let _e835 = wave;
            let _e836 = pin;
            let _e839 = wamp;
            let _e845 = (_e832.xyz + (_e834 * ((_e835 * _e836) * (0.04f + (_e839 * 0.12f)))));
            world.x = _e845.x;
            world.y = _e845.y;
            world.z = _e845.z;
            let _e852 = world;
            v_position = _e852.xyz;
        }
    } else {
        let _e854 = flags;
        if ((_e854 & kFlagGrass) != 0u) {
            {
                let _e858 = frame;
                t_1 = _e858.env_basis_x.w;
                let _e862 = frame;
                wspd_1 = max(_e862.env_basis_y.w, 0.8f);
                let _e868 = frame;
                wamp_1 = clamp(_e868.env_basis_z.w, 0.05f, 0.5f);
                let _e875 = t_1;
                let _e876 = wspd_1;
                let _e877 = dynamic_wind_xz(_e875, _e876);
                w_xz_2 = _e877;
                let _e879 = w_xz_2;
                let _e882 = w_xz_2;
                w_perp = vec2<f32>(-(_e879.y), _e882.x);
                let _e887 = in_uv0_1;
                tip = clamp((1f - _e887.y), 0f, 1f);
                let _e894 = in_pos;
                let _e896 = w_xz_2;
                let _e899 = w_perp;
                let _e904 = t_1;
                let _e906 = wspd_1;
                phase_2 = (dot(_e894.xz, ((_e896 * 0.42f) + (_e899 * 0.11f))) - (_e904 * (1.8f + _e906)));
                let _e911 = phase_2;
                let _e914 = phase_2;
                gust_1 = (sin(_e911) + (0.3f * sin(((_e914 * 2.1f) + 1.3f))));
                let _e923 = phase_2;
                cross_sway = (sin(((_e923 * 1.55f) + 2.1f)) * 0.25f);
                let _e933 = wamp_1;
                let _e937 = tip;
                amp_1 = ((0.06f + (_e933 * 0.25f)) * _e937);
                let _e940 = frame;
                let _e943 = w_xz_2;
                let _e946 = frame;
                let _e949 = w_xz_2;
                wind_main = ((_e940.env_basis_x.xyz * _e943.x) + (_e946.env_basis_z.xyz * _e949.y));
                let _e954 = frame;
                let _e957 = w_perp;
                let _e960 = frame;
                let _e963 = w_perp;
                wind_cross = ((_e954.env_basis_x.xyz * _e957.x) + (_e960.env_basis_z.xyz * _e963.y));
                let _e968 = world;
                let _e970 = world;
                let _e972 = wind_main;
                let _e973 = gust_1;
                let _e975 = wind_cross;
                let _e976 = cross_sway;
                let _e979 = amp_1;
                let _e981 = (_e970.xyz + (((_e972 * _e973) + (_e975 * _e976)) * _e979));
                world.x = _e981.x;
                world.y = _e981.y;
                world.z = _e981.z;
                let _e988 = world;
                v_position = _e988.xyz;
            }
        } else {
            let _e990 = blend_v;
            let _e993 = flags;
            let _e1003 = flags;
            if (((_e990 == 1u) && ((_e993 & 896u) != 0u)) && ((_e1003 & kFlagWater) == 0u)) {
                {
                    let _e1008 = in_centre_1;
                    rel_y = (-(f32(_e1008.y)) * 0.1f);
                    let _e1015 = frame;
                    wamp_2 = clamp(_e1015.env_basis_z.w, 0f, 0.65f);
                    let _e1022 = rel_y;
                    let _e1025 = wamp_2;
                    if ((_e1022 > 1.2f) && (_e1025 > 0.001f)) {
                        {
                            let _e1029 = frame;
                            t_2 = _e1029.env_basis_x.w;
                            let _e1033 = frame;
                            wspd_2 = max(_e1033.env_basis_y.w, 0.5f);
                            let _e1039 = t_2;
                            let _e1040 = wspd_2;
                            let _e1041 = dynamic_wind_xz(_e1039, _e1040);
                            w_xz_3 = _e1041;
                            let _e1043 = w_xz_3;
                            let _e1046 = w_xz_3;
                            w_perp_1 = vec2<f32>(-(_e1043.y), _e1046.x);
                            let _e1052 = rel_y;
                            height_w = smoothstep(1.2f, 8.5f, _e1052);
                            let _e1055 = in_pos;
                            let _e1056 = in_centre_1;
                            prop_base = (_e1055 + (vec3<f32>(_e1056.xyz) * 0.1f));
                            let _e1063 = prop_base;
                            let _e1065 = w_xz_3;
                            let _e1069 = t_2;
                            let _e1070 = wspd_2;
                            trunk_phase = (dot(_e1063.xz, (_e1065 * 0.18f)) - ((_e1069 * _e1070) * 1.1f));
                            let _e1076 = in_pos;
                            let _e1083 = t_2;
                            let _e1085 = wspd_2;
                            leaf_phase = (dot(_e1076.xyz, vec3<f32>(1.9f, 1.3f, 1.7f)) - (_e1083 * (2.8f + (_e1085 * 1.6f))));
                            let _e1092 = trunk_phase;
                            let _e1095 = trunk_phase;
                            let _e1103 = rel_y;
                            main_sway = ((sin(_e1092) + (0.3f * sin(((_e1095 * 2.17f) + 0.9f)))) * min((_e1103 * 0.024f), 0.22f));
                            let _e1110 = leaf_phase;
                            leaf_flutter = (sin(_e1110) * 0.032f);
                            let _e1115 = frame;
                            let _e1118 = w_xz_3;
                            let _e1121 = frame;
                            let _e1124 = w_xz_3;
                            wind_main_1 = ((_e1115.env_basis_x.xyz * _e1118.x) + (_e1121.env_basis_z.xyz * _e1124.y));
                            let _e1129 = frame;
                            let _e1132 = w_perp_1;
                            let _e1135 = frame;
                            let _e1138 = w_perp_1;
                            wind_cross_1 = ((_e1129.env_basis_x.xyz * _e1132.x) + (_e1135.env_basis_z.xyz * _e1138.y));
                            let _e1143 = world;
                            let _e1145 = world;
                            let _e1147 = wind_main_1;
                            let _e1148 = main_sway;
                            let _e1150 = wind_cross_1;
                            let _e1151 = leaf_flutter;
                            let _e1154 = height_w;
                            let _e1155 = wamp_2;
                            let _e1160 = (_e1145.xyz + (((_e1147 * _e1148) + (_e1150 * _e1151)) * (_e1154 * min(_e1155, 0.55f))));
                            world.x = _e1160.x;
                            world.y = _e1160.y;
                            world.z = _e1160.z;
                            let _e1167 = world;
                            v_position = _e1167.xyz;
                        }
                    }
                }
            }
        }
    }
    let _e1169 = in_uv0_1;
    v_uv0_ = _e1169;
    let _e1170 = flags;
    if ((_e1170 & kFlagWater) != 0u) {
        let _e1174 = in_pos;
        local_8 = _e1174.xz;
    } else {
        let _e1176 = in_uv1_1;
        local_8 = _e1176;
    }
    let _e1178 = local_8;
    v_uv1_ = _e1178;
    let _e1179 = in_uv2_1;
    v_uv2_ = _e1179;
    let _e1180 = in_colour_1;
    v_colour = _e1180;
    let _e1181 = world;
    placed = _e1181;
    let _e1183 = draw;
    if (_e1183.params.z > 0.5f) {
        {
            let _e1188 = world;
            let _e1190 = frame;
            ray = (_e1188.xyz - _e1190.eye.xyz);
            let _e1195 = ray;
            dist = length(_e1195);
            let _e1198 = draw;
            if (_e1198.params.z > 1.5f) {
                local_9 = 0.08f;
            } else {
                let _e1208 = dist;
                local_9 = mix(0.02f, 0.008f, smoothstep(250f, 500f, _e1208));
            }
            let _e1212 = local_9;
            far_push = _e1212;
            let _e1214 = draw;
            if (_e1214.params.z > 1.5f) {
                local_10 = 500f;
            } else {
                local_10 = 0f;
            }
            let _e1222 = local_10;
            min_dist = _e1222;
            let _e1225 = far_push;
            let _e1227 = min_dist;
            let _e1228 = dist;
            scale = max((1f + _e1225), (_e1227 / max(_e1228, 0.5f)));
            let _e1234 = placed;
            let _e1236 = frame;
            let _e1239 = ray;
            let _e1240 = scale;
            let _e1242 = (_e1236.eye.xyz + (_e1239 * _e1240));
            placed.x = _e1242.x;
            placed.y = _e1242.y;
            placed.z = _e1242.z;
        }
    }
    let _e1249 = frame;
    let _e1251 = placed;
    gl_Position = (_e1249.view_projection * _e1251);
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
