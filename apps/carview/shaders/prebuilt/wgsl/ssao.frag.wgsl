diagnostic(off, derivative_uniformity);

struct GtaoPush {
    proj_params: vec4<f32>,
    ao_params: vec4<f32>,
    texel_step: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_gtao: vec4<f32>,
}

const kPi: f32 = 3.1415927f;
const kHalfPi: f32 = 1.5707964f;

@group(0) @binding(0) 
var src_tex_tex: texture_2d<f32>;
@group(0) @binding(16) 
var src_tex_smp: sampler;
@group(0) @binding(1) 
var depth_tex_tex: texture_2d<f32>;
@group(0) @binding(17) 
var depth_tex_smp: sampler;
@group(2) @binding(0) 
var<uniform> pc: GtaoPush;
var<private> v_uv_1: vec2<f32>;
var<private> out_gtao: vec4<f32>;
var<private> gl_FragCoord_1: vec4<f32>;

fn linear_depth(uv: vec2<f32>) -> f32 {
    var uv_1: vec2<f32>;
    var z: f32;
    var near_p: f32;
    var local: f32;
    var far_p: f32;

    uv_1 = uv;
    let _e17 = uv_1;
    let _e23 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e17, vec2(0.0005f), vec2(0.9995f)));
    z = _e23.x;
    let _e26 = pc;
    near_p = max(_e26.proj_params.z, 0.05f);
    let _e32 = pc;
    if (_e32.texel_step.z > 0.5f) {
        {
            let _e37 = z;
            if (_e37 <= 0.00001f) {
                local = 100000f;
            } else {
                let _e41 = near_p;
                let _e42 = z;
                local = (_e41 / _e42);
            }
            let _e45 = local;
            return _e45;
        }
    }
    let _e46 = pc;
    let _e49 = near_p;
    far_p = max(_e46.proj_params.w, (_e49 + 1f));
    let _e54 = near_p;
    let _e55 = far_p;
    let _e57 = far_p;
    let _e58 = z;
    let _e59 = far_p;
    let _e60 = near_p;
    return ((_e54 * _e55) / max((_e57 - (_e58 * (_e59 - _e60))), 0.0001f));
}

fn view_pos_from_depth(uv_2: vec2<f32>, d: f32) -> vec3<f32> {
    var uv_3: vec2<f32>;
    var d_1: f32;
    var ndc: vec2<f32>;
    var local_1: f32;
    var p00_: f32;
    var local_2: f32;
    var p11_: f32;

    uv_3 = uv_2;
    d_1 = d;
    let _e19 = uv_3;
    ndc = ((_e19 * 2f) - vec2(1f));
    let _e26 = pc;
    if (abs(_e26.proj_params.x) > 0.0001f) {
        let _e32 = pc;
        local_1 = _e32.proj_params.x;
    } else {
        local_1 = 1f;
    }
    let _e37 = local_1;
    p00_ = _e37;
    let _e39 = pc;
    if (abs(_e39.proj_params.y) > 0.0001f) {
        let _e45 = pc;
        local_2 = _e45.proj_params.y;
    } else {
        local_2 = -1f;
    }
    let _e51 = local_2;
    p11_ = _e51;
    let _e53 = ndc;
    let _e55 = d_1;
    let _e57 = p00_;
    let _e59 = ndc;
    let _e61 = d_1;
    let _e63 = p11_;
    let _e65 = d_1;
    return vec3<f32>(((_e53.x * _e55) / _e57), ((_e59.y * _e61) / _e63), -(_e65));
}

