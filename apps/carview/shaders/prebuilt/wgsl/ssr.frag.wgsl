diagnostic(off, derivative_uniformity);

struct SsrPush {
    proj_params: vec4<f32>,
    ssr_params: vec4<f32>,
    texel_mode: vec4<f32>,
    hiz_params: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_ssr: vec4<f32>,
}

@group(0) @binding(0) 
var hdr_tex_tex: texture_2d<f32>;
@group(0) @binding(16) 
var hdr_tex_smp: sampler;
@group(0) @binding(1) 
var depth_tex_tex: texture_2d<f32>;
@group(0) @binding(17) 
var depth_tex_smp: sampler;
@group(0) @binding(2) 
var hiz_tex_tex: texture_2d<f32>;
@group(0) @binding(18) 
var hiz_tex_smp: sampler;
@group(0) @binding(3) 
var ssr_in_tex: texture_2d<f32>;
@group(0) @binding(19) 
var ssr_in_smp: sampler;
@group(2) @binding(0) 
var<uniform> pc: SsrPush;
var<private> v_uv_1: vec2<f32>;
var<private> out_ssr: vec4<f32>;
var<private> gl_FragCoord_1: vec4<f32>;

fn is_sky_z(z: f32) -> bool {
    var z_1: f32;
    var local: bool;

    z_1 = z;
    let _e21 = pc;
    if (_e21.ssr_params.y > 0.5f) {
        let _e26 = z_1;
        local = (_e26 <= 0.0001f);
    } else {
        let _e29 = z_1;
        local = (_e29 >= 0.9999f);
    }
    let _e33 = local;
    return _e33;
}

fn linear_depth_from_z(z_2: f32) -> f32 {
    var z_3: f32;
    var near_p: f32;
    var local_1: f32;
    var far_p: f32;

    z_3 = z_2;
    let _e21 = pc;
    near_p = max(_e21.proj_params.z, 0.05f);
    let _e27 = pc;
    if (_e27.ssr_params.y > 0.5f) {
        {
            let _e32 = z_3;
            if (_e32 <= 0.00001f) {
                local_1 = 100000f;
            } else {
                let _e36 = near_p;
                let _e37 = z_3;
                local_1 = (_e36 / _e37);
            }
            let _e40 = local_1;
            return _e40;
        }
    }
    let _e41 = pc;
    let _e44 = near_p;
    far_p = max(_e41.proj_params.w, (_e44 + 1f));
    let _e49 = near_p;
    let _e50 = far_p;
    let _e52 = far_p;
    let _e53 = z_3;
    let _e54 = far_p;
    let _e55 = near_p;
    return ((_e49 * _e50) / max((_e52 - (_e53 * (_e54 - _e55))), 0.0001f));
}

fn sample_linear_depth(uv: vec2<f32>) -> f32 {
    var uv_1: vec2<f32>;
    var z_4: f32;

    uv_1 = uv;
    let _e21 = uv_1;
    let _e27 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e21, vec2(0.0005f), vec2(0.9995f)));
    z_4 = _e27.x;
    let _e30 = z_4;
    let _e31 = linear_depth_from_z(_e30);
    return _e31;
}

fn view_pos_from_depth(uv_2: vec2<f32>, d: f32) -> vec3<f32> {
    var uv_3: vec2<f32>;
    var d_1: f32;
    var ndc: vec2<f32>;
    var local_2: f32;
    var p00_: f32;
    var local_3: f32;
    var p11_: f32;

    uv_3 = uv_2;
    d_1 = d;
    let _e23 = uv_3;
    ndc = ((_e23 * 2f) - vec2(1f));
    let _e30 = pc;
    if (abs(_e30.proj_params.x) > 0.0001f) {
        let _e36 = pc;
        local_2 = _e36.proj_params.x;
    } else {
        local_2 = 1f;
    }
    let _e41 = local_2;
    p00_ = _e41;
    let _e43 = pc;
    if (abs(_e43.proj_params.y) > 0.0001f) {
        let _e49 = pc;
        local_3 = _e49.proj_params.y;
    } else {
        local_3 = -1f;
    }
    let _e55 = local_3;
    p11_ = _e55;
    let _e57 = ndc;
    let _e59 = d_1;
    let _e61 = p00_;
    let _e63 = ndc;
    let _e65 = d_1;
    let _e67 = p11_;
    let _e69 = d_1;
    return vec3<f32>(((_e57.x * _e59) / _e61), ((_e63.y * _e65) / _e67), -(_e69));
}

