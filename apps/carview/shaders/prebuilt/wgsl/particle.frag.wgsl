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

struct ParticlePush {
    viewport_near: vec4<f32>,
    sun_dir: vec4<f32>,
    up_dir: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

@id(0) override kLinearOut: bool = false;
@id(1) override kReverseZ: bool = false;

@group(0) @binding(0) 
var<uniform> frame: Frame;
@group(0) @binding(2) 
var shadow_map_tex: texture_depth_2d_array;
@group(0) @binding(18) 
var shadow_map_smp: sampler_comparison;
@group(0) @binding(3) 
var headlight_cookie_tex: texture_2d<f32>;
@group(0) @binding(19) 
var headlight_cookie_smp: sampler;
@group(0) @binding(4) 
var<uniform> headlights: Headlights;
@group(1) @binding(0) 
var particle_atlas_tex: texture_2d<f32>;
@group(1) @binding(16) 
var particle_atlas_smp: sampler;
@group(1) @binding(1) 
var scene_depth_tex: texture_2d<f32>;
@group(1) @binding(17) 
var scene_depth_smp: sampler;
@group(2) @binding(0) 
var<uniform> push_c: ParticlePush;
var<private> v_world_pos_1: vec3<f32>;
var<private> v_uv_1: vec2<f32>;
var<private> v_color_1: vec4<f32>;
var<private> v_light_1: vec4<f32>;
var<private> v_extra_1: vec4<f32>;
var<private> v_local_uv_1: vec2<f32>;
var<private> v_shadow_near_1: vec4<f32>;
var<private> out_color: vec4<f32>;
var<private> gl_FragCoord_1: vec4<f32>;

fn sample_cascade(s: vec4<f32>, layer: f32) -> f32 {
    var s_1: vec4<f32>;
    var layer_1: f32;
    var uvc: vec2<f32>;

    s_1 = s;
    layer_1 = layer;
    let _e105 = s_1;
    uvc = clamp(((_e105.xy * 0.5f) + vec2(0.5f)), vec2(0.0005f), vec2(0.9995f));
    let _e118 = uvc;
    let _e119 = layer_1;
    let _e120 = s_1;
    let _e124 = vec4<f32>(_e118.x, _e118.y, _e119, _e120.z);
    let _e129 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e124.xy, i32(_e124.z), _e124.w);
    return _e129;
}

