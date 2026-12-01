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
    var u_lo: f32;
    var u_hi: f32;
    var uvc: vec2<f32>;

    s_1 = s;
    x_off_1 = x_off;
    inv_c_1 = inv_c;
    let _e101 = s_1;
    let _e107 = inv_c_1;
    let _e109 = x_off_1;
    let _e111 = s_1;
    uv = vec2<f32>(((((_e101.x * 0.5f) + 0.5f) * _e107) + _e109), ((_e111.y * 0.5f) + 0.5f));
    let _e119 = x_off_1;
    let _e120 = frame;
    let _e123 = inv_c_1;
    u_lo = (_e119 + (_e120.shadow.y * _e123));
    let _e127 = x_off_1;
    let _e128 = inv_c_1;
    let _e130 = frame;
    let _e133 = inv_c_1;
    u_hi = ((_e127 + _e128) - (_e130.shadow.y * _e133));
    let _e137 = uv;
    let _e139 = u_lo;
    let _e140 = u_hi;
    let _e142 = uv;
    uvc = vec2<f32>(clamp(_e137.x, _e139, _e140), clamp(_e142.y, 0.0005f, 0.9995f));
    let _e149 = uvc;
    let _e150 = s_1;
    let _e154 = vec3<f32>(_e149.x, _e149.y, _e150.z);
    let _e157 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e154.xy, _e154.z);
    return _e157;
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
    var sf: vec4<f32>;
    var edge_f: f32;
    var local_3: f32;
    var lit_f: f32;
    var sf_1: vec4<f32>;
    var edge_f_1: f32;
    var local_4: f32;
    var lit_f_1: f32;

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
            let _e235 = edge_m;
            if (_e234 && (_e235 < 0.8f)) {
                let _e239 = lit_m;
                return clamp(_e239, 0f, 1f);
            }
            let _e243 = frame;
            if (_e243.shadow_far_bias.y > 0.5f) {
                {
                    let _e248 = frame;
                    let _e250 = p_1;
                    let _e251 = n_1;
                    let _e252 = frame;
                    let _e256 = (_e250 + (_e251 * _e252.shadow_far_bias.x));
                    sf = (_e248.shadow_matrix_far * vec4<f32>(_e256.x, _e256.y, _e256.z, 1f));
                    let _e264 = sf;
                    let _e267 = sf;
                    edge_f = max(abs(_e264.x), abs(_e267.y));
                    let _e272 = edge_f;
                    let _e275 = sf;
                    let _e280 = sf;
                    if (((_e272 < 1f) && (_e275.z > 0f)) && (_e280.z < 1f)) {
                        let _e285 = sf;
                        let _e287 = inv_c_2;
                        let _e289 = inv_c_2;
                        let _e290 = sample_cascade(_e285, (2f * _e287), _e289);
                        local_3 = _e290;
                    } else {
                        local_3 = 1f;
                    }
                    let _e293 = local_3;
                    lit_f = _e293;
                    let _e295 = mid_ok;
                    if _e295 {
                        let _e296 = lit_m;
                        let _e297 = lit_f;
                        let _e300 = edge_m;
                        return clamp(mix(_e296, _e297, smoothstep(0.8f, 0.98f, _e300)), 0f, 1f);
                    }
                    let _e306 = lit_f;
                    return clamp(_e306, 0f, 1f);
                }
            }
            let _e310 = mid_ok;
            if _e310 {
                let _e311 = lit_m;
                return clamp(_e311, 0f, 1f);
            }
            return 1f;
        }
    }
    let _e316 = near_ok;
    let _e317 = edge_n;
    if (_e316 && (_e317 < 0.8f)) {
        let _e321 = lit_n;
        return clamp(_e321, 0f, 1f);
    }
    let _e325 = frame;
    if (_e325.shadow_far_bias.y > 0.5f) {
        {
            let _e330 = frame;
            let _e332 = p_1;
            let _e333 = n_1;
            let _e334 = frame;
            let _e338 = (_e332 + (_e333 * _e334.shadow_far_bias.x));
            sf_1 = (_e330.shadow_matrix_far * vec4<f32>(_e338.x, _e338.y, _e338.z, 1f));
            let _e346 = sf_1;
            let _e349 = sf_1;
            edge_f_1 = max(abs(_e346.x), abs(_e349.y));
            let _e354 = edge_f_1;
            let _e357 = sf_1;
            let _e362 = sf_1;
            if (((_e354 < 1f) && (_e357.z > 0f)) && (_e362.z < 1f)) {
                let _e367 = sf_1;
                let _e370 = sample_cascade(_e367, 0.5f, 0.5f);
                local_4 = _e370;
            } else {
                local_4 = 1f;
            }
            let _e373 = local_4;
            lit_f_1 = _e373;
            let _e375 = near_ok;
            if _e375 {
                let _e376 = lit_n;
                let _e377 = lit_f_1;
                let _e380 = edge_n;
                return clamp(mix(_e376, _e377, smoothstep(0.8f, 0.98f, _e380)), 0f, 1f);
            }
            let _e386 = lit_f_1;
            return clamp(_e386, 0f, 1f);
        }
    }
    let _e390 = near_ok;
    if _e390 {
        let _e391 = lit_n;
        return clamp(_e391, 0f, 1f);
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
    var local_5: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_6: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_7: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_8: f32;
    var shadow_scale: f32;
    var ndl: f32;
    var sh: f32;
    var local_9: f32;
    var ibl_amb: f32;
    var lit: vec3<f32>;
    var is_rut: bool;
    var tread_luma: f32;
    var asphalt_tint: vec3<f32>;
    var local_10: vec3<f32>;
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
    var local_11: vec3<f32>;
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
        local_5 = _e141.sun_color.xyz;
    } else {
        local_5 = vec3<f32>(0.9695f, 0.8358f, 0.584f);
    }
    let _e149 = local_5;
    sun_col = _e149;
    let _e151 = frame;
    if (_e151.sun_color.w >= 0f) {
        let _e156 = frame;
        local_6 = _e156.sky_color.xyz;
    } else {
        local_6 = vec3<f32>(0.1687f, 0.2229f, 0.2746f);
    }
    let _e164 = local_6;
    sky_col = _e164;
    let _e166 = frame;
    if (_e166.sun_color.w >= 0f) {
        let _e171 = frame;
        local_7 = _e171.ground_color.xyz;
    } else {
        local_7 = vec3<f32>(0.1788f, 0.1729f, 0.1024f);
    }
    let _e179 = local_7;
    gnd_col = _e179;
    let _e181 = frame;
    if (_e181.sun_color.w >= 0f) {
        let _e186 = frame;
        local_8 = clamp(_e186.sun_color.w, 0f, 1f);
    } else {
        let _e192 = frame;
        local_8 = clamp(_e192.shadow.z, 0f, 1f);
    }
    let _e199 = local_8;
    shadow_scale = _e199;
    let _e201 = n_2;
    let _e202 = sun;
    ndl = max(dot(_e201, _e202), 0f);
    let _e208 = v_world_pos_1;
    let _e209 = n_2;
    let _e210 = skid_shadow(_e208, _e209);
    let _e211 = shadow_scale;
    sh = mix(1f, _e210, _e211);
    let _e214 = frame;
    if (_e214.sun_color.w >= 0f) {
        let _e219 = frame;
        local_9 = max(_e219.car_light_top.w, 0.01f);
    } else {
        local_9 = 1f;
    }
    let _e226 = local_9;
    ibl_amb = _e226;
    let _e228 = sun_col;
    let _e229 = ndl;
    let _e230 = sh;
    let _e233 = gnd_col;
    let _e234 = sky_col;
    let _e237 = n_2;
    let _e238 = up;
    let _e245 = ibl_amb;
    lit = ((_e228 * (_e229 * _e230)) + (mix(_e233, _e234, vec3((0.5f + (0.5f * dot(_e237, _e238))))) * (1.15f * _e245)));
    let _e250 = push_c;
    is_rut = (_e250.up_dir.w > 0.5f);
    let _e256 = tex;
    tread_luma = dot(_e256.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
    let _e268 = v_color_1;
    asphalt_tint = mix(vec3<f32>(0.025f, 0.025f, 0.028f), _e268.xyz, vec3(0.85f));
    let _e274 = is_rut;
    if _e274 {
        let _e275 = tex;
        let _e281 = v_color_1;
        local_10 = (_e275.xyz * mix(vec3<f32>(0.48f, 0.37f, 0.27f), (_e281.xyz * vec3<f32>(0.62f, 0.52f, 0.4f)), vec3(0.5f)));
    } else {
        let _e292 = asphalt_tint;
        let _e295 = tex;
        let _e297 = tread_luma;
        local_10 = (_e292 * mix(vec3(0.45f), max(_e295.xyz, vec3((_e297 * 0.55f))), vec3(0.85f)));
    }
    let _e307 = local_10;
    base = _e307;
    let _e309 = base;
    let _e310 = lit;
    let _e312 = push_c;
    col = ((_e309 * _e310) * _e312.sun_dir.w);
    let _e317 = headlights;
    n_beams = i32((_e317.count_night.x + 0.5f));
    let _e324 = headlights;
    night_s = _e324.count_night.y;
    let _e328 = n_beams;
    let _e331 = night_s;
    if ((_e328 > 0i) && (_e331 > 0.01f)) {
        {
            loop {
                let _e337 = i;
                if !((_e337 < 16i)) {
                    break;
                }
                {
                    let _e344 = i;
                    let _e345 = n_beams;
                    if (_e344 >= _e345) {
                        break;
                    }
                    let _e347 = v_world_pos_1;
                    let _e348 = i;
                    let _e351 = headlights.beams[_e348];
                    to_p = (_e347 - _e351.origin_range.xyz);
                    let _e356 = to_p;
                    dist = length(_e356);
                    let _e359 = i;
                    let _e362 = headlights.beams[_e359];
                    range = _e362.origin_range.w;
                    let _e366 = dist;
                    let _e367 = range;
                    let _e369 = dist;
                    if ((_e366 > _e367) || (_e369 < 0.2f)) {
                        continue;
                    }
                    let _e373 = i;
                    let _e376 = headlights.beams[_e373];
                    let _e378 = v_world_pos_1;
                    lp = (_e376.proj * vec4<f32>(_e378.x, _e378.y, _e378.z, 1f));
                    let _e386 = lp;
                    if (_e386.w <= 0.1f) {
                        continue;
                    }
                    let _e390 = lp;
                    let _e392 = lp;
                    luv = (((_e390.xy / vec2(_e392.w)) * 0.5f) + vec2(0.5f));
                    let _e402 = luv;
                    let _e406 = luv;
                    let _e411 = luv;
                    let _e416 = luv;
                    if ((((_e402.x < 0f) || (_e406.x > 1f)) || (_e411.y < 0f)) || (_e416.y > 1f)) {
                        continue;
                    }
                    let _e421 = luv;
                    let _e422 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e421);
                    cookie = _e422.x;
                    let _e426 = dist;
                    let _e427 = range;
                    att = pow(clamp((1f - (_e426 / _e427)), 0f, 1f), 1.8f);
                    let _e436 = col;
                    let _e437 = base;
                    let _e438 = i;
                    let _e441 = headlights.beams[_e438];
                    let _e445 = cookie;
                    let _e446 = att;
                    let _e448 = i;
                    let _e451 = headlights.beams[_e448];
                    let _e455 = night_s;
                    col = (_e436 + ((_e437 * _e441.color.xyz) * (((_e445 * _e446) * _e451.dir_power.w) * _e455)));
                }
                continuing {
                    let _e341 = i;
                    i = (_e341 + 1i);
                }
            }
        }
    }
    let _e459 = frame;
    let _e462 = v_world_pos_1;
    eye_dist = length((_e459.eye.xyz - _e462));
    let _e466 = frame;
    if (_e466.sun_color.w >= 0f) {
        {
            let _e472 = eye_dist;
            let _e473 = frame;
            let _e480 = frame;
            fog_amt = clamp((1f - exp2((-(max((_e472 - _e473.fog_color.w), 0f)) * max(_e480.fog_params.x, 0f)))), 0f, 0.9f);
            let _e492 = col;
            let _e493 = frame;
            let _e496 = fog_amt;
            col = mix(_e492, _e493.fog_color.xyz, vec3(_e496));
        }
    }
    let _e499 = alpha;
    let _e503 = eye_dist;
    alpha = (_e499 * (1f - smoothstep(100f, 160f, _e503)));
    if kLinearOut {
        let _e507 = col;
        local_11 = min(max(_e507, vec3(0f)), vec3(4f));
    } else {
        let _e514 = col;
        let _e515 = encode_srgb(_e514);
        local_11 = _e515;
    }
    let _e517 = local_11;
    out_c = _e517;
    let _e519 = out_c;
    let _e520 = alpha;
    out_color = vec4<f32>(_e519.x, _e519.y, _e519.z, clamp(_e520, 0f, 1f));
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
