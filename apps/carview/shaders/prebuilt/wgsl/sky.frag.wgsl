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
    var sc_h: f32;
    var horiz_fog: vec3<f32>;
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
            let _e168 = h_u;
            let _e169 = knee_eps;
            let _e171 = atmo_pow;
            let _e173 = knee_eps;
            let _e174 = atmo_pow;
            let _e178 = knee_eps;
            let _e180 = atmo_pow;
            let _e182 = knee_eps;
            let _e183 = atmo_pow;
            h_raw = ((pow((_e168 + _e169), _e171) - pow(_e173, _e174)) / max((pow((1f + _e178), _e180) - pow(_e182, _e183)), 0.0001f));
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
            {
                let _e316 = V;
                let _e317 = sky;
                let _e325 = sky;
                sc_h = pow(clamp(dot(_e316, normalize(_e317.sun_dir.xyz)), 0f, 1f), max(_e325.fog_scatter.w, 1f));
                let _e332 = sky;
                let _e335 = sky;
                let _e338 = sc_h;
                horiz_fog = mix(_e332.fog_color.xyz, _e335.fog_scatter.xyz, vec3(f32(_e338)));
                let _e347 = V;
                below_t = (1f - smoothstep(-0.08f, 0.04f, _e347.y));
                let _e352 = lin_rgb;
                let _e353 = horiz_fog;
                let _e354 = below_t;
                lin_rgb = mix(_e352, _e353, vec3((_e354 * 0.85f)));
            }
            let _e359 = lin_rgb;
            sky_lum_d = dot(_e359, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e367 = gl_FragCoord_1;
            let _e372 = textureSample(tex_dither_tex, tex_dither_smp, (_e367.xy / vec2(128f)));
            let _e377 = sky_lum_d;
            dither = ((_e372.x - 0.5f) * (0.0015f * _e377));
            let _e381 = lin_rgb;
            let _e382 = dither;
            lin_rgb = max((_e381 + vec3(_e382)), vec3(0f));
            let _e388 = lin_rgb;
            base_lin_rgb = _e388;
            let _e389 = mode;
            if (_e389 == 0i) {
                {
                    let _e392 = sky;
                    sky_sat = clamp(_e392.close_back_dense_col.w, 0f, 2f);
                    let _e399 = lin_rgb;
                    sky_luma = dot(_e399, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
                    let _e406 = sky_luma;
                    let _e408 = lin_rgb;
                    let _e409 = sky_sat;
                    lin_rgb = max(mix(vec3(_e406), _e408, vec3(_e409)), vec3(0f));
                    let _e415 = lin_rgb;
                    let _e416 = out_rgb(_e415);
                    out_color = vec4<f32>(_e416.x, _e416.y, _e416.z, 1f);
                    return;
                }
            }
        }
    }
    {
        let _e427 = sky;
        D = normalize(_e427.sun_obj_dir.xyz);
        let _e432 = sky;
        rad = max(_e432.sun_obj_dir.w, 0.005f);
        let _e438 = V;
        let _e439 = D;
        cos_ang = dot(_e438, _e439);
        let _e442 = cos_ang;
        let _e445 = sky;
        if ((_e442 > 0f) && (_e445.sun_obj_col.w > 0.001f)) {
            {
                let _e451 = D;
                if (abs(_e451.y) < 0.99f) {
                    local_2 = vec3<f32>(0f, 1f, 0f);
                } else {
                    local_2 = vec3<f32>(1f, 0f, 0f);
                }
                let _e465 = local_2;
                up_ref = _e465;
                let _e467 = up_ref;
                let _e468 = D;
                right_d = normalize(cross(_e467, _e468));
                let _e472 = D;
                let _e473 = right_d;
                up_d = cross(_e472, _e473);
                let _e476 = V;
                let _e477 = cos_ang;
                let _e482 = D;
                proj = ((_e476 / vec3(max(_e477, 0.0001f))) - _e482);
                let _e485 = proj;
                let _e486 = right_d;
                let _e488 = proj;
                let _e489 = up_d;
                let _e493 = rad;
                duv = ((vec2<f32>(dot(_e485, _e486), -(dot(_e488, _e489))) / vec2((_e493 * 2f))) + vec2(0.5f));
                let _e502 = duv;
                let _e506 = duv;
                let _e511 = duv;
                let _e516 = duv;
                if ((((_e502.x >= 0f) && (_e506.x <= 1f)) && (_e511.y >= 0f)) && (_e516.y <= 1f)) {
                    {
                        let _e521 = duv;
                        let _e522 = textureSample(tex_disc_tex, tex_disc_smp, _e521);
                        tex = _e522;
                        let _e524 = tex;
                        let _e532 = sky;
                        disc_rgb = (pow(max(_e524.xyz, vec3(0f)), vec3(2.2f)) * _e532.sun_obj_col.xyz);
                        let _e537 = tex;
                        let _e539 = sky;
                        let _e546 = V;
                        disc_a = clamp(((_e537.w * _e539.sun_obj_col.w) * smoothstep(-0.02f, 0.04f, _e546.y)), 0f, 1f);
                        let _e554 = disc_rgb;
                        let _e555 = disc_a;
                        let _e557 = acc_premul;
                        let _e559 = disc_a;
                        acc_premul = ((_e554 * _e555) + (_e557 * (1f - _e559)));
                        let _e563 = disc_a;
                        let _e564 = acc_a;
                        let _e566 = disc_a;
                        acc_a = (_e563 + (_e564 * (1f - _e566)));
                    }
                }
            }
        }
        let _e570 = sky;
        let _e575 = V;
        if ((_e570.fog_sky.z > 0.5f) && (_e575.y > -0.01f)) {
            {
                let _e581 = V;
                let _e583 = V;
                plane_uv = ((_e581.xz / vec2((max(_e583.y, 0f) + 0.14f))) * 0.22f);
                let _e597 = V;
                horizon_t = smoothstep(-0.01f, 0.24f, _e597.y);
                let _e601 = sky;
                far_exp = clamp((_e601.far_thin.w * 0.03f), 0.35f, 3f);
                let _e615 = sky;
                let _e620 = sky;
                let _e625 = sky;
                if ((_e615.far_params.w > 0.001f) && ((_e620.far_back_dense.w > 0.001f) || (_e625.far_back_thin.w > 0.001f))) {
                    {
                        let _e632 = plane_uv;
                        let _e635 = sky;
                        uv_b_diff = ((_e632 * 5f) + (_e635.far_scroll.zw * 0.4f));
                        let _e642 = plane_uv;
                        let _e645 = sky;
                        let _e649 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e642 * 1.01f) + _e645.far_scroll.zw));
                        mb1_ = _e649.x;
                        let _e652 = plane_uv;
                        let _e655 = sky;
                        let _e659 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e652 * 3.2f) + _e655.far_scroll.zw));
                        mb2_ = _e659.x;
                        let _e662 = uv_b_diff;
                        let _e663 = textureSample(tex_far_back_tex, tex_far_back_smp, _e662);
                        let _e666 = mb1_;
                        let _e667 = mb2_;
                        raw_b = (_e663.x * (0.5f * (_e666 + _e667)));
                        let _e672 = raw_b;
                        let _e674 = sky;
                        dens_b = clamp(((_e672 - (1f - _e674.far_params.w)) * 1.8f), 0f, 1f);
                        let _e685 = dens_b;
                        if (_e685 > 0.001f) {
                            let _e688 = dens_b;
                            let _e689 = far_exp;
                            let _e691 = sky;
                            let _e694 = sky;
                            let _e697 = horizon_t;
                            let _e700 = horizon_t;
                            local_3 = (((pow(_e688, _e689) * mix(_e691.far_back_thin.w, _e694.far_back_dense.w, _e697)) * _e700) * 0.55f);
                        } else {
                            local_3 = 0f;
                        }
                        let _e706 = local_3;
                        alpha_b = _e706;
                        let _e707 = sky;
                        let _e710 = sky;
                        let _e714 = sky;
                        let _e717 = dens_b;
                        col_b = mix((_e707.far_back_thin.xyz * _e710.far_dense.w), _e714.far_back_dense.xyz, vec3(_e717));
                    }
                }
                let _e725 = sky;
                let _e730 = sky;
                let _e735 = sky;
                if ((_e725.far_params.z > 0.001f) && ((_e730.far_params.x > 0.001f) || (_e735.far_params.y > 0.001f))) {
                    {
                        let _e742 = plane_uv;
                        let _e745 = sky;
                        uv_f_diff = ((_e742 * 5f) + (_e745.far_scroll.xy * 0.4f));
                        let _e752 = plane_uv;
                        let _e755 = sky;
                        let _e759 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e752 * 1.01f) + _e755.far_scroll.xy));
                        mf1_ = _e759.x;
                        let _e762 = plane_uv;
                        let _e765 = sky;
                        let _e769 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e762 * 3.2f) + _e765.far_scroll.xy));
                        mf2_ = _e769.x;
                        let _e772 = uv_f_diff;
                        let _e773 = textureSample(tex_far_front_tex, tex_far_front_smp, _e772);
                        let _e776 = mf1_;
                        let _e777 = mf2_;
                        raw_f = (_e773.x * (0.5f * (_e776 + _e777)));
                        let _e782 = raw_f;
                        let _e784 = sky;
                        dens_f = clamp(((_e782 - (1f - _e784.far_params.z)) * 1.8f), 0f, 1f);
                        let _e795 = dens_f;
                        if (_e795 > 0.001f) {
                            let _e798 = dens_f;
                            let _e799 = far_exp;
                            let _e801 = sky;
                            let _e804 = sky;
                            let _e807 = horizon_t;
                            let _e810 = horizon_t;
                            local_4 = (((pow(_e798, _e799) * mix(_e801.far_params.y, _e804.far_params.x, _e807)) * _e810) * 0.65f);
                        } else {
                            local_4 = 0f;
                        }
                        let _e816 = local_4;
                        alpha_f = _e816;
                        let _e817 = sky;
                        let _e820 = sky;
                        let _e824 = sky;
                        let _e827 = dens_f;
                        col_f = mix((_e817.far_thin.xyz * _e820.far_dense.w), _e824.far_dense.xyz, vec3(_e827));
                    }
                }
                let _e830 = alpha_f;
                let _e831 = alpha_b;
                let _e833 = alpha_f;
                far_a = clamp((_e830 + (_e831 * (1f - _e833))), 0f, 1f);
                let _e841 = col_f;
                let _e842 = alpha_f;
                let _e844 = col_b;
                let _e845 = alpha_b;
                let _e848 = alpha_f;
                far_premul = ((_e841 * _e842) + ((_e844 * _e845) * (1f - _e848)));
                let _e853 = far_a;
                if (_e853 > 0.001f) {
                    {
                        let _e856 = far_premul;
                        let _e857 = acc_premul;
                        let _e859 = far_a;
                        acc_premul = (_e856 + (_e857 * (1f - _e859)));
                        let _e863 = far_a;
                        let _e864 = acc_a;
                        let _e866 = far_a;
                        acc_a = (_e863 + (_e864 * (1f - _e866)));
                    }
                }
                let _e870 = sky;
                let _e875 = sky;
                if ((_e870.close_layers.x > 0.001f) || (_e875.close_layers.y > 0.001f)) {
                    {
                        let _e882 = V;
                        let _e884 = V;
                        az = (1f - ((atan2(_e882.z, _e884.x) / kTwoPi) + 0.5f));
                        let _e893 = V;
                        elev_v = clamp((1f - (asin(clamp(_e893.y, 0f, 1f)) / 1.5707964f)), 0.002f, 0.996f);
                        let _e908 = az;
                        let _e909 = dpdx(_e908);
                        let _e915 = elev_v;
                        let _e916 = dpdx(_e915);
                        cuv_dx = vec2<f32>((fract((_e909 + 0.5f)) - 0.5f), _e916);
                        let _e919 = az;
                        let _e920 = dpdy(_e919);
                        let _e926 = elev_v;
                        let _e927 = dpdy(_e926);
                        cuv_dy = vec2<f32>((fract((_e920 + 0.5f)) - 0.5f), _e927);
                        let _e930 = az;
                        let _e931 = sky;
                        let _e936 = elev_v;
                        cuv_f = vec2<f32>(fract((_e930 + _e931.close_layers.z)), _e936);
                        let _e939 = az;
                        let _e940 = sky;
                        let _e945 = elev_v;
                        cuv_b = vec2<f32>(fract((_e939 + _e940.close_layers.w)), _e945);
                        let _e948 = sky;
                        if (_e948.close_layers.x > 0.001f) {
                            let _e953 = cuv_f;
                            let _e954 = cuv_dx;
                            let _e955 = cuv_dy;
                            let _e956 = textureSampleGrad(tex_close_ad_f_tex, tex_close_ad_f_smp, _e953, _e954, _e955);
                            local_5 = _e956.xy;
                        } else {
                            local_5 = vec2(0f);
                        }
                        let _e961 = local_5;
                        ad_f = _e961;
                        let _e963 = sky;
                        if (_e963.close_layers.y > 0.001f) {
                            let _e968 = cuv_b;
                            let _e969 = cuv_dx;
                            let _e970 = cuv_dy;
                            let _e971 = textureSampleGrad(tex_close_ad_b_tex, tex_close_ad_b_smp, _e968, _e969, _e970);
                            local_6 = _e971.xy;
                        } else {
                            local_6 = vec2(0f);
                        }
                        let _e976 = local_6;
                        ad_b = _e976;
                        let _e978 = ad_f;
                        let _e982 = sky;
                        has_f = ((_e978.x > 0.03f) && (_e982.close_layers.x > 0.001f));
                        let _e989 = ad_b;
                        let _e993 = sky;
                        has_b = ((_e989.x > 0.03f) && (_e993.close_layers.y > 0.001f));
                        let _e1000 = has_f;
                        let _e1001 = has_b;
                        if (_e1000 || _e1001) {
                            {
                                let _e1003 = V;
                                let _e1004 = D;
                                sun_dot = clamp(dot(_e1003, _e1004), 0f, 1f);
                                let _e1010 = V;
                                let _e1011 = D;
                                sun_wrap = clamp(((dot(_e1010, _e1011) * 0.5f) + 0.5f), 0f, 1f);
                                let _e1021 = sun_dot;
                                let _e1022 = sky;
                                back_phase = pow(_e1021, max(_e1022.close_back_col.w, 0.5f));
                                let _e1031 = sun_wrap;
                                let _e1032 = sky;
                                top_phase = mix(0.42f, 1f, pow(_e1031, max((_e1032.close_top_col.w * 0.5f), 0.5f)));
                                let _e1042 = sky;
                                top_mask_pow = max(_e1042.close_masks.x, 0.25f);
                                let _e1048 = sky;
                                bot_mask_pow = max(_e1048.close_masks.y, 0.25f);
                                let _e1054 = sky;
                                alpha_curve = clamp((_e1054.close_intens.w * 0.1f), 0.45f, 2.2f);
                                let _e1066 = V;
                                let _e1069 = sky;
                                let _e1072 = sky;
                                let _e1075 = V;
                                h_fade = (smoothstep(-0.005f, 0.16f, _e1066.y) * mix(_e1069.close_masks.w, _e1072.close_masks.z, clamp((_e1075.y * 2.5f), 0f, 1f)));
                                let _e1090 = has_f;
                                if _e1090 {
                                    {
                                        let _e1091 = cuv_f;
                                        let _e1092 = cuv_dx;
                                        let _e1093 = cuv_dy;
                                        let _e1094 = textureSampleGrad(tex_close_am_f_tex, tex_close_am_f_smp, _e1091, _e1092, _e1093);
                                        am_f = _e1094.x;
                                        let _e1097 = cuv_f;
                                        let _e1098 = cuv_dx;
                                        let _e1099 = cuv_dy;
                                        let _e1100 = textureSampleGrad(tex_close_tb_f_tex, tex_close_tb_f_smp, _e1097, _e1098, _e1099);
                                        tb_f = _e1100.xy;
                                        let _e1103 = sky;
                                        let _e1106 = sky;
                                        let _e1110 = sky;
                                        let _e1113 = sky;
                                        let _e1117 = am_f;
                                        base_f = mix((_e1103.close_dense_col.xyz * _e1106.close_dense_col.w), (_e1110.close_thin_col.xyz * _e1113.close_thin_col.w), vec3(_e1117));
                                        let _e1121 = sky;
                                        let _e1124 = sky;
                                        let _e1128 = back_phase;
                                        let _e1131 = ad_f;
                                        back_f = (((_e1121.close_back_col.xyz * _e1124.close_intens.x) * _e1128) * (1f - _e1131.y));
                                        let _e1136 = sky;
                                        let _e1139 = sky;
                                        let _e1143 = top_phase;
                                        let _e1145 = tb_f;
                                        let _e1147 = top_mask_pow;
                                        top_f = (((_e1136.close_top_col.xyz * _e1139.close_intens.y) * _e1143) * pow(_e1145.x, _e1147));
                                        let _e1151 = sky;
                                        let _e1154 = sky;
                                        let _e1160 = sun_wrap;
                                        let _e1161 = sky;
                                        let _e1171 = tb_f;
                                        let _e1173 = bot_mask_pow;
                                        bot_f = (((_e1151.close_bot_col.xyz * _e1154.close_intens.z) * mix(0.36f, 1f, pow(_e1160, max((_e1161.close_bot_col.w * 0.5f), 0.5f)))) * pow(_e1171.y, _e1173));
                                        let _e1177 = base_f;
                                        let _e1178 = back_f;
                                        let _e1180 = top_f;
                                        let _e1182 = bot_f;
                                        lit_f = (((_e1177 + _e1178) + _e1180) + _e1182);
                                        let _e1186 = ad_f;
                                        let _e1189 = alpha_curve;
                                        let _e1191 = sky;
                                        ca_f = (pow(smoothstep(0.03f, 0.96f, _e1186.x), _e1189) * _e1191.close_layers.x);
                                    }
                                }
                                let _e1195 = ca_f;
                                let _e1196 = h_fade;
                                ca_f_h = clamp((_e1195 * _e1196), 0f, 1f);
                                let _e1207 = has_b;
                                let _e1208 = ca_f_h;
                                if (_e1207 && (_e1208 < 0.985f)) {
                                    {
                                        let _e1212 = cuv_b;
                                        let _e1213 = cuv_dx;
                                        let _e1214 = cuv_dy;
                                        let _e1215 = textureSampleGrad(tex_close_am_b_tex, tex_close_am_b_smp, _e1212, _e1213, _e1214);
                                        am_b = _e1215.x;
                                        let _e1218 = cuv_b;
                                        let _e1219 = cuv_dx;
                                        let _e1220 = cuv_dy;
                                        let _e1221 = textureSampleGrad(tex_close_tb_b_tex, tex_close_tb_b_smp, _e1218, _e1219, _e1220);
                                        tb_b = _e1221.xy;
                                        let _e1224 = sky;
                                        let _e1227 = sky;
                                        let _e1231 = sky;
                                        let _e1234 = sky;
                                        let _e1238 = am_b;
                                        base_b = mix((_e1224.close_back_dense_col.xyz * _e1227.close_dense_col.w), (_e1231.close_back_thin_col.xyz * _e1234.close_thin_col.w), vec3(_e1238));
                                        let _e1242 = sky;
                                        let _e1245 = sky;
                                        let _e1249 = back_phase;
                                        let _e1252 = ad_b;
                                        back_b = (((_e1242.close_back_col.xyz * _e1245.close_intens.x) * _e1249) * (1f - _e1252.y));
                                        let _e1257 = sky;
                                        let _e1260 = sky;
                                        let _e1264 = top_phase;
                                        let _e1266 = tb_b;
                                        let _e1268 = top_mask_pow;
                                        top_b = (((_e1257.close_top_col.xyz * _e1260.close_intens.y) * _e1264) * pow(_e1266.x, _e1268));
                                        let _e1272 = sky;
                                        let _e1275 = sky;
                                        let _e1281 = sun_wrap;
                                        let _e1282 = sky;
                                        let _e1292 = tb_b;
                                        let _e1294 = bot_mask_pow;
                                        bot_b = (((_e1272.close_back_bot_col.xyz * _e1275.close_back_thin_col.w) * mix(0.36f, 1f, pow(_e1281, max((_e1282.close_back_bot_col.w * 0.5f), 0.5f)))) * pow(_e1292.y, _e1294));
                                        let _e1298 = base_b;
                                        let _e1299 = back_b;
                                        let _e1301 = top_b;
                                        let _e1303 = bot_b;
                                        lit_b = (((_e1298 + _e1299) + _e1301) + _e1303);
                                        let _e1307 = ad_b;
                                        let _e1310 = alpha_curve;
                                        let _e1312 = sky;
                                        ca_b = (pow(smoothstep(0.03f, 0.96f, _e1307.x), _e1310) * _e1312.close_layers.y);
                                    }
                                }
                                let _e1316 = ca_b;
                                let _e1317 = h_fade;
                                ca_b_h = clamp((_e1316 * _e1317), 0f, 1f);
                                let _e1323 = ca_f_h;
                                let _e1324 = ca_b_h;
                                let _e1326 = ca_f_h;
                                close_a = clamp((_e1323 + (_e1324 * (1f - _e1326))), 0f, 1f);
                                let _e1334 = lit_f;
                                let _e1335 = ca_f_h;
                                let _e1337 = lit_b;
                                let _e1338 = ca_b_h;
                                let _e1341 = ca_f_h;
                                close_premul = ((_e1334 * _e1335) + ((_e1337 * _e1338) * (1f - _e1341)));
                                let _e1346 = close_a;
                                if (_e1346 > 0.001f) {
                                    {
                                        let _e1349 = close_premul;
                                        let _e1350 = acc_premul;
                                        let _e1352 = close_a;
                                        acc_premul = (_e1349 + (_e1350 * (1f - _e1352)));
                                        let _e1356 = close_a;
                                        let _e1357 = acc_a;
                                        let _e1359 = close_a;
                                        acc_a = (_e1356 + (_e1357 * (1f - _e1359)));
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        let _e1363 = sky;
        f_start = min(_e1363.fog_color.w, -0.06f);
        let _e1370 = sky;
        let _e1373 = f_start;
        f_end = max(_e1370.fog_sky.x, max((_e1373 + 0.16f), 0.14f));
        let _e1380 = V;
        let _e1382 = f_start;
        let _e1384 = f_end;
        let _e1385 = f_start;
        ft = clamp(((_e1380.y - _e1382) / (_e1384 - _e1385)), 0f, 1f);
        let _e1393 = ft;
        let _e1394 = ft;
        let _e1398 = ft;
        let _e1403 = sky;
        fog_a = clamp(((1f - ((_e1393 * _e1394) * (3f - (2f * _e1398)))) * clamp(_e1403.fog_sky.y, 0f, 1f)), 0f, 1f);
        let _e1414 = V;
        let _e1415 = sky;
        let _e1423 = sky;
        scatter = pow(clamp(dot(_e1414, normalize(_e1415.sun_dir.xyz)), 0f, 1f), max(_e1423.fog_scatter.w, 1f));
        let _e1430 = sky;
        let _e1433 = sky;
        let _e1436 = scatter;
        fog_rgb = mix(_e1430.fog_color.xyz, _e1433.fog_scatter.xyz, vec3(f32(_e1436)));
        let _e1441 = fog_a;
        if (_e1441 > 0.001f) {
            {
                let _e1444 = fog_rgb;
                let _e1445 = fog_a;
                let _e1447 = acc_premul;
                let _e1449 = fog_a;
                acc_premul = ((_e1444 * _e1445) + (_e1447 * (1f - _e1449)));
                let _e1453 = fog_a;
                let _e1454 = acc_a;
                let _e1456 = fog_a;
                acc_a = (_e1453 + (_e1454 * (1f - _e1456)));
            }
        }
    }
    let _e1460 = sky;
    sky_sat_1 = clamp(_e1460.close_back_dense_col.w, 0f, 2f);
    let _e1467 = mode;
    if (_e1467 == 2i) {
        {
            let _e1470 = acc_premul;
            let _e1471 = base_lin_rgb;
            let _e1473 = acc_a;
            combined = (_e1470 + (_e1471 * (1f - _e1473)));
            let _e1478 = combined;
            c_luma = dot(_e1478, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1485 = c_luma;
            let _e1487 = combined;
            let _e1488 = sky_sat_1;
            combined = max(mix(vec3(_e1485), _e1487, vec3(_e1488)), vec3(0f));
            let _e1494 = combined;
            let _e1495 = out_rgb(_e1494);
            out_color = vec4<f32>(_e1495.x, _e1495.y, _e1495.z, 1f);
            return;
        }
    }
    let _e1501 = acc_a;
    if (_e1501 > 0.0001f) {
        let _e1504 = acc_premul;
        let _e1505 = acc_a;
        local_7 = (_e1504 / vec3(_e1505));
    } else {
        local_7 = vec3(0f);
    }
    let _e1511 = local_7;
    straight_rgb = _e1511;
    let _e1513 = straight_rgb;
    acc_luma = dot(_e1513, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e1520 = acc_luma;
    let _e1522 = straight_rgb;
    let _e1523 = sky_sat_1;
    straight_rgb = max(mix(vec3(_e1520), _e1522, vec3(_e1523)), vec3(0f));
    let _e1529 = straight_rgb;
    let _e1530 = out_rgb(_e1529);
    enc = _e1530;
    let _e1532 = enc;
    let _e1533 = acc_a;
    let _e1534 = (_e1532 * _e1533);
    let _e1535 = acc_a;
    out_color = vec4<f32>(_e1534.x, _e1534.y, _e1534.z, _e1535);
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
