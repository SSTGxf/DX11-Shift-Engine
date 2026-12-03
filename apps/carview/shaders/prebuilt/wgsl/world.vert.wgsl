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

fn crysis_wind_waves(t_sec_2: f32, phase: f32) -> vec4<f32> {
    var t_sec_3: f32;
    var phase_1: f32;
    var kFreq: vec4<f32> = vec4<f32>(0.375f, 0.193f, 0.793f, 1.975f);
    var t: vec4<f32>;
    var s: vec4<f32>;

    t_sec_3 = t_sec_2;
    phase_1 = phase;
    let _e110 = t_sec_3;
    let _e111 = kFreq;
    let _e113 = phase_1;
    t = ((_e110 * _e111) + vec4(_e113));
    let _e118 = t;
    s = abs(((2f * fract(_e118)) - vec4(1f)));
    let _e126 = s;
    let _e127 = s;
    let _e131 = s;
    return ((_e126 * _e127) * (vec4(3f) - (2f * _e131)));
}

fn main_1() {
    var in_pos: vec3<f32>;
    var flags: u32;
    var prop_id: vec3<f32>;
    var centre: vec3<f32>;
    var d: f32;
    var s_1: f32;
    var e: f32;
    var local_1: bool;
    var hidden: bool;
    var dir: vec3<f32>;
    var local_2: f32;
    var has_water_attr: bool;
    var kPiW: f32 = 3.1415927f;
    var phase_2: f32;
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
    var s_2: f32;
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
    var phase_3: f32;
    var gust: f32;
    var cross_gust: f32;
    var amp: f32;
    var local_7: vec3<f32>;
    var blend_v: u32;
    var t_1: f32;
    var wspd_raw_1: f32;
    var wamp_raw_1: f32;
    var wspd_1: f32;
    var wamp_1: f32;
    var w_xz_1: vec2<f32>;
    var pin: f32;
    var phase_4: f32;
    var wave: f32;
    var horiz_n: vec3<f32>;
    var fallback_dir: vec3<f32>;
    var local_8: vec3<f32>;
    var wave_dir: vec3<f32>;
    var d_grass: f32;
    var local_9: f32;
    var grass_end: f32;
    var rel_y: f32;
    var wspd_raw_2: f32;
    var wamp_raw_2: f32;
    var wamp_2: f32;
    var t_2: f32;
    var wspd_2: f32;
    var up_v: vec3<f32>;
    var sun_h: vec3<f32>;
    var sh_len: f32;
    var w_xz_2: vec2<f32>;
    var local_10: vec3<f32>;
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
    var local_11: vec3<f32>;
    var n_dir: vec3<f32>;
    var flutter_n: f32;
    var flutter_y: f32;
    var local_12: vec2<f32>;
    var placed: vec4<f32>;
    var ray: vec3<f32>;
    var dist: f32;
    var local_13: f32;
    var far_push: f32;
    var local_14: f32;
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
            s_1 = smoothstep(_e238.world_fade.x, (_e241.world_fade.x + _e244.world_fade.y), _e248);
            let _e251 = frame;
            let _e254 = frame;
            let _e257 = d;
            e = smoothstep(_e251.world_fade.z, _e254.world_fade.w, _e257);
            let _e260 = s_1;
            let _e261 = e;
            v_fade = vec2<f32>(_e260, _e261);
            let _e263 = flags;
            if ((_e263 & kFlagLodNear) != 0u) {
                let _e267 = s_1;
                local_1 = (_e267 >= 1f);
            } else {
                let _e270 = e;
                let _e273 = flags;
                let _e277 = s_1;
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
    let _e397 = flags;
    if ((_e397 & kFlagWater) != 0u) {
        {
            let _e401 = in_colour_1;
            let _e405 = in_colour_1;
            let _e410 = in_colour_1;
            let _e415 = in_colour_1;
            let _e420 = in_uv0_1;
            let _e421 = in_uv0_1;
            has_water_attr = (((((_e401.x < 0.995f) || (_e405.y < 0.995f)) || (_e410.z < 0.995f)) || (_e415.w < 0.995f)) || (dot(_e420, _e421) > 0.000001f));
            let _e427 = has_water_attr;
            let _e428 = in_colour_1;
            if (_e427 && (_e428.x > 0.001f)) {
                {
                    let _e436 = in_colour_1;
                    let _e441 = frame;
                    let _e445 = kPiW;
                    let _e446 = ((((10f * _e436.w) - 5f) + _e441.env_basis_x.w) + _e445);
                    let _e448 = kPiW;
                    let _e449 = (2f * _e448);
                    let _e454 = kPiW;
                    phase_2 = ((_e446 - (floor((_e446 / _e449)) * _e449)) - _e454);
                    let _e458 = in_pos;
                    let _e461 = in_colour_1;
                    let _e464 = phase_2;
                    in_pos.y = (_e458.y + ((0.05f * _e461.x) * sin(_e464)));
                }
            }
        }
    }
    let _e468 = draw;
    let _e470 = in_pos;
    world = (_e468.model * vec4<f32>(_e470.x, _e470.y, _e470.z, 1f));
    let _e478 = draw;
    normal_matrix = mat3x3<f32>(_e478.model[0].xyz, _e478.model[1].xyz, _e478.model[2].xyz);
    let _e490 = flags;
    if ((_e490 & kFlagBillboard) != 0u) {
        {
            let _e494 = normal_matrix;
            let _e495 = in_normal_1;
            u = normalize((_e494 * _e495.xyz));
            let _e500 = frame;
            let _e503 = world;
            to_eye = (_e500.eye.xyz - _e503.xyz);
            let _e507 = to_eye;
            eye_dist = length(_e507);
            v_fade = vec2<f32>(1f, 0f);
            let _e513 = frame;
            if (_e513.world_fade.y > 0f) {
                {
                    let _e518 = flags;
                    is_distant_proxy = ((_e518 & kFlagLodFar) != 0u);
                    let _e523 = is_distant_proxy;
                    if _e523 {
                        let _e524 = frame;
                        local_3 = _e524.world_fade.z;
                    } else {
                        local_3 = 8f;
                    }
                    let _e529 = local_3;
                    near_start = _e529;
                    let _e531 = is_distant_proxy;
                    if _e531 {
                        let _e532 = frame;
                        let _e535 = frame;
                        local_4 = max(_e532.world_fade.w, (_e535.world_fade.z + 1f));
                    } else {
                        let _e541 = near_start;
                        let _e542 = frame;
                        local_4 = (_e541 + min(max(_e542.world_fade.y, 12f), 18f));
                    }
                    let _e551 = local_4;
                    near_end = _e551;
                    let _e553 = near_start;
                    let _e554 = near_end;
                    let _e555 = eye_dist;
                    s_2 = smoothstep(_e553, _e554, _e555);
                    let _e558 = frame;
                    far_end = clamp((_e558.world_fade.w * 3.1f), 820f, 2400f);
                    let _e567 = far_end;
                    let _e568 = frame;
                    far_start = (_e567 - max((_e568.world_fade.y * 8f), 180f));
                    let _e577 = far_start;
                    let _e578 = far_end;
                    let _e579 = eye_dist;
                    e_1 = smoothstep(_e577, _e578, _e579);
                    let _e582 = s_2;
                    let _e583 = e_1;
                    v_fade = vec2<f32>(_e582, _e583);
                    let _e585 = s_2;
                    let _e588 = e_1;
                    if ((_e585 <= 0.001f) || (_e588 >= 0.999f)) {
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
            let _e609 = u;
            let _e610 = to_eye;
            r = cross(_e609, _e610);
            let _e613 = r;
            len = length(_e613);
            let _e616 = len;
            if (_e616 > 0.0001f) {
                let _e619 = r;
                let _e620 = len;
                local_5 = (_e619 / vec3(_e620));
            } else {
                local_5 = vec3<f32>(1f, 0f, 0f);
            }
            let _e628 = local_5;
            r = _e628;
            let _e632 = frame;
            t_bb = _e632.env_basis_x.w;
            resolve_wind_params((&wspd_raw), (&wamp_raw));
            let _e642 = wspd_raw;
            wspd_bb = max(_e642, 0.4f);
            let _e646 = wamp_raw;
            wamp_bb = clamp(_e646, 0f, 0.85f);
            let _e651 = in_uv1_1;
            let _e655 = wamp_bb;
            if ((_e651.y > 0.01f) && (_e655 > 0.001f)) {
                {
                    let _e659 = t_bb;
                    let _e660 = wspd_bb;
                    let _e661 = dynamic_wind_xz(_e659, _e660);
                    w_xz = _e661;
                    let _e663 = frame;
                    let _e666 = w_xz;
                    let _e669 = frame;
                    let _e672 = w_xz;
                    wind_world = ((_e663.env_basis_x.xyz * _e666.x) + (_e669.env_basis_z.xyz * _e672.y));
                    let _e677 = wind_world;
                    let _e678 = u;
                    let _e679 = wind_world;
                    let _e680 = u;
                    wind_world = (_e677 - (_e678 * dot(_e679, _e680)));
                    let _e684 = wind_world;
                    wlen = length(_e684);
                    let _e687 = wlen;
                    if (_e687 > 0.0001f) {
                        let _e690 = wind_world;
                        let _e691 = wlen;
                        local_6 = (_e690 / vec3(_e691));
                    } else {
                        let _e694 = r;
                        local_6 = _e694;
                    }
                    let _e696 = local_6;
                    wind_dir = _e696;
                    let _e698 = u;
                    let _e699 = wind_dir;
                    wind_side = cross(_e698, _e699);
                    let _e702 = in_pos;
                    let _e704 = w_xz;
                    let _e708 = t_bb;
                    let _e709 = wspd_bb;
                    phase_3 = (dot(_e702.xz, (_e704 * 0.2f)) - ((_e708 * _e709) * 1.15f));
                    let _e715 = phase_3;
                    let _e718 = phase_3;
                    gust = (sin(_e715) + (0.35f * sin(((_e718 * 2.3f) + 1.1f))));
                    let _e727 = phase_3;
                    cross_gust = (sin(((_e727 * 1.47f) + 2.4f)) * 0.22f);
                    let _e736 = wamp_bb;
                    let _e737 = in_uv1_1;
                    amp = (_e736 * min((_e737.y * 0.045f), 0.4f));
                    let _e745 = wind_dir;
                    let _e746 = gust;
                    let _e748 = wind_side;
                    let _e749 = cross_gust;
                    let _e752 = amp;
                    bb_sway = (((_e745 * _e746) + (_e748 * _e749)) * _e752);
                }
            }
            let _e754 = world;
            let _e756 = world;
            let _e758 = r;
            let _e759 = in_uv1_1;
            let _e762 = u;
            let _e763 = in_uv1_1;
            let _e767 = bb_sway;
            let _e769 = (_e756.xyz + (((_e758 * _e759.x) + (_e762 * _e763.y)) + _e767));
            world.x = _e769.x;
            world.y = _e769.y;
            world.z = _e769.z;
            let _e776 = world;
            v_position = _e776.xyz;
            let _e778 = u;
            let _e781 = to_eye;
            v_normal = normalize(((_e778 * 0.65f) + (normalize((_e781 + vec3<f32>(0f, 0.001f, 0f))) * 0.35f)));
            let _e792 = in_uv0_1;
            v_uv0_ = _e792;
            let _e793 = in_uv1_1;
            v_uv1_ = _e793;
            v_uv2_ = vec2(0f);
            let _e796 = in_colour_1;
            v_colour = _e796;
            let _e797 = frame;
            let _e799 = world;
            gl_Position = (_e797.view_projection * _e799);
            return;
        }
    }
    let _e801 = world;
    v_position = _e801.xyz;
    let _e803 = in_normal_1;
    let _e805 = in_normal_1;
    if (dot(_e803.xyz, _e805.xyz) > 0.01f) {
        let _e810 = normal_matrix;
        let _e811 = in_normal_1;
        local_7 = (_e810 * _e811.xyz);
    } else {
        local_7 = vec3(0f);
    }
    let _e817 = local_7;
    v_normal = _e817;
    let _e818 = draw;
    blend_v = u32((_e818.params.x + 0.5f));
    let _e825 = flags;
    if ((_e825 & kFlagAnimFlag) != 0u) {
        {
            let _e829 = frame;
            t_1 = _e829.env_basis_x.w;
            resolve_wind_params((&wspd_raw_1), (&wamp_raw_1));
            let _e839 = wspd_raw_1;
            wspd_1 = clamp(max(_e839, 0.8f), 0.8f, 2.2f);
            let _e846 = wamp_raw_1;
            wamp_1 = clamp(_e846, 0.05f, 0.45f);
            let _e851 = t_1;
            let _e852 = wspd_1;
            let _e853 = dynamic_wind_xz(_e851, _e852);
            w_xz_1 = _e853;
            let _e855 = in_uv0_1;
            let _e862 = in_colour_1;
            let _e864 = in_uv0_1;
            pin = (clamp(_e855.x, 0f, 1f) * smoothstep(0f, 0.25f, max(_e862.w, _e864.x)));
            let _e870 = in_pos;
            let _e872 = w_xz_1;
            let _e877 = w_xz_1;
            phase_4 = dot(_e870.xyz, vec3<f32>((_e872.x * 1.35f), 0.65f, (_e877.y * 1.35f)));
            let _e884 = t_1;
            let _e886 = wspd_1;
            let _e891 = phase_4;
            let _e895 = t_1;
            let _e898 = phase_4;
            wave = (sin(((_e884 * (2.6f + (_e886 * 1.4f))) - _e891)) + (0.25f * sin(((_e895 * 5.4f) - (_e898 * 1.6f)))));
            let _e906 = v_normal;
            let _e909 = v_normal;
            horiz_n = vec3<f32>(_e906.x, 0f, _e909.z);
            let _e913 = frame;
            let _e916 = w_xz_1;
            let _e919 = frame;
            let _e922 = w_xz_1;
            fallback_dir = normalize(((_e913.env_basis_x.xyz * _e916.x) + (_e919.env_basis_z.xyz * _e922.y)));
            let _e928 = horiz_n;
            if (length(_e928) > 0.15f) {
                let _e932 = horiz_n;
                local_8 = normalize(_e932);
            } else {
                let _e934 = fallback_dir;
                local_8 = _e934;
            }
            let _e936 = local_8;
            wave_dir = _e936;
            let _e938 = world;
            let _e940 = world;
            let _e942 = wave_dir;
            let _e943 = wave;
            let _e944 = pin;
            let _e947 = wamp_1;
            let _e953 = (_e940.xyz + (_e942 * ((_e943 * _e944) * (0.04f + (_e947 * 0.12f)))));
            world.x = _e953.x;
            world.y = _e953.y;
            world.z = _e953.z;
            let _e960 = world;
            v_position = _e960.xyz;
        }
    } else {
        let _e962 = flags;
        if ((_e962 & kFlagGrass) != 0u) {
            {
                let _e966 = world;
                let _e968 = frame;
                d_grass = length((_e966.xyz - _e968.eye.xyz));
                let _e974 = frame;
                if (_e974.world_fade.y > 0f) {
                    let _e979 = frame;
                    local_9 = min(_e979.world_fade.w, 150f);
                } else {
                    local_9 = 150f;
                }
                let _e986 = local_9;
                grass_end = _e986;
                let _e988 = d_grass;
                let _e989 = grass_end;
                if (_e988 >= _e989) {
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
        } else {
            let _e1008 = blend_v;
            let _e1011 = flags;
            let _e1021 = flags;
            if (((_e1008 == 1u) && ((_e1011 & 896u) != 0u)) && ((_e1021 & kFlagWater) == 0u)) {
                {
                    let _e1026 = in_centre_1;
                    rel_y = (-(f32(_e1026.y)) * 0.1f);
                    resolve_wind_params((&wspd_raw_2), (&wamp_raw_2));
                    let _e1039 = wamp_raw_2;
                    wamp_2 = clamp(_e1039, 0f, 0.65f);
                    let _e1044 = rel_y;
                    let _e1047 = wamp_2;
                    if ((_e1044 > 1.2f) && (_e1047 > 0.001f)) {
                        {
                            let _e1051 = frame;
                            t_2 = _e1051.env_basis_x.w;
                            let _e1055 = wspd_raw_2;
                            wspd_2 = max(_e1055, 0.5f);
                            let _e1059 = draw;
                            up_v = normalize(_e1059.up.xyz);
                            let _e1064 = draw;
                            let _e1068 = up_v;
                            let _e1069 = draw;
                            let _e1073 = up_v;
                            sun_h = (-(_e1064.sun.xyz) - (_e1068 * dot(-(_e1069.sun.xyz), _e1073)));
                            let _e1078 = sun_h;
                            sh_len = length(_e1078);
                            let _e1081 = t_2;
                            let _e1082 = wspd_2;
                            let _e1083 = dynamic_wind_xz(_e1081, _e1082);
                            w_xz_2 = _e1083;
                            let _e1085 = sh_len;
                            if (_e1085 > 0.08f) {
                                let _e1088 = sun_h;
                                let _e1089 = sh_len;
                                local_10 = (_e1088 / vec3(_e1089));
                            } else {
                                let _e1092 = frame;
                                let _e1095 = w_xz_2;
                                let _e1098 = frame;
                                let _e1101 = w_xz_2;
                                local_10 = normalize(((_e1092.env_basis_x.xyz * _e1095.x) + (_e1098.env_basis_z.xyz * _e1101.y)));
                            }
                            let _e1107 = local_10;
                            wind_dir_1 = _e1107;
                            let _e1109 = in_pos;
                            let _e1110 = in_centre_1;
                            prop_base = (_e1109 + (vec3<f32>(_e1110.xyz) * 0.1f));
                            let _e1117 = prop_base;
                            let _e1119 = prop_base;
                            tree_phase = ((_e1117.x + _e1119.z) * 0.12f);
                            let _e1125 = t_2;
                            let _e1127 = wspd_2;
                            let _e1130 = tree_phase;
                            let _e1131 = crysis_wind_waves((_e1125 * (0.45f * _e1127)), _e1130);
                            w_trunk = _e1131;
                            let _e1133 = t_2;
                            let _e1135 = wspd_2;
                            let _e1138 = tree_phase;
                            let _e1139 = in_pos;
                            let _e1147 = crysis_wind_waves((_e1133 * (0.65f * _e1135)), (_e1138 + dot(_e1139.xyz, vec3<f32>(0.37f, 0.23f, 0.41f))));
                            w_leaf = _e1147;
                            let _e1151 = rel_y;
                            height_w = smoothstep(1.2f, 8.5f, _e1151);
                            let _e1154 = height_w;
                            let _e1155 = wamp_2;
                            w_scale = (_e1154 * min(_e1155, 0.55f));
                            let _e1160 = w_trunk;
                            let _e1163 = w_trunk;
                            bend_sig = ((((_e1160.x + (0.5f * _e1163.y)) / 1.5f) * 2f) - 1f);
                            let _e1174 = bend_sig;
                            let _e1175 = rel_y;
                            let _e1181 = w_scale;
                            bend_amp = ((_e1174 * min((_e1175 * 0.028f), 0.24f)) * _e1181);
                            let _e1184 = normal_matrix;
                            let _e1185 = in_centre_1;
                            rel_world = -((_e1184 * (vec3<f32>(_e1185.xyz) * 0.1f)));
                            let _e1193 = rel_world;
                            orig_len = length(_e1193);
                            let _e1196 = orig_len;
                            if (_e1196 > 0.05f) {
                                {
                                    let _e1199 = rel_world;
                                    let _e1200 = wind_dir_1;
                                    let _e1201 = bend_amp;
                                    bent_rel = (_e1199 + (_e1200 * _e1201));
                                    let _e1205 = world;
                                    let _e1207 = rel_world;
                                    pivot_world = (_e1205.xyz - _e1207);
                                    let _e1210 = world;
                                    let _e1212 = pivot_world;
                                    let _e1213 = bent_rel;
                                    let _e1215 = orig_len;
                                    let _e1217 = (_e1212 + (normalize(_e1213) * _e1215));
                                    world.x = _e1217.x;
                                    world.y = _e1217.y;
                                    world.z = _e1217.z;
                                }
                            } else {
                                {
                                    let _e1224 = world;
                                    let _e1226 = world;
                                    let _e1228 = wind_dir_1;
                                    let _e1229 = bend_amp;
                                    let _e1231 = (_e1226.xyz + (_e1228 * _e1229));
                                    world.x = _e1231.x;
                                    world.y = _e1231.y;
                                    world.z = _e1231.z;
                                }
                            }
                            let _e1238 = in_colour_1;
                            leaf_w = dot(_e1238.xyz, vec3(0.3333f));
                            let _e1244 = v_normal;
                            let _e1245 = v_normal;
                            if (dot(_e1244, _e1245) > 0.0001f) {
                                let _e1249 = v_normal;
                                local_11 = normalize(_e1249);
                            } else {
                                let _e1251 = wind_dir_1;
                                local_11 = _e1251;
                            }
                            let _e1253 = local_11;
                            n_dir = _e1253;
                            let _e1255 = w_leaf;
                            let _e1263 = w_scale;
                            flutter_n = ((((_e1255.z * 2f) - 1f) * 0.026f) * _e1263);
                            let _e1266 = w_leaf;
                            let _e1274 = w_scale;
                            flutter_y = ((((_e1266.w * 2f) - 1f) * 0.018f) * _e1274);
                            let _e1277 = world;
                            let _e1279 = world;
                            let _e1281 = n_dir;
                            let _e1282 = flutter_n;
                            let _e1284 = up_v;
                            let _e1285 = flutter_y;
                            let _e1288 = leaf_w;
                            let _e1290 = (_e1279.xyz + (((_e1281 * _e1282) + (_e1284 * _e1285)) * _e1288));
                            world.x = _e1290.x;
                            world.y = _e1290.y;
                            world.z = _e1290.z;
                            let _e1297 = world;
                            v_position = _e1297.xyz;
                        }
                    }
                }
            }
        }
    }
    let _e1299 = in_uv0_1;
    v_uv0_ = _e1299;
    let _e1300 = flags;
    if ((_e1300 & kFlagWater) != 0u) {
        {
            let _e1304 = in_uv1_1;
            let _e1305 = in_uv1_1;
            if (dot(_e1304, _e1305) > 0.000001f) {
                let _e1309 = in_uv1_1;
                local_12 = _e1309;
            } else {
                let _e1310 = in_pos;
                local_12 = _e1310.xz;
            }
            let _e1313 = local_12;
            v_uv1_ = _e1313;
            let _e1314 = in_pos;
            v_uv2_ = _e1314.xz;
        }
    } else {
        {
            let _e1316 = in_uv1_1;
            v_uv1_ = _e1316;
            let _e1317 = in_uv2_1;
            v_uv2_ = _e1317;
        }
    }
    let _e1318 = in_colour_1;
    v_colour = _e1318;
    let _e1319 = world;
    placed = _e1319;
    let _e1321 = draw;
    if (_e1321.params.z > 0.5f) {
        {
            let _e1326 = world;
            let _e1328 = frame;
            ray = (_e1326.xyz - _e1328.eye.xyz);
            let _e1333 = ray;
            dist = length(_e1333);
            let _e1336 = draw;
            if (_e1336.params.z > 1.5f) {
                local_13 = 0.08f;
            } else {
                let _e1346 = dist;
                local_13 = mix(0.02f, 0.008f, smoothstep(250f, 500f, _e1346));
            }
            let _e1350 = local_13;
            far_push = _e1350;
            let _e1352 = draw;
            if (_e1352.params.z > 1.5f) {
                local_14 = 500f;
            } else {
                local_14 = 0f;
            }
            let _e1360 = local_14;
            min_dist = _e1360;
            let _e1363 = far_push;
            let _e1365 = min_dist;
            let _e1366 = dist;
            scale = max((1f + _e1363), (_e1365 / max(_e1366, 0.5f)));
            let _e1372 = placed;
            let _e1374 = frame;
            let _e1377 = ray;
            let _e1378 = scale;
            let _e1380 = (_e1374.eye.xyz + (_e1377 * _e1378));
            placed.x = _e1380.x;
            placed.y = _e1380.y;
            placed.z = _e1380.z;
        }
    }
    let _e1387 = frame;
    let _e1389 = placed;
    gl_Position = (_e1387.view_projection * _e1389);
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
