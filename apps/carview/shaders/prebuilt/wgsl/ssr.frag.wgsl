diagnostic(off, derivative_uniformity);

struct SsrPush {
    proj_params: vec4<f32>,
    ssr_params: vec4<f32>,
    texel_mode: vec4<f32>,
    hiz_params: vec4<f32>,
    world_x: vec4<f32>,
    world_z: vec4<f32>,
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
    let _e25 = pc;
    if (_e25.ssr_params.y > 0.5f) {
        let _e30 = z_1;
        local = (_e30 <= 0.0001f);
    } else {
        let _e33 = z_1;
        local = (_e33 >= 0.9999f);
    }
    let _e37 = local;
    return _e37;
}

fn linear_depth_from_z(z_2: f32) -> f32 {
    var z_3: f32;
    var near_p: f32;
    var local_1: f32;
    var far_p: f32;

    z_3 = z_2;
    let _e25 = pc;
    near_p = max(_e25.proj_params.z, 0.05f);
    let _e31 = pc;
    if (_e31.ssr_params.y > 0.5f) {
        {
            let _e36 = z_3;
            if (_e36 <= 0.00001f) {
                local_1 = 100000f;
            } else {
                let _e40 = near_p;
                let _e41 = z_3;
                local_1 = (_e40 / _e41);
            }
            let _e44 = local_1;
            return _e44;
        }
    }
    let _e45 = pc;
    let _e48 = near_p;
    far_p = max(_e45.proj_params.w, (_e48 + 1f));
    let _e53 = near_p;
    let _e54 = far_p;
    let _e56 = far_p;
    let _e57 = z_3;
    let _e58 = far_p;
    let _e59 = near_p;
    return ((_e53 * _e54) / max((_e56 - (_e57 * (_e58 - _e59))), 0.0001f));
}

fn sample_linear_depth(uv: vec2<f32>) -> f32 {
    var uv_1: vec2<f32>;
    var z_4: f32;

    uv_1 = uv;
    let _e25 = uv_1;
    let _e31 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e25, vec2(0.0005f), vec2(0.9995f)));
    z_4 = _e31.x;
    let _e34 = z_4;
    let _e35 = linear_depth_from_z(_e34);
    return _e35;
}

fn sample_snapped_gloss(uv_2: vec2<f32>) -> f32 {
    var uv_3: vec2<f32>;
    var hdr_sz: vec2<i32>;
    var cuv: vec2<f32>;
    var tc: vec2<i32>;

    uv_3 = uv_2;
    let _e26 = textureDimensions(hdr_tex_tex, 0i);
    hdr_sz = max(vec2<i32>(_e26), vec2(1i));
    let _e32 = uv_3;
    cuv = clamp(_e32, vec2(0f), vec2(0.99999f));
    let _e39 = cuv;
    let _e40 = hdr_sz;
    let _e47 = hdr_sz;
    tc = clamp(vec2<i32>(floor((_e39 * vec2<f32>(_e40)))), vec2(0i), (_e47 - vec2(1i)));
    let _e53 = tc;
    let _e55 = textureLoad(hdr_tex_tex, _e53, 0i);
    return clamp(_e55.w, 0f, 1f);
}

fn view_pos_from_depth(uv_4: vec2<f32>, d: f32) -> vec3<f32> {
    var uv_5: vec2<f32>;
    var d_1: f32;
    var ndc: vec2<f32>;
    var local_2: f32;
    var p00_: f32;
    var local_3: f32;
    var p11_: f32;

    uv_5 = uv_4;
    d_1 = d;
    let _e27 = uv_5;
    ndc = ((_e27 * 2f) - vec2(1f));
    let _e34 = pc;
    if (abs(_e34.proj_params.x) > 0.0001f) {
        let _e40 = pc;
        local_2 = _e40.proj_params.x;
    } else {
        local_2 = 1f;
    }
    let _e45 = local_2;
    p00_ = _e45;
    let _e47 = pc;
    if (abs(_e47.proj_params.y) > 0.0001f) {
        let _e53 = pc;
        local_3 = _e53.proj_params.y;
    } else {
        local_3 = -1f;
    }
    let _e59 = local_3;
    p11_ = _e59;
    let _e61 = ndc;
    let _e63 = d_1;
    let _e65 = p00_;
    let _e67 = ndc;
    let _e69 = d_1;
    let _e71 = p11_;
    let _e73 = d_1;
    return vec3<f32>(((_e61.x * _e63) / _e65), ((_e67.y * _e69) / _e71), -(_e73));
}

