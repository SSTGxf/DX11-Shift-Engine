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
    let _e325 = in_colour_1;
    let _e330 = in_colour_1;
    let _e335 = frame;
    if (((((_e321 & kFlagVertexLit) != 0u) && (_e325.w > 0.01f)) && (_e330.w < 0.22f)) && (_e335.sky_color.w < 0.08f)) {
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
    let _e358 = draw;
    let _e360 = in_pos;
    world = (_e358.model * vec4<f32>(_e360.x, _e360.y, _e360.z, 1f));
    let _e368 = draw;
    normal_matrix = mat3x3<f32>(_e368.model[0].xyz, _e368.model[1].xyz, _e368.model[2].xyz);
    let _e380 = flags;
    if ((_e380 & kFlagBillboard) != 0u) {
        {
            let _e384 = normal_matrix;
            let _e385 = in_normal_1;
            u = normalize((_e384 * _e385.xyz));
            let _e390 = frame;
            let _e393 = world;
            to_eye = (_e390.eye.xyz - _e393.xyz);
            let _e397 = to_eye;
            eye_dist = length(_e397);
            v_fade = vec2<f32>(1f, 0f);
            let _e403 = frame;
            if (_e403.world_fade.y > 0f) {
                {
                    let _e408 = flags;
                    is_distant_proxy = ((_e408 & kFlagLodFar) != 0u);
                    let _e413 = is_distant_proxy;
                    if _e413 {
                        let _e414 = frame;
                        local_2 = _e414.world_fade.z;
                    } else {
                        local_2 = 8f;
                    }
                    let _e419 = local_2;
                    near_start = _e419;
                    let _e421 = is_distant_proxy;
                    if _e421 {
                        let _e422 = frame;
                        let _e425 = frame;
                        local_3 = max(_e422.world_fade.w, (_e425.world_fade.z + 1f));
                    } else {
                        let _e431 = near_start;
                        let _e432 = frame;
                        local_3 = (_e431 + min(max(_e432.world_fade.y, 12f), 18f));
                    }
                    let _e441 = local_3;
                    near_end = _e441;
                    let _e443 = near_start;
                    let _e444 = near_end;
                    let _e445 = eye_dist;
                    s_1 = smoothstep(_e443, _e444, _e445);
                    let _e448 = frame;
                    far_end = clamp((_e448.world_fade.w * 3.1f), 820f, 2400f);
                    let _e457 = far_end;
                    let _e458 = frame;
                    far_start = (_e457 - max((_e458.world_fade.y * 8f), 180f));
                    let _e467 = far_start;
                    let _e468 = far_end;
                    let _e469 = eye_dist;
                    e_1 = smoothstep(_e467, _e468, _e469);
                    let _e472 = s_1;
                    let _e473 = e_1;
                    v_fade = vec2<f32>(_e472, _e473);
                    let _e475 = s_1;
                    let _e478 = e_1;
                    if ((_e475 <= 0.001f) || (_e478 >= 0.999f)) {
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
            let _e499 = u;
            let _e500 = to_eye;
            r = cross(_e499, _e500);
            let _e503 = r;
            len = length(_e503);
            let _e506 = len;
            if (_e506 > 0.0001f) {
                let _e509 = r;
                let _e510 = len;
                local_4 = (_e509 / vec3(_e510));
            } else {
                local_4 = vec3<f32>(1f, 0f, 0f);
            }
            let _e518 = local_4;
            r = _e518;
            let _e522 = frame;
            t_bb = _e522.env_basis_x.w;
            let _e526 = frame;
            wspd_bb = max(_e526.env_basis_y.w, 0.4f);
            let _e532 = frame;
            wamp_bb = clamp(_e532.env_basis_z.w, 0f, 0.85f);
            let _e539 = in_uv1_1;
            let _e543 = wamp_bb;
            if ((_e539.y > 0.01f) && (_e543 > 0.001f)) {
                {
                    let _e547 = t_bb;
                    let _e548 = wspd_bb;
                    let _e549 = dynamic_wind_xz(_e547, _e548);
                    w_xz = _e549;
                    let _e551 = frame;
                    let _e554 = w_xz;
                    let _e557 = frame;
                    let _e560 = w_xz;
                    wind_world = ((_e551.env_basis_x.xyz * _e554.x) + (_e557.env_basis_z.xyz * _e560.y));
                    let _e565 = wind_world;
                    let _e566 = u;
                    let _e567 = wind_world;
                    let _e568 = u;
                    wind_world = (_e565 - (_e566 * dot(_e567, _e568)));
                    let _e572 = wind_world;
                    wlen = length(_e572);
                    let _e575 = wlen;
                    if (_e575 > 0.0001f) {
                        let _e578 = wind_world;
                        let _e579 = wlen;
                        local_5 = (_e578 / vec3(_e579));
                    } else {
                        let _e582 = r;
                        local_5 = _e582;
                    }
                    let _e584 = local_5;
                    wind_dir = _e584;
                    let _e586 = u;
                    let _e587 = wind_dir;
                    wind_side = cross(_e586, _e587);
                    let _e590 = in_pos;
                    let _e592 = w_xz;
                    let _e596 = t_bb;
                    let _e597 = wspd_bb;
                    phase = (dot(_e590.xz, (_e592 * 0.2f)) - ((_e596 * _e597) * 1.15f));
                    let _e603 = phase;
                    let _e606 = phase;
                    gust = (sin(_e603) + (0.35f * sin(((_e606 * 2.3f) + 1.1f))));
                    let _e615 = phase;
                    cross_gust = (sin(((_e615 * 1.47f) + 2.4f)) * 0.22f);
                    let _e624 = wamp_bb;
                    let _e625 = in_uv1_1;
                    amp = (_e624 * min((_e625.y * 0.045f), 0.4f));
                    let _e633 = wind_dir;
                    let _e634 = gust;
                    let _e636 = wind_side;
                    let _e637 = cross_gust;
                    let _e640 = amp;
                    bb_sway = (((_e633 * _e634) + (_e636 * _e637)) * _e640);
                }
            }
            let _e642 = world;
            let _e644 = world;
            let _e646 = r;
            let _e647 = in_uv1_1;
            let _e650 = u;
            let _e651 = in_uv1_1;
            let _e655 = bb_sway;
            let _e657 = (_e644.xyz + (((_e646 * _e647.x) + (_e650 * _e651.y)) + _e655));
            world.x = _e657.x;
            world.y = _e657.y;
            world.z = _e657.z;
            let _e664 = world;
            v_position = _e664.xyz;
            let _e666 = u;
            let _e669 = to_eye;
            v_normal = normalize(((_e666 * 0.65f) + (normalize((_e669 + vec3<f32>(0f, 0.001f, 0f))) * 0.35f)));
            let _e680 = in_uv0_1;
            v_uv0_ = _e680;
            let _e681 = in_uv1_1;
            v_uv1_ = _e681;
            v_uv2_ = vec2(0f);
            let _e684 = in_colour_1;
            v_colour = _e684;
            let _e685 = frame;
            let _e687 = world;
            gl_Position = (_e685.view_projection * _e687);
            return;
        }
    }
    let _e689 = world;
    v_position = _e689.xyz;
    let _e691 = in_normal_1;
    let _e693 = in_normal_1;
    if (dot(_e691.xyz, _e693.xyz) > 0.01f) {
        let _e698 = normal_matrix;
        let _e699 = in_normal_1;
        local_6 = (_e698 * _e699.xyz);
    } else {
        local_6 = vec3(0f);
    }
    let _e705 = local_6;
    v_normal = _e705;
    let _e706 = draw;
    blend_v = u32((_e706.params.x + 0.5f));
    let _e713 = flags;
    if ((_e713 & kFlagAnimFlag) != 0u) {
        {
            let _e717 = frame;
            t = _e717.env_basis_x.w;
            let _e721 = frame;
            wspd = clamp(max(_e721.env_basis_y.w, 0.8f), 0.8f, 2.2f);
            let _e730 = frame;
            wamp = clamp(_e730.env_basis_z.w, 0.05f, 0.45f);
            let _e737 = t;
            let _e738 = wspd;
            let _e739 = dynamic_wind_xz(_e737, _e738);
            w_xz_1 = _e739;
            let _e741 = in_uv0_1;
            let _e748 = in_colour_1;
            let _e750 = in_uv0_1;
            pin = (clamp(_e741.x, 0f, 1f) * smoothstep(0f, 0.25f, max(_e748.w, _e750.x)));
            let _e756 = in_pos;
            let _e758 = w_xz_1;
            let _e763 = w_xz_1;
            phase_1 = dot(_e756.xyz, vec3<f32>((_e758.x * 1.35f), 0.65f, (_e763.y * 1.35f)));
            let _e770 = t;
            let _e772 = wspd;
            let _e777 = phase_1;
            let _e781 = t;
            let _e784 = phase_1;
            wave = (sin(((_e770 * (2.6f + (_e772 * 1.4f))) - _e777)) + (0.25f * sin(((_e781 * 5.4f) - (_e784 * 1.6f)))));
            let _e792 = v_normal;
            let _e795 = v_normal;
            horiz_n = vec3<f32>(_e792.x, 0f, _e795.z);
            let _e799 = frame;
            let _e802 = w_xz_1;
            let _e805 = frame;
            let _e808 = w_xz_1;
            fallback_dir = normalize(((_e799.env_basis_x.xyz * _e802.x) + (_e805.env_basis_z.xyz * _e808.y)));
            let _e814 = horiz_n;
            if (length(_e814) > 0.15f) {
                let _e818 = horiz_n;
                local_7 = normalize(_e818);
            } else {
                let _e820 = fallback_dir;
                local_7 = _e820;
            }
            let _e822 = local_7;
            wave_dir = _e822;
            let _e824 = world;
            let _e826 = world;
            let _e828 = wave_dir;
            let _e829 = wave;
            let _e830 = pin;
            let _e833 = wamp;
            let _e839 = (_e826.xyz + (_e828 * ((_e829 * _e830) * (0.04f + (_e833 * 0.12f)))));
            world.x = _e839.x;
            world.y = _e839.y;
            world.z = _e839.z;
            let _e846 = world;
            v_position = _e846.xyz;
        }
    } else {
        let _e848 = flags;
        if ((_e848 & kFlagGrass) != 0u) {
            {
                let _e852 = frame;
                t_1 = _e852.env_basis_x.w;
                let _e856 = frame;
                wspd_1 = max(_e856.env_basis_y.w, 0.8f);
                let _e862 = frame;
                wamp_1 = clamp(_e862.env_basis_z.w, 0.05f, 0.5f);
                let _e869 = t_1;
                let _e870 = wspd_1;
                let _e871 = dynamic_wind_xz(_e869, _e870);
                w_xz_2 = _e871;
                let _e873 = w_xz_2;
                let _e876 = w_xz_2;
                w_perp = vec2<f32>(-(_e873.y), _e876.x);
                let _e881 = in_uv0_1;
                tip = clamp((1f - _e881.y), 0f, 1f);
                let _e888 = in_pos;
                let _e890 = w_xz_2;
                let _e893 = w_perp;
                let _e898 = t_1;
                let _e900 = wspd_1;
                phase_2 = (dot(_e888.xz, ((_e890 * 0.42f) + (_e893 * 0.11f))) - (_e898 * (1.8f + _e900)));
                let _e905 = phase_2;
                let _e908 = phase_2;
                gust_1 = (sin(_e905) + (0.3f * sin(((_e908 * 2.1f) + 1.3f))));
                let _e917 = phase_2;
                cross_sway = (sin(((_e917 * 1.55f) + 2.1f)) * 0.25f);
                let _e927 = wamp_1;
                let _e931 = tip;
                amp_1 = ((0.06f + (_e927 * 0.25f)) * _e931);
                let _e934 = frame;
                let _e937 = w_xz_2;
                let _e940 = frame;
                let _e943 = w_xz_2;
                wind_main = ((_e934.env_basis_x.xyz * _e937.x) + (_e940.env_basis_z.xyz * _e943.y));
                let _e948 = frame;
                let _e951 = w_perp;
                let _e954 = frame;
                let _e957 = w_perp;
                wind_cross = ((_e948.env_basis_x.xyz * _e951.x) + (_e954.env_basis_z.xyz * _e957.y));
                let _e962 = world;
                let _e964 = world;
                let _e966 = wind_main;
                let _e967 = gust_1;
                let _e969 = wind_cross;
                let _e970 = cross_sway;
                let _e973 = amp_1;
                let _e975 = (_e964.xyz + (((_e966 * _e967) + (_e969 * _e970)) * _e973));
                world.x = _e975.x;
                world.y = _e975.y;
                world.z = _e975.z;
                let _e982 = world;
                v_position = _e982.xyz;
            }
        } else {
            let _e984 = blend_v;
            let _e987 = flags;
            let _e997 = flags;
            if (((_e984 == 1u) && ((_e987 & 896u) != 0u)) && ((_e997 & kFlagWater) == 0u)) {
                {
                    let _e1002 = in_centre_1;
                    rel_y = (-(f32(_e1002.y)) * 0.1f);
                    let _e1009 = frame;
                    wamp_2 = clamp(_e1009.env_basis_z.w, 0f, 0.65f);
                    let _e1016 = rel_y;
                    let _e1019 = wamp_2;
                    if ((_e1016 > 1.2f) && (_e1019 > 0.001f)) {
                        {
                            let _e1023 = frame;
                            t_2 = _e1023.env_basis_x.w;
                            let _e1027 = frame;
                            wspd_2 = max(_e1027.env_basis_y.w, 0.5f);
                            let _e1033 = t_2;
                            let _e1034 = wspd_2;
                            let _e1035 = dynamic_wind_xz(_e1033, _e1034);
                            w_xz_3 = _e1035;
                            let _e1037 = w_xz_3;
                            let _e1040 = w_xz_3;
                            w_perp_1 = vec2<f32>(-(_e1037.y), _e1040.x);
                            let _e1046 = rel_y;
                            height_w = smoothstep(1.2f, 8.5f, _e1046);
                            let _e1049 = in_pos;
                            let _e1050 = in_centre_1;
                            prop_base = (_e1049 + (vec3<f32>(_e1050.xyz) * 0.1f));
                            let _e1057 = prop_base;
                            let _e1059 = w_xz_3;
                            let _e1063 = t_2;
                            let _e1064 = wspd_2;
                            trunk_phase = (dot(_e1057.xz, (_e1059 * 0.18f)) - ((_e1063 * _e1064) * 1.1f));
                            let _e1070 = in_pos;
                            let _e1077 = t_2;
                            let _e1079 = wspd_2;
                            leaf_phase = (dot(_e1070.xyz, vec3<f32>(1.9f, 1.3f, 1.7f)) - (_e1077 * (2.8f + (_e1079 * 1.6f))));
                            let _e1086 = trunk_phase;
                            let _e1089 = trunk_phase;
                            let _e1097 = rel_y;
                            main_sway = ((sin(_e1086) + (0.3f * sin(((_e1089 * 2.17f) + 0.9f)))) * min((_e1097 * 0.024f), 0.22f));
                            let _e1104 = leaf_phase;
                            leaf_flutter = (sin(_e1104) * 0.032f);
                            let _e1109 = frame;
                            let _e1112 = w_xz_3;
                            let _e1115 = frame;
                            let _e1118 = w_xz_3;
                            wind_main_1 = ((_e1109.env_basis_x.xyz * _e1112.x) + (_e1115.env_basis_z.xyz * _e1118.y));
                            let _e1123 = frame;
                            let _e1126 = w_perp_1;
                            let _e1129 = frame;
                            let _e1132 = w_perp_1;
                            wind_cross_1 = ((_e1123.env_basis_x.xyz * _e1126.x) + (_e1129.env_basis_z.xyz * _e1132.y));
                            let _e1137 = world;
                            let _e1139 = world;
                            let _e1141 = wind_main_1;
                            let _e1142 = main_sway;
                            let _e1144 = wind_cross_1;
                            let _e1145 = leaf_flutter;
                            let _e1148 = height_w;
                            let _e1149 = wamp_2;
                            let _e1154 = (_e1139.xyz + (((_e1141 * _e1142) + (_e1144 * _e1145)) * (_e1148 * min(_e1149, 0.55f))));
                            world.x = _e1154.x;
                            world.y = _e1154.y;
                            world.z = _e1154.z;
                            let _e1161 = world;
                            v_position = _e1161.xyz;
                        }
                    }
                }
            }
        }
    }
    let _e1163 = in_uv0_1;
    v_uv0_ = _e1163;
    let _e1164 = flags;
    if ((_e1164 & kFlagWater) != 0u) {
        let _e1168 = in_pos;
        local_8 = _e1168.xz;
    } else {
        let _e1170 = in_uv1_1;
        local_8 = _e1170;
    }
    let _e1172 = local_8;
    v_uv1_ = _e1172;
    let _e1173 = in_uv2_1;
    v_uv2_ = _e1173;
    let _e1174 = in_colour_1;
    v_colour = _e1174;
    let _e1175 = world;
    placed = _e1175;
    let _e1177 = draw;
    if (_e1177.params.z > 0.5f) {
        {
            let _e1182 = world;
            let _e1184 = frame;
            ray = (_e1182.xyz - _e1184.eye.xyz);
            let _e1189 = ray;
            dist = length(_e1189);
            let _e1192 = draw;
            if (_e1192.params.z > 1.5f) {
                local_9 = 0.08f;
            } else {
                let _e1202 = dist;
                local_9 = mix(0.02f, 0.008f, smoothstep(250f, 500f, _e1202));
            }
            let _e1206 = local_9;
            far_push = _e1206;
            let _e1208 = draw;
            if (_e1208.params.z > 1.5f) {
                local_10 = 500f;
            } else {
                local_10 = 0f;
            }
            let _e1216 = local_10;
            min_dist = _e1216;
            let _e1219 = far_push;
            let _e1221 = min_dist;
            let _e1222 = dist;
            scale = max((1f + _e1219), (_e1221 / max(_e1222, 0.5f)));
            let _e1228 = placed;
            let _e1230 = frame;
            let _e1233 = ray;
            let _e1234 = scale;
            let _e1236 = (_e1230.eye.xyz + (_e1233 * _e1234));
            placed.x = _e1236.x;
            placed.y = _e1236.y;
            placed.z = _e1236.z;
        }
    }
    let _e1243 = frame;
    let _e1245 = placed;
    gl_Position = (_e1243.view_projection * _e1245);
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
