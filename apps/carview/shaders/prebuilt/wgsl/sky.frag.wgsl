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
    if kLinearOut {
        let _e93 = c_3;
        local = min(max(_e93, vec3(0f)), vec3(64f));
    } else {
        let _e100 = c_3;
        let _e101 = encode_srgb(_e100);
        local = _e101;
    }
    let _e103 = local;
    return _e103;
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
    var uv_b: vec2<f32>;
    var mb1_: f32;
    var mb2_: f32;
    var raw_b: f32;
    var dens_b: f32;
    var far_exp: f32;
    var alpha_b: f32;
    var col_b: vec3<f32>;
    var uv_f: vec2<f32>;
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
                let _e533 = sky;
                uv_b = (_e532 + _e533.far_scroll.zw);
                let _e538 = uv_b;
                let _e545 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e538 * 1.7f) + vec2<f32>(0.13f, 0.27f)));
                mb1_ = _e545.x;
                let _e548 = uv_b;
                let _e551 = sky;
                let _e557 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e548 * 0.85f) - (_e551.far_scroll.zw * 0.5f)));
                mb2_ = _e557.x;
                let _e560 = uv_b;
                let _e561 = textureSample(tex_far_back_tex, tex_far_back_smp, _e560);
                let _e563 = mb1_;
                let _e565 = mb2_;
                raw_b = ((_e561.x * _e563) * _e565);
                let _e568 = raw_b;
                let _e570 = sky;
                dens_b = clamp(((_e568 - (1f - _e570.far_params.w)) * 1.8f), 0f, 1f);
                let _e581 = sky;
                far_exp = clamp((_e581.far_thin.w * 0.03f), 0.35f, 3f);
                let _e590 = dens_b;
                let _e591 = far_exp;
                let _e593 = sky;
                let _e596 = sky;
                let _e599 = horizon_t;
                let _e602 = horizon_t;
                alpha_b = (((pow(_e590, _e591) * mix(_e593.far_back_thin.w, _e596.far_back_dense.w, _e599)) * _e602) * 0.55f);
                let _e607 = sky;
                let _e610 = sky;
                let _e614 = sky;
                let _e617 = dens_b;
                col_b = mix((_e607.far_back_thin.xyz * _e610.far_dense.w), _e614.far_back_dense.xyz, vec3(_e617));
                let _e621 = plane_uv;
                let _e624 = sky;
                uv_f = ((_e621 * 1.15f) + _e624.far_scroll.xy);
                let _e629 = uv_f;
                let _e636 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e629 * 1.5f) + vec2<f32>(0.41f, 0.19f)));
                mf1_ = _e636.x;
                let _e639 = uv_f;
                let _e642 = sky;
                let _e648 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e639 * 0.75f) + (_e642.far_scroll.xy * 0.4f)));
                mf2_ = _e648.x;
                let _e651 = uv_f;
                let _e652 = textureSample(tex_far_front_tex, tex_far_front_smp, _e651);
                let _e654 = mf1_;
                let _e656 = mf2_;
                raw_f = ((_e652.x * _e654) * _e656);
                let _e659 = raw_f;
                let _e661 = sky;
                dens_f = clamp(((_e659 - (1f - _e661.far_params.z)) * 1.8f), 0f, 1f);
                let _e672 = dens_f;
                let _e673 = far_exp;
                let _e675 = sky;
                let _e678 = sky;
                let _e681 = horizon_t;
                let _e684 = horizon_t;
                alpha_f = (((pow(_e672, _e673) * mix(_e675.far_params.y, _e678.far_params.x, _e681)) * _e684) * 0.65f);
                let _e689 = sky;
                let _e692 = sky;
                let _e696 = sky;
                let _e699 = dens_f;
                col_f = mix((_e689.far_thin.xyz * _e692.far_dense.w), _e696.far_dense.xyz, vec3(_e699));
                let _e703 = alpha_f;
                let _e704 = alpha_b;
                let _e706 = alpha_f;
                far_a = clamp((_e703 + (_e704 * (1f - _e706))), 0f, 1f);
                let _e714 = col_f;
                let _e715 = alpha_f;
                let _e717 = col_b;
                let _e718 = alpha_b;
                let _e721 = alpha_f;
                far_premul = ((_e714 * _e715) + ((_e717 * _e718) * (1f - _e721)));
                let _e726 = far_a;
                if (_e726 > 0.001f) {
                    {
                        let _e729 = far_premul;
                        let _e730 = acc_premul;
                        let _e732 = far_a;
                        acc_premul = (_e729 + (_e730 * (1f - _e732)));
                        let _e736 = far_a;
                        let _e737 = acc_a;
                        let _e739 = far_a;
                        acc_a = (_e736 + (_e737 * (1f - _e739)));
                    }
                }
                let _e743 = V;
                let _e745 = V;
                az = ((atan2(_e743.z, _e745.x) / kTwoPi) + 0.5f);
                let _e753 = V;
                elev_v = clamp((1f - (asin(clamp(_e753.y, 0f, 1f)) / 1.5707964f)), 0.002f, 0.998f);
                let _e768 = az;
                let _e769 = dpdx(_e768);
                let _e775 = elev_v;
                let _e776 = dpdx(_e775);
                cuv_dx = vec2<f32>((fract((_e769 + 0.5f)) - 0.5f), _e776);
                let _e779 = az;
                let _e780 = dpdy(_e779);
                let _e786 = elev_v;
                let _e787 = dpdy(_e786);
                cuv_dy = vec2<f32>((fract((_e780 + 0.5f)) - 0.5f), _e787);
                let _e790 = V;
                let _e791 = D;
                sun_dot = clamp(dot(_e790, _e791), 0f, 1f);
                let _e797 = V;
                let _e798 = D;
                sun_wrap = clamp(((dot(_e797, _e798) * 0.5f) + 0.5f), 0f, 1f);
                let _e808 = sun_dot;
                let _e809 = sky;
                back_phase = pow(_e808, max(_e809.close_back_col.w, 0.5f));
                let _e818 = sun_wrap;
                let _e819 = sky;
                top_phase = mix(0.32f, 1f, pow(_e818, max((_e819.close_top_col.w * 0.5f), 0.5f)));
                let _e829 = sky;
                top_mask_pow = max(_e829.close_masks.x, 0.25f);
                let _e835 = sky;
                bot_mask_pow = max(_e835.close_masks.y, 0.25f);
                let _e841 = sky;
                alpha_curve = clamp((_e841.close_intens.w * 0.1f), 0.45f, 2.2f);
                let _e850 = az;
                let _e851 = sky;
                let _e856 = elev_v;
                cuv_f = vec2<f32>(fract((_e850 + _e851.close_layers.z)), _e856);
                let _e859 = cuv_f;
                let _e860 = cuv_dx;
                let _e861 = cuv_dy;
                let _e862 = textureSampleGrad(tex_close_ad_f_tex, tex_close_ad_f_smp, _e859, _e860, _e861);
                ad_f = _e862.xy;
                let _e865 = cuv_f;
                let _e866 = cuv_dx;
                let _e867 = cuv_dy;
                let _e868 = textureSampleGrad(tex_close_am_f_tex, tex_close_am_f_smp, _e865, _e866, _e867);
                am_f = _e868.x;
                let _e871 = cuv_f;
                let _e872 = cuv_dx;
                let _e873 = cuv_dy;
                let _e874 = textureSampleGrad(tex_close_tb_f_tex, tex_close_tb_f_smp, _e871, _e872, _e873);
                tb_f = _e874.xy;
                let _e877 = sky;
                let _e880 = sky;
                let _e884 = sky;
                let _e887 = sky;
                let _e891 = am_f;
                base_f = mix((_e877.close_dense_col.xyz * _e880.close_dense_col.w), (_e884.close_thin_col.xyz * _e887.close_thin_col.w), vec3(_e891));
                let _e895 = sky;
                let _e898 = sky;
                let _e902 = back_phase;
                let _e905 = ad_f;
                back_f = (((_e895.close_back_col.xyz * _e898.close_intens.x) * _e902) * (1f - _e905.y));
                let _e910 = sky;
                let _e913 = sky;
                let _e917 = top_phase;
                let _e919 = tb_f;
                let _e921 = top_mask_pow;
                top_f = (((_e910.close_top_col.xyz * _e913.close_intens.y) * _e917) * pow(_e919.x, _e921));
                let _e925 = sky;
                let _e928 = sky;
                let _e934 = sun_wrap;
                let _e935 = sky;
                let _e945 = tb_f;
                let _e947 = bot_mask_pow;
                bot_f = (((_e925.close_bot_col.xyz * _e928.close_intens.z) * mix(0.28f, 1f, pow(_e934, max((_e935.close_bot_col.w * 0.5f), 0.5f)))) * pow(_e945.y, _e947));
                let _e951 = base_f;
                let _e952 = back_f;
                let _e954 = top_f;
                let _e956 = bot_f;
                lit_f = (((_e951 + _e952) + _e954) + _e956);
                let _e961 = ad_f;
                let _e964 = alpha_curve;
                let _e966 = sky;
                ca_f = (pow(smoothstep(0.03f, 0.96f, _e961.x), _e964) * _e966.close_layers.x);
                let _e971 = az;
                let _e972 = sky;
                let _e977 = elev_v;
                cuv_b = vec2<f32>(fract((_e971 + _e972.close_layers.w)), _e977);
                let _e980 = cuv_b;
                let _e981 = cuv_dx;
                let _e982 = cuv_dy;
                let _e983 = textureSampleGrad(tex_close_ad_b_tex, tex_close_ad_b_smp, _e980, _e981, _e982);
                ad_b = _e983.xy;
                let _e986 = cuv_b;
                let _e987 = cuv_dx;
                let _e988 = cuv_dy;
                let _e989 = textureSampleGrad(tex_close_am_b_tex, tex_close_am_b_smp, _e986, _e987, _e988);
                am_b = _e989.x;
                let _e992 = cuv_b;
                let _e993 = cuv_dx;
                let _e994 = cuv_dy;
                let _e995 = textureSampleGrad(tex_close_tb_b_tex, tex_close_tb_b_smp, _e992, _e993, _e994);
                tb_b = _e995.xy;
                let _e998 = sky;
                let _e1001 = sky;
                let _e1005 = sky;
                let _e1008 = sky;
                let _e1012 = am_b;
                base_b = mix((_e998.close_back_dense_col.xyz * _e1001.close_dense_col.w), (_e1005.close_back_thin_col.xyz * _e1008.close_thin_col.w), vec3(_e1012));
                let _e1016 = sky;
                let _e1019 = sky;
                let _e1023 = back_phase;
                let _e1026 = ad_b;
                back_b = (((_e1016.close_back_col.xyz * _e1019.close_intens.x) * _e1023) * (1f - _e1026.y));
                let _e1031 = sky;
                let _e1034 = sky;
                let _e1038 = top_phase;
                let _e1040 = tb_b;
                let _e1042 = top_mask_pow;
                top_b = (((_e1031.close_top_col.xyz * _e1034.close_intens.y) * _e1038) * pow(_e1040.x, _e1042));
                let _e1046 = sky;
                let _e1049 = sky;
                let _e1055 = sun_wrap;
                let _e1056 = sky;
                let _e1066 = tb_b;
                let _e1068 = bot_mask_pow;
                bot_b = (((_e1046.close_back_bot_col.xyz * _e1049.close_back_thin_col.w) * mix(0.28f, 1f, pow(_e1055, max((_e1056.close_back_bot_col.w * 0.5f), 0.5f)))) * pow(_e1066.y, _e1068));
                let _e1072 = base_b;
                let _e1073 = back_b;
                let _e1075 = top_b;
                let _e1077 = bot_b;
                lit_b = (((_e1072 + _e1073) + _e1075) + _e1077);
                let _e1082 = ad_b;
                let _e1085 = alpha_curve;
                let _e1087 = sky;
                ca_b = (pow(smoothstep(0.03f, 0.96f, _e1082.x), _e1085) * _e1087.close_layers.y);
                let _e1094 = V;
                let _e1097 = sky;
                let _e1100 = sky;
                let _e1103 = V;
                h_fade = (smoothstep(0.03f, 0.22f, _e1094.y) * mix(_e1097.close_masks.w, _e1100.close_masks.z, clamp((_e1103.y * 2.5f), 0f, 1f)));
                let _e1113 = ca_f;
                let _e1114 = h_fade;
                ca_f_h = clamp((_e1113 * _e1114), 0f, 1f);
                let _e1120 = ca_b;
                let _e1121 = h_fade;
                ca_b_h = clamp((_e1120 * _e1121), 0f, 1f);
                let _e1127 = ca_f_h;
                let _e1128 = ca_b_h;
                let _e1130 = ca_f_h;
                close_a = clamp((_e1127 + (_e1128 * (1f - _e1130))), 0f, 1f);
                let _e1138 = lit_f;
                let _e1139 = ca_f_h;
                let _e1141 = lit_b;
                let _e1142 = ca_b_h;
                let _e1145 = ca_f_h;
                close_premul = ((_e1138 * _e1139) + ((_e1141 * _e1142) * (1f - _e1145)));
                let _e1150 = close_a;
                if (_e1150 > 0.001f) {
                    {
                        let _e1153 = close_premul;
                        let _e1154 = acc_premul;
                        let _e1156 = close_a;
                        acc_premul = (_e1153 + (_e1154 * (1f - _e1156)));
                        let _e1160 = close_a;
                        let _e1161 = acc_a;
                        let _e1163 = close_a;
                        acc_a = (_e1160 + (_e1161 * (1f - _e1163)));
                    }
                }
            }
        }
        let _e1167 = sky;
        f_start = _e1167.fog_color.w;
        let _e1171 = sky;
        let _e1174 = f_start;
        f_end = max(_e1171.fog_sky.x, (_e1174 + 0.06f));
        let _e1179 = V;
        let _e1181 = f_start;
        let _e1183 = f_end;
        let _e1184 = f_start;
        ft = clamp(((_e1179.y - _e1181) / (_e1183 - _e1184)), 0f, 1f);
        let _e1192 = ft;
        let _e1193 = ft;
        let _e1197 = ft;
        let _e1202 = sky;
        skirt_a = ((1f - ((_e1192 * _e1193) * (3f - (2f * _e1197)))) * clamp(_e1202.fog_sky.y, 0f, 1f));
        let _e1214 = V;
        let _e1218 = sky;
        below_h = ((1f - smoothstep(-0.02f, 0f, _e1214.y)) * clamp(_e1218.fog_sky.y, 0f, 1f));
        let _e1226 = skirt_a;
        let _e1227 = below_h;
        fog_a = clamp(max(_e1226, _e1227), 0f, 1f);
        let _e1233 = V;
        let _e1234 = sky;
        let _e1242 = sky;
        scatter = pow(clamp(dot(_e1233, normalize(_e1234.sun_dir.xyz)), 0f, 1f), max(_e1242.fog_scatter.w, 1f));
        let _e1249 = sky;
        let _e1252 = sky;
        let _e1255 = scatter;
        fog_rgb = mix(_e1249.fog_color.xyz, _e1252.fog_scatter.xyz, vec3(f32(_e1255)));
        let _e1260 = fog_a;
        if (_e1260 > 0.001f) {
            {
                let _e1263 = fog_rgb;
                let _e1264 = fog_a;
                let _e1266 = acc_premul;
                let _e1268 = fog_a;
                acc_premul = ((_e1263 * _e1264) + (_e1266 * (1f - _e1268)));
                let _e1272 = fog_a;
                let _e1273 = acc_a;
                let _e1275 = fog_a;
                acc_a = (_e1272 + (_e1273 * (1f - _e1275)));
            }
        }
    }
    let _e1279 = sky;
    sky_sat_1 = clamp(_e1279.close_back_dense_col.w, 0f, 2f);
    let _e1286 = mode;
    if (_e1286 == 2i) {
        {
            let _e1289 = acc_premul;
            let _e1290 = base_lin_rgb;
            let _e1292 = acc_a;
            combined = (_e1289 + (_e1290 * (1f - _e1292)));
            let _e1297 = combined;
            c_luma = dot(_e1297, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1304 = c_luma;
            let _e1306 = combined;
            let _e1307 = sky_sat_1;
            combined = max(mix(vec3(_e1304), _e1306, vec3(_e1307)), vec3(0f));
            let _e1313 = combined;
            let _e1314 = out_rgb(_e1313);
            out_color = vec4<f32>(_e1314.x, _e1314.y, _e1314.z, 1f);
            return;
        }
    }
    let _e1320 = acc_a;
    if (_e1320 > 0.0001f) {
        let _e1323 = acc_premul;
        let _e1324 = acc_a;
        local_3 = (_e1323 / vec3(_e1324));
    } else {
        local_3 = vec3(0f);
    }
    let _e1330 = local_3;
    straight_rgb = _e1330;
    let _e1332 = straight_rgb;
    acc_luma = dot(_e1332, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e1339 = acc_luma;
    let _e1341 = straight_rgb;
    let _e1342 = sky_sat_1;
    straight_rgb = max(mix(vec3(_e1339), _e1341, vec3(_e1342)), vec3(0f));
    let _e1348 = straight_rgb;
    let _e1349 = out_rgb(_e1348);
    enc = _e1349;
    let _e1351 = enc;
    let _e1352 = acc_a;
    let _e1353 = (_e1351 * _e1352);
    let _e1354 = acc_a;
    out_color = vec4<f32>(_e1353.x, _e1353.y, _e1353.z, _e1354);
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
