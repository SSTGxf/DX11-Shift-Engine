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
                    far_end = max((_e448.world_fade.w * 4.5f), 1750f);
                    let _e456 = far_end;
                    let _e457 = frame;
                    far_start = (_e456 - max((_e457.world_fade.y * 8f), 180f));
                    let _e466 = far_start;
                    let _e467 = far_end;
                    let _e468 = eye_dist;
                    e_1 = smoothstep(_e466, _e467, _e468);
                    let _e471 = s_1;
                    let _e472 = e_1;
                    v_fade = vec2<f32>(_e471, _e472);
                    let _e474 = s_1;
                    let _e477 = e_1;
                    if ((_e474 <= 0.001f) || (_e477 >= 0.999f)) {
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
            let _e498 = u;
            let _e499 = to_eye;
            r = cross(_e498, _e499);
            let _e502 = r;
            len = length(_e502);
            let _e505 = len;
            if (_e505 > 0.0001f) {
                let _e508 = r;
                let _e509 = len;
                local_4 = (_e508 / vec3(_e509));
            } else {
                local_4 = vec3<f32>(1f, 0f, 0f);
            }
            let _e517 = local_4;
            r = _e517;
            let _e521 = frame;
            t_bb = _e521.env_basis_x.w;
            let _e525 = frame;
            wspd_bb = max(_e525.env_basis_y.w, 0.4f);
            let _e531 = frame;
            wamp_bb = clamp(_e531.env_basis_z.w, 0f, 0.85f);
            let _e538 = in_uv1_1;
            let _e542 = wamp_bb;
            if ((_e538.y > 0.01f) && (_e542 > 0.001f)) {
                {
                    let _e546 = t_bb;
                    let _e547 = wspd_bb;
                    let _e548 = dynamic_wind_xz(_e546, _e547);
                    w_xz = _e548;
                    let _e550 = frame;
                    let _e553 = w_xz;
                    let _e556 = frame;
                    let _e559 = w_xz;
                    wind_world = ((_e550.env_basis_x.xyz * _e553.x) + (_e556.env_basis_z.xyz * _e559.y));
                    let _e564 = wind_world;
                    let _e565 = u;
                    let _e566 = wind_world;
                    let _e567 = u;
                    wind_world = (_e564 - (_e565 * dot(_e566, _e567)));
                    let _e571 = wind_world;
                    wlen = length(_e571);
                    let _e574 = wlen;
                    if (_e574 > 0.0001f) {
                        let _e577 = wind_world;
                        let _e578 = wlen;
                        local_5 = (_e577 / vec3(_e578));
                    } else {
                        let _e581 = r;
                        local_5 = _e581;
                    }
                    let _e583 = local_5;
                    wind_dir = _e583;
                    let _e585 = u;
                    let _e586 = wind_dir;
                    wind_side = cross(_e585, _e586);
                    let _e589 = in_pos;
                    let _e591 = w_xz;
                    let _e595 = t_bb;
                    let _e596 = wspd_bb;
                    phase = (dot(_e589.xz, (_e591 * 0.2f)) - ((_e595 * _e596) * 1.15f));
                    let _e602 = phase;
                    let _e605 = phase;
                    gust = (sin(_e602) + (0.35f * sin(((_e605 * 2.3f) + 1.1f))));
                    let _e614 = phase;
                    cross_gust = (sin(((_e614 * 1.47f) + 2.4f)) * 0.22f);
                    let _e623 = wamp_bb;
                    let _e624 = in_uv1_1;
                    amp = (_e623 * min((_e624.y * 0.045f), 0.4f));
                    let _e632 = wind_dir;
                    let _e633 = gust;
                    let _e635 = wind_side;
                    let _e636 = cross_gust;
                    let _e639 = amp;
                    bb_sway = (((_e632 * _e633) + (_e635 * _e636)) * _e639);
                }
            }
            let _e641 = world;
            let _e643 = world;
            let _e645 = r;
            let _e646 = in_uv1_1;
            let _e649 = u;
            let _e650 = in_uv1_1;
            let _e654 = bb_sway;
            let _e656 = (_e643.xyz + (((_e645 * _e646.x) + (_e649 * _e650.y)) + _e654));
            world.x = _e656.x;
            world.y = _e656.y;
            world.z = _e656.z;
            let _e663 = world;
            v_position = _e663.xyz;
            let _e665 = u;
            let _e668 = to_eye;
            v_normal = normalize(((_e665 * 0.65f) + (normalize((_e668 + vec3<f32>(0f, 0.001f, 0f))) * 0.35f)));
            let _e679 = in_uv0_1;
            v_uv0_ = _e679;
            let _e680 = in_uv1_1;
            v_uv1_ = _e680;
            v_uv2_ = vec2(0f);
            let _e683 = in_colour_1;
            v_colour = _e683;
            let _e684 = frame;
            let _e686 = world;
            gl_Position = (_e684.view_projection * _e686);
            return;
        }
    }
    let _e688 = world;
    v_position = _e688.xyz;
    let _e690 = in_normal_1;
    let _e692 = in_normal_1;
    if (dot(_e690.xyz, _e692.xyz) > 0.01f) {
        let _e697 = normal_matrix;
        let _e698 = in_normal_1;
        local_6 = (_e697 * _e698.xyz);
    } else {
        local_6 = vec3(0f);
    }
    let _e704 = local_6;
    v_normal = _e704;
    let _e705 = draw;
    blend_v = u32((_e705.params.x + 0.5f));
    let _e712 = flags;
    if ((_e712 & kFlagAnimFlag) != 0u) {
        {
            let _e716 = frame;
            t = _e716.env_basis_x.w;
            let _e720 = frame;
            wspd = clamp(max(_e720.env_basis_y.w, 0.8f), 0.8f, 2.2f);
            let _e729 = frame;
            wamp = clamp(_e729.env_basis_z.w, 0.05f, 0.45f);
            let _e736 = t;
            let _e737 = wspd;
            let _e738 = dynamic_wind_xz(_e736, _e737);
            w_xz_1 = _e738;
            let _e740 = in_uv0_1;
            let _e747 = in_colour_1;
            let _e749 = in_uv0_1;
            pin = (clamp(_e740.x, 0f, 1f) * smoothstep(0f, 0.25f, max(_e747.w, _e749.x)));
            let _e755 = in_pos;
            let _e757 = w_xz_1;
            let _e762 = w_xz_1;
            phase_1 = dot(_e755.xyz, vec3<f32>((_e757.x * 1.35f), 0.65f, (_e762.y * 1.35f)));
            let _e769 = t;
            let _e771 = wspd;
            let _e776 = phase_1;
            let _e780 = t;
            let _e783 = phase_1;
            wave = (sin(((_e769 * (2.6f + (_e771 * 1.4f))) - _e776)) + (0.25f * sin(((_e780 * 5.4f) - (_e783 * 1.6f)))));
            let _e791 = v_normal;
            let _e794 = v_normal;
            horiz_n = vec3<f32>(_e791.x, 0f, _e794.z);
            let _e798 = frame;
            let _e801 = w_xz_1;
            let _e804 = frame;
            let _e807 = w_xz_1;
            fallback_dir = normalize(((_e798.env_basis_x.xyz * _e801.x) + (_e804.env_basis_z.xyz * _e807.y)));
            let _e813 = horiz_n;
            if (length(_e813) > 0.15f) {
                let _e817 = horiz_n;
                local_7 = normalize(_e817);
            } else {
                let _e819 = fallback_dir;
                local_7 = _e819;
            }
            let _e821 = local_7;
            wave_dir = _e821;
            let _e823 = world;
            let _e825 = world;
            let _e827 = wave_dir;
            let _e828 = wave;
            let _e829 = pin;
            let _e832 = wamp;
            let _e838 = (_e825.xyz + (_e827 * ((_e828 * _e829) * (0.04f + (_e832 * 0.12f)))));
            world.x = _e838.x;
            world.y = _e838.y;
            world.z = _e838.z;
            let _e845 = world;
            v_position = _e845.xyz;
        }
    } else {
        let _e847 = flags;
        if ((_e847 & kFlagGrass) != 0u) {
            {
                let _e851 = frame;
                t_1 = _e851.env_basis_x.w;
                let _e855 = frame;
                wspd_1 = max(_e855.env_basis_y.w, 0.8f);
                let _e861 = frame;
                wamp_1 = clamp(_e861.env_basis_z.w, 0.05f, 0.5f);
                let _e868 = t_1;
                let _e869 = wspd_1;
                let _e870 = dynamic_wind_xz(_e868, _e869);
                w_xz_2 = _e870;
                let _e872 = w_xz_2;
                let _e875 = w_xz_2;
                w_perp = vec2<f32>(-(_e872.y), _e875.x);
                let _e880 = in_uv0_1;
                tip = clamp((1f - _e880.y), 0f, 1f);
                let _e887 = in_pos;
                let _e889 = w_xz_2;
                let _e892 = w_perp;
                let _e897 = t_1;
                let _e899 = wspd_1;
                phase_2 = (dot(_e887.xz, ((_e889 * 0.42f) + (_e892 * 0.11f))) - (_e897 * (1.8f + _e899)));
                let _e904 = phase_2;
                let _e907 = phase_2;
                gust_1 = (sin(_e904) + (0.3f * sin(((_e907 * 2.1f) + 1.3f))));
                let _e916 = phase_2;
                cross_sway = (sin(((_e916 * 1.55f) + 2.1f)) * 0.25f);
                let _e926 = wamp_1;
                let _e930 = tip;
                amp_1 = ((0.06f + (_e926 * 0.25f)) * _e930);
                let _e933 = frame;
                let _e936 = w_xz_2;
                let _e939 = frame;
                let _e942 = w_xz_2;
                wind_main = ((_e933.env_basis_x.xyz * _e936.x) + (_e939.env_basis_z.xyz * _e942.y));
                let _e947 = frame;
                let _e950 = w_perp;
                let _e953 = frame;
                let _e956 = w_perp;
                wind_cross = ((_e947.env_basis_x.xyz * _e950.x) + (_e953.env_basis_z.xyz * _e956.y));
                let _e961 = world;
                let _e963 = world;
                let _e965 = wind_main;
                let _e966 = gust_1;
                let _e968 = wind_cross;
                let _e969 = cross_sway;
                let _e972 = amp_1;
                let _e974 = (_e963.xyz + (((_e965 * _e966) + (_e968 * _e969)) * _e972));
                world.x = _e974.x;
                world.y = _e974.y;
                world.z = _e974.z;
                let _e981 = world;
                v_position = _e981.xyz;
            }
        } else {
            let _e983 = blend_v;
            let _e986 = flags;
            let _e996 = flags;
            if (((_e983 == 1u) && ((_e986 & 896u) != 0u)) && ((_e996 & kFlagWater) == 0u)) {
                {
                    let _e1001 = in_centre_1;
                    rel_y = (-(f32(_e1001.y)) * 0.1f);
                    let _e1008 = frame;
                    wamp_2 = clamp(_e1008.env_basis_z.w, 0f, 0.65f);
                    let _e1015 = rel_y;
                    let _e1018 = wamp_2;
                    if ((_e1015 > 1.2f) && (_e1018 > 0.001f)) {
                        {
                            let _e1022 = frame;
                            t_2 = _e1022.env_basis_x.w;
                            let _e1026 = frame;
                            wspd_2 = max(_e1026.env_basis_y.w, 0.5f);
                            let _e1032 = t_2;
                            let _e1033 = wspd_2;
                            let _e1034 = dynamic_wind_xz(_e1032, _e1033);
                            w_xz_3 = _e1034;
                            let _e1036 = w_xz_3;
                            let _e1039 = w_xz_3;
                            w_perp_1 = vec2<f32>(-(_e1036.y), _e1039.x);
                            let _e1045 = rel_y;
                            height_w = smoothstep(1.2f, 8.5f, _e1045);
                            let _e1048 = in_pos;
                            let _e1049 = in_centre_1;
                            prop_base = (_e1048 + (vec3<f32>(_e1049.xyz) * 0.1f));
                            let _e1056 = prop_base;
                            let _e1058 = w_xz_3;
                            let _e1062 = t_2;
                            let _e1063 = wspd_2;
                            trunk_phase = (dot(_e1056.xz, (_e1058 * 0.18f)) - ((_e1062 * _e1063) * 1.1f));
                            let _e1069 = in_pos;
                            let _e1076 = t_2;
                            let _e1078 = wspd_2;
                            leaf_phase = (dot(_e1069.xyz, vec3<f32>(1.9f, 1.3f, 1.7f)) - (_e1076 * (2.8f + (_e1078 * 1.6f))));
                            let _e1085 = trunk_phase;
                            let _e1088 = trunk_phase;
                            let _e1096 = rel_y;
                            main_sway = ((sin(_e1085) + (0.3f * sin(((_e1088 * 2.17f) + 0.9f)))) * min((_e1096 * 0.024f), 0.22f));
                            let _e1103 = leaf_phase;
                            leaf_flutter = (sin(_e1103) * 0.032f);
                            let _e1108 = frame;
                            let _e1111 = w_xz_3;
                            let _e1114 = frame;
                            let _e1117 = w_xz_3;
                            wind_main_1 = ((_e1108.env_basis_x.xyz * _e1111.x) + (_e1114.env_basis_z.xyz * _e1117.y));
                            let _e1122 = frame;
                            let _e1125 = w_perp_1;
                            let _e1128 = frame;
                            let _e1131 = w_perp_1;
                            wind_cross_1 = ((_e1122.env_basis_x.xyz * _e1125.x) + (_e1128.env_basis_z.xyz * _e1131.y));
                            let _e1136 = world;
                            let _e1138 = world;
                            let _e1140 = wind_main_1;
                            let _e1141 = main_sway;
                            let _e1143 = wind_cross_1;
                            let _e1144 = leaf_flutter;
                            let _e1147 = height_w;
                            let _e1148 = wamp_2;
                            let _e1153 = (_e1138.xyz + (((_e1140 * _e1141) + (_e1143 * _e1144)) * (_e1147 * min(_e1148, 0.55f))));
                            world.x = _e1153.x;
                            world.y = _e1153.y;
                            world.z = _e1153.z;
                            let _e1160 = world;
                            v_position = _e1160.xyz;
                        }
                    }
                }
            }
        }
    }
    let _e1162 = in_uv0_1;
    v_uv0_ = _e1162;
    let _e1163 = flags;
    if ((_e1163 & kFlagWater) != 0u) {
        let _e1167 = in_pos;
        local_8 = _e1167.xz;
    } else {
        let _e1169 = in_uv1_1;
        local_8 = _e1169;
    }
    let _e1171 = local_8;
    v_uv1_ = _e1171;
    let _e1172 = in_uv2_1;
    v_uv2_ = _e1172;
    let _e1173 = in_colour_1;
    v_colour = _e1173;
    let _e1174 = world;
    placed = _e1174;
    let _e1176 = draw;
    if (_e1176.params.z > 0.5f) {
        {
            let _e1181 = world;
            let _e1183 = frame;
            ray = (_e1181.xyz - _e1183.eye.xyz);
            let _e1188 = ray;
            dist = length(_e1188);
            let _e1191 = draw;
            if (_e1191.params.z > 1.5f) {
                local_9 = 0.06f;
            } else {
                local_9 = 0.006f;
            }
            let _e1199 = local_9;
            far_push = _e1199;
            let _e1201 = draw;
            if (_e1201.params.z > 1.5f) {
                local_10 = 450f;
            } else {
                local_10 = 0f;
            }
            let _e1209 = local_10;
            min_dist = _e1209;
            let _e1212 = far_push;
            let _e1214 = min_dist;
            let _e1215 = dist;
            scale = max((1f + _e1212), (_e1214 / max(_e1215, 0.5f)));
            let _e1221 = placed;
            let _e1223 = frame;
            let _e1226 = ray;
            let _e1227 = scale;
            let _e1229 = (_e1223.eye.xyz + (_e1226 * _e1227));
            placed.x = _e1229.x;
            placed.y = _e1229.y;
            placed.z = _e1229.z;
        }
    }
    let _e1236 = frame;
    let _e1238 = placed;
    gl_Position = (_e1236.view_projection * _e1238);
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