fn project_view_to_uv(p: vec3<f32>) -> vec2<f32> {
    var p_1: vec3<f32>;
    var d_2: f32;
    var ndc_1: vec2<f32>;

    p_1 = p;
    let _e25 = p_1;
    d_2 = max(-(_e25.z), 0.0001f);
    let _e31 = p_1;
    let _e33 = pc;
    let _e37 = d_2;
    let _e39 = p_1;
    let _e41 = pc;
    let _e45 = d_2;
    ndc_1 = vec2<f32>(((_e31.x * _e33.proj_params.x) / _e37), ((_e39.y * _e41.proj_params.y) / _e45));
    let _e49 = ndc_1;
    return ((_e49 * 0.5f) + vec2(0.5f));
}

fn ign(px: vec2<f32>) -> f32 {
    var px_1: vec2<f32>;

    px_1 = px;
    let _e26 = px_1;
    return fract((52.982918f * fract(dot(_e26, vec2<f32>(0.06711056f, 0.00583715f)))));
}

fn reconstruct_view_normal(uv_6: vec2<f32>, P: vec3<f32>, d_c: f32) -> vec3<f32> {
    var uv_7: vec2<f32>;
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

    uv_7 = uv_6;
    P_1 = P;
    d_c_1 = d_c;
    let _e29 = pc;
    tx = _e29.texel_mode.xy;
    let _e33 = uv_7;
    let _e34 = tx;
    let _e39 = sample_linear_depth((_e33 - vec2<f32>(_e34.x, 0f)));
    d_l = _e39;
    let _e41 = uv_7;
    let _e42 = tx;
    let _e47 = sample_linear_depth((_e41 + vec2<f32>(_e42.x, 0f)));
    d_r = _e47;
    let _e49 = uv_7;
    let _e51 = tx;
    let _e55 = sample_linear_depth((_e49 - vec2<f32>(0f, _e51.y)));
    d_d = _e55;
    let _e57 = uv_7;
    let _e59 = tx;
    let _e63 = sample_linear_depth((_e57 + vec2<f32>(0f, _e59.y)));
    d_u = _e63;
    let _e65 = uv_7;
    let _e66 = tx;
    let _e71 = d_l;
    let _e72 = view_pos_from_depth((_e65 - vec2<f32>(_e66.x, 0f)), _e71);
    P_l = _e72;
    let _e74 = uv_7;
    let _e75 = tx;
    let _e80 = d_r;
    let _e81 = view_pos_from_depth((_e74 + vec2<f32>(_e75.x, 0f)), _e80);
    P_r = _e81;
    let _e83 = uv_7;
    let _e85 = tx;
    let _e89 = d_d;
    let _e90 = view_pos_from_depth((_e83 - vec2<f32>(0f, _e85.y)), _e89);
    P_d = _e90;
    let _e92 = uv_7;
    let _e94 = tx;
    let _e98 = d_u;
    let _e99 = view_pos_from_depth((_e92 + vec2<f32>(0f, _e94.y)), _e98);
    P_u = _e99;
    let _e101 = d_r;
    let _e102 = d_c_1;
    let _e105 = d_l;
    let _e106 = d_c_1;
    if (abs((_e101 - _e102)) < abs((_e105 - _e106))) {
        let _e110 = P_r;
        let _e111 = P_1;
        local_4 = (_e110 - _e111);
    } else {
        let _e113 = P_1;
        let _e114 = P_l;
        local_4 = (_e113 - _e114);
    }
    let _e117 = local_4;
    dpdx_ = _e117;
    let _e119 = d_u;
    let _e120 = d_c_1;
    let _e123 = d_d;
    let _e124 = d_c_1;
    if (abs((_e119 - _e120)) < abs((_e123 - _e124))) {
        let _e128 = P_u;
        let _e129 = P_1;
        local_5 = (_e128 - _e129);
    } else {
        let _e131 = P_1;
        let _e132 = P_d;
        local_5 = (_e131 - _e132);
    }
    let _e135 = local_5;
    dpdy_ = _e135;
    let _e137 = dpdx_;
    let _e138 = dpdy_;
    N = cross(_e137, _e138);
    let _e141 = N;
    let _e142 = N;
    len2_ = dot(_e141, _e142);
    let _e145 = len2_;
    if (_e145 < 0.0000000001f) {
        return vec3<f32>(0f, 1f, 0f);
    }
    let _e152 = N;
    let _e153 = len2_;
    N = (_e152 * inverseSqrt(_e153));
    let _e156 = N;
    let _e157 = P_1;
    if (dot(_e156, _e157) > 0f) {
        let _e161 = N;
        N = -(_e161);
    }
    let _e163 = N;
    return _e163;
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
    var gloss_1: f32;
    var z_c: f32;
    var d_c_3: f32;
    var P_2: vec3<f32>;
    var V: vec3<f32>;
    var N_1: vec3<f32>;
    var world_up_v: vec3<f32>;
    var wu_len: f32;
    var local_6: vec3<f32>;
    var world_up_dot: f32;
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
    var local_7: vec3<f32>;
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
    var local_8: f32;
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
    var uv_8: vec2<f32>;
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

    let _e23 = pc;
    mode = i32((_e23.texel_mode.z + 0.5f));
    let _e30 = mode;
    if (_e30 == 1i) {
        {
            let _e33 = v_uv_1;
            let _e34 = sample_snapped_gloss(_e33);
            gloss = _e34;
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
                    let _e122 = sample_snapped_gloss(_e121);
                    sg = _e122;
                    let _e124 = sd;
                    let _e125 = d_c_2;
                    let _e129 = z_tol;
                    wz = exp((-(abs((_e124 - _e125))) / _e129));
                    let _e133 = sg;
                    let _e134 = gloss;
                    wg = exp((-(abs((_e133 - _e134))) * 6f));
                    let _e142 = wz;
                    let _e143 = wg;
                    w = (_e142 * _e143);
                    let _e146 = suv;
                    let _e147 = textureSample(ssr_in_tex, ssr_in_smp, _e146);
                    s_val = _e147;
                    let _e149 = acc;
                    let _e150 = s_val;
                    let _e151 = w;
                    acc = (_e149 + (_e150 * _e151));
                    let _e154 = wsum;
                    let _e155 = w;
                    wsum = (_e154 + _e155);
                }
                continuing {
                    let _e102 = i;
                    i = (_e102 + 1i);
                }
            }
            let _e157 = acc;
            let _e158 = wsum;
            out_ssr = (_e157 / vec4(max(_e158, 0.0001f)));
            return;
        }
    }
    let _e163 = v_uv_1;
    let _e164 = sample_snapped_gloss(_e163);
    gloss_1 = _e164;
    let _e166 = gloss_1;
    if (_e166 < 0.18f) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e171 = v_uv_1;
    let _e172 = textureSample(depth_tex_tex, depth_tex_smp, _e171);
    z_c = _e172.x;
    let _e175 = z_c;
    let _e176 = is_sky_z(_e175);
    if _e176 {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e179 = z_c;
    let _e180 = linear_depth_from_z(_e179);
    d_c_3 = _e180;
    let _e182 = d_c_3;
    if (_e182 > 550f) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e187 = v_uv_1;
    let _e188 = d_c_3;
    let _e189 = view_pos_from_depth(_e187, _e188);
    P_2 = _e189;
    let _e191 = P_2;
    V = normalize(-(_e191));
    let _e195 = v_uv_1;
    let _e196 = P_2;
    let _e197 = d_c_3;
    let _e198 = reconstruct_view_normal(_e195, _e196, _e197);
    N_1 = _e198;
    let _e200 = pc;
    let _e203 = pc;
    world_up_v = cross(_e200.world_z.xyz, _e203.world_x.xyz);
    let _e208 = world_up_v;
    wu_len = length(_e208);
    let _e211 = wu_len;
    if (_e211 > 0.0001f) {
        let _e214 = world_up_v;
        let _e215 = wu_len;
        local_6 = (_e214 / vec3(_e215));
    } else {
        local_6 = vec3<f32>(0f, 1f, 0f);
    }
    let _e223 = local_6;
    world_up_v = _e223;
    let _e224 = N_1;
    let _e225 = world_up_v;
    world_up_dot = dot(_e224, _e225);
    let _e230 = gloss_1;
    let _e234 = world_up_dot;
    let _e239 = d_c_3;
    let _e245 = d_c_3;
    water_mask = (((smoothstep(0.6f, 0.78f, _e230) * smoothstep(0.72f, 0.9f, _e234)) * smoothstep(3.5f, 8f, _e239)) * (1f - smoothstep(220f, 420f, _e245)));
    let _e250 = water_mask;
    if (_e250 > 0.005f) {
        {
            let _e253 = pc;
            wt = (_e253.hiz_params.w * 1.1f);
            let _e259 = pc;
            let _e262 = P_2;
            let _e264 = pc;
            let _e268 = pc;
            let _e271 = P_2;
            let _e273 = pc;
            wp = vec2<f32>((dot(_e259.world_x.xyz, _e262) + _e264.world_x.w), (dot(_e268.world_z.xyz, _e271) + _e273.world_z.w));
            let _e279 = wp;
            let _e284 = wt;
            w1_ = sin((dot(_e279, vec2<f32>(1.45f, 0.85f)) + (_e284 * 2f)));
            let _e290 = wp;
            let _e296 = wt;
            w2_ = cos((dot(_e290, vec2<f32>(-0.95f, 1.75f)) - (_e296 * 3f)));
            let _e302 = wp;
            let _e308 = wt;
            w3_ = sin((dot(_e302, vec2<f32>(2.65f, -2.1f)) + (_e308 * 4f)));
            let _e314 = w1_;
            let _e317 = w3_;
            let _e321 = w2_;
            let _e324 = w3_;
            let _e330 = water_mask;
            ripple = (vec2<f32>(((_e314 * 0.52f) + (_e317 * 0.24f)), ((_e321 * 0.52f) - (_e324 * 0.24f))) * (0.016f * _e330));
            let _e334 = N_1;
            let _e335 = pc;
            let _e338 = ripple;
            let _e342 = pc;
            let _e345 = ripple;
            N_1 = normalize(((_e334 + (_e335.world_x.xyz * _e338.x)) + (_e342.world_z.xyz * _e345.y)));
            let _e350 = N_1;
            let _e351 = P_2;
            if (dot(_e350, _e351) > 0f) {
                let _e355 = N_1;
                N_1 = -(_e355);
            }
        }
    }
    let _e357 = N_1;
    let _e358 = V;
    nv = clamp(dot(_e357, _e358), 0f, 1f);
    let _e365 = gloss_1;
    rough_1 = clamp((1f - _e365), 0.04f, 0.85f);
    let _e373 = pc;
    if (_e373.ssr_params.w > 0.0001f) {
        {
            let _e379 = gl_FragCoord_1;
            let _e381 = ign(_e379.xy);
            let _e382 = pc;
            r1_ = fract((_e381 + (_e382.ssr_params.w * 0.618034f)));
            let _e389 = gl_FragCoord_1;
            let _e395 = ign((_e389.xy + vec2<f32>(17f, 31f)));
            let _e396 = pc;
            r2_ = fract((_e395 + (_e396.ssr_params.w * 0.38196602f)));
        }
    } else {
        {
            let _e403 = gl_FragCoord_1;
            bp = (vec2<i32>(_e403.xy) & vec2(1i));
            let _e410 = bp;
            let _e414 = bp;
            r1_ = ((f32(((_e410.x * 2i) + _e414.y)) + 0.5f) * 0.25f);
            let _e422 = bp;
            let _e424 = bp;
            let _e429 = bp;
            r2_ = ((f32((((_e422.x ^ _e424.y) * 2i) + _e429.x)) + 0.5f) * 0.25f);
        }
    }
    let _e437 = N_1;
    if (abs(_e437.y) < 0.95f) {
        local_7 = vec3<f32>(0f, 1f, 0f);
    } else {
        local_7 = vec3<f32>(1f, 0f, 0f);
    }
    let _e451 = local_7;
    up_ref = _e451;
    let _e453 = up_ref;
    let _e454 = N_1;
    T = normalize(cross(_e453, _e454));
    let _e458 = N_1;
    let _e459 = T;
    B = cross(_e458, _e459);
    let _e462 = rough_1;
    let _e463 = rough_1;
    cone = ((_e462 * _e463) * 0.18f);
    let _e469 = r1_;
    phi = (6.2831855f * _e469);
    let _e472 = N_1;
    let _e473 = T;
    let _e474 = phi;
    let _e477 = B;
    let _e478 = phi;
    let _e482 = cone;
    let _e483 = r2_;
    N_jit = normalize((_e472 + (((_e473 * cos(_e474)) + (_e477 * sin(_e478))) * (_e482 * sqrt(_e483)))));
    let _e490 = V;
    let _e492 = N_jit;
    R = reflect(-(_e490), _e492);
    let _e499 = R;
    back_fade = (1f - smoothstep(-0.1f, 0.32f, _e499.z));
    let _e504 = back_fade;
    if (_e504 <= 0.005f) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e513 = gloss_1;
    max_dist = mix(28f, 160f, smoothstep(0.35f, 0.9f, _e513));
    let _e517 = pc;
    near_p_1 = max(_e517.proj_params.z, 0.05f);
    let _e523 = R;
    if (_e523.z > 0.0001f) {
        {
            let _e527 = near_p_1;
            let _e531 = P_2;
            let _e534 = R;
            safe_t = (((-(_e527) * 1.15f) - _e531.z) / _e534.z);
            let _e538 = max_dist;
            let _e539 = safe_t;
            max_dist = min(_e538, max(_e539, 0f));
        }
    }
    let _e543 = max_dist;
    if (_e543 < 0.25f) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e548 = pc;
    max_steps = clamp(i32((_e548.ssr_params.x + 0.5f)), 12i, 40i);
    let _e558 = pc;
    has_hiz = (_e558.ssr_params.z > 0.5f);
    let _e564 = pc;
    hiz_max_mip = max(_e564.hiz_params.z, 0f);
    let _e570 = has_hiz;
    if _e570 {
        let _e572 = hiz_max_mip;
        local_8 = min(2f, _e572);
    } else {
        local_8 = 0f;
    }
    let _e576 = local_8;
    mip = _e576;
    let _e578 = P_2;
    let _e579 = N_1;
    let _e581 = d_c_3;
    ray_orig = (_e578 + (_e579 * clamp((0.03f + (_e581 * 0.0025f)), 0.03f, 0.3f)));
    let _e592 = d_c_3;
    let _e601 = r1_;
    t = (clamp((0.1f + (_e592 * 0.008f)), 0.1f, 1.2f) * (0.35f + (0.65f * _e601)));
    let _e608 = max_dist;
    let _e609 = max_steps;
    base_step = (_e608 / f32(_e609));
    loop {
        let _e622 = i_1;
        let _e623 = max_steps;
        if !((_e622 < _e623)) {
            break;
        }
        {
            let _e629 = t;
            let _e630 = max_dist;
            if (_e629 > _e630) {
                break;
            }
            let _e632 = ray_orig;
            let _e633 = R;
            let _e634 = t;
            Q = (_e632 + (_e633 * _e634));
            let _e638 = Q;
            let _e640 = near_p_1;
            if (_e638.z >= -(_e640)) {
                break;
            }
            let _e643 = Q;
            let _e644 = project_view_to_uv(_e643);
            uv_8 = _e644;
            let _e646 = uv_8;
            let _e650 = uv_8;
            let _e655 = uv_8;
            let _e660 = uv_8;
            if ((((_e646.x <= 0.002f) || (_e650.x >= 0.998f)) || (_e655.y <= 0.002f)) || (_e660.y >= 0.998f)) {
                break;
            }
            let _e665 = Q;
            ray_d = -(_e665.z);
            let _e669 = base_step;
            let _e672 = i_1;
            let _e674 = max_steps;
            step_len = (_e669 * (0.45f + (1.35f * (f32(_e672) / f32(_e674)))));
            let _e681 = has_hiz;
            let _e682 = mip;
            if (_e681 && (_e682 > 0.5f)) {
                {
                    let _e686 = uv_8;
                    let _e687 = mip;
                    let _e688 = textureSampleLevel(hiz_tex_tex, hiz_tex_smp, _e686, _e687);
                    hz = _e688.y;
                    let _e691 = hz;
                    let _e692 = linear_depth_from_z(_e691);
                    hiz_d = _e692;
                    let _e694 = ray_d;
                    let _e695 = hiz_d;
                    if (_e694 < ((_e695 * 0.92f) - 0.15f)) {
                        {
                            let _e701 = t;
                            prev_t = _e701;
                            let _e702 = t;
                            let _e703 = step_len;
                            let _e706 = mip;
                            t = (_e702 + (_e703 * (1f + (0.45f * _e706))));
                            let _e711 = mip;
                            let _e714 = hiz_max_mip;
                            mip = min((_e711 + 1f), min(_e714, 4f));
                            continue;
                        }
                    }
                    let _e718 = prev_t;
                    let _e721 = t;
                    let _e722 = prev_t;
                    let _e723 = step_len;
                    if ((_e718 > 0f) && (_e721 > (_e722 + (_e723 * 0.5f)))) {
                        {
                            let _e729 = prev_t;
                            let _e730 = step_len;
                            t = (_e729 + (_e730 * 0.5f));
                            mip = 0f;
                            continue;
                        }
                    }
                    mip = 0f;
                }
            }
            let _e736 = uv_8;
            let _e737 = textureSample(depth_tex_tex, depth_tex_smp, _e736);
            sz = _e737.x;
            let _e740 = sz;
            let _e741 = is_sky_z(_e740);
            if !(_e741) {
                {
                    let _e743 = sz;
                    let _e744 = linear_depth_from_z(_e743);
                    scene_d = _e744;
                    let _e746 = ray_d;
                    let _e747 = scene_d;
                    delta = (_e746 - _e747);
                    let _e751 = step_len;
                    let _e755 = ray_d;
                    thickness = clamp(((0.32f + (_e751 * 0.75f)) + (_e755 * 0.025f)), 0.32f, 6.5f);
                    let _e763 = delta;
                    let _e766 = delta;
                    let _e767 = thickness;
                    if ((_e763 > 0.02f) && (_e766 < _e767)) {
                        {
                            let _e770 = prev_t;
                            lo = _e770;
                            let _e772 = t;
                            hi = _e772;
                            b = 0i;
                            loop {
                                let _e776 = b;
                                if !((_e776 < 4i)) {
                                    break;
                                }
                                {
                                    let _e784 = lo;
                                    let _e785 = hi;
                                    mid = (0.5f * (_e784 + _e785));
                                    let _e789 = ray_orig;
                                    let _e790 = R;
                                    let _e791 = mid;
                                    Qm = (_e789 + (_e790 * _e791));
                                    let _e795 = Qm;
                                    let _e796 = project_view_to_uv(_e795);
                                    uvm = _e796;
                                    let _e798 = uvm;
                                    let _e799 = sample_linear_depth(_e798);
                                    sm_d = _e799;
                                    let _e801 = Qm;
                                    let _e804 = sm_d;
                                    if (-(_e801.z) > _e804) {
                                        let _e806 = mid;
                                        hi = _e806;
                                    } else {
                                        let _e807 = mid;
                                        lo = _e807;
                                    }
                                }
                                continuing {
                                    let _e780 = b;
                                    b = (_e780 + 1i);
                                }
                            }
                            let _e808 = ray_orig;
                            let _e809 = R;
                            let _e810 = hi;
                            Qf = (_e808 + (_e809 * _e810));
                            let _e814 = Qf;
                            let _e815 = project_view_to_uv(_e814);
                            hit_uv = _e815;
                            let _e816 = hit_uv;
                            let _e822 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e816, vec2(0.001f), vec2(0.999f)));
                            final_z = _e822.x;
                            let _e825 = final_z;
                            let _e826 = linear_depth_from_z(_e825);
                            final_d = _e826;
                            let _e828 = final_z;
                            let _e829 = is_sky_z(_e828);
                            let _e831 = Qf;
                            let _e834 = final_d;
                            let _e837 = thickness;
                            if (!(_e829) && (abs((-(_e831.z) - _e834)) < (_e837 * 1.15f))) {
                                {
                                    hit = true;
                                    let _e843 = hi;
                                    let _e844 = max_dist;
                                    hit_dist_frac = clamp((_e843 / _e844), 0f, 1f);
                                    break;
                                }
                            }
                        }
                    }
                }
            } else {
                let _e849 = has_hiz;
                if _e849 {
                    {
                        let _e850 = mip;
                        let _e853 = hiz_max_mip;
                        mip = min((_e850 + 1f), min(_e853, 2f));
                    }
                }
            }
            let _e857 = t;
            prev_t = _e857;
            let _e858 = t;
            let _e859 = step_len;
            t = (_e858 + _e859);
        }
        continuing {
            let _e626 = i_1;
            i_1 = (_e626 + 1i);
        }
    }
    let _e861 = hit;
    if !(_e861) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e865 = hit_uv;
    let _e871 = textureSample(hdr_tex_tex, hdr_tex_smp, clamp(_e865, vec2(0.001f), vec2(0.999f)));
    refl_rgb = min(max(_e871.xyz, vec3(0f)), vec3(32f));
    let _e880 = hit_uv;
    let _e883 = hit_uv;
    edge = min(_e880, (vec2(1f) - _e883));
    let _e889 = edge;
    let _e891 = edge;
    edge_fade = smoothstep(0f, 0.08f, min(_e889.x, _e891.y));
    let _e899 = hit_dist_frac;
    dist_fade = (1f - smoothstep(0.7f, 1f, _e899));
    let _e906 = rough_1;
    rough_fade = (1f - smoothstep(0.14f, 0.82f, _e906));
    let _e911 = nv;
    omv = (1f - _e911);
    let _e914 = omv;
    let _e915 = omv;
    omv2_ = (_e914 * _e915);
    let _e920 = omv2_;
    let _e921 = omv2_;
    fresnel = clamp((0.06f + (0.94f * (_e920 * _e921))), 0.06f, 0.96f);
    let _e929 = fresnel;
    let _e930 = fresnel;
    let _e935 = gloss_1;
    angle_weight = mix(_e929, max(_e930, 0.55f), smoothstep(0.78f, 0.95f, _e935));
    let _e939 = edge_fade;
    let _e940 = dist_fade;
    let _e942 = back_fade;
    let _e944 = rough_fade;
    let _e946 = angle_weight;
    let _e948 = gloss_1;
    let _e950 = pc;
    conf = clamp(((((((_e939 * _e940) * _e942) * _e944) * _e946) * _e948) * _e950.texel_mode.w), 0f, 0.88f);
    let _e958 = refl_rgb;
    let _e959 = conf;
    out_ssr = vec4<f32>(_e958.x, _e958.y, _e958.z, _e959);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e38 = out_ssr;
    return FragmentOutput(_e38);
}
