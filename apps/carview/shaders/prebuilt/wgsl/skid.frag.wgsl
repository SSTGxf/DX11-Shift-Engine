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
    beams: array<HeadlightBeam, 24>,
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
    var col_lin: vec3<f32>;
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
    var edge: f32;
    var to_frag: vec3<f32>;
    var eye_dist: f32;
    var view_dir: vec3<f32>;
    var fog_dist: f32;
    var world_y: f32;
    var h_span: f32;
    var h_u: f32;
    var h_smooth: f32;
    var fog_amt: f32;
    var sc_dist: f32;
    var sc_ang: f32;
    var fog_col: vec3<f32>;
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
    let _e256 = v_color_1;
    col_lin = pow(max(_e256.xyz, vec3(0f)), vec3(2.2f));
    let _e265 = tex;
    tread_luma = dot(_e265.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
    let _e277 = col_lin;
    asphalt_tint = mix(vec3<f32>(0.025f, 0.025f, 0.028f), _e277, vec3(0.85f));
    let _e282 = is_rut;
    if _e282 {
        let _e283 = tex;
        let _e285 = col_lin;
        local_10 = (_e283.xyz * _e285);
    } else {
        let _e287 = asphalt_tint;
        let _e290 = tex;
        let _e292 = tread_luma;
        local_10 = (_e287 * mix(vec3(0.45f), max(_e290.xyz, vec3((_e292 * 0.55f))), vec3(0.85f)));
    }
    let _e302 = local_10;
    base = _e302;
    let _e304 = base;
    let _e305 = lit;
    let _e307 = push_c;
    col = ((_e304 * _e305) * _e307.sun_dir.w);
    let _e312 = headlights;
    n_beams = i32((_e312.count_night.x + 0.5f));
    let _e319 = headlights;
    night_s = _e319.count_night.y;
    let _e323 = n_beams;
    let _e326 = night_s;
    if ((_e323 > 0i) && (_e326 > 0.01f)) {
        {
            loop {
                let _e332 = i;
                if !((_e332 < 24i)) {
                    break;
                }
                {
                    let _e339 = i;
                    let _e340 = n_beams;
                    if (_e339 >= _e340) {
                        break;
                    }
                    let _e342 = v_world_pos_1;
                    let _e343 = i;
                    let _e346 = headlights.beams[_e343];
                    to_p = (_e342 - _e346.origin_range.xyz);
                    let _e351 = to_p;
                    dist = length(_e351);
                    let _e354 = i;
                    let _e357 = headlights.beams[_e354];
                    range = _e357.origin_range.w;
                    let _e361 = dist;
                    let _e362 = range;
                    let _e364 = dist;
                    if ((_e361 > _e362) || (_e364 < 0.2f)) {
                        continue;
                    }
                    let _e368 = i;
                    let _e371 = headlights.beams[_e368];
                    let _e373 = v_world_pos_1;
                    lp = (_e371.proj * vec4<f32>(_e373.x, _e373.y, _e373.z, 1f));
                    let _e381 = lp;
                    if (_e381.w <= 0.1f) {
                        continue;
                    }
                    let _e385 = lp;
                    let _e387 = lp;
                    luv = (((_e385.xy / vec2(_e387.w)) * 0.5f) + vec2(0.5f));
                    let _e397 = luv;
                    let _e401 = luv;
                    let _e406 = luv;
                    let _e411 = luv;
                    if ((((_e397.x < 0f) || (_e401.x > 1f)) || (_e406.y < 0f)) || (_e411.y > 1f)) {
                        continue;
                    }
                    let _e416 = luv;
                    let _e417 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e416);
                    cookie = _e417.x;
                    let _e421 = dist;
                    let _e422 = range;
                    att = pow(clamp((1f - (_e421 / _e422)), 0f, 1f), 1.8f);
                    let _e433 = luv;
                    let _e439 = luv;
                    let _e446 = luv;
                    let _e453 = luv;
                    edge = (((smoothstep(0f, 0.08f, _e433.x) * (1f - smoothstep(0.92f, 1f, _e439.x))) * smoothstep(0f, 0.08f, _e446.y)) * (1f - smoothstep(0.92f, 1f, _e453.y)));
                    let _e459 = col;
                    let _e460 = base;
                    let _e461 = i;
                    let _e464 = headlights.beams[_e461];
                    let _e468 = cookie;
                    let _e469 = att;
                    let _e471 = edge;
                    let _e473 = i;
                    let _e476 = headlights.beams[_e473];
                    let _e480 = night_s;
                    let _e482 = push_c;
                    col = (_e459 + ((_e460 * _e464.color.xyz) * (((((_e468 * _e469) * _e471) * _e476.dir_power.w) * _e480) * _e482.sun_dir.w)));
                }
                continuing {
                    let _e336 = i;
                    i = (_e336 + 1i);
                }
            }
        }
    }
    let _e488 = v_world_pos_1;
    let _e489 = frame;
    to_frag = (_e488 - _e489.eye.xyz);
    let _e494 = to_frag;
    eye_dist = length(_e494);
    let _e497 = frame;
    if (_e497.sun_color.w >= 0f) {
        {
            let _e502 = to_frag;
            let _e503 = eye_dist;
            view_dir = (_e502 / vec3(max(_e503, 0.001f)));
            let _e510 = eye_dist;
            let _e511 = frame;
            let _e518 = frame;
            fog_dist = (1f - exp2((-(max((_e510 - _e511.fog_color.w), 0f)) * max(_e518.fog_params.x, 0f))));
            let _e527 = eye_dist;
            let _e528 = view_dir;
            let _e529 = up;
            let _e532 = frame;
            world_y = ((_e527 * dot(_e528, _e529)) + _e532.car_light_bot.w);
            let _e537 = frame;
            let _e540 = frame;
            h_span = max((_e537.fog_params.z - _e540.fog_params.y), 1f);
            let _e547 = world_y;
            let _e548 = frame;
            let _e552 = h_span;
            h_u = clamp(((_e547 - _e548.fog_params.y) / _e552), 0f, 1f);
            let _e558 = h_u;
            let _e559 = h_u;
            let _e563 = h_u;
            h_smooth = ((_e558 * _e559) * (3f - (2f * _e563)));
            let _e568 = fog_dist;
            let _e570 = h_smooth;
            let _e571 = frame;
            fog_amt = clamp((_e568 * (1f - (_e570 * _e571.fog_params.w))), 0f, 1f);
            let _e581 = eye_dist;
            sc_dist = clamp((_e581 / 10000f), 0f, 1f);
            let _e588 = view_dir;
            let _e589 = sun;
            let _e594 = frame;
            sc_ang = pow(clamp(dot(_e588, _e589), 0f, 1f), max(_e594.fog_scatter.w, 1f));
            let _e601 = frame;
            let _e604 = frame;
            let _e607 = sc_dist;
            let _e608 = sc_ang;
            fog_col = mix(_e601.fog_color.xyz, _e604.fog_scatter.xyz, vec3((_e607 * _e608)));
            let _e613 = col;
            let _e615 = fog_amt;
            let _e618 = fog_amt;
            let _e619 = fog_col;
            col = ((_e613 * (1f - _e615)) + (_e618 * _e619));
        }
    }
    let _e622 = alpha;
    let _e626 = eye_dist;
    alpha = (_e622 * (1f - smoothstep(100f, 160f, _e626)));
    if kLinearOut {
        let _e630 = col;
        local_11 = min(max(_e630, vec3(0f)), vec3(4f));
    } else {
        let _e637 = col;
        let _e638 = encode_srgb(_e637);
        local_11 = _e638;
    }
    let _e640 = local_11;
    out_c = _e640;
    let _e642 = out_c;
    let _e643 = alpha;
    out_color = vec4<f32>(_e642.x, _e642.y, _e642.z, clamp(_e643, 0f, 1f));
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
