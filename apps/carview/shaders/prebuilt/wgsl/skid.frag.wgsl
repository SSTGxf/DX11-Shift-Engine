diagnostic(off, derivative_uniformity);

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

struct HeadlightBeam {
    proj: mat4x4<f32>,
    origin_range: vec4<f32>,
    dir_power: vec4<f32>,
    color: vec4<f32>,
}

struct Headlights {
    count_night: vec4<f32>,
    beams: array<HeadlightBeam, 16>,
}

struct SkidPush {
    model: mat4x4<f32>,
    sun_dir: vec4<f32>,
    up_dir: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

@id(0) override kLinearOut: bool = false;

@group(0) @binding(0) 
var<uniform> frame: Frame;
@group(0) @binding(2) 
var shadow_map_tex: texture_depth_2d;
@group(0) @binding(18) 
var shadow_map_smp: sampler_comparison;
@group(0) @binding(3) 
var headlight_cookie_tex: texture_2d<f32>;
@group(0) @binding(19) 
var headlight_cookie_smp: sampler;
@group(0) @binding(4) 
var<uniform> headlights: Headlights;
@group(1) @binding(0) 
var skid_tex_tex: texture_2d<f32>;
@group(1) @binding(16) 
var skid_tex_smp: sampler;
@group(2) @binding(0) 
var<uniform> push_c: SkidPush;
var<private> v_world_pos_1: vec3<f32>;
var<private> v_normal_1: vec3<f32>;
var<private> v_uv_1: vec2<f32>;
var<private> v_color_1: vec4<f32>;
var<private> out_color: vec4<f32>;

fn sample_cascade(s: vec4<f32>, x_off: f32, inv_c: f32) -> f32 {
    var s_1: vec4<f32>;
    var x_off_1: f32;
    var inv_c_1: f32;
    var uv: vec2<f32>;

    s_1 = s;
    x_off_1 = x_off;
    inv_c_1 = inv_c;
    let _e101 = s_1;
    let _e107 = inv_c_1;
    let _e109 = x_off_1;
    let _e111 = s_1;
    uv = vec2<f32>(((((_e101.x * 0.5f) + 0.5f) * _e107) + _e109), ((_e111.y * 0.5f) + 0.5f));
    let _e119 = uv;
    let _e120 = s_1;
    let _e124 = vec3<f32>(_e119.x, _e119.y, _e120.z);
    let _e127 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e124.xy, _e124.z);
    return _e127;
}