fn particle_shadow(p: vec3<f32>) -> f32 {
    var p_1: vec3<f32>;
    var three_c: bool;
    var sn: vec4<f32>;
    var edge_n: f32;
    var near_ok: bool;
    var local: f32;
    var lit_n: f32;
    var sm: vec4<f32>;
    var edge_m: f32;
    var mid_ok: bool;
    var local_1: f32;
    var lit_m: f32;
    var sf: vec4<f32>;
    var edge_f: f32;
    var local_2: f32;
    var lit_f: f32;
    var sf_1: vec4<f32>;
    var edge_f_1: f32;
    var local_3: f32;
    var lit_f_1: f32;
    var local_4: f32;
    var blend: f32;

    p_1 = p;
    let _e103 = frame;
    if (_e103.shadow.x < 0.5f) {
        return 1f;
    }
    let _e109 = frame;
    three_c = (_e109.shadow_mid_bias.y > 0.5f);
    let _e115 = v_shadow_near_1;
    sn = _e115;
    let _e117 = sn;
    let _e120 = sn;
    edge_n = max(abs(_e117.x), abs(_e120.y));
    let _e125 = edge_n;
    let _e128 = sn;
    let _e133 = sn;
    if (((_e125 < 0.85f) && (_e128.z > 0f)) && (_e133.z < 1f)) {
        {
            let _e138 = sn;
            let _e140 = sample_cascade(_e138, 0f);
            return clamp(_e140, 0f, 1f);
        }
    }
    let _e144 = edge_n;
    let _e147 = sn;
    let _e152 = sn;
    near_ok = (((_e144 < 1f) && (_e147.z > 0f)) && (_e152.z < 1f));
    let _e158 = near_ok;
    if _e158 {
        let _e159 = sn;
        let _e161 = sample_cascade(_e159, 0f);
        local = _e161;
    } else {
        local = 1f;
    }
    let _e164 = local;
    lit_n = _e164;
    let _e166 = three_c;
    if _e166 {
        {
            let _e167 = frame;
            let _e169 = p_1;
            sm = (_e167.shadow_matrix_mid * vec4<f32>(_e169.x, _e169.y, _e169.z, 1f));
            let _e177 = sm;
            let _e180 = sm;
            edge_m = max(abs(_e177.x), abs(_e180.y));
            let _e185 = edge_m;
            let _e188 = sm;
            let _e193 = sm;
            mid_ok = (((_e185 < 1f) && (_e188.z > 0f)) && (_e193.z < 1f));
            let _e199 = mid_ok;
            if _e199 {
                let _e200 = sm;
                let _e202 = sample_cascade(_e200, 1f);
                local_1 = _e202;
            } else {
                local_1 = 1f;
            }
            let _e205 = local_1;
            lit_m = _e205;
            let _e207 = near_ok;
            if _e207 {
                let _e208 = lit_n;
                let _e209 = lit_m;
                let _e212 = edge_n;
                return clamp(mix(_e208, _e209, smoothstep(0.85f, 1f, _e212)), 0f, 1f);
            }
            let _e218 = mid_ok;
            let _e219 = edge_m;
            if (_e218 && (_e219 < 0.85f)) {
                let _e223 = lit_m;
                return clamp(_e223, 0f, 1f);
            }
            let _e227 = frame;
            if (_e227.shadow_far_bias.y > 0.5f) {
                {
                    let _e232 = frame;
                    let _e234 = p_1;
                    sf = (_e232.shadow_matrix_far * vec4<f32>(_e234.x, _e234.y, _e234.z, 1f));
                    let _e242 = sf;
                    let _e245 = sf;
                    edge_f = max(abs(_e242.x), abs(_e245.y));
                    let _e250 = edge_f;
                    let _e253 = sf;
                    let _e258 = sf;
                    if (((_e250 < 1f) && (_e253.z > 0f)) && (_e258.z < 1f)) {
                        let _e263 = sf;
                        let _e265 = sample_cascade(_e263, 2f);
                        local_2 = _e265;
                    } else {
                        local_2 = 1f;
                    }
                    let _e268 = local_2;
                    lit_f = _e268;
                    let _e270 = mid_ok;
                    if _e270 {
                        let _e271 = lit_m;
                        let _e272 = lit_f;
                        let _e275 = edge_m;
                        return clamp(mix(_e271, _e272, smoothstep(0.85f, 1f, _e275)), 0f, 1f);
                    }
                    let _e281 = lit_f;
                    return clamp(_e281, 0f, 1f);
                }
            }
            let _e285 = lit_m;
            return clamp(_e285, 0f, 1f);
        }
    }
    let _e289 = frame;
    if (_e289.shadow_far_bias.y > 0.5f) {
        {
            let _e294 = frame;
            let _e296 = p_1;
            sf_1 = (_e294.shadow_matrix_far * vec4<f32>(_e296.x, _e296.y, _e296.z, 1f));
            let _e304 = sf_1;
            let _e307 = sf_1;
            edge_f_1 = max(abs(_e304.x), abs(_e307.y));
            let _e312 = edge_f_1;
            let _e315 = sf_1;
            let _e320 = sf_1;
            if (((_e312 < 1f) && (_e315.z > 0f)) && (_e320.z < 1f)) {
                let _e325 = sf_1;
                let _e327 = sample_cascade(_e325, 1f);
                local_3 = _e327;
            } else {
                local_3 = 1f;
            }
            let _e330 = local_3;
            lit_f_1 = _e330;
            let _e332 = near_ok;
            if _e332 {
                let _e335 = edge_n;
                local_4 = smoothstep(0.85f, 1f, _e335);
            } else {
                local_4 = 1f;
            }
            let _e339 = local_4;
            blend = _e339;
            let _e341 = lit_n;
            let _e342 = lit_f_1;
            let _e343 = blend;
            return clamp(mix(_e341, _e342, _e343), 0f, 1f);
        }
    }
    let _e348 = lit_n;
    return clamp(_e348, 0f, 1f);
}

fn linearize_depth(d: f32, near_p: f32) -> f32 {
    var d_1: f32;
    var near_p_1: f32;
    var far_p: f32 = 16000f;

    d_1 = d;
    near_p_1 = near_p;
    if kReverseZ {
        {
            let _e105 = near_p_1;
            let _e106 = d_1;
            return (_e105 / max(_e106, 0.00001f));
        }
    }
    let _e112 = near_p_1;
    let _e113 = far_p;
    let _e115 = far_p;
    let _e116 = d_1;
    let _e117 = far_p;
    let _e118 = near_p_1;
    return ((_e112 * _e113) / max((_e115 - (_e116 * (_e117 - _e118))), 0.0001f));
}