fn project_view_to_uv(p: vec3<f32>) -> vec2<f32> {
    var p_1: vec3<f32>;
    var d_2: f32;
    var ndc_1: vec2<f32>;

    p_1 = p;
    let _e21 = p_1;
    d_2 = max(-(_e21.z), 0.0001f);
    let _e27 = p_1;
    let _e29 = pc;
    let _e33 = d_2;
    let _e35 = p_1;
    let _e37 = pc;
    let _e41 = d_2;
    ndc_1 = vec2<f32>(((_e27.x * _e29.proj_params.x) / _e33), ((_e35.y * _e37.proj_params.y) / _e41));
    let _e45 = ndc_1;
    return ((_e45 * 0.5f) + vec2(0.5f));
}

fn ign(px: vec2<f32>) -> f32 {
    var px_1: vec2<f32>;

    px_1 = px;
    let _e22 = px_1;
    return fract((52.982918f * fract(dot(_e22, vec2<f32>(0.06711056f, 0.00583715f)))));
}

fn reconstruct_view_normal(uv_4: vec2<f32>, P: vec3<f32>, d_c: f32) -> vec3<f32> {
    var uv_5: vec2<f32>;
    var P_1: vec3<f32>;
    var d_c_1: f32;
    var tx: vec2<f32>;
    var d_l: f32;
    var d_r: f32;
    var d_d: f32;
    var d_u: f32;
    var P_l: vec3<f32>;
    var P_r: vec3<f32>;
    var P_d: vec3<f32>;
    var P_u: vec3<f32>;
    var local_4: vec3<f32>;
    var dpdx_: vec3<f32>;
    var local_5: vec3<f32>;
    var dpdy_: vec3<f32>;
    var N: vec3<f32>;
    var len2_: f32;

    uv_5 = uv_4;
    P_1 = P;
    d_c_1 = d_c;
    let _e25 = pc;
    tx = _e25.texel_mode.xy;
    let _e29 = uv_5;
    let _e30 = tx;
    let _e35 = sample_linear_depth((_e29 - vec2<f32>(_e30.x, 0f)));
    d_l = _e35;
    let _e37 = uv_5;
    let _e38 = tx;
    let _e43 = sample_linear_depth((_e37 + vec2<f32>(_e38.x, 0f)));
    d_r = _e43;
    let _e45 = uv_5;
    let _e47 = tx;
    let _e51 = sample_linear_depth((_e45 - vec2<f32>(0f, _e47.y)));
    d_d = _e51;
    let _e53 = uv_5;
    let _e55 = tx;
    let _e59 = sample_linear_depth((_e53 + vec2<f32>(0f, _e55.y)));
    d_u = _e59;
    let _e61 = uv_5;
    let _e62 = tx;
    let _e67 = d_l;
    let _e68 = view_pos_from_depth((_e61 - vec2<f32>(_e62.x, 0f)), _e67);
    P_l = _e68;
    let _e70 = uv_5;
    let _e71 = tx;
    let _e76 = d_r;
    let _e77 = view_pos_from_depth((_e70 + vec2<f32>(_e71.x, 0f)), _e76);
    P_r = _e77;
    let _e79 = uv_5;
    let _e81 = tx;
    let _e85 = d_d;
    let _e86 = view_pos_from_depth((_e79 - vec2<f32>(0f, _e81.y)), _e85);
    P_d = _e86;
    let _e88 = uv_5;
    let _e90 = tx;
    let _e94 = d_u;
    let _e95 = view_pos_from_depth((_e88 + vec2<f32>(0f, _e90.y)), _e94);
    P_u = _e95;
    let _e97 = d_r;
    let _e98 = d_c_1;
    let _e101 = d_l;
    let _e102 = d_c_1;
    if (abs((_e97 - _e98)) < abs((_e101 - _e102))) {
        let _e106 = P_r;
        let _e107 = P_1;
        local_4 = (_e106 - _e107);
    } else {
        let _e109 = P_1;
        let _e110 = P_l;
        local_4 = (_e109 - _e110);
    }
    let _e113 = local_4;
    dpdx_ = _e113;
    let _e115 = d_u;
    let _e116 = d_c_1;
    let _e119 = d_d;
    let _e120 = d_c_1;
    if (abs((_e115 - _e116)) < abs((_e119 - _e120))) {
        let _e124 = P_u;
        let _e125 = P_1;
        local_5 = (_e124 - _e125);
    } else {
        let _e127 = P_1;
        let _e128 = P_d;
        local_5 = (_e127 - _e128);
    }
    let _e131 = local_5;
    dpdy_ = _e131;
    let _e133 = dpdx_;
    let _e134 = dpdy_;
    N = cross(_e133, _e134);
    let _e137 = N;
    let _e138 = N;
    len2_ = dot(_e137, _e138);
    let _e141 = len2_;
    if (_e141 < 0.0000000001f) {
        return vec3<f32>(0f, 1f, 0f);
    }
    let _e148 = N;
    let _e149 = len2_;
    N = (_e148 * inverseSqrt(_e149));
    let _e152 = N;
    let _e153 = P_1;
    if (dot(_e152, _e153) > 0f) {
        let _e157 = N;
        N = -(_e157);
    }
    let _e159 = N;
    return _e159;
}