fn skid_shadow(p: vec3<f32>, n: vec3<f32>) -> f32 {
    var p_1: vec3<f32>;
    var n_1: vec3<f32>;
    var three_c: bool;
    var local: f32;
    var inv_c_2: f32;
    var sn: vec4<f32>;
    var edge_n: f32;
    var near_ok: bool;
    var local_1: f32;
    var lit_n: f32;
    var sm: vec4<f32>;
    var edge_m: f32;
    var mid_ok: bool;
    var local_2: f32;
    var lit_m: f32;

    p_1 = p;
    n_1 = n;
    let _e99 = frame;
    if (_e99.shadow.x < 0.5f) {
        return 1f;
    }
    let _e105 = frame;
    three_c = (_e105.shadow_mid_bias.y > 0.5f);
    let _e111 = three_c;
    if _e111 {
        local = 0.33333334f;
    } else {
        local = 0.5f;
    }
    let _e117 = local;
    inv_c_2 = _e117;
    let _e119 = frame;
    let _e121 = p_1;
    let _e122 = n_1;
    let _e123 = frame;
    let _e127 = (_e121 + (_e122 * _e123.shadow_bias.x));
    sn = (_e119.shadow_matrix * vec4<f32>(_e127.x, _e127.y, _e127.z, 1f));
    let _e135 = sn;
    let _e138 = sn;
    edge_n = max(abs(_e135.x), abs(_e138.y));
    let _e143 = edge_n;
    let _e146 = sn;
    let _e151 = sn;
    near_ok = (((_e143 < 1f) && (_e146.z > 0f)) && (_e151.z < 1f));
    let _e157 = near_ok;
    if _e157 {
        let _e158 = sn;
        let _e160 = inv_c_2;
        let _e161 = sample_cascade(_e158, 0f, _e160);
        local_1 = _e161;
    } else {
        local_1 = 1f;
    }
    let _e164 = local_1;
    lit_n = _e164;
    let _e166 = three_c;
    if _e166 {
        {
            let _e167 = near_ok;
            let _e168 = edge_n;
            if (_e167 && (_e168 < 0.8f)) {
                let _e172 = lit_n;
                return clamp(_e172, 0f, 1f);
            }
            let _e176 = frame;
            let _e178 = p_1;
            let _e179 = n_1;
            let _e180 = frame;
            let _e184 = (_e178 + (_e179 * _e180.shadow_mid_bias.x));
            sm = (_e176.shadow_matrix_mid * vec4<f32>(_e184.x, _e184.y, _e184.z, 1f));
            let _e192 = sm;
            let _e195 = sm;
            edge_m = max(abs(_e192.x), abs(_e195.y));
            let _e200 = edge_m;
            let _e203 = sm;
            let _e208 = sm;
            mid_ok = (((_e200 < 1f) && (_e203.z > 0f)) && (_e208.z < 1f));
            let _e214 = mid_ok;
            if _e214 {
                let _e215 = sm;
                let _e216 = inv_c_2;
                let _e217 = inv_c_2;
                let _e218 = sample_cascade(_e215, _e216, _e217);
                local_2 = _e218;
            } else {
                local_2 = 1f;
            }
            let _e221 = local_2;
            lit_m = _e221;
            let _e223 = near_ok;
            if _e223 {
                let _e224 = lit_n;
                let _e225 = lit_m;
                let _e228 = edge_n;
                return clamp(mix(_e224, _e225, smoothstep(0.8f, 0.98f, _e228)), 0f, 1f);
            }
            let _e234 = mid_ok;
            if _e234 {
                let _e235 = lit_m;
                return clamp(_e235, 0f, 1f);
            }
            return 1f;
        }
    }
    let _e240 = near_ok;
    if _e240 {
        let _e241 = lit_n;
        return clamp(_e241, 0f, 1f);
    }
    return 1f;
}

fn encode_srgb(c: vec3<f32>) -> vec3<f32> {
    var c_1: vec3<f32>;

    c_1 = c;
    let _e97 = c_1;
    c_1 = max(_e97, vec3(0f));
    let _e101 = c_1;
    let _e105 = c_1;
    let _e117 = c_1;
    return mix((_e101 * 12.92f), ((1.055f * pow(_e105, vec3(0.41666666f))) - vec3(0.055f)), step(vec3(0.0031308f), _e117));
}