fn reconstruct_view_normal(uv_4: vec2<f32>, P: vec3<f32>, center_d: f32) -> vec3<f32> {
    var uv_5: vec2<f32>;
    var P_1: vec3<f32>;
    var center_d_1: f32;
    var du: vec2<f32>;
    var dv: vec2<f32>;
    var dl: f32;
    var dr: f32;
    var dt: f32;
    var db: f32;
    var Pl: vec3<f32>;
    var Pr: vec3<f32>;
    var Pt: vec3<f32>;
    var Pb: vec3<f32>;
    var local_3: vec3<f32>;
    var dpx: vec3<f32>;
    var local_4: vec3<f32>;
    var dpy: vec3<f32>;
    var N: vec3<f32>;
    var nlen: f32;

    uv_5 = uv_4;
    P_1 = P;
    center_d_1 = center_d;
    let _e21 = pc;
    du = vec2<f32>(_e21.texel_step.x, 0f);
    let _e28 = pc;
    dv = vec2<f32>(0f, _e28.texel_step.y);
    let _e33 = uv_5;
    let _e34 = du;
    let _e36 = linear_depth((_e33 - _e34));
    dl = _e36;
    let _e38 = uv_5;
    let _e39 = du;
    let _e41 = linear_depth((_e38 + _e39));
    dr = _e41;
    let _e43 = uv_5;
    let _e44 = dv;
    let _e46 = linear_depth((_e43 - _e44));
    dt = _e46;
    let _e48 = uv_5;
    let _e49 = dv;
    let _e51 = linear_depth((_e48 + _e49));
    db = _e51;
    let _e53 = uv_5;
    let _e54 = du;
    let _e56 = dl;
    let _e57 = view_pos_from_depth((_e53 - _e54), _e56);
    Pl = _e57;
    let _e59 = uv_5;
    let _e60 = du;
    let _e62 = dr;
    let _e63 = view_pos_from_depth((_e59 + _e60), _e62);
    Pr = _e63;
    let _e65 = uv_5;
    let _e66 = dv;
    let _e68 = dt;
    let _e69 = view_pos_from_depth((_e65 - _e66), _e68);
    Pt = _e69;
    let _e71 = uv_5;
    let _e72 = dv;
    let _e74 = db;
    let _e75 = view_pos_from_depth((_e71 + _e72), _e74);
    Pb = _e75;
    let _e77 = dl;
    let _e78 = center_d_1;
    let _e81 = dr;
    let _e82 = center_d_1;
    if (abs((_e77 - _e78)) < abs((_e81 - _e82))) {
        let _e86 = P_1;
        let _e87 = Pl;
        local_3 = (_e86 - _e87);
    } else {
        let _e89 = Pr;
        let _e90 = P_1;
        local_3 = (_e89 - _e90);
    }
    let _e93 = local_3;
    dpx = _e93;
    let _e95 = dt;
    let _e96 = center_d_1;
    let _e99 = db;
    let _e100 = center_d_1;
    if (abs((_e95 - _e96)) < abs((_e99 - _e100))) {
        let _e104 = P_1;
        let _e105 = Pt;
        local_4 = (_e104 - _e105);
    } else {
        let _e107 = Pb;
        let _e108 = P_1;
        local_4 = (_e107 - _e108);
    }
    let _e111 = local_4;
    dpy = _e111;
    let _e113 = dpy;
    let _e114 = dpx;
    N = cross(_e113, _e114);
    let _e117 = N;
    nlen = length(_e117);
    let _e120 = nlen;
    if (_e120 < 0.000001f) {
        return vec3<f32>(0f, 0f, 1f);
    }
    let _e127 = N;
    let _e128 = nlen;
    N = (_e127 / vec3(_e128));
    let _e131 = N;
    let _e132 = P_1;
    if (dot(_e131, normalize(-(_e132))) < 0f) {
        let _e138 = N;
        N = -(_e138);
    }
    let _e140 = N;
    return _e140;
}

fn ign(px: vec2<f32>) -> f32 {
    var px_1: vec2<f32>;

    px_1 = px;
    let _e18 = px_1;
    return fract((52.982918f * fract(dot(_e18, vec2<f32>(0.06711056f, 0.00583715f)))));
}

fn fast_acos(x: f32) -> f32 {
    var x_1: f32;
    var ax: f32;
    var res: f32;
    var local_5: f32;

    x_1 = x;
    let _e17 = x_1;
    ax = abs(clamp(_e17, -1f, 1f));
    let _e26 = ax;
    res = ((-0.156583f * _e26) + kHalfPi);
    let _e30 = res;
    let _e32 = ax;
    res = (_e30 * sqrt(max((1f - _e32), 0f)));
    let _e38 = x_1;
    if (_e38 >= 0f) {
        let _e41 = res;
        local_5 = _e41;
    } else {
        let _e42 = res;
        local_5 = (kPi - _e42);
    }
    let _e45 = local_5;
    return _e45;
}

