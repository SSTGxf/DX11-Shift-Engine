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
    let _e27 = uv_3;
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
    let _e29 = pc;
    tx = _e29.texel_mode.xy;
    let _e33 = uv_5;
    let _e34 = tx;
    let _e39 = sample_linear_depth((_e33 - vec2<f32>(_e34.x, 0f)));
    d_l = _e39;
    let _e41 = uv_5;
    let _e42 = tx;
    let _e47 = sample_linear_depth((_e41 + vec2<f32>(_e42.x, 0f)));
    d_r = _e47;
    let _e49 = uv_5;
    let _e51 = tx;
    let _e55 = sample_linear_depth((_e49 - vec2<f32>(0f, _e51.y)));
    d_d = _e55;
    let _e57 = uv_5;
    let _e59 = tx;
    let _e63 = sample_linear_depth((_e57 + vec2<f32>(0f, _e59.y)));
    d_u = _e63;
    let _e65 = uv_5;
    let _e66 = tx;
    let _e71 = d_l;
    let _e72 = view_pos_from_depth((_e65 - vec2<f32>(_e66.x, 0f)), _e71);
    P_l = _e72;
    let _e74 = uv_5;
    let _e75 = tx;
    let _e80 = d_r;
    let _e81 = view_pos_from_depth((_e74 + vec2<f32>(_e75.x, 0f)), _e80);
    P_r = _e81;
    let _e83 = uv_5;
    let _e85 = tx;
    let _e89 = d_d;
    let _e90 = view_pos_from_depth((_e83 - vec2<f32>(0f, _e85.y)), _e89);
    P_d = _e90;
    let _e92 = uv_5;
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

    let _e23 = pc;
    mode = i32((_e23.texel_mode.z + 0.5f));
    let _e30 = mode;
    if (_e30 == 1i) {
        {
            let _e33 = v_uv_1;
            let _e34 = textureSample(hdr_tex_tex, hdr_tex_smp, _e33);
            gloss = clamp(_e34.w, 0f, 1f);
            let _e40 = gloss;
            if (_e40 < 0.18f) {
                {
                    out_ssr = vec4(0f);
                    return;
                }
            }
            let _e45 = v_uv_1;
            let _e46 = sample_linear_depth(_e45);
            d_c_2 = _e46;
            let _e48 = d_c_2;
            if (_e48 > 800f) {
                {
                    out_ssr = vec4(0f);
                    return;
                }
            }
            let _e53 = v_uv_1;
            let _e54 = textureSample(ssr_in_tex, ssr_in_smp, _e53);
            center = _e54;
            let _e57 = gloss;
            rough = clamp((1f - _e57), 0.04f, 0.85f);
            let _e63 = pc;
            let _e68 = rough;
            step_uv = (_e63.texel_mode.xy * mix(0.75f, 2.25f, _e68));
            let _e88 = center;
            acc = (_e88 * 2f);
            let _e94 = d_c_2;
            z_tol = max((_e94 * 0.045f), 0.35f);
            loop {
                let _e102 = i;
                if !((_e102 < 4i)) {
                    break;
                }
                {
                    let _e109 = v_uv_1;
                    let _e110 = i;
                    let _e112 = offs[_e110];
                    let _e113 = step_uv;
                    suv = clamp((_e109 + (_e112 * _e113)), vec2(0.001f), vec2(0.999f));
                    let _e122 = suv;
                    let _e123 = sample_linear_depth(_e122);
                    sd = _e123;
                    let _e125 = suv;
                    let _e126 = textureSample(hdr_tex_tex, hdr_tex_smp, _e125);
                    sg = clamp(_e126.w, 0f, 1f);
                    let _e132 = sd;
                    let _e133 = d_c_2;
                    let _e137 = z_tol;
                    wz = exp((-(abs((_e132 - _e133))) / _e137));
                    let _e141 = sg;
                    let _e142 = gloss;
                    wg = exp((-(abs((_e141 - _e142))) * 6f));
                    let _e150 = wz;
                    let _e151 = wg;
                    w = (_e150 * _e151);
                    let _e154 = suv;
                    let _e155 = textureSample(ssr_in_tex, ssr_in_smp, _e154);
                    s_val = _e155;
                    let _e157 = acc;
                    let _e158 = s_val;
                    let _e159 = w;
                    acc = (_e157 + (_e158 * _e159));
                    let _e162 = wsum;
                    let _e163 = w;
                    wsum = (_e162 + _e163);
                }
                continuing {
                    let _e106 = i;
                    i = (_e106 + 1i);
                }
            }
            let _e165 = acc;
            let _e166 = wsum;
            out_ssr = (_e165 / vec4(max(_e166, 0.0001f)));
            return;
        }
    }
    let _e171 = v_uv_1;
    let _e172 = textureSample(hdr_tex_tex, hdr_tex_smp, _e171);
    hdr_c = _e172;
    let _e174 = hdr_c;
    gloss_1 = clamp(_e174.w, 0f, 1f);
    let _e180 = gloss_1;
    if (_e180 < 0.18f) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e185 = v_uv_1;
    let _e186 = textureSample(depth_tex_tex, depth_tex_smp, _e185);
    z_c = _e186.x;
    let _e189 = z_c;
    let _e190 = is_sky_z(_e189);
    if _e190 {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e193 = z_c;
    let _e194 = linear_depth_from_z(_e193);
    d_c_3 = _e194;
    let _e196 = d_c_3;
    if (_e196 > 550f) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e201 = v_uv_1;
    let _e202 = d_c_3;
    let _e203 = view_pos_from_depth(_e201, _e202);
    P_2 = _e203;
    let _e205 = P_2;
    V = normalize(-(_e205));
    let _e209 = v_uv_1;
    let _e210 = P_2;
    let _e211 = d_c_3;
    let _e212 = reconstruct_view_normal(_e209, _e210, _e211);
    N_1 = _e212;
    let _e216 = gloss_1;
    let _e220 = N_1;
    let _e226 = d_c_3;
    let _e232 = d_c_3;
    water_mask = (((smoothstep(0.6f, 0.78f, _e216) * smoothstep(0.72f, 0.9f, _e220.y)) * smoothstep(3.5f, 8f, _e226)) * (1f - smoothstep(220f, 420f, _e232)));
    let _e237 = water_mask;
    if (_e237 > 0.005f) {
        {
            let _e240 = pc;
            wt = (_e240.hiz_params.w * 1.1f);
            let _e246 = pc;
            let _e249 = P_2;
            let _e251 = pc;
            let _e255 = pc;
            let _e258 = P_2;
            let _e260 = pc;
            wp = vec2<f32>((dot(_e246.world_x.xyz, _e249) + _e251.world_x.w), (dot(_e255.world_z.xyz, _e258) + _e260.world_z.w));
            let _e266 = wp;
            let _e271 = wt;
            w1_ = sin((dot(_e266, vec2<f32>(1.45f, 0.85f)) + (_e271 * 2f)));
            let _e277 = wp;
            let _e283 = wt;
            w2_ = cos((dot(_e277, vec2<f32>(-0.95f, 1.75f)) - (_e283 * 3f)));
            let _e289 = wp;
            let _e295 = wt;
            w3_ = sin((dot(_e289, vec2<f32>(2.65f, -2.1f)) + (_e295 * 4f)));
            let _e301 = w1_;
            let _e304 = w3_;
            let _e308 = w2_;
            let _e311 = w3_;
            let _e317 = water_mask;
            ripple = (vec2<f32>(((_e301 * 0.52f) + (_e304 * 0.24f)), ((_e308 * 0.52f) - (_e311 * 0.24f))) * (0.016f * _e317));
            let _e321 = N_1;
            let _e322 = ripple;
            let _e325 = ripple;
            N_1 = normalize((_e321 + vec3<f32>(_e322.x, 0f, _e325.y)));
            let _e330 = N_1;
            let _e331 = P_2;
            if (dot(_e330, _e331) > 0f) {
                let _e335 = N_1;
                N_1 = -(_e335);
            }
        }
    }
    let _e337 = N_1;
    let _e338 = V;
    nv = clamp(dot(_e337, _e338), 0f, 1f);
    let _e345 = gloss_1;
    rough_1 = clamp((1f - _e345), 0.04f, 0.85f);
    let _e353 = pc;
    if (_e353.ssr_params.w > 0.0001f) {
        {
            let _e359 = gl_FragCoord_1;
            let _e361 = ign(_e359.xy);
            let _e362 = pc;
            r1_ = fract((_e361 + (_e362.ssr_params.w * 0.618034f)));
            let _e369 = gl_FragCoord_1;
            let _e375 = ign((_e369.xy + vec2<f32>(17f, 31f)));
            let _e376 = pc;
            r2_ = fract((_e375 + (_e376.ssr_params.w * 0.38196602f)));
        }
    } else {
        {
            let _e383 = gl_FragCoord_1;
            bp = (vec2<i32>(_e383.xy) & vec2(1i));
            let _e390 = bp;
            let _e394 = bp;
            r1_ = ((f32(((_e390.x * 2i) + _e394.y)) + 0.5f) * 0.25f);
            let _e402 = bp;
            let _e404 = bp;
            let _e409 = bp;
            r2_ = ((f32((((_e402.x ^ _e404.y) * 2i) + _e409.x)) + 0.5f) * 0.25f);
        }
    }
    let _e417 = N_1;
    if (abs(_e417.y) < 0.95f) {
        local_6 = vec3<f32>(0f, 1f, 0f);
    } else {
        local_6 = vec3<f32>(1f, 0f, 0f);
    }
    let _e431 = local_6;
    up_ref = _e431;
    let _e433 = up_ref;
    let _e434 = N_1;
    T = normalize(cross(_e433, _e434));
    let _e438 = N_1;
    let _e439 = T;
    B = cross(_e438, _e439);
    let _e442 = rough_1;
    let _e443 = rough_1;
    cone = ((_e442 * _e443) * 0.18f);
    let _e449 = r1_;
    phi = (6.2831855f * _e449);
    let _e452 = N_1;
    let _e453 = T;
    let _e454 = phi;
    let _e457 = B;
    let _e458 = phi;
    let _e462 = cone;
    let _e463 = r2_;
    N_jit = normalize((_e452 + (((_e453 * cos(_e454)) + (_e457 * sin(_e458))) * (_e462 * sqrt(_e463)))));
    let _e470 = V;
    let _e472 = N_jit;
    R = reflect(-(_e470), _e472);
    let _e479 = R;
    back_fade = (1f - smoothstep(-0.1f, 0.32f, _e479.z));
    let _e484 = back_fade;
    if (_e484 <= 0.005f) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e493 = gloss_1;
    max_dist = mix(28f, 160f, smoothstep(0.35f, 0.9f, _e493));
    let _e497 = pc;
    near_p_1 = max(_e497.proj_params.z, 0.05f);
    let _e503 = R;
    if (_e503.z > 0.0001f) {
        {
            let _e507 = near_p_1;
            let _e511 = P_2;
            let _e514 = R;
            safe_t = (((-(_e507) * 1.15f) - _e511.z) / _e514.z);
            let _e518 = max_dist;
            let _e519 = safe_t;
            max_dist = min(_e518, max(_e519, 0f));
        }
    }
    let _e523 = max_dist;
    if (_e523 < 0.25f) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e528 = pc;
    max_steps = clamp(i32((_e528.ssr_params.x + 0.5f)), 12i, 40i);
    let _e538 = pc;
    has_hiz = (_e538.ssr_params.z > 0.5f);
    let _e544 = pc;
    hiz_max_mip = max(_e544.hiz_params.z, 0f);
    let _e550 = has_hiz;
    if _e550 {
        let _e552 = hiz_max_mip;
        local_7 = min(2f, _e552);
    } else {
        local_7 = 0f;
    }
    let _e556 = local_7;
    mip = _e556;
    let _e558 = P_2;
    let _e559 = N_1;
    let _e561 = d_c_3;
    ray_orig = (_e558 + (_e559 * clamp((0.03f + (_e561 * 0.0025f)), 0.03f, 0.3f)));
    let _e572 = d_c_3;
    let _e581 = r1_;
    t = (clamp((0.1f + (_e572 * 0.008f)), 0.1f, 1.2f) * (0.35f + (0.65f * _e581)));
    let _e588 = max_dist;
    let _e589 = max_steps;
    base_step = (_e588 / f32(_e589));
    loop {
        let _e602 = i_1;
        let _e603 = max_steps;
        if !((_e602 < _e603)) {
            break;
        }
        {
            let _e609 = t;
            let _e610 = max_dist;
            if (_e609 > _e610) {
                break;
            }
            let _e612 = ray_orig;
            let _e613 = R;
            let _e614 = t;
            Q = (_e612 + (_e613 * _e614));
            let _e618 = Q;
            let _e620 = near_p_1;
            if (_e618.z >= -(_e620)) {
                break;
            }
            let _e623 = Q;
            let _e624 = project_view_to_uv(_e623);
            uv_6 = _e624;
            let _e626 = uv_6;
            let _e630 = uv_6;
            let _e635 = uv_6;
            let _e640 = uv_6;
            if ((((_e626.x <= 0.002f) || (_e630.x >= 0.998f)) || (_e635.y <= 0.002f)) || (_e640.y >= 0.998f)) {
                break;
            }
            let _e645 = Q;
            ray_d = -(_e645.z);
            let _e649 = base_step;
            let _e652 = i_1;
            let _e654 = max_steps;
            step_len = (_e649 * (0.45f + (1.35f * (f32(_e652) / f32(_e654)))));
            let _e661 = has_hiz;
            let _e662 = mip;
            if (_e661 && (_e662 > 0.5f)) {
                {
                    let _e666 = uv_6;
                    let _e667 = mip;
                    let _e668 = textureSampleLevel(hiz_tex_tex, hiz_tex_smp, _e666, _e667);
                    hz = _e668.y;
                    let _e671 = hz;
                    let _e672 = linear_depth_from_z(_e671);
                    hiz_d = _e672;
                    let _e674 = ray_d;
                    let _e675 = hiz_d;
                    if (_e674 < ((_e675 * 0.92f) - 0.15f)) {
                        {
                            let _e681 = t;
                            prev_t = _e681;
                            let _e682 = t;
                            let _e683 = step_len;
                            let _e686 = mip;
                            t = (_e682 + (_e683 * (1f + (0.45f * _e686))));
                            let _e691 = mip;
                            let _e694 = hiz_max_mip;
                            mip = min((_e691 + 1f), min(_e694, 4f));
                            continue;
                        }
                    }
                    let _e698 = mip;
                    mip = max((_e698 - 1.5f), 0f);
                }
            }
            let _e703 = uv_6;
            let _e704 = textureSample(depth_tex_tex, depth_tex_smp, _e703);
            sz = _e704.x;
            let _e707 = sz;
            let _e708 = is_sky_z(_e707);
            if !(_e708) {
                {
                    let _e710 = sz;
                    let _e711 = linear_depth_from_z(_e710);
                    scene_d = _e711;
                    let _e713 = ray_d;
                    let _e714 = scene_d;
                    delta = (_e713 - _e714);
                    let _e718 = step_len;
                    let _e722 = ray_d;
                    thickness = clamp(((0.32f + (_e718 * 0.75f)) + (_e722 * 0.025f)), 0.32f, 6.5f);
                    let _e730 = delta;
                    let _e733 = delta;
                    let _e734 = thickness;
                    if ((_e730 > 0.02f) && (_e733 < _e734)) {
                        {
                            let _e737 = prev_t;
                            lo = _e737;
                            let _e739 = t;
                            hi = _e739;
                            b = 0i;
                            loop {
                                let _e743 = b;
                                if !((_e743 < 4i)) {
                                    break;
                                }
                                {
                                    let _e751 = lo;
                                    let _e752 = hi;
                                    mid = (0.5f * (_e751 + _e752));
                                    let _e756 = ray_orig;
                                    let _e757 = R;
                                    let _e758 = mid;
                                    Qm = (_e756 + (_e757 * _e758));
                                    let _e762 = Qm;
                                    let _e763 = project_view_to_uv(_e762);
                                    uvm = _e763;
                                    let _e765 = uvm;
                                    let _e766 = sample_linear_depth(_e765);
                                    sm_d = _e766;
                                    let _e768 = Qm;
                                    let _e771 = sm_d;
                                    if (-(_e768.z) > _e771) {
                                        let _e773 = mid;
                                        hi = _e773;
                                    } else {
                                        let _e774 = mid;
                                        lo = _e774;
                                    }
                                }
                                continuing {
                                    let _e747 = b;
                                    b = (_e747 + 1i);
                                }
                            }
                            let _e775 = ray_orig;
                            let _e776 = R;
                            let _e777 = hi;
                            Qf = (_e775 + (_e776 * _e777));
                            let _e781 = Qf;
                            let _e782 = project_view_to_uv(_e781);
                            hit_uv = _e782;
                            let _e783 = hit_uv;
                            let _e789 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e783, vec2(0.001f), vec2(0.999f)));
                            final_z = _e789.x;
                            let _e792 = final_z;
                            let _e793 = linear_depth_from_z(_e792);
                            final_d = _e793;
                            let _e795 = final_z;
                            let _e796 = is_sky_z(_e795);
                            let _e798 = Qf;
                            let _e801 = final_d;
                            let _e804 = thickness;
                            if (!(_e796) && (abs((-(_e798.z) - _e801)) < (_e804 * 1.15f))) {
                                {
                                    hit = true;
                                    let _e810 = hi;
                                    let _e811 = max_dist;
                                    hit_dist_frac = clamp((_e810 / _e811), 0f, 1f);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            let _e816 = t;
            prev_t = _e816;
            let _e817 = t;
            let _e818 = step_len;
            t = (_e817 + _e818);
        }
        continuing {
            let _e606 = i_1;
            i_1 = (_e606 + 1i);
        }
    }
    let _e820 = hit;
    if !(_e820) {
        {
            out_ssr = vec4(0f);
            return;
        }
    }
    let _e824 = hit_uv;
    let _e830 = textureSample(hdr_tex_tex, hdr_tex_smp, clamp(_e824, vec2(0.001f), vec2(0.999f)));
    refl_rgb = min(max(_e830.xyz, vec3(0f)), vec3(32f));
    let _e839 = hit_uv;
    let _e842 = hit_uv;
    edge = min(_e839, (vec2(1f) - _e842));
    let _e848 = edge;
    let _e850 = edge;
    edge_fade = smoothstep(0f, 0.08f, min(_e848.x, _e850.y));
    let _e858 = hit_dist_frac;
    dist_fade = (1f - smoothstep(0.7f, 1f, _e858));
    let _e865 = rough_1;
    rough_fade = (1f - smoothstep(0.14f, 0.82f, _e865));
    let _e870 = nv;
    omv = (1f - _e870);
    let _e873 = omv;
    let _e874 = omv;
    omv2_ = (_e873 * _e874);
    let _e879 = omv2_;
    let _e880 = omv2_;
    fresnel = clamp((0.06f + (0.94f * (_e879 * _e880))), 0.06f, 0.96f);
    let _e888 = fresnel;
    let _e889 = fresnel;
    let _e894 = gloss_1;
    angle_weight = mix(_e888, max(_e889, 0.55f), smoothstep(0.78f, 0.95f, _e894));
    let _e898 = edge_fade;
    let _e899 = dist_fade;
    let _e901 = back_fade;
    let _e903 = rough_fade;
    let _e905 = angle_weight;
    let _e907 = gloss_1;
    let _e909 = pc;
    conf = clamp(((((((_e898 * _e899) * _e901) * _e903) * _e905) * _e907) * _e909.texel_mode.w), 0f, 0.88f);
    let _e917 = refl_rgb;
    let _e918 = conf;
    out_ssr = vec4<f32>(_e917.x, _e917.y, _e917.z, _e918);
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