fn main_1() {
    var tex: vec4<f32>;
    var edge_feather: f32;
    var alpha: f32;
    var n_2: vec3<f32>;
    var sun: vec3<f32>;
    var up: vec3<f32>;
    var local_3: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_4: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_5: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_6: f32;
    var shadow_scale: f32;
    var ndl: f32;
    var sh: f32;
    var lit: vec3<f32>;
    var is_rut: bool;
    var tread_luma: f32;
    var asphalt_tint: vec3<f32>;
    var local_7: vec3<f32>;
    var base: vec3<f32>;
    var col: vec3<f32>;
    var n_beams: i32;
    var night_s: f32;
    var i: i32 = 0i;
    var to_p: vec3<f32>;
    var dist: f32;
    var range: f32;
    var lp: vec4<f32>;
    var luv: vec2<f32>;
    var cookie: f32;
    var att: f32;
    var eye_dist: f32;
    var fog_amt: f32;
    var local_8: vec3<f32>;
    var out_c: vec3<f32>;

    let _e95 = v_uv_1;
    let _e96 = textureSample(skid_tex_tex, skid_tex_smp, _e95);
    tex = _e96;
    let _e100 = v_uv_1;
    let _e106 = v_uv_1;
    edge_feather = (smoothstep(0f, 0.08f, _e100.x) * (1f - smoothstep(0.92f, 1f, _e106.x)));
    let _e112 = tex;
    let _e114 = v_color_1;
    let _e117 = edge_feather;
    alpha = ((_e112.w * _e114.w) * _e117);
    let _e120 = alpha;
    if (_e120 <= 0.005f) {
        discard;
    }
    let _e123 = v_normal_1;
    n_2 = normalize(_e123);
    let _e126 = push_c;
    sun = normalize(_e126.sun_dir.xyz);
    let _e131 = push_c;
    up = normalize(_e131.up_dir.xyz);
    let _e136 = frame;
    if (_e136.sun_color.w >= 0f) {
        let _e141 = frame;
        local_3 = _e141.sun_color.xyz;
    } else {
        local_3 = vec3<f32>(0.9695f, 0.8358f, 0.584f);
    }
    let _e149 = local_3;
    sun_col = _e149;
    let _e151 = frame;
    if (_e151.sun_color.w >= 0f) {
        let _e156 = frame;
        local_4 = _e156.sky_color.xyz;
    } else {
        local_4 = vec3<f32>(0.1687f, 0.2229f, 0.2746f);
    }
    let _e164 = local_4;
    sky_col = _e164;
    let _e166 = frame;
    if (_e166.sun_color.w >= 0f) {
        let _e171 = frame;
        local_5 = _e171.ground_color.xyz;
    } else {
        local_5 = vec3<f32>(0.1788f, 0.1729f, 0.1024f);
    }
    let _e179 = local_5;
    gnd_col = _e179;
    let _e181 = frame;
    if (_e181.sun_color.w >= 0f) {
        let _e186 = frame;
        local_6 = clamp(_e186.sun_color.w, 0f, 1f);
    } else {
        let _e192 = frame;
        local_6 = clamp(_e192.shadow.z, 0f, 1f);
    }
    let _e199 = local_6;
    shadow_scale = _e199;
    let _e201 = n_2;
    let _e202 = sun;
    ndl = max(dot(_e201, _e202), 0f);
    let _e208 = v_world_pos_1;
    let _e209 = n_2;
    let _e210 = skid_shadow(_e208, _e209);
    let _e211 = shadow_scale;
    sh = mix(1f, _e210, _e211);
    let _e214 = sun_col;
    let _e215 = ndl;
    let _e216 = sh;
    let _e219 = gnd_col;
    let _e220 = sky_col;
    let _e223 = n_2;
    let _e224 = up;
    lit = ((_e214 * (_e215 * _e216)) + (mix(_e219, _e220, vec3((0.5f + (0.5f * dot(_e223, _e224))))) * 1.15f));
    let _e234 = push_c;
    is_rut = (_e234.up_dir.w > 0.5f);
    let _e240 = tex;
    tread_luma = dot(_e240.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
    let _e252 = v_color_1;
    asphalt_tint = mix(vec3<f32>(0.025f, 0.025f, 0.028f), _e252.xyz, vec3(0.85f));
    let _e258 = is_rut;
    if _e258 {
        let _e259 = tex;
        let _e265 = v_color_1;
        local_7 = (_e259.xyz * mix(vec3<f32>(0.48f, 0.37f, 0.27f), (_e265.xyz * vec3<f32>(0.62f, 0.52f, 0.4f)), vec3(0.5f)));
    } else {
        let _e276 = asphalt_tint;
        let _e279 = tex;
        let _e281 = tread_luma;
        local_7 = (_e276 * mix(vec3(0.45f), max(_e279.xyz, vec3((_e281 * 0.55f))), vec3(0.85f)));
    }
    let _e291 = local_7;
    base = _e291;
    let _e293 = base;
    let _e294 = lit;
    let _e296 = push_c;
    col = ((_e293 * _e294) * _e296.sun_dir.w);
    let _e301 = headlights;
    n_beams = i32((_e301.count_night.x + 0.5f));
    let _e308 = headlights;
    night_s = _e308.count_night.y;
    let _e312 = n_beams;
    let _e315 = night_s;
    if ((_e312 > 0i) && (_e315 > 0.01f)) {
        {
            loop {
                let _e321 = i;
                if !((_e321 < 16i)) {
                    break;
                }
                {
                    let _e328 = i;
                    let _e329 = n_beams;
                    if (_e328 >= _e329) {
                        break;
                    }
                    let _e331 = v_world_pos_1;
                    let _e332 = i;
                    let _e335 = headlights.beams[_e332];
                    to_p = (_e331 - _e335.origin_range.xyz);
                    let _e340 = to_p;
                    dist = length(_e340);
                    let _e343 = i;
                    let _e346 = headlights.beams[_e343];
                    range = _e346.origin_range.w;
                    let _e350 = dist;
                    let _e351 = range;
                    let _e353 = dist;
                    if ((_e350 > _e351) || (_e353 < 0.2f)) {
                        continue;
                    }
                    let _e357 = i;
                    let _e360 = headlights.beams[_e357];
                    let _e362 = v_world_pos_1;
                    lp = (_e360.proj * vec4<f32>(_e362.x, _e362.y, _e362.z, 1f));
                    let _e370 = lp;
                    if (_e370.w <= 0.1f) {
                        continue;
                    }
                    let _e374 = lp;
                    let _e376 = lp;
                    luv = (((_e374.xy / vec2(_e376.w)) * 0.5f) + vec2(0.5f));
                    let _e386 = luv;
                    let _e390 = luv;
                    let _e395 = luv;
                    let _e400 = luv;
                    if ((((_e386.x < 0f) || (_e390.x > 1f)) || (_e395.y < 0f)) || (_e400.y > 1f)) {
                        continue;
                    }
                    let _e405 = luv;
                    let _e406 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e405);
                    cookie = _e406.x;
                    let _e410 = dist;
                    let _e411 = range;
                    att = pow(clamp((1f - (_e410 / _e411)), 0f, 1f), 1.8f);
                    let _e420 = col;
                    let _e421 = base;
                    let _e422 = i;
                    let _e425 = headlights.beams[_e422];
                    let _e429 = cookie;
                    let _e430 = att;
                    let _e432 = i;
                    let _e435 = headlights.beams[_e432];
                    let _e439 = night_s;
                    col = (_e420 + ((_e421 * _e425.color.xyz) * (((_e429 * _e430) * _e435.dir_power.w) * _e439)));
                }
                continuing {
                    let _e325 = i;
                    i = (_e325 + 1i);
                }
            }
        }
    }
    let _e443 = frame;
    let _e446 = v_world_pos_1;
    eye_dist = length((_e443.eye.xyz - _e446));
    let _e450 = frame;
    if (_e450.sun_color.w >= 0f) {
        {
            let _e456 = eye_dist;
            let _e457 = frame;
            let _e464 = frame;
            fog_amt = clamp((1f - exp2((-(max((_e456 - _e457.fog_color.w), 0f)) * max(_e464.fog_params.x, 0f)))), 0f, 0.9f);
            let _e476 = col;
            let _e477 = frame;
            let _e480 = fog_amt;
            col = mix(_e476, _e477.fog_color.xyz, vec3(_e480));
        }
    }
    let _e483 = alpha;
    let _e487 = eye_dist;
    alpha = (_e483 * (1f - smoothstep(100f, 160f, _e487)));
    if kLinearOut {
        let _e491 = col;
        local_8 = min(max(_e491, vec3(0f)), vec3(4f));
    } else {
        let _e498 = col;
        let _e499 = encode_srgb(_e498);
        local_8 = _e499;
    }
    let _e501 = local_8;
    out_c = _e501;
    let _e503 = out_c;
    let _e504 = alpha;
    out_color = vec4<f32>(_e503.x, _e503.y, _e503.z, clamp(_e504, 0f, 1f));
    return;
}

@fragment 
fn main(@location(0) v_world_pos: vec3<f32>, @location(1) v_normal: vec3<f32>, @location(2) v_uv: vec2<f32>, @location(3) v_color: vec4<f32>) -> FragmentOutput {
    v_world_pos_1 = v_world_pos;
    v_normal_1 = v_normal;
    v_uv_1 = v_uv;
    v_color_1 = v_color;
    main_1();
    let _e116 = out_color;
    return FragmentOutput(_e116);
}