fn compute_xegtao(uv_6: vec2<f32>) -> vec4<f32> {
    var uv_7: vec2<f32>;
    var center_d_2: f32;
    var P_2: vec3<f32>;
    var V: vec3<f32>;
    var N_1: vec3<f32>;
    var radius: f32;
    var proj_scale: f32;
    var screen_r: f32;
    var min_uv_r: f32;
    var num_slices: i32;
    var steps_per_side: i32;
    var local_6: f32;
    var aspect: f32;
    var px_2: vec2<f32>;
    var noise_slice: f32;
    var noise_step: f32;
    var bq: vec2<i32>;
    var inv_radius: f32;
    var falloff_range: f32;
    var falloff_from: f32;
    var falloff_mul: f32;
    var falloff_add: f32;
    var P_biased: vec3<f32>;
    var vis_sum: f32 = 0f;
    var bent_sum: vec3<f32> = vec3(0f);
    var weight_sum: f32 = 0f;
    var s: i32 = 0i;
    var slice_t: f32;
    var phi: f32;
    var cos_phi: f32;
    var sin_phi: f32;
    var omega: vec2<f32>;
    var dir_v: vec3<f32>;
    var ortho_dir: vec3<f32>;
    var ortho_len: f32;
    var axis_v: vec3<f32>;
    var proj_n: vec3<f32>;
    var proj_n_len: f32;
    var cos_n: f32;
    var sgn: f32;
    var n_angle: f32;
    var sin_n: f32;
    var low_h_cos1_: f32;
    var low_h_cos2_: f32;
    var max_h_cos1_: f32;
    var max_h_cos2_: f32;
    var st: i32;
    var step_base: f32;
    var step_frac: f32;
    var step_uv: vec2<f32>;
    var uv1_: vec2<f32>;
    var d1_: f32;
    var H1_: vec3<f32>;
    var h1_len: f32;
    var h1_cos: f32;
    var weight: f32;
    var h1_weighted: f32;
    var uv2_: vec2<f32>;
    var d2_: f32;
    var H2_: vec3<f32>;
    var h2_len: f32;
    var h2_cos: f32;
    var weight_1: f32;
    var h2_weighted: f32;
    var h1_: f32;
    var h2_: f32;
    var i1_: f32;
    var i2_: f32;
    var unocc_norm: f32;
    var slice_vis: f32;
    var t0_: f32;
    var t1_: f32;
    var local_7: f32;
    var vis: f32;
    var local_8: vec3<f32>;
    var bent_n: vec3<f32>;
    var dist_fade: f32;
    var bent_mix: vec3<f32>;
    var bmlen: f32;
    var local_9: vec3<f32>;

    uv_7 = uv_6;
    let _e17 = uv_7;
    let _e18 = linear_depth(_e17);
    center_d_2 = _e18;
    let _e20 = center_d_2;
    if (_e20 > 320f) {
        return vec4<f32>(1f, 0.5f, 0.5f, 1f);
    }
    let _e28 = uv_7;
    let _e29 = center_d_2;
    let _e30 = view_pos_from_depth(_e28, _e29);
    P_2 = _e30;
    let _e32 = P_2;
    V = normalize(-(_e32));
    let _e36 = uv_7;
    let _e37 = P_2;
    let _e38 = center_d_2;
    let _e39 = reconstruct_view_normal(_e36, _e37, _e38);
    N_1 = _e39;
    let _e41 = pc;
    radius = max(_e41.ao_params.x, 0.3f);
    let _e47 = pc;
    proj_scale = (abs(_e47.proj_params.y) * 0.5f);
    let _e54 = radius;
    let _e55 = proj_scale;
    let _e57 = center_d_2;
    screen_r = clamp(((_e54 * _e55) / max(_e57, 0.35f)), 0.004f, 0.11f);
    let _e65 = pc;
    let _e68 = pc;
    min_uv_r = (max(_e65.texel_step.x, _e68.texel_step.y) * 2.5f);
    let _e75 = screen_r;
    let _e76 = min_uv_r;
    screen_r = max(_e75, _e76);
    let _e78 = pc;
    num_slices = clamp(i32((_e78.ao_params.y + 0.5f)), 1i, 4i);
    let _e88 = pc;
    steps_per_side = clamp(i32((_e88.ao_params.z + 0.5f)), 2i, 5i);
    let _e98 = pc;
    let _e101 = pc;
    if (abs(_e101.proj_params.x) > 0.0001f) {
        let _e107 = pc;
        local_6 = _e107.proj_params.x;
    } else {
        local_6 = 1f;
    }
    let _e112 = local_6;
    aspect = abs((_e98.proj_params.y / _e112));
    let _e117 = gl_FragCoord_1;
    px_2 = _e117.xy;
    let _e122 = pc;
    if (_e122.texel_step.w > 0.0001f) {
        {
            let _e127 = px_2;
            let _e128 = ign(_e127);
            let _e129 = pc;
            noise_slice = fract((_e128 + (_e129.texel_step.w * 0.618034f)));
            let _e136 = px_2;
            let _e141 = ign((_e136 + vec2<f32>(37f, 17f)));
            let _e142 = pc;
            noise_step = fract((_e141 + (_e142.texel_step.w * 0.38196602f)));
        }
    } else {
        {
            let _e149 = px_2;
            bq = (vec2<i32>(_e149) & vec2(1i));
            let _e155 = bq;
            let _e157 = bq;
            let _e160 = bq;
            noise_slice = ((f32(((_e155.x ^ _e157.y) + (_e160.y * 2i))) + 0.5f) * 0.25f);
            let _e170 = bq;
            let _e176 = bq;
            noise_step = ((f32((((_e170.x + 1i) & 1i) + (_e176.y * 2i))) + 0.5f) * 0.25f);
        }
    }
    let _e187 = radius;
    inv_radius = (1f / _e187);
    let _e191 = radius;
    falloff_range = (0.615f * _e191);
    let _e194 = radius;
    falloff_from = (_e194 * 0.385f);
    let _e202 = falloff_range;
    falloff_mul = (-1f / max(_e202, 0.0001f));
    let _e207 = falloff_from;
    let _e208 = falloff_range;
    falloff_add = ((_e207 / max(_e208, 0.0001f)) + 1f);
    let _e215 = P_2;
    let _e216 = V;
    let _e217 = center_d_2;
    P_biased = (_e215 + (_e216 * clamp((_e217 * 0.0012f), 0.002f, 0.04f)));
    loop {
        let _e235 = s;
        let _e236 = num_slices;
        if !((_e235 < _e236)) {
            break;
        }
        {
            let _e242 = s;
            let _e244 = noise_slice;
            let _e246 = num_slices;
            slice_t = ((f32(_e242) + _e244) / f32(_e246));
            let _e250 = slice_t;
            phi = (_e250 * kPi);
            let _e253 = phi;
            cos_phi = cos(_e253);
            let _e256 = phi;
            sin_phi = sin(_e256);
            let _e259 = cos_phi;
            let _e260 = sin_phi;
            let _e261 = aspect;
            omega = vec2<f32>(_e259, (_e260 * _e261));
            let _e265 = cos_phi;
            let _e266 = sin_phi;
            let _e267 = pc;
            dir_v = vec3<f32>(_e265, (_e266 * sign(_e267.proj_params.y)), 0f);
            let _e275 = dir_v;
            let _e276 = dir_v;
            let _e277 = V;
            let _e279 = V;
            ortho_dir = (_e275 - (dot(_e276, _e277) * _e279));
            let _e283 = ortho_dir;
            ortho_len = length(_e283);
            let _e286 = ortho_len;
            if (_e286 < 0.00001f) {
                continue;
            }
            let _e289 = ortho_dir;
            let _e290 = ortho_len;
            ortho_dir = (_e289 / vec3(_e290));
            let _e293 = ortho_dir;
            let _e294 = V;
            axis_v = normalize(cross(_e293, _e294));
            let _e298 = N_1;
            let _e299 = axis_v;
            let _e300 = N_1;
            let _e301 = axis_v;
            proj_n = (_e298 - (_e299 * dot(_e300, _e301)));
            let _e306 = proj_n;
            proj_n_len = length(_e306);
            let _e309 = proj_n_len;
            if (_e309 < 0.00001f) {
                continue;
            }
            let _e312 = proj_n;
            let _e313 = proj_n_len;
            let _e316 = V;
            cos_n = clamp(dot((_e312 / vec3(_e313)), _e316), -1f, 1f);
            let _e323 = proj_n;
            let _e324 = ortho_dir;
            sgn = sign(dot(_e323, _e324));
            let _e328 = sgn;
            let _e329 = cos_n;
            let _e330 = fast_acos(_e329);
            n_angle = (_e328 * _e330);
            let _e333 = n_angle;
            sin_n = sin(_e333);
            let _e336 = sin_n;
            low_h_cos1_ = -(_e336);
            let _e339 = sin_n;
            low_h_cos2_ = _e339;
            let _e341 = low_h_cos1_;
            max_h_cos1_ = _e341;
            let _e343 = low_h_cos2_;
            max_h_cos2_ = _e343;
            st = 0i;
            loop {
                let _e347 = st;
                let _e348 = steps_per_side;
                if !((_e347 < _e348)) {
                    break;
                }
                {
                    let _e354 = st;
                    let _e356 = noise_step;
                    let _e358 = steps_per_side;
                    step_base = ((f32(_e354) + _e356) / f32(_e358));
                    let _e362 = step_base;
                    let _e363 = step_base;
                    let _e367 = step_base;
                    step_frac = (((_e362 * _e363) * 0.85f) + (_e367 * 0.15f));
                    let _e372 = omega;
                    let _e373 = screen_r;
                    let _e374 = step_frac;
                    step_uv = (_e372 * (_e373 * _e374));
                    let _e378 = uv_7;
                    let _e379 = step_uv;
                    uv1_ = (_e378 + _e379);
                    let _e382 = uv1_;
                    let _e386 = uv1_;
                    let _e391 = uv1_;
                    let _e396 = uv1_;
                    if ((((_e382.x > 0.001f) && (_e386.x < 0.999f)) && (_e391.y > 0.001f)) && (_e396.y < 0.999f)) {
                        {
                            let _e401 = uv1_;
                            let _e402 = linear_depth(_e401);
                            d1_ = _e402;
                            let _e404 = d1_;
                            if (_e404 < 350f) {
                                {
                                    let _e407 = uv1_;
                                    let _e408 = d1_;
                                    let _e409 = view_pos_from_depth(_e407, _e408);
                                    let _e410 = P_biased;
                                    H1_ = (_e409 - _e410);
                                    let _e413 = H1_;
                                    h1_len = length(_e413);
                                    let _e416 = H1_;
                                    let _e417 = V;
                                    let _e419 = h1_len;
                                    h1_cos = (dot(_e416, _e417) / max(_e419, 0.00001f));
                                    let _e424 = h1_len;
                                    let _e425 = falloff_mul;
                                    let _e427 = falloff_add;
                                    weight = clamp(((_e424 * _e425) + _e427), 0f, 1f);
                                    let _e433 = low_h_cos1_;
                                    let _e434 = h1_cos;
                                    let _e435 = weight;
                                    h1_weighted = mix(_e433, _e434, _e435);
                                    let _e438 = max_h_cos1_;
                                    let _e439 = h1_weighted;
                                    max_h_cos1_ = max(_e438, _e439);
                                }
                            }
                        }
                    }
                    let _e441 = uv_7;
                    let _e442 = step_uv;
                    uv2_ = (_e441 - _e442);
                    let _e445 = uv2_;
                    let _e449 = uv2_;
                    let _e454 = uv2_;
                    let _e459 = uv2_;
                    if ((((_e445.x > 0.001f) && (_e449.x < 0.999f)) && (_e454.y > 0.001f)) && (_e459.y < 0.999f)) {
                        {
                            let _e464 = uv2_;
                            let _e465 = linear_depth(_e464);
                            d2_ = _e465;
                            let _e467 = d2_;
                            if (_e467 < 350f) {
                                {
                                    let _e470 = uv2_;
                                    let _e471 = d2_;
                                    let _e472 = view_pos_from_depth(_e470, _e471);
                                    let _e473 = P_biased;
                                    H2_ = (_e472 - _e473);
                                    let _e476 = H2_;
                                    h2_len = length(_e476);
                                    let _e479 = H2_;
                                    let _e480 = V;
                                    let _e482 = h2_len;
                                    h2_cos = (dot(_e479, _e480) / max(_e482, 0.00001f));
                                    let _e487 = h2_len;
                                    let _e488 = falloff_mul;
                                    let _e490 = falloff_add;
                                    weight_1 = clamp(((_e487 * _e488) + _e490), 0f, 1f);
                                    let _e496 = low_h_cos2_;
                                    let _e497 = h2_cos;
                                    let _e498 = weight_1;
                                    h2_weighted = mix(_e496, _e497, _e498);
                                    let _e501 = max_h_cos2_;
                                    let _e502 = h2_weighted;
                                    max_h_cos2_ = max(_e501, _e502);
                                }
                            }
                        }
                    }
                }
                continuing {
                    let _e351 = st;
                    st = (_e351 + 1i);
                }
            }
            let _e504 = n_angle;
            let _e505 = max_h_cos2_;
            let _e506 = fast_acos(_e505);
            let _e508 = n_angle;
            h1_ = (_e504 + max((-(_e506) - _e508), -1.5707964f));
            let _e515 = n_angle;
            let _e516 = max_h_cos1_;
            let _e517 = fast_acos(_e516);
            let _e518 = n_angle;
            h2_ = (_e515 + min((_e517 - _e518), kHalfPi));
            let _e524 = h1_;
            let _e526 = n_angle;
            let _e530 = cos_n;
            let _e533 = h1_;
            let _e535 = sin_n;
            i1_ = ((-(cos(((2f * _e524) - _e526))) + _e530) + ((2f * _e533) * _e535));
            let _e540 = h2_;
            let _e542 = n_angle;
            let _e546 = cos_n;
            let _e549 = h2_;
            let _e551 = sin_n;
            i2_ = ((-(cos(((2f * _e540) - _e542))) + _e546) + ((2f * _e549) * _e551));
            let _e555 = cos_n;
            let _e556 = n_angle;
            let _e557 = sin_n;
            unocc_norm = max((_e555 + (_e556 * _e557)), 0.05f);
            let _e564 = i1_;
            let _e565 = i2_;
            let _e568 = unocc_norm;
            slice_vis = clamp(((0.25f * (_e564 + _e565)) / _e568), 0f, 1f);
            let _e574 = vis_sum;
            let _e575 = proj_n_len;
            let _e576 = slice_vis;
            vis_sum = (_e574 + (_e575 * _e576));
            let _e579 = weight_sum;
            let _e580 = proj_n_len;
            weight_sum = (_e579 + _e580);
            let _e583 = h1_;
            let _e584 = n_angle;
            let _e589 = h1_;
            let _e591 = n_angle;
            let _e596 = h2_;
            let _e597 = n_angle;
            let _e603 = h2_;
            let _e605 = n_angle;
            let _e610 = sin_n;
            let _e614 = h1_;
            let _e615 = n_angle;
            let _e618 = h2_;
            let _e619 = n_angle;
            t0_ = (((((((6f * sin((_e583 - _e584))) - sin(((3f * _e589) - _e591))) + (6f * sin((_e596 - _e597)))) - sin(((3f * _e603) - _e605))) + (16f * _e610)) - (3f * (sin((_e614 + _e615)) + sin((_e618 + _e619))))) / 12f);
            let _e629 = h1_;
            let _e631 = n_angle;
            let _e636 = h2_;
            let _e638 = n_angle;
            let _e643 = cos_n;
            let _e647 = h1_;
            let _e648 = n_angle;
            let _e651 = h2_;
            let _e652 = n_angle;
            t1_ = ((((-(cos(((3f * _e629) - _e631))) - cos(((3f * _e636) - _e638))) + (8f * _e643)) - (3f * (cos((_e647 + _e648)) + cos((_e651 + _e652))))) / 12f);
            let _e661 = bent_sum;
            let _e662 = proj_n_len;
            let _e663 = ortho_dir;
            let _e664 = t0_;
            let _e666 = V;
            let _e667 = t1_;
            bent_sum = (_e661 + (_e662 * ((_e663 * _e664) + (_e666 * _e667))));
        }
        continuing {
            let _e239 = s;
            s = (_e239 + 1i);
        }
    }
    let _e672 = weight_sum;
    if (_e672 > 0.0001f) {
        let _e675 = vis_sum;
        let _e676 = weight_sum;
        local_7 = clamp((_e675 / _e676), 0f, 1f);
    } else {
        local_7 = 1f;
    }
    let _e683 = local_7;
    vis = _e683;
    let _e685 = vis;
    vis = clamp(pow(_e685, 1.12f), 0.08f, 1f);
    let _e691 = bent_sum;
    if (length(_e691) > 0.0001f) {
        let _e695 = bent_sum;
        local_8 = normalize(_e695);
    } else {
        let _e697 = N_1;
        local_8 = _e697;
    }
    let _e699 = local_8;
    bent_n = _e699;
    let _e704 = center_d_2;
    dist_fade = (1f - smoothstep(110f, 260f, _e704));
    let _e709 = vis;
    let _e710 = dist_fade;
    vis = mix(1f, _e709, _e710);
    let _e712 = N_1;
    let _e713 = bent_n;
    let _e714 = dist_fade;
    bent_mix = mix(_e712, _e713, vec3(_e714));
    let _e718 = bent_mix;
    bmlen = length(_e718);
    let _e721 = bmlen;
    if (_e721 > 0.0001f) {
        let _e724 = bent_mix;
        let _e725 = bmlen;
        local_9 = (_e724 / vec3(_e725));
    } else {
        let _e728 = N_1;
        local_9 = _e728;
    }
    let _e730 = local_9;
    bent_n = _e730;
    let _e731 = vis;
    let _e732 = bent_n;
    let _e737 = ((_e732 * 0.5f) + vec3(0.5f));
    return vec4<f32>(_e731, _e737.x, _e737.y, _e737.z);
}

