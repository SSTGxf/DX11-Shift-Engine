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
    var uv_b_diff: vec2<f32>;
    var mb1_: f32;
    var mb2_: f32;
    var raw_b: f32;
    var dens_b: f32;
    var far_exp: f32;
    var alpha_b: f32;
    var col_b: vec3<f32>;
    var uv_f_diff: vec2<f32>;
    var mf1_: f32;
    var mf2_: f32;
    var raw_f: f32;
    var dens_f: f32;
    var alpha_f: f32;
    var col_f: vec3<f32>;
    var far_a: f32;
    var far_premul: vec3<f32>;
    var az: f32;
    var elev_v: f32;
    var cuv_dx: vec2<f32>;
    var cuv_dy: vec2<f32>;
    var sun_dot: f32;
    var sun_wrap: f32;
    var back_phase: f32;
    var top_phase: f32;
    var top_mask_pow: f32;
    var bot_mask_pow: f32;
    var alpha_curve: f32;
    var cuv_f: vec2<f32>;
    var ad_f: vec2<f32>;
    var am_f: f32;
    var tb_f: vec2<f32>;
    var base_f: vec3<f32>;
    var back_f: vec3<f32>;
    var top_f: vec3<f32>;
    var bot_f: vec3<f32>;
    var lit_f: vec3<f32>;
    var ca_f: f32;
    var cuv_b: vec2<f32>;
    var ad_b: vec2<f32>;
    var am_b: f32;
    var tb_b: vec2<f32>;
    var base_b: vec3<f32>;
    var back_b: vec3<f32>;
    var top_b: vec3<f32>;
    var bot_b: vec3<f32>;
    var lit_b: vec3<f32>;
    var ca_b: f32;
    var h_fade: f32;
    var ca_f_h: f32;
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
    var local_3: vec3<f32>;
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
            hi = max(_e134.atmo_haze.w, (_e137 + 0.05f));
            let _e142 = sky;
            atmo_pow = max(_e142.atmo_top.w, 0.04f);
            let _e148 = V;
            let _e150 = lo;
            let _e152 = hi;
            let _e153 = lo;
            h_u = clamp(((_e148.y - _e150) / (_e152 - _e153)), 0f, 1f);
            let _e160 = h_u;
            let _e161 = atmo_pow;
            h_t = pow(_e160, _e161);
            let _e164 = sky;
            let _e167 = sky;
            let _e170 = h_t;
            base_rgb = mix(_e164.atmo_bottom.xyz, _e167.atmo_top.xyz, vec3(f32(_e170)));
            let _e175 = sky;
            S = normalize(_e175.haze_dir.xyz);
            let _e180 = S;
            let _e183 = S;
            horiz_s = vec3<f32>(_e180.x, 0f, _e183.z);
            let _e187 = horiz_s;
            hl = length(_e187);
            let _e190 = hl;
            if (_e190 > 0.0001f) {
                let _e193 = horiz_s;
                let _e196 = hl;
                let _e199 = horiz_s;
                let _e201 = hl;
                local_1 = vec3<f32>((-(_e193.z) / _e196), 0f, (_e199.x / _e201));
            } else {
                local_1 = vec3<f32>(1f, 0f, 0f);
            }
            let _e209 = local_1;
            T = _e209;
            let _e211 = V;
            let _e212 = S;
            let _e218 = sky;
            let _e223 = V;
            let _e224 = T;
            haze_dot = (clamp(dot(_e211, _e212), 0f, 1f) * clamp((1f + ((_e218.atmo_haze_p.z - 1f) * abs(dot(_e223, _e224)))), 0.15f, 4f));
            let _e234 = sky;
            let _e237 = haze_dot;
            let _e240 = sky;
            let _e250 = sky;
            haze_t = (clamp((_e234.atmo_haze_p.y * pow(max(_e237, 0f), max(_e240.atmo_haze_p.x, 0.5f))), 0f, 1f) * _e250.atmo_haze_p.w);
            let _e255 = base_rgb;
            let _e256 = sky;
            let _e259 = haze_t;
            let _e268 = sky;
            lin_rgb = (clamp(mix(_e255, _e256.atmo_haze.xyz, vec3(f32(_e259))), vec3(0f), vec3(1f)) * f32(_e268.sun_dir.w));
            let _e274 = V;
            if (_e274.y < 0f) {
                {
                    let _e282 = V;
                    below_t = (1f - smoothstep(-0.055f, 0f, _e282.y));
                    let _e287 = lin_rgb;
                    let _e288 = sky;
                    let _e291 = below_t;
                    lin_rgb = mix(_e287, _e288.fog_color.xyz, vec3(_e291));
                }
            }
            let _e294 = lin_rgb;
            sky_lum_d = dot(_e294, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e302 = gl_FragCoord_1;
            let _e307 = textureSample(tex_dither_tex, tex_dither_smp, (_e302.xy / vec2(128f)));
            let _e312 = sky_lum_d;
            dither = ((_e307.x - 0.5f) * (0.0015f * _e312));
            let _e316 = lin_rgb;
            let _e317 = dither;
            lin_rgb = max((_e316 + vec3(_e317)), vec3(0f));
            let _e323 = lin_rgb;
            base_lin_rgb = _e323;
            let _e324 = mode;
            if (_e324 == 0i) {
                {
                    let _e327 = sky;
                    sky_sat = clamp(_e327.close_back_dense_col.w, 0f, 2f);
                    let _e334 = lin_rgb;
                    sky_luma = dot(_e334, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
                    let _e341 = sky_luma;
                    let _e343 = lin_rgb;
                    let _e344 = sky_sat;
                    lin_rgb = max(mix(vec3(_e341), _e343, vec3(_e344)), vec3(0f));
                    let _e350 = lin_rgb;
                    let _e351 = out_rgb(_e350);
                    out_color = vec4<f32>(_e351.x, _e351.y, _e351.z, 1f);
                    return;
                }
            }
        }
    }
    {
        let _e362 = sky;
        D = normalize(_e362.sun_obj_dir.xyz);
        let _e367 = sky;
        rad = max(_e367.sun_obj_dir.w, 0.005f);
        let _e373 = V;
        let _e374 = D;
        cos_ang = dot(_e373, _e374);
        let _e377 = cos_ang;
        let _e380 = sky;
        if ((_e377 > 0f) && (_e380.sun_obj_col.w > 0.001f)) {
            {
                let _e386 = D;
                if (abs(_e386.y) < 0.99f) {
                    local_2 = vec3<f32>(0f, 1f, 0f);
                } else {
                    local_2 = vec3<f32>(1f, 0f, 0f);
                }
                let _e400 = local_2;
                up_ref = _e400;
                let _e402 = up_ref;
                let _e403 = D;
                right_d = normalize(cross(_e402, _e403));
                let _e407 = D;
                let _e408 = right_d;
                up_d = cross(_e407, _e408);
                let _e411 = V;
                let _e412 = cos_ang;
                let _e417 = D;
                proj = ((_e411 / vec3(max(_e412, 0.0001f))) - _e417);
                let _e420 = proj;
                let _e421 = right_d;
                let _e423 = proj;
                let _e424 = up_d;
                let _e428 = rad;
                duv = ((vec2<f32>(dot(_e420, _e421), -(dot(_e423, _e424))) / vec2((_e428 * 2f))) + vec2(0.5f));
                let _e437 = duv;
                let _e441 = duv;
                let _e446 = duv;
                let _e451 = duv;
                if ((((_e437.x >= 0f) && (_e441.x <= 1f)) && (_e446.y >= 0f)) && (_e451.y <= 1f)) {
                    {
                        let _e456 = duv;
                        let _e457 = textureSample(tex_disc_tex, tex_disc_smp, _e456);
                        tex = _e457;
                        let _e459 = tex;
                        let _e467 = sky;
                        disc_rgb = (pow(max(_e459.xyz, vec3(0f)), vec3(2.2f)) * _e467.sun_obj_col.xyz);
                        let _e472 = tex;
                        let _e474 = sky;
                        let _e481 = V;
                        disc_a = clamp(((_e472.w * _e474.sun_obj_col.w) * smoothstep(-0.02f, 0.04f, _e481.y)), 0f, 1f);
                        let _e489 = disc_rgb;
                        let _e490 = disc_a;
                        let _e492 = acc_premul;
                        let _e494 = disc_a;
                        acc_premul = ((_e489 * _e490) + (_e492 * (1f - _e494)));
                        let _e498 = disc_a;
                        let _e499 = acc_a;
                        let _e501 = disc_a;
                        acc_a = (_e498 + (_e499 * (1f - _e501)));
                    }
                }
            }
        }
        let _e505 = sky;
        let _e510 = V;
        if ((_e505.fog_sky.z > 0.5f) && (_e510.y > 0.005f)) {
            {
                let _e515 = V;
                let _e517 = V;
                plane_uv = ((_e515.xz / vec2((_e517.y + 0.14f))) * 0.22f);
                let _e528 = V;
                horizon_t = smoothstep(0.02f, 0.3f, _e528.y);
                let _e532 = plane_uv;
                let _e535 = sky;
                uv_b_diff = ((_e532 * 5f) + (_e535.far_scroll.zw * 0.4f));
                let _e542 = plane_uv;
                let _e545 = sky;
                let _e549 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e542 * 1.01f) + _e545.far_scroll.zw));
                mb1_ = _e549.x;
                let _e552 = plane_uv;
                let _e555 = sky;
                let _e559 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e552 * 3.2f) + _e555.far_scroll.zw));
                mb2_ = _e559.x;
                let _e562 = uv_b_diff;
                let _e563 = textureSample(tex_far_back_tex, tex_far_back_smp, _e562);
                let _e566 = mb1_;
                let _e567 = mb2_;
                raw_b = (_e563.x * (0.5f * (_e566 + _e567)));
                let _e572 = raw_b;
                let _e574 = sky;
                dens_b = clamp(((_e572 - (1f - _e574.far_params.w)) * 1.8f), 0f, 1f);
                let _e585 = sky;
                far_exp = clamp((_e585.far_thin.w * 0.03f), 0.35f, 3f);
                let _e594 = dens_b;
                let _e595 = far_exp;
                let _e597 = sky;
                let _e600 = sky;
                let _e603 = horizon_t;
                let _e606 = horizon_t;
                alpha_b = (((pow(_e594, _e595) * mix(_e597.far_back_thin.w, _e600.far_back_dense.w, _e603)) * _e606) * 0.55f);
                let _e611 = sky;
                let _e614 = sky;
                let _e618 = sky;
                let _e621 = dens_b;
                col_b = mix((_e611.far_back_thin.xyz * _e614.far_dense.w), _e618.far_back_dense.xyz, vec3(_e621));
                let _e625 = plane_uv;
                let _e628 = sky;
                uv_f_diff = ((_e625 * 5f) + (_e628.far_scroll.xy * 0.4f));
                let _e635 = plane_uv;
                let _e638 = sky;
                let _e642 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e635 * 1.01f) + _e638.far_scroll.xy));
                mf1_ = _e642.x;
                let _e645 = plane_uv;
                let _e648 = sky;
                let _e652 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e645 * 3.2f) + _e648.far_scroll.xy));
                mf2_ = _e652.x;
                let _e655 = uv_f_diff;
                let _e656 = textureSample(tex_far_front_tex, tex_far_front_smp, _e655);
                let _e659 = mf1_;
                let _e660 = mf2_;
                raw_f = (_e656.x * (0.5f * (_e659 + _e660)));
                let _e665 = raw_f;
                let _e667 = sky;
                dens_f = clamp(((_e665 - (1f - _e667.far_params.z)) * 1.8f), 0f, 1f);
                let _e678 = dens_f;
                let _e679 = far_exp;
                let _e681 = sky;
                let _e684 = sky;
                let _e687 = horizon_t;
                let _e690 = horizon_t;
                alpha_f = (((pow(_e678, _e679) * mix(_e681.far_params.y, _e684.far_params.x, _e687)) * _e690) * 0.65f);
                let _e695 = sky;
                let _e698 = sky;
                let _e702 = sky;
                let _e705 = dens_f;
                col_f = mix((_e695.far_thin.xyz * _e698.far_dense.w), _e702.far_dense.xyz, vec3(_e705));
                let _e709 = alpha_f;
                let _e710 = alpha_b;
                let _e712 = alpha_f;
                far_a = clamp((_e709 + (_e710 * (1f - _e712))), 0f, 1f);
                let _e720 = col_f;
                let _e721 = alpha_f;
                let _e723 = col_b;
                let _e724 = alpha_b;
                let _e727 = alpha_f;
                far_premul = ((_e720 * _e721) + ((_e723 * _e724) * (1f - _e727)));
                let _e732 = far_a;
                if (_e732 > 0.001f) {
                    {
                        let _e735 = far_premul;
                        let _e736 = acc_premul;
                        let _e738 = far_a;
                        acc_premul = (_e735 + (_e736 * (1f - _e738)));
                        let _e742 = far_a;
                        let _e743 = acc_a;
                        let _e745 = far_a;
                        acc_a = (_e742 + (_e743 * (1f - _e745)));
                    }
                }
                let _e750 = V;
                let _e752 = V;
                az = (1f - ((atan2(_e750.z, _e752.x) / kTwoPi) + 0.5f));
                let _e761 = V;
                elev_v = clamp((1f - (asin(clamp(_e761.y, 0f, 1f)) / 1.5707964f)), 0.002f, 0.998f);
                let _e776 = az;
                let _e777 = dpdx(_e776);
                let _e783 = elev_v;
                let _e784 = dpdx(_e783);
                cuv_dx = vec2<f32>((fract((_e777 + 0.5f)) - 0.5f), _e784);
                let _e787 = az;
                let _e788 = dpdy(_e787);
                let _e794 = elev_v;
                let _e795 = dpdy(_e794);
                cuv_dy = vec2<f32>((fract((_e788 + 0.5f)) - 0.5f), _e795);
                let _e798 = V;
                let _e799 = D;
                sun_dot = clamp(dot(_e798, _e799), 0f, 1f);
                let _e805 = V;
                let _e806 = D;
                sun_wrap = clamp(((dot(_e805, _e806) * 0.5f) + 0.5f), 0f, 1f);
                let _e816 = sun_dot;
                let _e817 = sky;
                back_phase = pow(_e816, max(_e817.close_back_col.w, 0.5f));
                let _e826 = sun_wrap;
                let _e827 = sky;
                top_phase = mix(0.32f, 1f, pow(_e826, max((_e827.close_top_col.w * 0.5f), 0.5f)));
                let _e837 = sky;
                top_mask_pow = max(_e837.close_masks.x, 0.25f);
                let _e843 = sky;
                bot_mask_pow = max(_e843.close_masks.y, 0.25f);
                let _e849 = sky;
                alpha_curve = clamp((_e849.close_intens.w * 0.1f), 0.45f, 2.2f);
                let _e858 = az;
                let _e859 = sky;
                let _e864 = elev_v;
                cuv_f = vec2<f32>(fract((_e858 + _e859.close_layers.z)), _e864);
                let _e867 = cuv_f;
                let _e868 = cuv_dx;
                let _e869 = cuv_dy;
                let _e870 = textureSampleGrad(tex_close_ad_f_tex, tex_close_ad_f_smp, _e867, _e868, _e869);
                ad_f = _e870.xy;
                let _e873 = cuv_f;
                let _e874 = cuv_dx;
                let _e875 = cuv_dy;
                let _e876 = textureSampleGrad(tex_close_am_f_tex, tex_close_am_f_smp, _e873, _e874, _e875);
                am_f = _e876.x;
                let _e879 = cuv_f;
                let _e880 = cuv_dx;
                let _e881 = cuv_dy;
                let _e882 = textureSampleGrad(tex_close_tb_f_tex, tex_close_tb_f_smp, _e879, _e880, _e881);
                tb_f = _e882.xy;
                let _e885 = sky;
                let _e888 = sky;
                let _e892 = sky;
                let _e895 = sky;
                let _e899 = am_f;
                base_f = mix((_e885.close_dense_col.xyz * _e888.close_dense_col.w), (_e892.close_thin_col.xyz * _e895.close_thin_col.w), vec3(_e899));
                let _e903 = sky;
                let _e906 = sky;
                let _e910 = back_phase;
                let _e913 = ad_f;
                back_f = (((_e903.close_back_col.xyz * _e906.close_intens.x) * _e910) * (1f - _e913.y));
                let _e918 = sky;
                let _e921 = sky;
                let _e925 = top_phase;
                let _e927 = tb_f;
                let _e929 = top_mask_pow;
                top_f = (((_e918.close_top_col.xyz * _e921.close_intens.y) * _e925) * pow(_e927.x, _e929));
                let _e933 = sky;
                let _e936 = sky;
                let _e942 = sun_wrap;
                let _e943 = sky;
                let _e953 = tb_f;
                let _e955 = bot_mask_pow;
                bot_f = (((_e933.close_bot_col.xyz * _e936.close_intens.z) * mix(0.28f, 1f, pow(_e942, max((_e943.close_bot_col.w * 0.5f), 0.5f)))) * pow(_e953.y, _e955));
                let _e959 = base_f;
                let _e960 = back_f;
                let _e962 = top_f;
                let _e964 = bot_f;
                lit_f = (((_e959 + _e960) + _e962) + _e964);
                let _e969 = ad_f;
                let _e972 = alpha_curve;
                let _e974 = sky;
                ca_f = (pow(smoothstep(0.03f, 0.96f, _e969.x), _e972) * _e974.close_layers.x);
                let _e979 = az;
                let _e980 = sky;
                let _e985 = elev_v;
                cuv_b = vec2<f32>(fract((_e979 + _e980.close_layers.w)), _e985);
                let _e988 = cuv_b;
                let _e989 = cuv_dx;
                let _e990 = cuv_dy;
                let _e991 = textureSampleGrad(tex_close_ad_b_tex, tex_close_ad_b_smp, _e988, _e989, _e990);
                ad_b = _e991.xy;
                let _e994 = cuv_b;
                let _e995 = cuv_dx;
                let _e996 = cuv_dy;
                let _e997 = textureSampleGrad(tex_close_am_b_tex, tex_close_am_b_smp, _e994, _e995, _e996);
                am_b = _e997.x;
                let _e1000 = cuv_b;
                let _e1001 = cuv_dx;
                let _e1002 = cuv_dy;
                let _e1003 = textureSampleGrad(tex_close_tb_b_tex, tex_close_tb_b_smp, _e1000, _e1001, _e1002);
                tb_b = _e1003.xy;
                let _e1006 = sky;
                let _e1009 = sky;
                let _e1013 = sky;
                let _e1016 = sky;
                let _e1020 = am_b;
                base_b = mix((_e1006.close_back_dense_col.xyz * _e1009.close_dense_col.w), (_e1013.close_back_thin_col.xyz * _e1016.close_thin_col.w), vec3(_e1020));
                let _e1024 = sky;
                let _e1027 = sky;
                let _e1031 = back_phase;
                let _e1034 = ad_b;
                back_b = (((_e1024.close_back_col.xyz * _e1027.close_intens.x) * _e1031) * (1f - _e1034.y));
                let _e1039 = sky;
                let _e1042 = sky;
                let _e1046 = top_phase;
                let _e1048 = tb_b;
                let _e1050 = top_mask_pow;
                top_b = (((_e1039.close_top_col.xyz * _e1042.close_intens.y) * _e1046) * pow(_e1048.x, _e1050));
                let _e1054 = sky;
                let _e1057 = sky;
                let _e1063 = sun_wrap;
                let _e1064 = sky;
                let _e1074 = tb_b;
                let _e1076 = bot_mask_pow;
                bot_b = (((_e1054.close_back_bot_col.xyz * _e1057.close_back_thin_col.w) * mix(0.28f, 1f, pow(_e1063, max((_e1064.close_back_bot_col.w * 0.5f), 0.5f)))) * pow(_e1074.y, _e1076));
                let _e1080 = base_b;
                let _e1081 = back_b;
                let _e1083 = top_b;
                let _e1085 = bot_b;
                lit_b = (((_e1080 + _e1081) + _e1083) + _e1085);
                let _e1090 = ad_b;
                let _e1093 = alpha_curve;
                let _e1095 = sky;
                ca_b = (pow(smoothstep(0.03f, 0.96f, _e1090.x), _e1093) * _e1095.close_layers.y);
                let _e1102 = V;
                let _e1105 = sky;
                let _e1108 = sky;
                let _e1111 = V;
                h_fade = (smoothstep(0.03f, 0.22f, _e1102.y) * mix(_e1105.close_masks.w, _e1108.close_masks.z, clamp((_e1111.y * 2.5f), 0f, 1f)));
                let _e1121 = ca_f;
                let _e1122 = h_fade;
                ca_f_h = clamp((_e1121 * _e1122), 0f, 1f);
                let _e1128 = ca_b;
                let _e1129 = h_fade;
                ca_b_h = clamp((_e1128 * _e1129), 0f, 1f);
                let _e1135 = ca_f_h;
                let _e1136 = ca_b_h;
                let _e1138 = ca_f_h;
                close_a = clamp((_e1135 + (_e1136 * (1f - _e1138))), 0f, 1f);
                let _e1146 = lit_f;
                let _e1147 = ca_f_h;
                let _e1149 = lit_b;
                let _e1150 = ca_b_h;
                let _e1153 = ca_f_h;
                close_premul = ((_e1146 * _e1147) + ((_e1149 * _e1150) * (1f - _e1153)));
                let _e1158 = close_a;
                if (_e1158 > 0.001f) {
                    {
                        let _e1161 = close_premul;
                        let _e1162 = acc_premul;
                        let _e1164 = close_a;
                        acc_premul = (_e1161 + (_e1162 * (1f - _e1164)));
                        let _e1168 = close_a;
                        let _e1169 = acc_a;
                        let _e1171 = close_a;
                        acc_a = (_e1168 + (_e1169 * (1f - _e1171)));
                    }
                }
            }
        }
        let _e1175 = sky;
        f_start = _e1175.fog_color.w;
        let _e1179 = sky;
        let _e1182 = f_start;
        f_end = max(_e1179.fog_sky.x, (_e1182 + 0.06f));
        let _e1187 = V;
        let _e1189 = f_start;
        let _e1191 = f_end;
        let _e1192 = f_start;
        ft = clamp(((_e1187.y - _e1189) / (_e1191 - _e1192)), 0f, 1f);
        let _e1200 = ft;
        let _e1201 = ft;
        let _e1205 = ft;
        let _e1210 = sky;
        skirt_a = ((1f - ((_e1200 * _e1201) * (3f - (2f * _e1205)))) * clamp(_e1210.fog_sky.y, 0f, 1f));
        let _e1222 = V;
        let _e1226 = sky;
        below_h = ((1f - smoothstep(-0.02f, 0f, _e1222.y)) * clamp(_e1226.fog_sky.y, 0f, 1f));
        let _e1234 = skirt_a;
        let _e1235 = below_h;
        fog_a = clamp(max(_e1234, _e1235), 0f, 1f);
        let _e1241 = V;
        let _e1242 = sky;
        let _e1250 = sky;
        scatter = pow(clamp(dot(_e1241, normalize(_e1242.sun_dir.xyz)), 0f, 1f), max(_e1250.fog_scatter.w, 1f));
        let _e1257 = sky;
        let _e1260 = sky;
        let _e1263 = scatter;
        fog_rgb = mix(_e1257.fog_color.xyz, _e1260.fog_scatter.xyz, vec3(f32(_e1263)));
        let _e1268 = fog_a;
        if (_e1268 > 0.001f) {
            {
                let _e1271 = fog_rgb;
                let _e1272 = fog_a;
                let _e1274 = acc_premul;
                let _e1276 = fog_a;
                acc_premul = ((_e1271 * _e1272) + (_e1274 * (1f - _e1276)));
                let _e1280 = fog_a;
                let _e1281 = acc_a;
                let _e1283 = fog_a;
                acc_a = (_e1280 + (_e1281 * (1f - _e1283)));
            }
        }
    }
    let _e1287 = sky;
    sky_sat_1 = clamp(_e1287.close_back_dense_col.w, 0f, 2f);
    let _e1294 = mode;
    if (_e1294 == 2i) {
        {
            let _e1297 = acc_premul;
            let _e1298 = base_lin_rgb;
            let _e1300 = acc_a;
            combined = (_e1297 + (_e1298 * (1f - _e1300)));
            let _e1305 = combined;
            c_luma = dot(_e1305, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1312 = c_luma;
            let _e1314 = combined;
            let _e1315 = sky_sat_1;
            combined = max(mix(vec3(_e1312), _e1314, vec3(_e1315)), vec3(0f));
            let _e1321 = combined;
            let _e1322 = out_rgb(_e1321);
            out_color = vec4<f32>(_e1322.x, _e1322.y, _e1322.z, 1f);
            return;
        }
    }
    let _e1328 = acc_a;
    if (_e1328 > 0.0001f) {
        let _e1331 = acc_premul;
        let _e1332 = acc_a;
        local_3 = (_e1331 / vec3(_e1332));
    } else {
        local_3 = vec3(0f);
    }
    let _e1338 = local_3;
    straight_rgb = _e1338;
    let _e1340 = straight_rgb;
    acc_luma = dot(_e1340, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e1347 = acc_luma;
    let _e1349 = straight_rgb;
    let _e1350 = sky_sat_1;
    straight_rgb = max(mix(vec3(_e1347), _e1349, vec3(_e1350)), vec3(0f));
    let _e1356 = straight_rgb;
    let _e1357 = out_rgb(_e1356);
    enc = _e1357;
    let _e1359 = enc;
    let _e1360 = acc_a;
    let _e1361 = (_e1359 * _e1360);
    let _e1362 = acc_a;
    out_color = vec4<f32>(_e1361.x, _e1361.y, _e1361.z, _e1362);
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