fn encode_srgb(c: vec3<f32>) -> vec3<f32> {
    var c_1: vec3<f32>;

    c_1 = c;
    let _e103 = c_1;
    c_1 = max(_e103, vec3(0f));
    let _e107 = c_1;
    let _e111 = c_1;
    let _e123 = c_1;
    return mix((_e107 * 12.92f), ((1.055f * pow(_e111, vec3(0.41666666f))) - vec3(0.055f)), step(vec3(0.0031308f), _e123));
}

fn main_1() {
    var eye_dist: f32;
    var cock_fade: f32;
    var tex: vec4<f32>;
    var flags: u32;
    var dynamic_light: bool;
    var additive: bool;
    var tex2_slot: u32;
    var qd: vec2<f32>;
    var qr: f32;
    var quad_radial: f32;
    var quad_border: f32;
    var base_luma: f32;
    var base_peak: f32;
    var raw_soft: f32;
    var soft_m: f32;
    var grad_q: f32;
    var grad_v: f32;
    var grad_u: f32;
    var inv_grid: f32 = 0.1f;
    var pad: f32 = 0.0005859375f;
    var cell2_: vec2<f32>;
    var uv2_: vec2<f32>;
    var tex2_: vec4<f32>;
    var alpha: f32;
    var shape_mask: f32;
    var soft_tex_a: f32;
    var local_5: f32;
    var stack_atten: f32;
    var suv: vec2<f32>;
    var dsz: vec2<i32>;
    var dpx: vec2<i32>;
    var sd: f32;
    var near_p_2: f32;
    var z_scene: f32;
    var z_part: f32;
    var dz: f32;
    var col: vec3<f32>;
    var local_6: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_7: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_8: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_9: f32;
    var shadow_scale: f32;
    var local_10: f32;
    var sh: f32;
    var amb_w: f32;
    var sun_w: f32;
    var sky_w: f32;
    var lit: vec3<f32>;
    var n_beams: i32;
    var night_s: f32;
    var hl_pow: f32;
    var hl_acc: vec3<f32> = vec3(0f);
    var i: i32 = 0i;
    var to_p: vec3<f32>;
    var dist: f32;
    var range: f32;
    var lp: vec4<f32>;
    var luv: vec2<f32>;
    var cookie: f32;
    var att: f32;
    var hl_scaled: vec3<f32>;
    var fog_start: f32;
    var fog_dens: f32;
    var fog_amt: f32;
    var local_11: vec3<f32>;
    var out_c: vec3<f32>;

    let _e101 = v_color_1;
    if (_e101.w <= 0.002f) {
        discard;
    }
    let _e105 = v_extra_1;
    eye_dist = _e105.w;
    let _e108 = push_c;
    let _e113 = eye_dist;
    let _e114 = push_c;
    if ((_e108.viewport_near.w > 0.05f) && (_e113 < _e114.viewport_near.w)) {
        {
            let _e119 = push_c;
            let _e124 = push_c;
            let _e127 = eye_dist;
            cock_fade = smoothstep((_e119.viewport_near.w * 0.55f), _e124.viewport_near.w, _e127);
            let _e130 = cock_fade;
            if (_e130 <= 0.01f) {
                discard;
            }
        }
    }
    let _e133 = v_uv_1;
    let _e134 = textureSample(particle_atlas_tex, particle_atlas_smp, _e133);
    tex = _e134;
    let _e136 = v_extra_1;
    flags = u32((_e136.z + 0.5f));
    let _e142 = flags;
    dynamic_light = ((_e142 & 2u) != 0u);
    let _e148 = flags;
    additive = ((_e148 & 4u) != 0u);
    let _e154 = flags;
    tex2_slot = ((_e154 >> 3u) & 31u);
    let _e160 = v_local_uv_1;
    qd = ((_e160 * 2f) - vec2(1f));
    let _e167 = qd;
    qr = length(_e167);
    let _e173 = qr;
    quad_radial = (1f - smoothstep(0.66f, 0.98f, _e173));
    let _e180 = qd;
    let _e183 = qd;
    quad_border = (1f - smoothstep(0.96f, 1f, max(abs(_e180.x), abs(_e183.y))));
    let _e190 = tex;
    base_luma = dot(_e190.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
    let _e198 = tex;
    let _e200 = tex;
    let _e202 = tex;
    base_peak = max(_e198.x, max(_e200.y, _e202.z));
    let _e207 = v_extra_1;
    raw_soft = _e207.x;
    let _e210 = raw_soft;
    soft_m = _e210;
    let _e212 = tex2_slot;
    if (_e212 > 0u) {
        {
            let _e215 = raw_soft;
            grad_q = max((floor((_e215 * 0.25f)) - 1f), 0f);
            let _e224 = raw_soft;
            soft_m = (fract((_e224 * 0.25f)) * 4f);
            let _e230 = grad_q;
            grad_v = clamp(((_e230 + 0.5f) / 16f), 0.03f, 0.97f);
            let _e239 = base_luma;
            grad_u = clamp(_e239, 0.02f, 0.98f);
            let _e252 = tex2_slot;
            let _e256 = tex2_slot;
            cell2_ = vec2<f32>(f32((_e252 % 10u)), f32((_e256 / 10u)));
            let _e262 = cell2_;
            let _e263 = inv_grid;
            let _e265 = pad;
            let _e268 = grad_u;
            let _e269 = grad_v;
            let _e271 = inv_grid;
            let _e273 = pad;
            uv2_ = (((_e262 * _e263) + vec2(_e265)) + (vec2<f32>(_e268, _e269) * (_e271 - (2f * _e273))));
            let _e279 = uv2_;
            let _e280 = textureSample(particle_atlas_tex, particle_atlas_smp, _e279);
            tex2_ = _e280;
            let _e282 = tex;
            let _e284 = tex;
            let _e286 = tex2_;
            let _e288 = tex2_;
            let _e294 = mix(_e284.xyz, _e286.xyz, vec3(clamp(_e288.w, 0.65f, 1f)));
            tex.x = _e294.x;
            tex.y = _e294.y;
            tex.z = _e294.z;
        }
    }
    let _e301 = tex;
    let _e303 = v_color_1;
    let _e306 = quad_border;
    alpha = ((_e301.w * _e303.w) * _e306);
    let _e309 = additive;
    if _e309 {
        {
            let _e310 = tex;
            let _e314 = base_peak;
            shape_mask = (_e310.w * smoothstep(0.005f, 0.08f, max(_e314, 0.001f)));
            let _e320 = shape_mask;
            let _e321 = quad_radial;
            let _e323 = v_color_1;
            alpha = ((_e320 * _e321) * _e323.w);
        }
    } else {
        let _e326 = soft_m;
        let _e329 = v_color_1;
        if ((_e326 > 0.01f) || (_e329.w < 0.95f)) {
            {
                let _e334 = tex;
                let _e341 = quad_radial;
                soft_tex_a = (pow(clamp(_e334.w, 0f, 1f), 1.45f) * _e341);
                let _e344 = dynamic_light;
                if _e344 {
                    local_5 = 0.85f;
                } else {
                    local_5 = 0.62f;
                }
                let _e348 = local_5;
                stack_atten = _e348;
                let _e350 = soft_tex_a;
                let _e351 = v_color_1;
                let _e354 = stack_atten;
                alpha = ((_e350 * _e351.w) * _e354);
            }
        }
    }
    let _e356 = alpha;
    if (_e356 <= 0.004f) {
        discard;
    }
    let _e359 = soft_m;
    let _e362 = push_c;
    if ((_e359 > 0.01f) && (_e362.up_dir.w > 0.5f)) {
        {
            let _e369 = gl_FragCoord_1;
            let _e371 = push_c;
            suv = clamp((_e369.xy * _e371.viewport_near.xy), vec2(0f), vec2(1f));
            let _e382 = textureDimensions(scene_depth_tex, 0i);
            dsz = vec2<i32>(_e382);
            let _e385 = suv;
            let _e386 = dsz;
            let _e392 = dsz;
            dpx = clamp(vec2<i32>((_e385 * vec2<f32>(_e386))), vec2(0i), max((_e392 - vec2(1i)), vec2(0i)));
            let _e401 = dpx;
            let _e403 = textureLoad(scene_depth_tex, _e401, 0i);
            sd = _e403.x;
            let _e406 = push_c;
            near_p_2 = max(_e406.viewport_near.z, 0.05f);
            let _e412 = sd;
            let _e413 = near_p_2;
            let _e414 = linearize_depth(_e412, _e413);
            z_scene = _e414;
            let _e416 = gl_FragCoord_1;
            let _e418 = near_p_2;
            let _e419 = linearize_depth(_e416.z, _e418);
            z_part = _e419;
            let _e421 = z_scene;
            let _e422 = z_part;
            dz = (_e421 - _e422);
            let _e425 = dz;
            if (_e425 <= 0f) {
                discard;
            }
            let _e428 = alpha;
            let _e430 = soft_m;
            let _e431 = dz;
            alpha = (_e428 * smoothstep(0f, _e430, f32(_e431)));
        }
    }
    let _e435 = push_c;
    if (_e435.viewport_near.w > 0.05f) {
        {
            let _e440 = alpha;
            let _e441 = push_c;
            let _e446 = push_c;
            let _e449 = eye_dist;
            alpha = (_e440 * smoothstep((_e441.viewport_near.w * 0.55f), _e446.viewport_near.w, _e449));
        }
    }
    let _e452 = alpha;
    if (_e452 <= 0.003f) {
        discard;
    }
    let _e455 = tex;
    let _e457 = v_color_1;
    col = (_e455.xyz * _e457.xyz);
    let _e461 = additive;
    if !(_e461) {
        {
            let _e463 = frame;
            if (_e463.sun_color.w >= 0f) {
                let _e468 = frame;
                local_6 = _e468.sun_color.xyz;
            } else {
                local_6 = vec3<f32>(0.9695f, 0.8358f, 0.584f);
            }
            let _e476 = local_6;
            sun_col = _e476;
            let _e478 = frame;
            if (_e478.sun_color.w >= 0f) {
                let _e483 = frame;
                local_7 = _e483.sky_color.xyz;
            } else {
                local_7 = vec3<f32>(0.1687f, 0.2229f, 0.2746f);
            }
            let _e491 = local_7;
            sky_col = _e491;
            let _e493 = frame;
            if (_e493.sun_color.w >= 0f) {
                let _e498 = frame;
                local_8 = _e498.ground_color.xyz;
            } else {
                local_8 = vec3<f32>(0.1788f, 0.1729f, 0.1024f);
            }
            let _e506 = local_8;
            gnd_col = _e506;
            let _e508 = frame;
            if (_e508.sun_color.w >= 0f) {
                let _e513 = frame;
                local_9 = clamp(_e513.sun_color.w, 0f, 1f);
            } else {
                let _e519 = frame;
                local_9 = clamp(_e519.shadow.z, 0f, 1f);
            }
            let _e526 = local_9;
            shadow_scale = _e526;
            let _e528 = dynamic_light;
            if _e528 {
                let _e530 = v_world_pos_1;
                let _e531 = particle_shadow(_e530);
                let _e532 = shadow_scale;
                let _e533 = v_light_1;
                local_10 = mix(1f, _e531, (_e532 * clamp(_e533.w, 0f, 1f)));
            } else {
                local_10 = 1f;
            }
            let _e542 = local_10;
            sh = _e542;
            let _e544 = v_light_1;
            amb_w = clamp(((_e544.x * 0.25f) + 0.12f), 0.06f, 0.85f);
            let _e554 = v_light_1;
            sun_w = clamp((_e554.y * 0.36f), 0.12f, 1.05f);
            let _e562 = v_light_1;
            sky_w = clamp((_e562.z * 0.38f), 0.12f, 1.1f);
            let _e570 = sky_col;
            let _e573 = gnd_col;
            let _e577 = sky_w;
            let _e578 = amb_w;
            let _e581 = sun_col;
            let _e582 = sun_w;
            let _e583 = sh;
            lit = ((((_e570 * 0.62f) + (_e573 * 0.38f)) * (_e577 + _e578)) + (_e581 * (_e582 * _e583)));
            let _e588 = headlights;
            n_beams = i32((_e588.count_night.x + 0.5f));
            let _e595 = headlights;
            night_s = _e595.count_night.y;
            let _e599 = v_extra_1;
            hl_pow = _e599.y;
            let _e602 = n_beams;
            let _e605 = night_s;
            let _e609 = hl_pow;
            if (((_e602 > 0i) && (_e605 > 0.01f)) && (_e609 > 0.01f)) {
                {
                    loop {
                        let _e618 = i;
                        if !((_e618 < 24i)) {
                            break;
                        }
                        {
                            let _e625 = i;
                            let _e626 = n_beams;
                            if (_e625 >= _e626) {
                                break;
                            }
                            let _e628 = v_world_pos_1;
                            let _e629 = i;
                            let _e632 = headlights.beams[_e629];
                            to_p = (_e628 - _e632.origin_range.xyz);
                            let _e637 = to_p;
                            dist = length(_e637);
                            let _e640 = i;
                            let _e643 = headlights.beams[_e640];
                            range = _e643.origin_range.w;
                            let _e647 = dist;
                            let _e648 = range;
                            let _e650 = dist;
                            if ((_e647 > _e648) || (_e650 < 0.2f)) {
                                continue;
                            }
                            let _e654 = i;
                            let _e657 = headlights.beams[_e654];
                            let _e659 = v_world_pos_1;
                            lp = (_e657.proj * vec4<f32>(_e659.x, _e659.y, _e659.z, 1f));
                            let _e667 = lp;
                            if (_e667.w <= 0.1f) {
                                continue;
                            }
                            let _e671 = lp;
                            let _e673 = lp;
                            luv = (((_e671.xy / vec2(_e673.w)) * 0.5f) + vec2(0.5f));
                            let _e683 = luv;
                            let _e687 = luv;
                            let _e692 = luv;
                            let _e697 = luv;
                            if ((((_e683.x < 0f) || (_e687.x > 1f)) || (_e692.y < 0f)) || (_e697.y > 1f)) {
                                continue;
                            }
                            let _e702 = luv;
                            let _e703 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e702);
                            cookie = _e703.x;
                            let _e707 = dist;
                            let _e708 = range;
                            att = pow(clamp(f32((1f - (_e707 / _e708))), 0f, 1f), 1.8f);
                            let _e718 = hl_acc;
                            let _e719 = i;
                            let _e722 = headlights.beams[_e719];
                            let _e725 = cookie;
                            let _e726 = att;
                            let _e728 = i;
                            let _e731 = headlights.beams[_e728];
                            hl_acc = (_e718 + (_e722.color.xyz * (((_e725 * _e726) * _e731.dir_power.w) * 0.45f)));
                        }
                        continuing {
                            let _e622 = i;
                            i = (_e622 + 1i);
                        }
                    }
                    let _e739 = hl_acc;
                    let _e740 = night_s;
                    let _e741 = hl_pow;
                    hl_scaled = (_e739 * (_e740 * clamp(_e741, 0f, 1.5f)));
                    let _e748 = lit;
                    let _e749 = hl_scaled;
                    let _e752 = hl_scaled;
                    lit = (_e748 + (_e749 / (vec3(1f) + (_e752 * 1.15f))));
                }
            }
            let _e758 = col;
            let _e759 = lit;
            let _e760 = push_c;
            col = (_e758 * (_e759 * _e760.sun_dir.w));
            let _e765 = frame;
            if (_e765.sun_color.w >= 0f) {
                {
                    let _e770 = frame;
                    fog_start = _e770.fog_color.w;
                    let _e774 = frame;
                    fog_dens = max(_e774.fog_params.x, 0f);
                    let _e781 = eye_dist;
                    let _e782 = fog_start;
                    let _e787 = fog_dens;
                    fog_amt = f32(clamp((1f - exp2((-(max((_e781 - _e782), 0f)) * _e787))), 0f, 0.85f));
                    let _e796 = col;
                    let _e797 = frame;
                    let _e800 = fog_amt;
                    col = mix(_e796, _e797.fog_color.xyz, vec3(_e800));
                }
            }
        }
    } else {
        {
            let _e803 = col;
            let _e804 = push_c;
            col = (_e803 * (_e804.sun_dir.w * 2.2f));
        }
    }
    if kLinearOut {
        let _e810 = col;
        local_11 = min(max(_e810, vec3(0f)), vec3(4f));
    } else {
        let _e817 = col;
        let _e818 = encode_srgb(_e817);
        local_11 = _e818;
    }
    let _e820 = local_11;
    out_c = _e820;
    let _e822 = out_c;
    let _e823 = alpha;
    out_color = vec4<f32>(_e822.x, _e822.y, _e822.z, clamp(_e823, 0f, 1f));
    return;
}

@fragment 
fn main(@location(0) v_world_pos: vec3<f32>, @location(1) v_uv: vec2<f32>, @location(2) v_color: vec4<f32>, @location(3) v_light: vec4<f32>, @location(4) v_extra: vec4<f32>, @location(5) v_local_uv: vec2<f32>, @location(6) v_shadow_near: vec4<f32>, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_world_pos_1 = v_world_pos;
    v_uv_1 = v_uv;
    v_color_1 = v_color;
    v_light_1 = v_light;
    v_extra_1 = v_extra;
    v_local_uv_1 = v_local_uv;
    v_shadow_near_1 = v_shadow_near;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e136 = out_color;
    return FragmentOutput(_e136);
}