fn bilateral_denoise(uv_8: vec2<f32>, dir: vec2<f32>) -> vec4<f32> {
    var uv_9: vec2<f32>;
    var dir_1: vec2<f32>;
    var center: vec4<f32>;
    var center_d_3: f32;
    var center_raw: vec3<f32>;
    var center_bn_len: f32;
    var local_10: vec3<f32>;
    var center_bn: vec3<f32>;
    var kSpatial: array<f32, 4> = array<f32, 4>(0.28f, 0.215f, 0.11f, 0.035f);
    var depth_inv: f32;
    var acc: vec4<f32>;
    var wsum: f32;
    var side: i32 = -1i;
    var i: i32;
    var suv: vec2<f32>;
    var sd: f32;
    var sample_v: vec4<f32>;
    var dz: f32;
    var w_depth: f32;
    var s_raw: vec3<f32>;
    var s_bn_len: f32;
    var local_11: vec3<f32>;
    var s_bn: vec3<f32>;
    var w_norm: f32;
    var w: f32;
    var out_v: vec4<f32>;
    var bn_raw: vec3<f32>;
    var blen: f32;
    var local_12: vec3<f32>;
    var bn: vec3<f32>;

    uv_9 = uv_8;
    dir_1 = dir;
    let _e20 = uv_9;
    let _e21 = textureSample(src_tex_tex, src_tex_smp, _e20);
    center = _e21;
    let _e23 = uv_9;
    let _e24 = linear_depth(_e23);
    center_d_3 = _e24;
    let _e26 = center_d_3;
    if (_e26 > 320f) {
        return vec4<f32>(1f, 0.5f, 0.5f, 1f);
    }
    let _e34 = center;
    center_raw = ((vec3<f32>(_e34.yzw) * 2f) - vec3(1f));
    let _e43 = center_raw;
    center_bn_len = length(_e43);
    let _e46 = center_bn_len;
    if (_e46 > 0.0001f) {
        let _e49 = center_raw;
        let _e50 = center_bn_len;
        local_10 = (_e49 / vec3(_e50));
    } else {
        local_10 = vec3<f32>(0f, 0f, 1f);
    }
    let _e58 = local_10;
    center_bn = _e58;
    let _e67 = center_d_3;
    depth_inv = (1f / max((_e67 * 0.065f), 0.09f));
    let _e74 = center;
    let _e77 = kSpatial[0];
    acc = (_e74 * _e77);
    let _e82 = kSpatial[0];
    wsum = _e82;
    loop {
        let _e87 = side;
        if !((_e87 <= 1i)) {
            break;
        }
        {
            i = 1i;
            loop {
                let _e96 = i;
                if !((_e96 <= 3i)) {
                    break;
                }
                {
                    let _e103 = uv_9;
                    let _e104 = dir_1;
                    let _e105 = side;
                    let _e106 = i;
                    suv = clamp((_e103 + (_e104 * f32((_e105 * _e106)))), vec2(0.0005f), vec2(0.9995f));
                    let _e117 = suv;
                    let _e118 = linear_depth(_e117);
                    sd = _e118;
                    let _e120 = suv;
                    let _e121 = textureSample(src_tex_tex, src_tex_smp, _e120);
                    sample_v = _e121;
                    let _e123 = sd;
                    let _e124 = center_d_3;
                    let _e127 = depth_inv;
                    dz = (abs((_e123 - _e124)) * _e127);
                    let _e130 = dz;
                    let _e132 = dz;
                    w_depth = exp(((-(_e130) * _e132) * 1.8f));
                    let _e138 = sample_v;
                    s_raw = ((vec3<f32>(_e138.yzw) * 2f) - vec3(1f));
                    let _e147 = s_raw;
                    s_bn_len = length(_e147);
                    let _e150 = s_bn_len;
                    if (_e150 > 0.0001f) {
                        let _e153 = s_raw;
                        let _e154 = s_bn_len;
                        local_11 = (_e153 / vec3(_e154));
                    } else {
                        let _e157 = center_bn;
                        local_11 = _e157;
                    }
                    let _e159 = local_11;
                    s_bn = _e159;
                    let _e161 = center_bn;
                    let _e162 = s_bn;
                    w_norm = clamp(((dot(_e161, _e162) * 0.5f) + 0.5f), 0.15f, 1f);
                    let _e172 = i;
                    let _e174 = kSpatial[_e172];
                    let _e175 = w_depth;
                    let _e177 = w_norm;
                    w = ((_e174 * _e175) * _e177);
                    let _e180 = acc;
                    let _e181 = sample_v;
                    let _e182 = w;
                    acc = (_e180 + (_e181 * _e182));
                    let _e185 = wsum;
                    let _e186 = w;
                    wsum = (_e185 + _e186);
                }
                continuing {
                    let _e100 = i;
                    i = (_e100 + 1i);
                }
            }
        }
        continuing {
            let _e91 = side;
            side = (_e91 + 2i);
        }
    }
    let _e188 = acc;
    let _e189 = wsum;
    out_v = (_e188 / vec4(max(_e189, 0.0001f)));
    let _e195 = out_v;
    bn_raw = ((vec3<f32>(_e195.yzw) * 2f) - vec3(1f));
    let _e204 = bn_raw;
    blen = length(_e204);
    let _e207 = blen;
    if (_e207 > 0.0001f) {
        let _e210 = bn_raw;
        let _e211 = blen;
        local_12 = (_e210 / vec3(_e211));
    } else {
        let _e214 = center_bn;
        local_12 = _e214;
    }
    let _e216 = local_12;
    bn = _e216;
    let _e218 = out_v;
    let _e223 = bn;
    let _e228 = ((_e223 * 0.5f) + vec3(0.5f));
    return vec4<f32>(clamp(_e218.x, 0f, 1f), _e228.x, _e228.y, _e228.z);
}

fn main_1() {
    var mode: i32;

    let _e16 = pc;
    mode = i32((_e16.ao_params.w + 0.5f));
    let _e23 = mode;
    if (_e23 == 0i) {
        {
            let _e26 = v_uv_1;
            let _e27 = compute_xegtao(_e26);
            out_gtao = _e27;
            return;
        }
    } else {
        let _e28 = mode;
        if (_e28 == 1i) {
            {
                let _e31 = v_uv_1;
                let _e32 = pc;
                let _e37 = bilateral_denoise(_e31, vec2<f32>(_e32.texel_step.x, 0f));
                out_gtao = _e37;
                return;
            }
        } else {
            {
                let _e38 = v_uv_1;
                let _e40 = pc;
                let _e44 = bilateral_denoise(_e38, vec2<f32>(0f, _e40.texel_step.y));
                out_gtao = _e44;
                return;
            }
        }
    }
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e28 = out_gtao;
    return FragmentOutput(_e28);
}