fn main_1() {
    var mode: i32;
    var gloss: f32;
    var d_c_2: f32;
    var center: vec4<f32>;
    var rough: f32;
    var step_uv: vec2<f32>;
    var offs: array<vec2<f32>, 4> = array<vec2<f32>, 4>(vec2<f32>(-1f, 0f), vec2<f32>(1f, 0f), vec2<f32>(0f, -1f), vec2<f32>(0f, 1f));
    var acc: vec4<f32>;
    var wsum: f32 = 2f;
    var z_tol: f32;
    var i: i32 = 0i;
    var suv: vec2<f32>;
    var sd: f32;
    var sg: f32;
    var wz: f32;
    var wg: f32;
    var w: f32;
    var s_val: vec4<f32>;
    var hdr_c: vec4<f32>;
    var gloss_1: f32;
    var z_c: f32;
    var d_c_3: f32;
    var P_2: vec3<f32>;
    var V: vec3<f32>;
    var N_1: vec3<f32>;
    var water_mask: f32;
    var wt: f32;
    var wp: vec2<f32>;
    var w1_: f32;
    var w2_: f32;
    var w3_: f32;
    var ripple: vec2<f32>;
    var nv: f32;
    var rough_1: f32;
    var r1_: f32;
    var r2_: f32;
    var bp: vec2<i32>;
    var local_6: vec3<f32>;
    var up_ref: vec3<f32>;
    var T: vec3<f32>;
    var B: vec3<f32>;
    var cone: f32;
    var phi: f32;
    var N_jit: vec3<f32>;
    var R: vec3<f32>;
    var back_fade: f32;
    var max_dist: f32;
    var near_p_1: f32;
    var safe_t: f32;
    var max_steps: i32;
    var has_hiz: bool;
    var hiz_max_mip: f32;
    var local_7: f32;
    var mip: f32;
    var ray_orig: vec3<f32>;
    var t: f32;
    var prev_t: f32 = 0f;
    var base_step: f32;
    var hit: bool = false;
    var hit_uv: vec2<f32> = vec2(0f);
    var hit_dist_frac: f32 = 1f;
    var i_1: i32 = 0i;
    var Q: vec3<f32>;
    var uv_6: vec2<f32>;
    var ray_d: f32;
    var step_len: f32;
    var hz: f32;
    var hiz_d: f32;
    var sz: f32;
    var scene_d: f32;
    var delta: f32;
    var thickness: f32;
    var lo: f32;
    var hi: f32;
    var b: i32;
    var mid: f32;
    var Qm: vec3<f32>;
    var uvm: vec2<f32>;
    var sm_d: f32;
    var Qf: vec3<f32>;
    var final_z: f32;
    var final_d: f32;
    var refl_rgb: vec3<f32>;
    var edge: vec2<f32>;
    var edge_fade: f32;
    var dist_fade: f32;
    var rough_fade: f32;
    var omv: f32;
    var omv2_: f32;
    var fresnel: f32;
    var angle_weight: f32;
    var conf: f32;

    let _e19 = pc;
    mode = i32((_e19.texel_mode.z + 0.5f));
    let _e26 = mode;
    if (_e26 == 1i) {
        {
            let _e29 = v_uv_1;
            let _e30 = textureSample(hdr_tex_tex, hdr_tex_smp, _e29);
            gloss = clamp(_e30.w, 0f, 1f);
            let _e36 = gloss;
            if (_e36 < 0.18f) {
                {
                    out_ssr = vec4(0f);
                    return;
                }
            }
            let _e41 = v_uv_1;
            let _e42 = sample_linear_depth(_e41);
            d_c_2 = _e42;
            let _e44 = d_c_2;
            if (_e44 > 800f) {
                {
                    out_ssr = vec4(0f);
                    return;
                }
            }
            let _e49 = v_uv_1;
            let _e50 = textureSample(ssr_in_tex, ssr_in_smp, _e49);
            center = _e50;
            let _e53 = gloss;
            rough = clamp((1f - _e53), 0.04f, 0.85f);
            let _e59 = pc;
            let _e64 = rough;
            step_uv = (_e59.texel_mode.xy * mix(0.75f, 2.25f, _e64));
            let _e84 = center;
            acc = (_e84 * 2f);
            let _e90 = d_c_2;
            z_tol = max((_e90 * 0.045f), 0.35f);
            loop {
                let _e98 = i;
                if !((_e98 < 4i)) {
                    break;
                }
                {
                    let _e105 = v_uv_1;
                    let _e106 = i;
                    let _e108 = offs[_e106];
                    let _e109 = step_uv;
                    suv = clamp((_e105 + (_e108 * _e109)), vec2(0.001f), vec2(0.999f));
                    let _e118 = suv;
                    let _e119 = sample_linear_depth(_e118);
                    sd = _e119;
                    let _e121 = suv;
                    let _e122 = textureSample(hdr_tex_tex, hdr_tex_smp, _e121);
                    sg = clamp(_e122.w, 0f, 1f);
                    let _e128 = sd;
                    let _e129 = d_c_2;
                    let _e133 = z_tol;
                    wz = exp((-(abs((_e128 - _e129))) / _e133));
                    let _e137 = sg;
                    let _e138 = gloss;
                    wg = exp((-(abs((_e137 - _e138))) * 6f));
                    let _e146 = wz;
                    let _e147 = wg;
                    w = (_e146 * _e147);
                    let _e150 = suv;
                    let _e151 = textureSample(ssr_in_tex, ssr_in_smp, _e150);
                    s_val = _e151;
                    let _e153 = acc;
                    let _e154 = s_val;
                    let _e155 = w;
                    acc = (_e153 + (_e154 * _e155));
                    let _e158 = wsum;
                    let _e159 = w;
                    wsum = (_e158 + _e159);
                }
                continuing {
                    let _e102 = i;
                    i = (_e102 + 1i);
                }
            }
            let _e161 = acc;
            let _e162 = wsum;
            out_ssr = (_e161 / vec4(max(_e162, 0.0001f)));
            return;
        }
    }
    let _e167 = v_uv_1;
    let _e168 = textureSample(hdr_tex_tex, hdr_tex_smp, _e167);
    hdr_c = _e168;
    let _e170 = hdr_c;
    gloss_1 = clamp(_e170.w, 0f, 1f);
    let _e176 = gloss_1;
    if (_e176 < 0.18f) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e181 = v_uv_1;
    let _e182 = textureSample(depth_tex_tex, depth_tex_smp, _e181);
    z_c = _e182.x;
    let _e185 = z_c;
    let _e186 = is_sky_z(_e185);
    if _e186 {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e189 = z_c;
    let _e190 = linear_depth_from_z(_e189);
    d_c_3 = _e190;
    let _e192 = d_c_3;
    if (_e192 > 550f) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e197 = v_uv_1;
    let _e198 = d_c_3;
    let _e199 = view_pos_from_depth(_e197, _e198);
    P_2 = _e199;
    let _e201 = P_2;
    V = normalize(-(_e201));
    let _e205 = v_uv_1;
    let _e206 = P_2;
    let _e207 = d_c_3;
    let _e208 = reconstruct_view_normal(_e205, _e206, _e207);
    N_1 = _e208;
    let _e212 = gloss_1;
    let _e216 = N_1;
    let _e222 = d_c_3;
    let _e228 = d_c_3;
    water_mask = (((smoothstep(0.6f, 0.78f, _e212) * smoothstep(0.72f, 0.9f, _e216.y)) * smoothstep(3.5f, 8f, _e222)) * (1f - smoothstep(220f, 420f, _e228)));
    let _e233 = water_mask;
    if (_e233 > 0.005f) {
        {
            let _e236 = pc;
            wt = (_e236.hiz_params.w * 1.1f);
            let _e242 = P_2;
            wp = _e242.xz;
            let _e245 = wp;
            let _e250 = wt;
            w1_ = sin((dot(_e245, vec2<f32>(1.45f, 0.85f)) + (_e250 * 2f)));
            let _e256 = wp;
            let _e262 = wt;
            w2_ = cos((dot(_e256, vec2<f32>(-0.95f, 1.75f)) - (_e262 * 3f)));
            let _e268 = wp;
            let _e274 = wt;
            w3_ = sin((dot(_e268, vec2<f32>(2.65f, -2.1f)) + (_e274 * 4f)));
            let _e280 = w1_;
            let _e283 = w3_;
            let _e287 = w2_;
            let _e290 = w3_;
            let _e296 = water_mask;
            ripple = (vec2<f32>(((_e280 * 0.52f) + (_e283 * 0.24f)), ((_e287 * 0.52f) - (_e290 * 0.24f))) * (0.016f * _e296));
            let _e300 = N_1;
            let _e301 = ripple;
            let _e304 = ripple;
            N_1 = normalize((_e300 + vec3<f32>(_e301.x, 0f, _e304.y)));
            let _e309 = N_1;
            let _e310 = P_2;
            if (dot(_e309, _e310) > 0f) {
                let _e314 = N_1;
                N_1 = -(_e314);
            }
        }
    }
    let _e316 = N_1;
    let _e317 = V;
    nv = clamp(dot(_e316, _e317), 0f, 1f);
    let _e324 = gloss_1;
    rough_1 = clamp((1f - _e324), 0.04f, 0.85f);
    let _e332 = pc;
    if (_e332.ssr_params.w > 0.0001f) {
        {
            let _e338 = gl_FragCoord_1;
            let _e340 = ign(_e338.xy);
            let _e341 = pc;
            r1_ = fract((_e340 + (_e341.ssr_params.w * 0.618034f)));
            let _e348 = gl_FragCoord_1;
            let _e354 = ign((_e348.xy + vec2<f32>(17f, 31f)));
            let _e355 = pc;
            r2_ = fract((_e354 + (_e355.ssr_params.w * 0.38196602f)));
        }
    } else {
        {
            let _e362 = gl_FragCoord_1;
            bp = (vec2<i32>(_e362.xy) & vec2(1i));
            let _e369 = bp;
            let _e373 = bp;
            r1_ = ((f32(((_e369.x * 2i) + _e373.y)) + 0.5f) * 0.25f);
            let _e381 = bp;
            let _e383 = bp;
            let _e388 = bp;
            r2_ = ((f32((((_e381.x ^ _e383.y) * 2i) + _e388.x)) + 0.5f) * 0.25f);
        }
    }
    let _e396 = N_1;
    if (abs(_e396.y) < 0.95f) {
        local_6 = vec3<f32>(0f, 1f, 0f);
    } else {
        local_6 = vec3<f32>(1f, 0f, 0f);
    }
    let _e410 = local_6;
    up_ref = _e410;
    let _e412 = up_ref;
    let _e413 = N_1;
    T = normalize(cross(_e412, _e413));
    let _e417 = N_1;
    let _e418 = T;
    B = cross(_e417, _e418);
    let _e421 = rough_1;
    let _e422 = rough_1;
    cone = ((_e421 * _e422) * 0.18f);
    let _e428 = r1_;
    phi = (6.2831855f * _e428);
    let _e431 = N_1;
    let _e432 = T;
    let _e433 = phi;
    let _e436 = B;
    let _e437 = phi;
    let _e441 = cone;
    let _e442 = r2_;
    N_jit = normalize((_e431 + (((_e432 * cos(_e433)) + (_e436 * sin(_e437))) * (_e441 * sqrt(_e442)))));
    let _e449 = V;
    let _e451 = N_jit;
    R = reflect(-(_e449), _e451);
    let _e458 = R;
    back_fade = (1f - smoothstep(-0.1f, 0.32f, _e458.z));
    let _e463 = back_fade;
    if (_e463 <= 0.005f) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e472 = gloss_1;
    max_dist = mix(28f, 160f, smoothstep(0.35f, 0.9f, _e472));
    let _e476 = pc;
    near_p_1 = max(_e476.proj_params.z, 0.05f);
    let _e482 = R;
    if (_e482.z > 0.0001f) {
        {
            let _e486 = near_p_1;
            let _e490 = P_2;
            let _e493 = R;
            safe_t = (((-(_e486) * 1.15f) - _e490.z) / _e493.z);
            let _e497 = max_dist;
            let _e498 = safe_t;
            max_dist = min(_e497, max(_e498, 0f));
        }
    }
    let _e502 = max_dist;
    if (_e502 < 0.25f) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e507 = pc;
    max_steps = clamp(i32((_e507.ssr_params.x + 0.5f)), 12i, 40i);
    let _e517 = pc;
    has_hiz = (_e517.ssr_params.z > 0.5f);
    let _e523 = pc;
    hiz_max_mip = max(_e523.hiz_params.z, 0f);
    let _e529 = has_hiz;
    if _e529 {
        let _e531 = hiz_max_mip;
        local_7 = min(2f, _e531);
    } else {
        local_7 = 0f;
    }
    let _e535 = local_7;
    mip = _e535;
    let _e537 = P_2;
    let _e538 = N_1;
    let _e540 = d_c_3;
    ray_orig = (_e537 + (_e538 * clamp((0.03f + (_e540 * 0.0025f)), 0.03f, 0.3f)));
    let _e551 = d_c_3;
    let _e560 = r1_;
    t = (clamp((0.1f + (_e551 * 0.008f)), 0.1f, 1.2f) * (0.35f + (0.65f * _e560)));
    let _e567 = max_dist;
    let _e568 = max_steps;
    base_step = (_e567 / f32(_e568));
    loop {
        let _e581 = i_1;
        let _e582 = max_steps;
        if !((_e581 < _e582)) {
            break;
        }
        {
            let _e588 = t;
            let _e589 = max_dist;
            if (_e588 > _e589) {
                break;
            }
            let _e591 = ray_orig;
            let _e592 = R;
            let _e593 = t;
            Q = (_e591 + (_e592 * _e593));
            let _e597 = Q;
            let _e599 = near_p_1;
            if (_e597.z >= -(_e599)) {
                break;
            }
            let _e602 = Q;
            let _e603 = project_view_to_uv(_e602);
            uv_6 = _e603;
            let _e605 = uv_6;
            let _e609 = uv_6;
            let _e614 = uv_6;
            let _e619 = uv_6;
            if ((((_e605.x <= 0.002f) || (_e609.x >= 0.998f)) || (_e614.y <= 0.002f)) || (_e619.y >= 0.998f)) {
                break;
            }
            let _e624 = Q;
            ray_d = -(_e624.z);
            let _e628 = base_step;
            let _e631 = i_1;
            let _e633 = max_steps;
            step_len = (_e628 * (0.45f + (1.35f * (f32(_e631) / f32(_e633)))));
            let _e640 = has_hiz;
            let _e641 = mip;
            if (_e640 && (_e641 > 0.5f)) {
                {
                    let _e645 = uv_6;
                    let _e646 = mip;
                    let _e647 = textureSampleLevel(hiz_tex_tex, hiz_tex_smp, _e645, _e646);
                    hz = _e647.y;
                    let _e650 = hz;
                    let _e651 = linear_depth_from_z(_e650);
                    hiz_d = _e651;
                    let _e653 = ray_d;
                    let _e654 = hiz_d;
                    if (_e653 < ((_e654 * 0.92f) - 0.15f)) {
                        {
                            let _e660 = t;
                            prev_t = _e660;
                            let _e661 = t;
                            let _e662 = step_len;
                            let _e665 = mip;
                            t = (_e661 + (_e662 * (1f + (0.45f * _e665))));
                            let _e670 = mip;
                            let _e673 = hiz_max_mip;
                            mip = min((_e670 + 1f), min(_e673, 4f));
                            continue;
                        }
                    }
                    let _e677 = mip;
                    mip = max((_e677 - 1.5f), 0f);
                }
            }
            let _e682 = uv_6;
            let _e683 = textureSample(depth_tex_tex, depth_tex_smp, _e682);
            sz = _e683.x;
            let _e686 = sz;
            let _e687 = is_sky_z(_e686);
            if !(_e687) {
                {
                    let _e689 = sz;
                    let _e690 = linear_depth_from_z(_e689);
                    scene_d = _e690;
                    let _e692 = ray_d;
                    let _e693 = scene_d;
                    delta = (_e692 - _e693);
                    let _e697 = step_len;
                    let _e701 = ray_d;
                    thickness = clamp(((0.32f + (_e697 * 0.75f)) + (_e701 * 0.025f)), 0.32f, 6.5f);
                    let _e709 = delta;
                    let _e712 = delta;
                    let _e713 = thickness;
                    if ((_e709 > 0.02f) && (_e712 < _e713)) {
                        {
                            let _e716 = prev_t;
                            lo = _e716;
                            let _e718 = t;
                            hi = _e718;
                            b = 0i;
                            loop {
                                let _e722 = b;
                                if !((_e722 < 4i)) {
                                    break;
                                }
                                {
                                    let _e730 = lo;
                                    let _e731 = hi;
                                    mid = (0.5f * (_e730 + _e731));
                                    let _e735 = ray_orig;
                                    let _e736 = R;
                                    let _e737 = mid;
                                    Qm = (_e735 + (_e736 * _e737));
                                    let _e741 = Qm;
                                    let _e742 = project_view_to_uv(_e741);
                                    uvm = _e742;
                                    let _e744 = uvm;
                                    let _e745 = sample_linear_depth(_e744);
                                    sm_d = _e745;
                                    let _e747 = Qm;
                                    let _e750 = sm_d;
                                    if (-(_e747.z) > _e750) {
                                        let _e752 = mid;
                                        hi = _e752;
                                    } else {
                                        let _e753 = mid;
                                        lo = _e753;
                                    }
                                }
                                continuing {
                                    let _e726 = b;
                                    b = (_e726 + 1i);
                                }
                            }
                            let _e754 = ray_orig;
                            let _e755 = R;
                            let _e756 = hi;
                            Qf = (_e754 + (_e755 * _e756));
                            let _e760 = Qf;
                            let _e761 = project_view_to_uv(_e760);
                            hit_uv = _e761;
                            let _e762 = hit_uv;
                            let _e768 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e762, vec2(0.001f), vec2(0.999f)));
                            final_z = _e768.x;
                            let _e771 = final_z;
                            let _e772 = linear_depth_from_z(_e771);
                            final_d = _e772;
                            let _e774 = final_z;
                            let _e775 = is_sky_z(_e774);
                            let _e777 = Qf;
                            let _e780 = final_d;
                            let _e783 = thickness;
                            if (!(_e775) && (abs((-(_e777.z) - _e780)) < (_e783 * 1.15f))) {
                                {
                                    hit = true;
                                    let _e789 = hi;
                                    let _e790 = max_dist;
                                    hit_dist_frac = clamp((_e789 / _e790), 0f, 1f);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            let _e795 = t;
            prev_t = _e795;
            let _e796 = t;
            let _e797 = step_len;
            t = (_e796 + _e797);
        }
        continuing {
            let _e585 = i_1;
            i_1 = (_e585 + 1i);
        }
    }
    let _e799 = hit;
    if !(_e799) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e803 = hit_uv;
    let _e809 = textureSample(hdr_tex_tex, hdr_tex_smp, clamp(_e803, vec2(0.001f), vec2(0.999f)));
    refl_rgb = min(max(_e809.xyz, vec3(0f)), vec3(32f));
    let _e818 = hit_uv;
    let _e821 = hit_uv;
    edge = min(_e818, (vec2(1f) - _e821));
    let _e827 = edge;
    let _e829 = edge;
    edge_fade = smoothstep(0f, 0.08f, min(_e827.x, _e829.y));
    let _e837 = hit_dist_frac;
    dist_fade = (1f - smoothstep(0.7f, 1f, _e837));
    let _e844 = rough_1;
    rough_fade = (1f - smoothstep(0.14f, 0.82f, _e844));
    let _e849 = nv;
    omv = (1f - _e849);
    let _e852 = omv;
    let _e853 = omv;
    omv2_ = (_e852 * _e853);
    let _e858 = omv2_;
    let _e859 = omv2_;
    fresnel = clamp((0.06f + (0.94f * (_e858 * _e859))), 0.06f, 0.96f);
    let _e867 = fresnel;
    let _e868 = fresnel;
    let _e873 = gloss_1;
    angle_weight = mix(_e867, max(_e868, 0.55f), smoothstep(0.78f, 0.95f, _e873));
    let _e877 = edge_fade;
    let _e878 = dist_fade;
    let _e880 = back_fade;
    let _e882 = rough_fade;
    let _e884 = angle_weight;
    let _e886 = gloss_1;
    let _e888 = pc;
    conf = clamp(((((((_e877 * _e878) * _e880) * _e882) * _e884) * _e886) * _e888.texel_mode.w), 0f, 0.88f);
    let _e896 = refl_rgb;
    let _e897 = conf;
    out_ssr = vec4<f32>(_e896.x, _e896.y, _e896.z, _e897);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e34 = out_ssr;
    return FragmentOutput(_e34);
}
