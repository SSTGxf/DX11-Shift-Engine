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
    var hi: f32;
    var vy: f32;
    var scale: f32;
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
            hi = max(_e127.atmo_haze.w, 0.15f);
            let _e133 = V;
            vy = max(_e133.y, 0f);
            let _e138 = sky;
            let _e146 = hi;
            scale = (clamp((_e138.atmo_top.w * 1.45f), 0.11f, 0.45f) * clamp((_e146 / 0.5f), 0.5f, 1.5f));
            let _e155 = vy;
            let _e157 = scale;
            let _e164 = scale;
            h_t = ((1f - exp((-(_e155) / _e157))) / (1f - exp((-1f / _e164))));
            let _e170 = sky;
            let _e173 = sky;
            let _e176 = h_t;
            base_rgb = mix(_e170.atmo_bottom.xyz, _e173.atmo_top.xyz, vec3(f32(_e176)));
            let _e181 = sky;
            S = normalize(_e181.haze_dir.xyz);
            let _e186 = S;
            let _e189 = S;
            horiz_s = vec3<f32>(_e186.x, 0f, _e189.z);
            let _e193 = horiz_s;
            hl = length(_e193);
            let _e196 = hl;
            if (_e196 > 0.0001f) {
                let _e199 = horiz_s;
                let _e202 = hl;
                let _e205 = horiz_s;
                let _e207 = hl;
                local_1 = vec3<f32>((-(_e199.z) / _e202), 0f, (_e205.x / _e207));
            } else {
                local_1 = vec3<f32>(1f, 0f, 0f);
            }
            let _e215 = local_1;
            T = _e215;
            let _e217 = V;
            let _e218 = S;
            let _e224 = sky;
            let _e229 = V;
            let _e230 = T;
            haze_dot = (clamp(dot(_e217, _e218), 0f, 1f) * clamp((1f + ((_e224.atmo_haze_p.z - 1f) * abs(dot(_e229, _e230)))), 0.15f, 4f));
            let _e240 = sky;
            let _e243 = haze_dot;
            let _e246 = sky;
            let _e256 = sky;
            haze_t = (clamp((_e240.atmo_haze_p.y * pow(max(_e243, 0f), max(_e246.atmo_haze_p.x, 0.5f))), 0f, 1f) * _e256.atmo_haze_p.w);
            let _e261 = base_rgb;
            let _e262 = sky;
            let _e265 = haze_t;
            let _e274 = sky;
            lin_rgb = (clamp(mix(_e261, _e262.atmo_haze.xyz, vec3(f32(_e265))), vec3(0f), vec3(1f)) * f32(_e274.sun_dir.w));
            let _e280 = V;
            if (_e280.y < 0f) {
                {
                    let _e288 = V;
                    below_t = (1f - smoothstep(-0.055f, 0f, _e288.y));
                    let _e293 = lin_rgb;
                    let _e294 = sky;
                    let _e297 = below_t;
                    lin_rgb = mix(_e293, _e294.fog_color.xyz, vec3(_e297));
                }
            }
            let _e301 = gl_FragCoord_1;
            let _e306 = textureSample(tex_dither_tex, tex_dither_smp, (_e301.xy / vec2(128f)));
            dither = ((_e306.x - 0.5f) * 0.0004f);
            let _e313 = lin_rgb;
            let _e314 = dither;
            lin_rgb = max((_e313 + vec3(_e314)), vec3(0f));
            let _e320 = lin_rgb;
            base_lin_rgb = _e320;
            let _e321 = mode;
            if (_e321 == 0i) {
                {
                    let _e324 = sky;
                    sky_sat = clamp(_e324.close_back_dense_col.w, 0f, 2f);
                    let _e331 = lin_rgb;
                    sky_luma = dot(_e331, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
                    let _e338 = sky_luma;
                    let _e340 = lin_rgb;
                    let _e341 = sky_sat;
                    lin_rgb = max(mix(vec3(_e338), _e340, vec3(_e341)), vec3(0f));
                    let _e347 = lin_rgb;
                    let _e348 = out_rgb(_e347);
                    out_color = vec4<f32>(_e348.x, _e348.y, _e348.z, 1f);
                    return;
                }
            }
        }
    }
    {
        let _e359 = sky;
        D = normalize(_e359.sun_obj_dir.xyz);
        let _e364 = sky;
        rad = max(_e364.sun_obj_dir.w, 0.005f);
        let _e370 = V;
        let _e371 = D;
        cos_ang = dot(_e370, _e371);
        let _e374 = cos_ang;
        let _e377 = sky;
        if ((_e374 > 0f) && (_e377.sun_obj_col.w > 0.001f)) {
            {
                let _e383 = D;
                if (abs(_e383.y) < 0.99f) {
                    local_2 = vec3<f32>(0f, 1f, 0f);
                } else {
                    local_2 = vec3<f32>(1f, 0f, 0f);
                }
                let _e397 = local_2;
                up_ref = _e397;
                let _e399 = up_ref;
                let _e400 = D;
                right_d = normalize(cross(_e399, _e400));
                let _e404 = D;
                let _e405 = right_d;
                up_d = cross(_e404, _e405);
                let _e408 = V;
                let _e409 = cos_ang;
                let _e414 = D;
                proj = ((_e408 / vec3(max(_e409, 0.0001f))) - _e414);
                let _e417 = proj;
                let _e418 = right_d;
                let _e420 = proj;
                let _e421 = up_d;
                let _e425 = rad;
                duv = ((vec2<f32>(dot(_e417, _e418), -(dot(_e420, _e421))) / vec2((_e425 * 2f))) + vec2(0.5f));
                let _e434 = duv;
                let _e438 = duv;
                let _e443 = duv;
                let _e448 = duv;
                if ((((_e434.x >= 0f) && (_e438.x <= 1f)) && (_e443.y >= 0f)) && (_e448.y <= 1f)) {
                    {
                        let _e453 = duv;
                        let _e454 = textureSample(tex_disc_tex, tex_disc_smp, _e453);
                        tex = _e454;
                        let _e456 = tex;
                        let _e464 = sky;
                        disc_rgb = (pow(max(_e456.xyz, vec3(0f)), vec3(2.2f)) * _e464.sun_obj_col.xyz);
                        let _e469 = tex;
                        let _e471 = sky;
                        let _e478 = V;
                        disc_a = clamp(((_e469.w * _e471.sun_obj_col.w) * smoothstep(-0.02f, 0.04f, _e478.y)), 0f, 1f);
                        let _e486 = disc_rgb;
                        let _e487 = disc_a;
                        let _e489 = acc_premul;
                        let _e491 = disc_a;
                        acc_premul = ((_e486 * _e487) + (_e489 * (1f - _e491)));
                        let _e495 = disc_a;
                        let _e496 = acc_a;
                        let _e498 = disc_a;
                        acc_a = (_e495 + (_e496 * (1f - _e498)));
                    }
                }
            }
        }
        let _e502 = sky;
        let _e507 = V;
        if ((_e502.fog_sky.z > 0.5f) && (_e507.y > 0.005f)) {
            {
                let _e512 = V;
                let _e514 = V;
                plane_uv = ((_e512.xz / vec2((_e514.y + 0.14f))) * 0.22f);
                let _e525 = V;
                horizon_t = smoothstep(0.02f, 0.3f, _e525.y);
                let _e529 = plane_uv;
                let _e530 = sky;
                uv_b = (_e529 + _e530.far_scroll.zw);
                let _e535 = uv_b;
                let _e542 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e535 * 1.7f) + vec2<f32>(0.13f, 0.27f)));
                mb1_ = _e542.x;
                let _e545 = uv_b;
                let _e548 = sky;
                let _e554 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e545 * 0.85f) - (_e548.far_scroll.zw * 0.5f)));
                mb2_ = _e554.x;
                let _e557 = uv_b;
                let _e558 = textureSample(tex_far_back_tex, tex_far_back_smp, _e557);
                let _e560 = mb1_;
                let _e562 = mb2_;
                raw_b = ((_e558.x * _e560) * _e562);
                let _e565 = raw_b;
                let _e567 = sky;
                dens_b = clamp(((_e565 - (1f - _e567.far_params.w)) * 1.8f), 0f, 1f);
                let _e578 = sky;
                far_exp = clamp((_e578.far_thin.w * 0.03f), 0.35f, 3f);
                let _e587 = dens_b;
                let _e588 = far_exp;
                let _e590 = sky;
                let _e593 = sky;
                let _e596 = horizon_t;
                let _e599 = horizon_t;
                alpha_b = (((pow(_e587, _e588) * mix(_e590.far_back_thin.w, _e593.far_back_dense.w, _e596)) * _e599) * 0.55f);
                let _e604 = sky;
                let _e607 = sky;
                let _e611 = sky;
                let _e614 = dens_b;
                col_b = mix((_e604.far_back_thin.xyz * _e607.far_dense.w), _e611.far_back_dense.xyz, vec3(_e614));
                let _e618 = plane_uv;
                let _e621 = sky;
                uv_f = ((_e618 * 1.15f) + _e621.far_scroll.xy);
                let _e626 = uv_f;
                let _e633 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e626 * 1.5f) + vec2<f32>(0.41f, 0.19f)));
                mf1_ = _e633.x;
                let _e636 = uv_f;
                let _e639 = sky;
                let _e645 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e636 * 0.75f) + (_e639.far_scroll.xy * 0.4f)));
                mf2_ = _e645.x;
                let _e648 = uv_f;
                let _e649 = textureSample(tex_far_front_tex, tex_far_front_smp, _e648);
                let _e651 = mf1_;
                let _e653 = mf2_;
                raw_f = ((_e649.x * _e651) * _e653);
                let _e656 = raw_f;
                let _e658 = sky;
                dens_f = clamp(((_e656 - (1f - _e658.far_params.z)) * 1.8f), 0f, 1f);
                let _e669 = dens_f;
                let _e670 = far_exp;
                let _e672 = sky;
                let _e675 = sky;
                let _e678 = horizon_t;
                let _e681 = horizon_t;
                alpha_f = (((pow(_e669, _e670) * mix(_e672.far_params.y, _e675.far_params.x, _e678)) * _e681) * 0.65f);
                let _e686 = sky;
                let _e689 = sky;
                let _e693 = sky;
                let _e696 = dens_f;
                col_f = mix((_e686.far_thin.xyz * _e689.far_dense.w), _e693.far_dense.xyz, vec3(_e696));
                let _e700 = alpha_f;
                let _e701 = alpha_b;
                let _e703 = alpha_f;
                far_a = clamp((_e700 + (_e701 * (1f - _e703))), 0f, 1f);
                let _e711 = col_f;
                let _e712 = alpha_f;
                let _e714 = col_b;
                let _e715 = alpha_b;
                let _e718 = alpha_f;
                far_premul = ((_e711 * _e712) + ((_e714 * _e715) * (1f - _e718)));
                let _e723 = far_a;
                if (_e723 > 0.001f) {
                    {
                        let _e726 = far_premul;
                        let _e727 = acc_premul;
                        let _e729 = far_a;
                        acc_premul = (_e726 + (_e727 * (1f - _e729)));
                        let _e733 = far_a;
                        let _e734 = acc_a;
                        let _e736 = far_a;
                        acc_a = (_e733 + (_e734 * (1f - _e736)));
                    }
                }
                let _e740 = V;
                let _e742 = V;
                az = ((atan2(_e740.z, _e742.x) / kTwoPi) + 0.5f);
                let _e750 = V;
                elev_v = clamp((1f - (asin(clamp(_e750.y, 0f, 1f)) / 1.5707964f)), 0.002f, 0.998f);
                let _e765 = az;
                let _e766 = dpdx(_e765);
                let _e772 = elev_v;
                let _e773 = dpdx(_e772);
                cuv_dx = vec2<f32>((fract((_e766 + 0.5f)) - 0.5f), _e773);
                let _e776 = az;
                let _e777 = dpdy(_e776);
                let _e783 = elev_v;
                let _e784 = dpdy(_e783);
                cuv_dy = vec2<f32>((fract((_e777 + 0.5f)) - 0.5f), _e784);
                let _e787 = V;
                let _e788 = D;
                sun_dot = clamp(dot(_e787, _e788), 0f, 1f);
                let _e794 = V;
                let _e795 = D;
                sun_wrap = clamp(((dot(_e794, _e795) * 0.5f) + 0.5f), 0f, 1f);
                let _e805 = sun_dot;
                let _e806 = sky;
                back_phase = pow(_e805, max(_e806.close_back_col.w, 0.5f));
                let _e815 = sun_wrap;
                let _e816 = sky;
                top_phase = mix(0.32f, 1f, pow(_e815, max((_e816.close_top_col.w * 0.5f), 0.5f)));
                let _e826 = sky;
                top_mask_pow = max(_e826.close_masks.x, 0.25f);
                let _e832 = sky;
                bot_mask_pow = max(_e832.close_masks.y, 0.25f);
                let _e838 = sky;
                alpha_curve = clamp((_e838.close_intens.w * 0.1f), 0.45f, 2.2f);
                let _e847 = az;
                let _e848 = sky;
                let _e853 = elev_v;
                cuv_f = vec2<f32>(fract((_e847 + _e848.close_layers.z)), _e853);
                let _e856 = cuv_f;
                let _e857 = cuv_dx;
                let _e858 = cuv_dy;
                let _e859 = textureSampleGrad(tex_close_ad_f_tex, tex_close_ad_f_smp, _e856, _e857, _e858);
                ad_f = _e859.xy;
                let _e862 = cuv_f;
                let _e863 = cuv_dx;
                let _e864 = cuv_dy;
                let _e865 = textureSampleGrad(tex_close_am_f_tex, tex_close_am_f_smp, _e862, _e863, _e864);
                am_f = _e865.x;
                let _e868 = cuv_f;
                let _e869 = cuv_dx;
                let _e870 = cuv_dy;
                let _e871 = textureSampleGrad(tex_close_tb_f_tex, tex_close_tb_f_smp, _e868, _e869, _e870);
                tb_f = _e871.xy;
                let _e874 = sky;
                let _e877 = sky;
                let _e881 = sky;
                let _e884 = sky;
                let _e888 = am_f;
                base_f = mix((_e874.close_dense_col.xyz * _e877.close_dense_col.w), (_e881.close_thin_col.xyz * _e884.close_thin_col.w), vec3(_e888));
                let _e892 = sky;
                let _e895 = sky;
                let _e899 = back_phase;
                let _e902 = ad_f;
                back_f = (((_e892.close_back_col.xyz * _e895.close_intens.x) * _e899) * (1f - _e902.y));
                let _e907 = sky;
                let _e910 = sky;
                let _e914 = top_phase;
                let _e916 = tb_f;
                let _e918 = top_mask_pow;
                top_f = (((_e907.close_top_col.xyz * _e910.close_intens.y) * _e914) * pow(_e916.x, _e918));
                let _e922 = sky;
                let _e925 = sky;
                let _e931 = sun_wrap;
                let _e932 = sky;
                let _e942 = tb_f;
                let _e944 = bot_mask_pow;
                bot_f = (((_e922.close_bot_col.xyz * _e925.close_intens.z) * mix(0.28f, 1f, pow(_e931, max((_e932.close_bot_col.w * 0.5f), 0.5f)))) * pow(_e942.y, _e944));
                let _e948 = base_f;
                let _e949 = back_f;
                let _e951 = top_f;
                let _e953 = bot_f;
                lit_f = (((_e948 + _e949) + _e951) + _e953);
                let _e958 = ad_f;
                let _e961 = alpha_curve;
                let _e963 = sky;
                ca_f = (pow(smoothstep(0.03f, 0.96f, _e958.x), _e961) * _e963.close_layers.x);
                let _e968 = az;
                let _e969 = sky;
                let _e974 = elev_v;
                cuv_b = vec2<f32>(fract((_e968 + _e969.close_layers.w)), _e974);
                let _e977 = cuv_b;
                let _e978 = cuv_dx;
                let _e979 = cuv_dy;
                let _e980 = textureSampleGrad(tex_close_ad_b_tex, tex_close_ad_b_smp, _e977, _e978, _e979);
                ad_b = _e980.xy;
                let _e983 = cuv_b;
                let _e984 = cuv_dx;
                let _e985 = cuv_dy;
                let _e986 = textureSampleGrad(tex_close_am_b_tex, tex_close_am_b_smp, _e983, _e984, _e985);
                am_b = _e986.x;
                let _e989 = cuv_b;
                let _e990 = cuv_dx;
                let _e991 = cuv_dy;
                let _e992 = textureSampleGrad(tex_close_tb_b_tex, tex_close_tb_b_smp, _e989, _e990, _e991);
                tb_b = _e992.xy;
                let _e995 = sky;
                let _e998 = sky;
                let _e1002 = sky;
                let _e1005 = sky;
                let _e1009 = am_b;
                base_b = mix((_e995.close_back_dense_col.xyz * _e998.close_dense_col.w), (_e1002.close_back_thin_col.xyz * _e1005.close_thin_col.w), vec3(_e1009));
                let _e1013 = sky;
                let _e1016 = sky;
                let _e1022 = back_phase;
                let _e1025 = ad_b;
                back_b = ((((_e1013.close_back_col.xyz * _e1016.close_intens.x) * 0.5f) * _e1022) * (1f - _e1025.y));
                let _e1030 = sky;
                let _e1033 = sky;
                let _e1039 = top_phase;
                let _e1041 = tb_b;
                let _e1043 = top_mask_pow;
                top_b = ((((_e1030.close_top_col.xyz * _e1033.close_intens.y) * 0.5f) * _e1039) * pow(_e1041.x, _e1043));
                let _e1047 = sky;
                let _e1050 = sky;
                let _e1056 = sun_wrap;
                let _e1057 = sky;
                let _e1067 = tb_b;
                let _e1069 = bot_mask_pow;
                bot_b = (((_e1047.close_back_bot_col.xyz * _e1050.close_back_thin_col.w) * mix(0.28f, 1f, pow(_e1056, max((_e1057.close_back_bot_col.w * 0.5f), 0.5f)))) * pow(_e1067.y, _e1069));
                let _e1073 = base_b;
                let _e1074 = back_b;
                let _e1076 = top_b;
                let _e1078 = bot_b;
                lit_b = (((_e1073 + _e1074) + _e1076) + _e1078);
                let _e1083 = ad_b;
                let _e1086 = alpha_curve;
                let _e1088 = sky;
                ca_b = (pow(smoothstep(0.03f, 0.96f, _e1083.x), _e1086) * _e1088.close_layers.y);
                let _e1095 = V;
                let _e1098 = sky;
                let _e1101 = sky;
                let _e1104 = V;
                h_fade = (smoothstep(0.03f, 0.22f, _e1095.y) * mix(_e1098.close_masks.w, _e1101.close_masks.z, clamp((_e1104.y * 2.5f), 0f, 1f)));
                let _e1114 = ca_f;
                let _e1115 = h_fade;
                ca_f_h = clamp((_e1114 * _e1115), 0f, 1f);
                let _e1121 = ca_b;
                let _e1122 = h_fade;
                ca_b_h = clamp((_e1121 * _e1122), 0f, 1f);
                let _e1128 = ca_f_h;
                let _e1129 = ca_b_h;
                let _e1131 = ca_f_h;
                close_a = clamp((_e1128 + (_e1129 * (1f - _e1131))), 0f, 1f);
                let _e1139 = lit_f;
                let _e1140 = ca_f_h;
                let _e1142 = lit_b;
                let _e1143 = ca_b_h;
                let _e1146 = ca_f_h;
                close_premul = ((_e1139 * _e1140) + ((_e1142 * _e1143) * (1f - _e1146)));
                let _e1151 = close_a;
                if (_e1151 > 0.001f) {
                    {
                        let _e1154 = close_premul;
                        let _e1155 = acc_premul;
                        let _e1157 = close_a;
                        acc_premul = (_e1154 + (_e1155 * (1f - _e1157)));
                        let _e1161 = close_a;
                        let _e1162 = acc_a;
                        let _e1164 = close_a;
                        acc_a = (_e1161 + (_e1162 * (1f - _e1164)));
                    }
                }
            }
        }
        let _e1168 = sky;
        f_start = _e1168.fog_color.w;
        let _e1172 = sky;
        let _e1175 = f_start;
        f_end = max(_e1172.fog_sky.x, (_e1175 + 0.1f));
        let _e1180 = V;
        let _e1182 = f_start;
        let _e1184 = f_end;
        let _e1185 = f_start;
        ft = clamp(((_e1180.y - _e1182) / (_e1184 - _e1185)), 0f, 1f);
        let _e1196 = V;
        below_h = (1f - smoothstep(-0.008f, 0.015f, _e1196.y));
        let _e1202 = ft;
        let _e1203 = ft;
        let _e1207 = ft;
        let _e1212 = sky;
        let _e1216 = below_h;
        fog_a = clamp(max(((1f - ((_e1202 * _e1203) * (3f - (2f * _e1207)))) * _e1212.fog_sky.y), _e1216), 0f, 1f);
        let _e1222 = V;
        let _e1223 = sky;
        let _e1231 = sky;
        scatter = pow(clamp(dot(_e1222, normalize(_e1223.sun_dir.xyz)), 0f, 1f), max(_e1231.fog_scatter.w, 1f));
        let _e1238 = sky;
        let _e1241 = sky;
        let _e1244 = scatter;
        fog_rgb = mix(_e1238.fog_color.xyz, _e1241.fog_scatter.xyz, vec3(f32(_e1244)));
        let _e1249 = fog_a;
        if (_e1249 > 0.001f) {
            {
                let _e1252 = fog_rgb;
                let _e1253 = fog_a;
                let _e1255 = acc_premul;
                let _e1257 = fog_a;
                acc_premul = ((_e1252 * _e1253) + (_e1255 * (1f - _e1257)));
                let _e1261 = fog_a;
                let _e1262 = acc_a;
                let _e1264 = fog_a;
                acc_a = (_e1261 + (_e1262 * (1f - _e1264)));
            }
        }
    }
    let _e1268 = sky;
    sky_sat_1 = clamp(_e1268.close_back_dense_col.w, 0f, 2f);
    let _e1275 = mode;
    if (_e1275 == 2i) {
        {
            let _e1278 = acc_premul;
            let _e1279 = base_lin_rgb;
            let _e1281 = acc_a;
            combined = (_e1278 + (_e1279 * (1f - _e1281)));
            let _e1286 = combined;
            c_luma = dot(_e1286, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1293 = c_luma;
            let _e1295 = combined;
            let _e1296 = sky_sat_1;
            combined = max(mix(vec3(_e1293), _e1295, vec3(_e1296)), vec3(0f));
            let _e1302 = combined;
            let _e1303 = out_rgb(_e1302);
            out_color = vec4<f32>(_e1303.x, _e1303.y, _e1303.z, 1f);
            return;
        }
    }
    let _e1309 = acc_a;
    if (_e1309 > 0.0001f) {
        let _e1312 = acc_premul;
        let _e1313 = acc_a;
        local_3 = (_e1312 / vec3(_e1313));
    } else {
        local_3 = vec3(0f);
    }
    let _e1319 = local_3;
    straight_rgb = _e1319;
    let _e1321 = straight_rgb;
    acc_luma = dot(_e1321, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e1328 = acc_luma;
    let _e1330 = straight_rgb;
    let _e1331 = sky_sat_1;
    straight_rgb = max(mix(vec3(_e1328), _e1330, vec3(_e1331)), vec3(0f));
    let _e1337 = straight_rgb;
    let _e1338 = out_rgb(_e1337);
    enc = _e1338;
    let _e1340 = enc;
    let _e1341 = acc_a;
    let _e1342 = (_e1340 * _e1341);
    let _e1343 = acc_a;
    out_color = vec4<f32>(_e1342.x, _e1342.y, _e1342.z, _e1343);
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
