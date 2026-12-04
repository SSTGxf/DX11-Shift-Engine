diagnostic(off, derivative_uniformity);

struct SkyUniforms {
    cam_fwd: vec4<f32>,
    cam_right: vec4<f32>,
    cam_up: vec4<f32>,
    sun_dir: vec4<f32>,
    sun_obj_dir: vec4<f32>,
    haze_dir: vec4<f32>,
    atmo_top: vec4<f32>,
    atmo_bottom: vec4<f32>,
    atmo_haze: vec4<f32>,
    atmo_haze_p: vec4<f32>,
    sun_obj_col: vec4<f32>,
    far_dense: vec4<f32>,
    far_thin: vec4<f32>,
    far_params: vec4<f32>,
    far_back_dense: vec4<f32>,
    far_back_thin: vec4<f32>,
    far_scroll: vec4<f32>,
    close_top_col: vec4<f32>,
    close_bot_col: vec4<f32>,
    close_back_col: vec4<f32>,
    close_dense_col: vec4<f32>,
    close_thin_col: vec4<f32>,
    close_intens: vec4<f32>,
    close_masks: vec4<f32>,
    close_layers: vec4<f32>,
    close_back_dense_col: vec4<f32>,
    close_back_thin_col: vec4<f32>,
    close_back_bot_col: vec4<f32>,
    fog_color: vec4<f32>,
    fog_scatter: vec4<f32>,
    fog_sky: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

const kPi: f32 = 3.1415927f;
const kTwoPi: f32 = 6.2831855f;

@id(0) override kLinearOut: bool = false;

@group(0) @binding(0) 
var<uniform> sky: SkyUniforms;
@group(0) @binding(1) 
var tex_disc_tex: texture_2d<f32>;
@group(0) @binding(17) 
var tex_disc_smp: sampler;
@group(0) @binding(2) 
var tex_dither_tex: texture_2d<f32>;
@group(0) @binding(18) 
var tex_dither_smp: sampler;
@group(0) @binding(3) 
var tex_far_front_tex: texture_2d<f32>;
@group(0) @binding(19) 
var tex_far_front_smp: sampler;
@group(0) @binding(4) 
var tex_far_back_tex: texture_2d<f32>;
@group(0) @binding(20) 
var tex_far_back_smp: sampler;
@group(0) @binding(5) 
var tex_far_mask_tex: texture_2d<f32>;
@group(0) @binding(21) 
var tex_far_mask_smp: sampler;
@group(0) @binding(6) 
var tex_close_ad_f_tex: texture_2d<f32>;
@group(0) @binding(22) 
var tex_close_ad_f_smp: sampler;
@group(0) @binding(7) 
var tex_close_ad_b_tex: texture_2d<f32>;
@group(0) @binding(23) 
var tex_close_ad_b_smp: sampler;
@group(0) @binding(8) 
var tex_close_am_f_tex: texture_2d<f32>;
@group(0) @binding(24) 
var tex_close_am_f_smp: sampler;
@group(0) @binding(9) 
var tex_close_am_b_tex: texture_2d<f32>;
@group(0) @binding(25) 
var tex_close_am_b_smp: sampler;
@group(0) @binding(10) 
var tex_close_tb_f_tex: texture_2d<f32>;
@group(0) @binding(26) 
var tex_close_tb_f_smp: sampler;
@group(0) @binding(11) 
var tex_close_tb_b_tex: texture_2d<f32>;
@group(0) @binding(27) 
var tex_close_tb_b_smp: sampler;
var<private> v_ndc_1: vec2<f32>;
var<private> v_uv_1: vec2<f32>;
var<private> out_color: vec4<f32>;
var<private> gl_FragCoord_1: vec4<f32>;

fn wgsl_isnan(v: f32) -> bool {
    var v_1: f32;

    v_1 = v;
    let _e2 = v_1;
    return ((bitcast<u32>(_e2) & 2147483647u) > 2139095040u);
}

fn wgsl_isinf(v_2: f32) -> bool {
    var v_3: f32;

    v_3 = v_2;
    let _e2 = v_3;
    return ((bitcast<u32>(_e2) & 2147483647u) == 2139095040u);
}

fn wgsl_isnan_1(v_4: vec3<f32>) -> vec3<bool> {
    var v_5: vec3<f32>;

    v_5 = v_4;
    let _e2 = v_5;
    let _e4 = wgsl_isnan(_e2.x);
    let _e5 = v_5;
    let _e7 = wgsl_isnan(_e5.y);
    let _e8 = v_5;
    let _e10 = wgsl_isnan(_e8.z);
    return vec3<bool>(_e4, _e7, _e10);
}

fn wgsl_isinf_1(v_6: vec3<f32>) -> vec3<bool> {
    var v_7: vec3<f32>;

    v_7 = v_6;
    let _e2 = v_7;
    let _e4 = wgsl_isinf(_e2.x);
    let _e5 = v_7;
    let _e7 = wgsl_isinf(_e5.y);
    let _e8 = v_7;
    let _e10 = wgsl_isinf(_e8.z);
    return vec3<bool>(_e4, _e7, _e10);
}

fn encode_srgb(c: vec3<f32>) -> vec3<f32> {
    var c_1: vec3<f32>;

    c_1 = c;
    let _e93 = c_1;
    c_1 = clamp(_e93, vec3(0f), vec3(1f));
    let _e99 = c_1;
    let _e103 = c_1;
    let _e115 = c_1;
    return mix((_e99 * 12.92f), ((1.055f * pow(_e103, vec3(0.41666666f))) - vec3(0.055f)), step(vec3(0.0031308f), _e115));
}

fn out_rgb(c_2: vec3<f32>) -> vec3<f32> {
    var c_3: vec3<f32>;
    var local: vec3<f32>;

    c_3 = c_2;
    let _e93 = c_3;
    let _e96 = c_3;
    let _e97 = wgsl_isnan_1(_e96);
    c_3 = select(_e93, vec3(0f), _e97);
    let _e99 = c_3;
    let _e102 = c_3;
    let _e103 = wgsl_isinf_1(_e102);
    c_3 = select(_e99, vec3(0f), _e103);
    let _e105 = c_3;
    c_3 = clamp(_e105, vec3(0f), vec3(64f));
    if kLinearOut {
        let _e111 = c_3;
        local = _e111;
    } else {
        let _e112 = c_3;
        let _e113 = encode_srgb(_e112);
        local = _e113;
    }
    let _e115 = local;
    return _e115;
}

fn main_1() {
    var V: vec3<f32>;
    var mode: i32;
    var base_lin_rgb: vec3<f32> = vec3(0f);
    var lo: f32;
    var hi: f32;
    var atmo_pow: f32;
    var h_u: f32;
    var knee_eps: f32 = 0.035f;
    var pow_knee: f32;
    var h_raw: f32;
    var h_t: f32;
    var base_rgb: vec3<f32>;
    var S: vec3<f32>;
    var horiz_s: vec3<f32>;
    var hl: f32;
    var local_1: vec3<f32>;
    var T: vec3<f32>;
    var haze_dot: f32;
    var haze_t: f32;
    var lin_rgb: vec3<f32>;
    var below_t: f32;
    var sky_lum_d: f32;
    var dither: f32;
    var sky_sat: f32;
    var sky_luma: f32;
    var acc_premul: vec3<f32> = vec3(0f);
    var acc_a: f32 = 0f;
    var D: vec3<f32>;
    var rad: f32;
    var cos_ang: f32;
    var local_2: vec3<f32>;
    var up_ref: vec3<f32>;
    var right_d: vec3<f32>;
    var up_d: vec3<f32>;
    var proj: vec3<f32>;
    var duv: vec2<f32>;
    var tex: vec4<f32>;
    var disc_rgb: vec3<f32>;
    var disc_a: f32;
    var plane_uv: vec2<f32>;
    var horizon_t: f32;
    var far_exp: f32;
    var alpha_b: f32 = 0f;
    var col_b: vec3<f32> = vec3(0f);
    var uv_b_diff: vec2<f32>;
    var mb1_: f32;
    var mb2_: f32;
    var raw_b: f32;
    var dens_b: f32;
    var local_3: f32;
    var alpha_f: f32 = 0f;
    var col_f: vec3<f32> = vec3(0f);
    var uv_f_diff: vec2<f32>;
    var mf1_: f32;
    var mf2_: f32;
    var raw_f: f32;
    var dens_f: f32;
    var local_4: f32;
    var far_a: f32;
    var far_premul: vec3<f32>;
    var az: f32;
    var elev_v: f32;
    var cuv_dx: vec2<f32>;
    var cuv_dy: vec2<f32>;
    var cuv_f: vec2<f32>;
    var cuv_b: vec2<f32>;
    var local_5: vec2<f32>;
    var ad_f: vec2<f32>;
    var local_6: vec2<f32>;
    var ad_b: vec2<f32>;
    var has_f: bool;
    var has_b: bool;
    var sun_dot: f32;
    var sun_wrap: f32;
    var back_phase: f32;
    var top_phase: f32;
    var top_mask_pow: f32;
    var bot_mask_pow: f32;
    var alpha_curve: f32;
    var h_fade: f32;
    var lit_f: vec3<f32> = vec3(0f);
    var ca_f: f32 = 0f;
    var am_f: f32;
    var tb_f: vec2<f32>;
    var base_f: vec3<f32>;
    var back_f: vec3<f32>;
    var top_f: vec3<f32>;
    var bot_f: vec3<f32>;
    var ca_f_h: f32;
    var lit_b: vec3<f32> = vec3(0f);
    var ca_b: f32 = 0f;
    var am_b: f32;
    var tb_b: vec2<f32>;
    var base_b: vec3<f32>;
    var back_b: vec3<f32>;
    var top_b: vec3<f32>;
    var bot_b: vec3<f32>;
    var ca_b_h: f32;
    var close_a: f32;
    var close_premul: vec3<f32>;
    var f_start: f32;
    var f_end: f32;
    var ft: f32;
    var skirt_a: f32;
    var below_h: f32;
    var fog_a: f32;
    var scatter: f32;
    var fog_rgb: vec3<f32>;
    var sky_sat_1: f32;
    var combined: vec3<f32>;
    var c_luma: f32;
    var local_7: vec3<f32>;
    var straight_rgb: vec3<f32>;
    var acc_luma: f32;
    var enc: vec3<f32>;

    let _e91 = sky;
    let _e94 = v_ndc_1;
    let _e96 = sky;
    let _e101 = v_ndc_1;
    let _e103 = sky;
    V = normalize(((_e91.cam_fwd.xyz + (_e94.x * _e96.cam_right.xyz)) - (_e101.y * _e103.cam_up.xyz)));
    let _e110 = sky;
    mode = i32((_e110.cam_fwd.w + 0.5f));
    let _e120 = mode;
    let _e123 = mode;
    if ((_e120 == 0i) || (_e123 == 2i)) {
        {
            let _e127 = sky;
            lo = clamp(_e127.atmo_bottom.w, 0f, 0.85f);
            let _e134 = sky;
            let _e137 = lo;
            hi = max(_e134.atmo_haze.w, (_e137 + 0.08f));
            let _e142 = sky;
            atmo_pow = max(_e142.atmo_top.w, 0.04f);
            let _e148 = V;
            let _e150 = lo;
            let _e154 = hi;
            let _e155 = lo;
            h_u = clamp(((_e148.y - (_e150 * 0.25f)) / max((_e154 - (_e155 * 0.25f)), 0.08f)), 0f, 1f);
            let _e168 = knee_eps;
            let _e169 = atmo_pow;
            pow_knee = pow(_e168, _e169);
            let _e172 = h_u;
            let _e173 = knee_eps;
            let _e175 = atmo_pow;
            let _e177 = pow_knee;
            let _e180 = knee_eps;
            let _e182 = atmo_pow;
            let _e184 = pow_knee;
            h_raw = ((pow((_e172 + _e173), _e175) - _e177) / max((pow((1f + _e180), _e182) - _e184), 0.0001f));
            let _e190 = h_raw;
            let _e196 = lo;
            let _e201 = V;
            h_t = (clamp(_e190, 0f, 1f) * smoothstep(-0.02f, max((_e196 + 0.08f), 0.12f), _e201.y));
            let _e206 = sky;
            let _e209 = sky;
            let _e212 = h_t;
            base_rgb = mix(_e206.atmo_bottom.xyz, _e209.atmo_top.xyz, vec3(f32(_e212)));
            let _e217 = sky;
            S = normalize(_e217.haze_dir.xyz);
            let _e222 = S;
            let _e225 = S;
            horiz_s = vec3<f32>(_e222.x, 0f, _e225.z);
            let _e229 = horiz_s;
            hl = length(_e229);
            let _e232 = hl;
            if (_e232 > 0.0001f) {
                let _e235 = horiz_s;
                let _e238 = hl;
                let _e241 = horiz_s;
                let _e243 = hl;
                local_1 = vec3<f32>((-(_e235.z) / _e238), 0f, (_e241.x / _e243));
            } else {
                local_1 = vec3<f32>(1f, 0f, 0f);
            }
            let _e251 = local_1;
            T = _e251;
            let _e253 = V;
            let _e254 = S;
            let _e260 = sky;
            let _e265 = V;
            let _e266 = T;
            haze_dot = (clamp(dot(_e253, _e254), 0f, 1f) * clamp((1f + ((_e260.atmo_haze_p.z - 1f) * abs(dot(_e265, _e266)))), 0.15f, 4f));
            let _e276 = sky;
            let _e279 = haze_dot;
            let _e282 = sky;
            let _e292 = sky;
            haze_t = (clamp((_e276.atmo_haze_p.y * pow(max(_e279, 0f), max(_e282.atmo_haze_p.x, 0.5f))), 0f, 1f) * _e292.atmo_haze_p.w);
            let _e297 = base_rgb;
            let _e298 = sky;
            let _e301 = haze_t;
            let _e310 = sky;
            lin_rgb = (clamp(mix(_e297, _e298.atmo_haze.xyz, vec3(f32(_e301))), vec3(0f), vec3(1f)) * f32(_e310.sun_dir.w));
            let _e316 = V;
            if (_e316.y < 0f) {
                {
                    let _e324 = V;
                    below_t = (1f - smoothstep(-0.055f, 0f, _e324.y));
                    let _e329 = lin_rgb;
                    let _e330 = sky;
                    let _e333 = below_t;
                    lin_rgb = mix(_e329, _e330.fog_color.xyz, vec3(_e333));
                }
            }
            let _e336 = lin_rgb;
            sky_lum_d = dot(_e336, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e344 = gl_FragCoord_1;
            let _e349 = textureSample(tex_dither_tex, tex_dither_smp, (_e344.xy / vec2(128f)));
            let _e354 = sky_lum_d;
            dither = ((_e349.x - 0.5f) * (0.0015f * _e354));
            let _e358 = lin_rgb;
            let _e359 = dither;
            lin_rgb = max((_e358 + vec3(_e359)), vec3(0f));
            let _e365 = lin_rgb;
            base_lin_rgb = _e365;
            let _e366 = mode;
            if (_e366 == 0i) {
                {
                    let _e369 = sky;
                    sky_sat = clamp(_e369.close_back_dense_col.w, 0f, 2f);
                    let _e376 = lin_rgb;
                    sky_luma = dot(_e376, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
                    let _e383 = sky_luma;
                    let _e385 = lin_rgb;
                    let _e386 = sky_sat;
                    lin_rgb = max(mix(vec3(_e383), _e385, vec3(_e386)), vec3(0f));
                    let _e392 = lin_rgb;
                    let _e393 = out_rgb(_e392);
                    out_color = vec4<f32>(_e393.x, _e393.y, _e393.z, 1f);
                    return;
                }
            }
        }
    }
    {
        let _e404 = sky;
        D = normalize(_e404.sun_obj_dir.xyz);
        let _e409 = sky;
        rad = max(_e409.sun_obj_dir.w, 0.005f);
        let _e415 = V;
        let _e416 = D;
        cos_ang = dot(_e415, _e416);
        let _e419 = cos_ang;
        let _e422 = sky;
        if ((_e419 > 0f) && (_e422.sun_obj_col.w > 0.001f)) {
            {
                let _e428 = D;
                if (abs(_e428.y) < 0.99f) {
                    local_2 = vec3<f32>(0f, 1f, 0f);
                } else {
                    local_2 = vec3<f32>(1f, 0f, 0f);
                }
                let _e442 = local_2;
                up_ref = _e442;
                let _e444 = up_ref;
                let _e445 = D;
                right_d = normalize(cross(_e444, _e445));
                let _e449 = D;
                let _e450 = right_d;
                up_d = cross(_e449, _e450);
                let _e453 = V;
                let _e454 = cos_ang;
                let _e459 = D;
                proj = ((_e453 / vec3(max(_e454, 0.0001f))) - _e459);
                let _e462 = proj;
                let _e463 = right_d;
                let _e465 = proj;
                let _e466 = up_d;
                let _e470 = rad;
                duv = ((vec2<f32>(dot(_e462, _e463), -(dot(_e465, _e466))) / vec2((_e470 * 2f))) + vec2(0.5f));
                let _e479 = duv;
                let _e483 = duv;
                let _e488 = duv;
                let _e493 = duv;
                if ((((_e479.x >= 0f) && (_e483.x <= 1f)) && (_e488.y >= 0f)) && (_e493.y <= 1f)) {
                    {
                        let _e498 = duv;
                        let _e499 = textureSample(tex_disc_tex, tex_disc_smp, _e498);
                        tex = _e499;
                        let _e501 = tex;
                        let _e509 = sky;
                        disc_rgb = (pow(max(_e501.xyz, vec3(0f)), vec3(2.2f)) * _e509.sun_obj_col.xyz);
                        let _e514 = tex;
                        let _e516 = sky;
                        let _e523 = V;
                        disc_a = clamp(((_e514.w * _e516.sun_obj_col.w) * smoothstep(-0.02f, 0.04f, _e523.y)), 0f, 1f);
                        let _e531 = disc_rgb;
                        let _e532 = disc_a;
                        let _e534 = acc_premul;
                        let _e536 = disc_a;
                        acc_premul = ((_e531 * _e532) + (_e534 * (1f - _e536)));
                        let _e540 = disc_a;
                        let _e541 = acc_a;
                        let _e543 = disc_a;
                        acc_a = (_e540 + (_e541 * (1f - _e543)));
                    }
                }
            }
        }
        let _e547 = sky;
        let _e552 = V;
        if ((_e547.fog_sky.z > 0.5f) && (_e552.y > -0.01f)) {
            {
                let _e558 = V;
                let _e560 = V;
                plane_uv = ((_e558.xz / vec2((max(_e560.y, 0f) + 0.14f))) * 0.22f);
                let _e574 = V;
                horizon_t = smoothstep(-0.01f, 0.24f, _e574.y);
                let _e578 = sky;
                far_exp = clamp((_e578.far_thin.w * 0.03f), 0.35f, 3f);
                let _e592 = sky;
                let _e597 = sky;
                let _e602 = sky;
                if ((_e592.far_params.w > 0.001f) && ((_e597.far_back_dense.w > 0.001f) || (_e602.far_back_thin.w > 0.001f))) {
                    {
                        let _e609 = plane_uv;
                        let _e612 = sky;
                        uv_b_diff = ((_e609 * 5f) + (_e612.far_scroll.zw * 0.4f));
                        let _e619 = plane_uv;
                        let _e622 = sky;
                        let _e626 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e619 * 1.01f) + _e622.far_scroll.zw));
                        mb1_ = _e626.x;
                        let _e629 = plane_uv;
                        let _e632 = sky;
                        let _e636 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e629 * 3.2f) + _e632.far_scroll.zw));
                        mb2_ = _e636.x;
                        let _e639 = uv_b_diff;
                        let _e640 = textureSample(tex_far_back_tex, tex_far_back_smp, _e639);
                        let _e643 = mb1_;
                        let _e644 = mb2_;
                        raw_b = (_e640.x * (0.5f * (_e643 + _e644)));
                        let _e649 = raw_b;
                        let _e651 = sky;
                        dens_b = clamp(((_e649 - (1f - _e651.far_params.w)) * 1.8f), 0f, 1f);
                        let _e662 = dens_b;
                        if (_e662 > 0.001f) {
                            let _e665 = dens_b;
                            let _e666 = far_exp;
                            let _e668 = sky;
                            let _e671 = sky;
                            let _e674 = horizon_t;
                            let _e677 = horizon_t;
                            local_3 = (((pow(_e665, _e666) * mix(_e668.far_back_thin.w, _e671.far_back_dense.w, _e674)) * _e677) * 0.55f);
                        } else {
                            local_3 = 0f;
                        }
                        let _e683 = local_3;
                        alpha_b = _e683;
                        let _e684 = sky;
                        let _e687 = sky;
                        let _e691 = sky;
                        let _e694 = dens_b;
                        col_b = mix((_e684.far_back_thin.xyz * _e687.far_dense.w), _e691.far_back_dense.xyz, vec3(_e694));
                    }
                }
                let _e702 = sky;
                let _e707 = sky;
                let _e712 = sky;
                if ((_e702.far_params.z > 0.001f) && ((_e707.far_params.x > 0.001f) || (_e712.far_params.y > 0.001f))) {
                    {
                        let _e719 = plane_uv;
                        let _e722 = sky;
                        uv_f_diff = ((_e719 * 5f) + (_e722.far_scroll.xy * 0.4f));
                        let _e729 = plane_uv;
                        let _e732 = sky;
                        let _e736 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e729 * 1.01f) + _e732.far_scroll.xy));
                        mf1_ = _e736.x;
                        let _e739 = plane_uv;
                        let _e742 = sky;
                        let _e746 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e739 * 3.2f) + _e742.far_scroll.xy));
                        mf2_ = _e746.x;
                        let _e749 = uv_f_diff;
                        let _e750 = textureSample(tex_far_front_tex, tex_far_front_smp, _e749);
                        let _e753 = mf1_;
                        let _e754 = mf2_;
                        raw_f = (_e750.x * (0.5f * (_e753 + _e754)));
                        let _e759 = raw_f;
                        let _e761 = sky;
                        dens_f = clamp(((_e759 - (1f - _e761.far_params.z)) * 1.8f), 0f, 1f);
                        let _e772 = dens_f;
                        if (_e772 > 0.001f) {
                            let _e775 = dens_f;
                            let _e776 = far_exp;
                            let _e778 = sky;
                            let _e781 = sky;
                            let _e784 = horizon_t;
                            let _e787 = horizon_t;
                            local_4 = (((pow(_e775, _e776) * mix(_e778.far_params.y, _e781.far_params.x, _e784)) * _e787) * 0.65f);
                        } else {
                            local_4 = 0f;
                        }
                        let _e793 = local_4;
                        alpha_f = _e793;
                        let _e794 = sky;
                        let _e797 = sky;
                        let _e801 = sky;
                        let _e804 = dens_f;
                        col_f = mix((_e794.far_thin.xyz * _e797.far_dense.w), _e801.far_dense.xyz, vec3(_e804));
                    }
                }
                let _e807 = alpha_f;
                let _e808 = alpha_b;
                let _e810 = alpha_f;
                far_a = clamp((_e807 + (_e808 * (1f - _e810))), 0f, 1f);
                let _e818 = col_f;
                let _e819 = alpha_f;
                let _e821 = col_b;
                let _e822 = alpha_b;
                let _e825 = alpha_f;
                far_premul = ((_e818 * _e819) + ((_e821 * _e822) * (1f - _e825)));
                let _e830 = far_a;
                if (_e830 > 0.001f) {
                    {
                        let _e833 = far_premul;
                        let _e834 = acc_premul;
                        let _e836 = far_a;
                        acc_premul = (_e833 + (_e834 * (1f - _e836)));
                        let _e840 = far_a;
                        let _e841 = acc_a;
                        let _e843 = far_a;
                        acc_a = (_e840 + (_e841 * (1f - _e843)));
                    }
                }
                let _e847 = sky;
                let _e852 = sky;
                if ((_e847.close_layers.x > 0.001f) || (_e852.close_layers.y > 0.001f)) {
                    {
                        let _e859 = V;
                        let _e861 = V;
                        az = (1f - ((atan2(_e859.z, _e861.x) / kTwoPi) + 0.5f));
                        let _e870 = V;
                        elev_v = clamp((1f - (asin(clamp(_e870.y, 0f, 1f)) / 1.5707964f)), 0.002f, 0.996f);
                        let _e885 = az;
                        let _e886 = dpdx(_e885);
                        let _e892 = elev_v;
                        let _e893 = dpdx(_e892);
                        cuv_dx = vec2<f32>((fract((_e886 + 0.5f)) - 0.5f), _e893);
                        let _e896 = az;
                        let _e897 = dpdy(_e896);
                        let _e903 = elev_v;
                        let _e904 = dpdy(_e903);
                        cuv_dy = vec2<f32>((fract((_e897 + 0.5f)) - 0.5f), _e904);
                        let _e907 = az;
                        let _e908 = sky;
                        let _e913 = elev_v;
                        cuv_f = vec2<f32>(fract((_e907 + _e908.close_layers.z)), _e913);
                        let _e916 = az;
                        let _e917 = sky;
                        let _e922 = elev_v;
                        cuv_b = vec2<f32>(fract((_e916 + _e917.close_layers.w)), _e922);
                        let _e925 = sky;
                        if (_e925.close_layers.x > 0.001f) {
                            let _e930 = cuv_f;
                            let _e931 = cuv_dx;
                            let _e932 = cuv_dy;
                            let _e933 = textureSampleGrad(tex_close_ad_f_tex, tex_close_ad_f_smp, _e930, _e931, _e932);
                            local_5 = _e933.xy;
                        } else {
                            local_5 = vec2(0f);
                        }
                        let _e938 = local_5;
                        ad_f = _e938;
                        let _e940 = sky;
                        if (_e940.close_layers.y > 0.001f) {
                            let _e945 = cuv_b;
                            let _e946 = cuv_dx;
                            let _e947 = cuv_dy;
                            let _e948 = textureSampleGrad(tex_close_ad_b_tex, tex_close_ad_b_smp, _e945, _e946, _e947);
                            local_6 = _e948.xy;
                        } else {
                            local_6 = vec2(0f);
                        }
                        let _e953 = local_6;
                        ad_b = _e953;
                        let _e955 = ad_f;
                        let _e959 = sky;
                        has_f = ((_e955.x > 0.03f) && (_e959.close_layers.x > 0.001f));
                        let _e966 = ad_b;
                        let _e970 = sky;
                        has_b = ((_e966.x > 0.03f) && (_e970.close_layers.y > 0.001f));
                        let _e977 = has_f;
                        let _e978 = has_b;
                        if (_e977 || _e978) {
                            {
                                let _e980 = V;
                                let _e981 = D;
                                sun_dot = clamp(dot(_e980, _e981), 0f, 1f);
                                let _e987 = V;
                                let _e988 = D;
                                sun_wrap = clamp(((dot(_e987, _e988) * 0.5f) + 0.5f), 0f, 1f);
                                let _e998 = sun_dot;
                                let _e999 = sky;
                                back_phase = pow(_e998, max(_e999.close_back_col.w, 0.5f));
                                let _e1008 = sun_wrap;
                                let _e1009 = sky;
                                top_phase = mix(0.32f, 1f, pow(_e1008, max((_e1009.close_top_col.w * 0.5f), 0.5f)));
                                let _e1019 = sky;
                                top_mask_pow = max(_e1019.close_masks.x, 0.25f);
                                let _e1025 = sky;
                                bot_mask_pow = max(_e1025.close_masks.y, 0.25f);
                                let _e1031 = sky;
                                alpha_curve = clamp((_e1031.close_intens.w * 0.1f), 0.45f, 2.2f);
                                let _e1043 = V;
                                let _e1046 = sky;
                                let _e1049 = sky;
                                let _e1052 = V;
                                h_fade = (smoothstep(-0.005f, 0.16f, _e1043.y) * mix(_e1046.close_masks.w, _e1049.close_masks.z, clamp((_e1052.y * 2.5f), 0f, 1f)));
                                let _e1067 = has_f;
                                if _e1067 {
                                    {
                                        let _e1068 = cuv_f;
                                        let _e1069 = cuv_dx;
                                        let _e1070 = cuv_dy;
                                        let _e1071 = textureSampleGrad(tex_close_am_f_tex, tex_close_am_f_smp, _e1068, _e1069, _e1070);
                                        am_f = _e1071.x;
                                        let _e1074 = cuv_f;
                                        let _e1075 = cuv_dx;
                                        let _e1076 = cuv_dy;
                                        let _e1077 = textureSampleGrad(tex_close_tb_f_tex, tex_close_tb_f_smp, _e1074, _e1075, _e1076);
                                        tb_f = _e1077.xy;
                                        let _e1080 = sky;
                                        let _e1083 = sky;
                                        let _e1087 = sky;
                                        let _e1090 = sky;
                                        let _e1094 = am_f;
                                        base_f = mix((_e1080.close_dense_col.xyz * _e1083.close_dense_col.w), (_e1087.close_thin_col.xyz * _e1090.close_thin_col.w), vec3(_e1094));
                                        let _e1098 = sky;
                                        let _e1101 = sky;
                                        let _e1105 = back_phase;
                                        let _e1108 = ad_f;
                                        back_f = (((_e1098.close_back_col.xyz * _e1101.close_intens.x) * _e1105) * (1f - _e1108.y));
                                        let _e1113 = sky;
                                        let _e1116 = sky;
                                        let _e1120 = top_phase;
                                        let _e1122 = tb_f;
                                        let _e1124 = top_mask_pow;
                                        top_f = (((_e1113.close_top_col.xyz * _e1116.close_intens.y) * _e1120) * pow(_e1122.x, _e1124));
                                        let _e1128 = sky;
                                        let _e1131 = sky;
                                        let _e1137 = sun_wrap;
                                        let _e1138 = sky;
                                        let _e1148 = tb_f;
                                        let _e1150 = bot_mask_pow;
                                        bot_f = (((_e1128.close_bot_col.xyz * _e1131.close_intens.z) * mix(0.28f, 1f, pow(_e1137, max((_e1138.close_bot_col.w * 0.5f), 0.5f)))) * pow(_e1148.y, _e1150));
                                        let _e1154 = base_f;
                                        let _e1155 = back_f;
                                        let _e1157 = top_f;
                                        let _e1159 = bot_f;
                                        lit_f = (((_e1154 + _e1155) + _e1157) + _e1159);
                                        let _e1163 = ad_f;
                                        let _e1166 = alpha_curve;
                                        let _e1168 = sky;
                                        ca_f = (pow(smoothstep(0.03f, 0.96f, _e1163.x), _e1166) * _e1168.close_layers.x);
                                    }
                                }
                                let _e1172 = ca_f;
                                let _e1173 = h_fade;
                                ca_f_h = clamp((_e1172 * _e1173), 0f, 1f);
                                let _e1184 = has_b;
                                let _e1185 = ca_f_h;
                                if (_e1184 && (_e1185 < 0.985f)) {
                                    {
                                        let _e1189 = cuv_b;
                                        let _e1190 = cuv_dx;
                                        let _e1191 = cuv_dy;
                                        let _e1192 = textureSampleGrad(tex_close_am_b_tex, tex_close_am_b_smp, _e1189, _e1190, _e1191);
                                        am_b = _e1192.x;
                                        let _e1195 = cuv_b;
                                        let _e1196 = cuv_dx;
                                        let _e1197 = cuv_dy;
                                        let _e1198 = textureSampleGrad(tex_close_tb_b_tex, tex_close_tb_b_smp, _e1195, _e1196, _e1197);
                                        tb_b = _e1198.xy;
                                        let _e1201 = sky;
                                        let _e1204 = sky;
                                        let _e1208 = sky;
                                        let _e1211 = sky;
                                        let _e1215 = am_b;
                                        base_b = mix((_e1201.close_back_dense_col.xyz * _e1204.close_dense_col.w), (_e1208.close_back_thin_col.xyz * _e1211.close_thin_col.w), vec3(_e1215));
                                        let _e1219 = sky;
                                        let _e1222 = sky;
                                        let _e1226 = back_phase;
                                        let _e1229 = ad_b;
                                        back_b = (((_e1219.close_back_col.xyz * _e1222.close_intens.x) * _e1226) * (1f - _e1229.y));
                                        let _e1234 = sky;
                                        let _e1237 = sky;
                                        let _e1241 = top_phase;
                                        let _e1243 = tb_b;
                                        let _e1245 = top_mask_pow;
                                        top_b = (((_e1234.close_top_col.xyz * _e1237.close_intens.y) * _e1241) * pow(_e1243.x, _e1245));
                                        let _e1249 = sky;
                                        let _e1252 = sky;
                                        let _e1258 = sun_wrap;
                                        let _e1259 = sky;
                                        let _e1269 = tb_b;
                                        let _e1271 = bot_mask_pow;
                                        bot_b = (((_e1249.close_back_bot_col.xyz * _e1252.close_back_thin_col.w) * mix(0.28f, 1f, pow(_e1258, max((_e1259.close_back_bot_col.w * 0.5f), 0.5f)))) * pow(_e1269.y, _e1271));
                                        let _e1275 = base_b;
                                        let _e1276 = back_b;
                                        let _e1278 = top_b;
                                        let _e1280 = bot_b;
                                        lit_b = (((_e1275 + _e1276) + _e1278) + _e1280);
                                        let _e1284 = ad_b;
                                        let _e1287 = alpha_curve;
                                        let _e1289 = sky;
                                        ca_b = (pow(smoothstep(0.03f, 0.96f, _e1284.x), _e1287) * _e1289.close_layers.y);
                                    }
                                }
                                let _e1293 = ca_b;
                                let _e1294 = h_fade;
                                ca_b_h = clamp((_e1293 * _e1294), 0f, 1f);
                                let _e1300 = ca_f_h;
                                let _e1301 = ca_b_h;
                                let _e1303 = ca_f_h;
                                close_a = clamp((_e1300 + (_e1301 * (1f - _e1303))), 0f, 1f);
                                let _e1311 = lit_f;
                                let _e1312 = ca_f_h;
                                let _e1314 = lit_b;
                                let _e1315 = ca_b_h;
                                let _e1318 = ca_f_h;
                                close_premul = ((_e1311 * _e1312) + ((_e1314 * _e1315) * (1f - _e1318)));
                                let _e1323 = close_a;
                                if (_e1323 > 0.001f) {
                                    {
                                        let _e1326 = close_premul;
                                        let _e1327 = acc_premul;
                                        let _e1329 = close_a;
                                        acc_premul = (_e1326 + (_e1327 * (1f - _e1329)));
                                        let _e1333 = close_a;
                                        let _e1334 = acc_a;
                                        let _e1336 = close_a;
                                        acc_a = (_e1333 + (_e1334 * (1f - _e1336)));
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        let _e1340 = sky;
        f_start = min(_e1340.fog_color.w, -0.01f);
        let _e1347 = sky;
        let _e1350 = f_start;
        f_end = max(_e1347.fog_sky.x, max((_e1350 + 0.12f), 0.14f));
        let _e1357 = V;
        let _e1359 = f_start;
        let _e1361 = f_end;
        let _e1362 = f_start;
        ft = clamp(((_e1357.y - _e1359) / (_e1361 - _e1362)), 0f, 1f);
        let _e1370 = ft;
        let _e1371 = ft;
        let _e1375 = ft;
        let _e1380 = sky;
        skirt_a = ((1f - ((_e1370 * _e1371) * (3f - (2f * _e1375)))) * clamp(_e1380.fog_sky.y, 0f, 1f));
        let _e1392 = V;
        let _e1396 = sky;
        below_h = ((1f - smoothstep(-0.02f, 0f, _e1392.y)) * clamp(_e1396.fog_sky.y, 0f, 1f));
        let _e1404 = skirt_a;
        let _e1405 = below_h;
        fog_a = clamp(max(_e1404, _e1405), 0f, 1f);
        let _e1411 = V;
        let _e1412 = sky;
        let _e1420 = sky;
        scatter = pow(clamp(dot(_e1411, normalize(_e1412.sun_dir.xyz)), 0f, 1f), max(_e1420.fog_scatter.w, 1f));
        let _e1427 = sky;
        let _e1430 = sky;
        let _e1433 = scatter;
        fog_rgb = mix(_e1427.fog_color.xyz, _e1430.fog_scatter.xyz, vec3(f32(_e1433)));
        let _e1438 = fog_a;
        if (_e1438 > 0.001f) {
            {
                let _e1441 = fog_rgb;
                let _e1442 = fog_a;
                let _e1444 = acc_premul;
                let _e1446 = fog_a;
                acc_premul = ((_e1441 * _e1442) + (_e1444 * (1f - _e1446)));
                let _e1450 = fog_a;
                let _e1451 = acc_a;
                let _e1453 = fog_a;
                acc_a = (_e1450 + (_e1451 * (1f - _e1453)));
            }
        }
    }
    let _e1457 = sky;
    sky_sat_1 = clamp(_e1457.close_back_dense_col.w, 0f, 2f);
    let _e1464 = mode;
    if (_e1464 == 2i) {
        {
            let _e1467 = acc_premul;
            let _e1468 = base_lin_rgb;
            let _e1470 = acc_a;
            combined = (_e1467 + (_e1468 * (1f - _e1470)));
            let _e1475 = combined;
            c_luma = dot(_e1475, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1482 = c_luma;
            let _e1484 = combined;
            let _e1485 = sky_sat_1;
            combined = max(mix(vec3(_e1482), _e1484, vec3(_e1485)), vec3(0f));
            let _e1491 = combined;
            let _e1492 = out_rgb(_e1491);
            out_color = vec4<f32>(_e1492.x, _e1492.y, _e1492.z, 1f);
            return;
        }
    }
    let _e1498 = acc_a;
    if (_e1498 > 0.0001f) {
        let _e1501 = acc_premul;
        let _e1502 = acc_a;
        local_7 = (_e1501 / vec3(_e1502));
    } else {
        local_7 = vec3(0f);
    }
    let _e1508 = local_7;
    straight_rgb = _e1508;
    let _e1510 = straight_rgb;
    acc_luma = dot(_e1510, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e1517 = acc_luma;
    let _e1519 = straight_rgb;
    let _e1520 = sky_sat_1;
    straight_rgb = max(mix(vec3(_e1517), _e1519, vec3(_e1520)), vec3(0f));
    let _e1526 = straight_rgb;
    let _e1527 = out_rgb(_e1526);
    enc = _e1527;
    let _e1529 = enc;
    let _e1530 = acc_a;
    let _e1531 = (_e1529 * _e1530);
    let _e1532 = acc_a;
    out_color = vec4<f32>(_e1531.x, _e1531.y, _e1531.z, _e1532);
    return;
}

@fragment 
fn main(@location(0) v_ndc: vec2<f32>, @location(1) v_uv: vec2<f32>, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_ndc_1 = v_ndc;
    v_uv_1 = v_uv;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e126 = out_color;
    return FragmentOutput(_e126);
}
