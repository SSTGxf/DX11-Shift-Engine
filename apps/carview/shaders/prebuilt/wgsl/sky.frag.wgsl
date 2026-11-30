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
            haze_dot = (clamp(dot(_e217, _e218), 0f, 1f) * clamp((1f + ((_e224.atmo_haze_p.z - 1f) * clamp(dot(_e229, _e230), 0f, 1f))), 0f, 1f));
            let _e242 = sky;
            let _e245 = haze_dot;
            let _e248 = sky;
            let _e258 = sky;
            haze_t = (clamp((_e242.atmo_haze_p.y * pow(max(_e245, 0f), max(_e248.atmo_haze_p.x, 0.5f))), 0f, 1f) * _e258.atmo_haze_p.w);
            let _e263 = base_rgb;
            let _e264 = sky;
            let _e267 = haze_t;
            let _e276 = sky;
            lin_rgb = (clamp(mix(_e263, _e264.atmo_haze.xyz, vec3(f32(_e267))), vec3(0f), vec3(1f)) * f32(_e276.sun_dir.w));
            let _e282 = V;
            if (_e282.y < 0f) {
                {
                    let _e290 = V;
                    below_t = (1f - smoothstep(-0.055f, 0f, _e290.y));
                    let _e295 = lin_rgb;
                    let _e296 = sky;
                    let _e299 = below_t;
                    lin_rgb = mix(_e295, _e296.fog_color.xyz, vec3(_e299));
                }
            }
            let _e303 = gl_FragCoord_1;
            let _e308 = textureSample(tex_dither_tex, tex_dither_smp, (_e303.xy / vec2(128f)));
            dither = ((_e308.x - 0.5f) * 0.0004f);
            let _e315 = lin_rgb;
            let _e316 = dither;
            lin_rgb = max((_e315 + vec3(_e316)), vec3(0f));
            let _e322 = lin_rgb;
            base_lin_rgb = _e322;
            let _e323 = mode;
            if (_e323 == 0i) {
                {
                    let _e326 = sky;
                    sky_sat = clamp(_e326.close_back_dense_col.w, 0f, 2f);
                    let _e333 = lin_rgb;
                    sky_luma = dot(_e333, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
                    let _e340 = sky_luma;
                    let _e342 = lin_rgb;
                    let _e343 = sky_sat;
                    lin_rgb = max(mix(vec3(_e340), _e342, vec3(_e343)), vec3(0f));
                    let _e349 = lin_rgb;
                    let _e350 = out_rgb(_e349);
                    out_color = vec4<f32>(_e350.x, _e350.y, _e350.z, 1f);
                    return;
                }
            }
        }
    }
    {
        let _e361 = sky;
        D = normalize(_e361.sun_obj_dir.xyz);
        let _e366 = sky;
        rad = max(_e366.sun_obj_dir.w, 0.005f);
        let _e372 = V;
        let _e373 = D;
        cos_ang = dot(_e372, _e373);
        let _e376 = cos_ang;
        let _e379 = sky;
        if ((_e376 > 0f) && (_e379.sun_obj_col.w > 0.001f)) {
            {
                let _e385 = D;
                if (abs(_e385.y) < 0.99f) {
                    local_2 = vec3<f32>(0f, 1f, 0f);
                } else {
                    local_2 = vec3<f32>(1f, 0f, 0f);
                }
                let _e399 = local_2;
                up_ref = _e399;
                let _e401 = up_ref;
                let _e402 = D;
                right_d = normalize(cross(_e401, _e402));
                let _e406 = D;
                let _e407 = right_d;
                up_d = cross(_e406, _e407);
                let _e410 = V;
                let _e411 = cos_ang;
                let _e416 = D;
                proj = ((_e410 / vec3(max(_e411, 0.0001f))) - _e416);
                let _e419 = proj;
                let _e420 = right_d;
                let _e422 = proj;
                let _e423 = up_d;
                let _e427 = rad;
                duv = ((vec2<f32>(dot(_e419, _e420), -(dot(_e422, _e423))) / vec2((_e427 * 2f))) + vec2(0.5f));
                let _e436 = duv;
                let _e440 = duv;
                let _e445 = duv;
                let _e450 = duv;
                if ((((_e436.x >= 0f) && (_e440.x <= 1f)) && (_e445.y >= 0f)) && (_e450.y <= 1f)) {
                    {
                        let _e455 = duv;
                        let _e456 = textureSample(tex_disc_tex, tex_disc_smp, _e455);
                        tex = _e456;
                        let _e458 = tex;
                        let _e466 = sky;
                        disc_rgb = (pow(max(_e458.xyz, vec3(0f)), vec3(2.2f)) * _e466.sun_obj_col.xyz);
                        let _e471 = tex;
                        let _e473 = sky;
                        let _e480 = V;
                        disc_a = clamp(((_e471.w * _e473.sun_obj_col.w) * smoothstep(-0.02f, 0.04f, _e480.y)), 0f, 1f);
                        let _e488 = disc_rgb;
                        let _e489 = disc_a;
                        let _e491 = acc_premul;
                        let _e493 = disc_a;
                        acc_premul = ((_e488 * _e489) + (_e491 * (1f - _e493)));
                        let _e497 = disc_a;
                        let _e498 = acc_a;
                        let _e500 = disc_a;
                        acc_a = (_e497 + (_e498 * (1f - _e500)));
                    }
                }
            }
        }
        let _e504 = sky;
        let _e509 = V;
        if ((_e504.fog_sky.z > 0.5f) && (_e509.y > 0.005f)) {
            {
                let _e514 = V;
                let _e516 = V;
                plane_uv = ((_e514.xz / vec2((_e516.y + 0.14f))) * 0.22f);
                let _e527 = V;
                horizon_t = smoothstep(0.02f, 0.3f, _e527.y);
                let _e531 = plane_uv;
                let _e532 = sky;
                uv_b = (_e531 + _e532.far_scroll.zw);
                let _e537 = uv_b;
                let _e544 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e537 * 1.7f) + vec2<f32>(0.13f, 0.27f)));
                mb1_ = _e544.x;
                let _e547 = uv_b;
                let _e550 = sky;
                let _e556 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e547 * 0.85f) - (_e550.far_scroll.zw * 0.5f)));
                mb2_ = _e556.x;
                let _e559 = uv_b;
                let _e560 = textureSample(tex_far_back_tex, tex_far_back_smp, _e559);
                let _e562 = mb1_;
                let _e564 = mb2_;
                raw_b = ((_e560.x * _e562) * _e564);
                let _e567 = raw_b;
                let _e569 = sky;
                dens_b = clamp(((_e567 - (1f - _e569.far_params.w)) * 1.8f), 0f, 1f);
                let _e580 = sky;
                far_exp = clamp((_e580.far_thin.w * 0.03f), 0.35f, 3f);
                let _e589 = dens_b;
                let _e590 = far_exp;
                let _e592 = sky;
                let _e595 = sky;
                let _e598 = horizon_t;
                let _e601 = horizon_t;
                alpha_b = (((pow(_e589, _e590) * mix(_e592.far_back_thin.w, _e595.far_back_dense.w, _e598)) * _e601) * 0.55f);
                let _e606 = sky;
                let _e609 = sky;
                let _e613 = sky;
                let _e616 = dens_b;
                col_b = mix((_e606.far_back_thin.xyz * _e609.far_dense.w), _e613.far_back_dense.xyz, vec3(_e616));
                let _e620 = plane_uv;
                let _e623 = sky;
                uv_f = ((_e620 * 1.15f) + _e623.far_scroll.xy);
                let _e628 = uv_f;
                let _e635 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e628 * 1.5f) + vec2<f32>(0.41f, 0.19f)));
                mf1_ = _e635.x;
                let _e638 = uv_f;
                let _e641 = sky;
                let _e647 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e638 * 0.75f) + (_e641.far_scroll.xy * 0.4f)));
                mf2_ = _e647.x;
                let _e650 = uv_f;
                let _e651 = textureSample(tex_far_front_tex, tex_far_front_smp, _e650);
                let _e653 = mf1_;
                let _e655 = mf2_;
                raw_f = ((_e651.x * _e653) * _e655);
                let _e658 = raw_f;
                let _e660 = sky;
                dens_f = clamp(((_e658 - (1f - _e660.far_params.z)) * 1.8f), 0f, 1f);
                let _e671 = dens_f;
                let _e672 = far_exp;
                let _e674 = sky;
                let _e677 = sky;
                let _e680 = horizon_t;
                let _e683 = horizon_t;
                alpha_f = (((pow(_e671, _e672) * mix(_e674.far_params.y, _e677.far_params.x, _e680)) * _e683) * 0.65f);
                let _e688 = sky;
                let _e691 = sky;
                let _e695 = sky;
                let _e698 = dens_f;
                col_f = mix((_e688.far_thin.xyz * _e691.far_dense.w), _e695.far_dense.xyz, vec3(_e698));
                let _e702 = alpha_f;
                let _e703 = alpha_b;
                let _e705 = alpha_f;
                far_a = clamp((_e702 + (_e703 * (1f - _e705))), 0f, 1f);
                let _e713 = col_f;
                let _e714 = alpha_f;
                let _e716 = col_b;
                let _e717 = alpha_b;
                let _e720 = alpha_f;
                far_premul = ((_e713 * _e714) + ((_e716 * _e717) * (1f - _e720)));
                let _e725 = far_a;
                if (_e725 > 0.001f) {
                    {
                        let _e728 = far_premul;
                        let _e729 = acc_premul;
                        let _e731 = far_a;
                        acc_premul = (_e728 + (_e729 * (1f - _e731)));
                        let _e735 = far_a;
                        let _e736 = acc_a;
                        let _e738 = far_a;
                        acc_a = (_e735 + (_e736 * (1f - _e738)));
                    }
                }
                let _e742 = V;
                let _e744 = V;
                az = ((atan2(_e742.z, _e744.x) / kTwoPi) + 0.5f);
                let _e752 = V;
                elev_v = clamp((1f - (asin(clamp(_e752.y, 0f, 1f)) / 1.5707964f)), 0.002f, 0.998f);
                let _e767 = az;
                let _e768 = dpdx(_e767);
                let _e774 = elev_v;
                let _e775 = dpdx(_e774);
                cuv_dx = vec2<f32>((fract((_e768 + 0.5f)) - 0.5f), _e775);
                let _e778 = az;
                let _e779 = dpdy(_e778);
                let _e785 = elev_v;
                let _e786 = dpdy(_e785);
                cuv_dy = vec2<f32>((fract((_e779 + 0.5f)) - 0.5f), _e786);
                let _e789 = V;
                let _e790 = D;
                sun_dot = clamp(dot(_e789, _e790), 0f, 1f);
                let _e796 = V;
                let _e797 = D;
                sun_wrap = clamp(((dot(_e796, _e797) * 0.5f) + 0.5f), 0f, 1f);
                let _e807 = sun_dot;
                let _e808 = sky;
                back_phase = pow(_e807, max(_e808.close_back_col.w, 0.5f));
                let _e817 = sun_wrap;
                let _e818 = sky;
                top_phase = mix(0.32f, 1f, pow(_e817, max((_e818.close_top_col.w * 0.5f), 0.5f)));
                let _e828 = sky;
                top_mask_pow = max(_e828.close_masks.x, 0.25f);
                let _e834 = sky;
                bot_mask_pow = max(_e834.close_masks.y, 0.25f);
                let _e840 = sky;
                alpha_curve = clamp((_e840.close_intens.w * 0.1f), 0.45f, 2.2f);
                let _e849 = az;
                let _e850 = sky;
                let _e855 = elev_v;
                cuv_f = vec2<f32>(fract((_e849 + _e850.close_layers.z)), _e855);
                let _e858 = cuv_f;
                let _e859 = cuv_dx;
                let _e860 = cuv_dy;
                let _e861 = textureSampleGrad(tex_close_ad_f_tex, tex_close_ad_f_smp, _e858, _e859, _e860);
                ad_f = _e861.xy;
                let _e864 = cuv_f;
                let _e865 = cuv_dx;
                let _e866 = cuv_dy;
                let _e867 = textureSampleGrad(tex_close_am_f_tex, tex_close_am_f_smp, _e864, _e865, _e866);
                am_f = _e867.x;
                let _e870 = cuv_f;
                let _e871 = cuv_dx;
                let _e872 = cuv_dy;
                let _e873 = textureSampleGrad(tex_close_tb_f_tex, tex_close_tb_f_smp, _e870, _e871, _e872);
                tb_f = _e873.xy;
                let _e876 = sky;
                let _e879 = sky;
                let _e883 = sky;
                let _e886 = sky;
                let _e890 = am_f;
                base_f = mix((_e876.close_dense_col.xyz * _e879.close_dense_col.w), (_e883.close_thin_col.xyz * _e886.close_thin_col.w), vec3(_e890));
                let _e894 = sky;
                let _e897 = sky;
                let _e901 = back_phase;
                let _e904 = ad_f;
                back_f = (((_e894.close_back_col.xyz * _e897.close_intens.x) * _e901) * (1f - _e904.y));
                let _e909 = sky;
                let _e912 = sky;
                let _e916 = top_phase;
                let _e918 = tb_f;
                let _e920 = top_mask_pow;
                top_f = (((_e909.close_top_col.xyz * _e912.close_intens.y) * _e916) * pow(_e918.x, _e920));
                let _e924 = sky;
                let _e927 = sky;
                let _e933 = sun_wrap;
                let _e934 = sky;
                let _e944 = tb_f;
                let _e946 = bot_mask_pow;
                bot_f = (((_e924.close_bot_col.xyz * _e927.close_intens.z) * mix(0.28f, 1f, pow(_e933, max((_e934.close_bot_col.w * 0.5f), 0.5f)))) * pow(_e944.y, _e946));
                let _e950 = base_f;
                let _e951 = back_f;
                let _e953 = top_f;
                let _e955 = bot_f;
                lit_f = (((_e950 + _e951) + _e953) + _e955);
                let _e960 = ad_f;
                let _e963 = alpha_curve;
                let _e965 = sky;
                ca_f = (pow(smoothstep(0.03f, 0.96f, _e960.x), _e963) * _e965.close_layers.x);
                let _e970 = az;
                let _e971 = sky;
                let _e976 = elev_v;
                cuv_b = vec2<f32>(fract((_e970 + _e971.close_layers.w)), _e976);
                let _e979 = cuv_b;
                let _e980 = cuv_dx;
                let _e981 = cuv_dy;
                let _e982 = textureSampleGrad(tex_close_ad_b_tex, tex_close_ad_b_smp, _e979, _e980, _e981);
                ad_b = _e982.xy;
                let _e985 = cuv_b;
                let _e986 = cuv_dx;
                let _e987 = cuv_dy;
                let _e988 = textureSampleGrad(tex_close_am_b_tex, tex_close_am_b_smp, _e985, _e986, _e987);
                am_b = _e988.x;
                let _e991 = cuv_b;
                let _e992 = cuv_dx;
                let _e993 = cuv_dy;
                let _e994 = textureSampleGrad(tex_close_tb_b_tex, tex_close_tb_b_smp, _e991, _e992, _e993);
                tb_b = _e994.xy;
                let _e997 = sky;
                let _e1000 = sky;
                let _e1004 = sky;
                let _e1007 = sky;
                let _e1011 = am_b;
                base_b = mix((_e997.close_back_dense_col.xyz * _e1000.close_dense_col.w), (_e1004.close_back_thin_col.xyz * _e1007.close_thin_col.w), vec3(_e1011));
                let _e1015 = sky;
                let _e1018 = sky;
                let _e1024 = back_phase;
                let _e1027 = ad_b;
                back_b = ((((_e1015.close_back_col.xyz * _e1018.close_intens.x) * 0.5f) * _e1024) * (1f - _e1027.y));
                let _e1032 = sky;
                let _e1035 = sky;
                let _e1041 = top_phase;
                let _e1043 = tb_b;
                let _e1045 = top_mask_pow;
                top_b = ((((_e1032.close_top_col.xyz * _e1035.close_intens.y) * 0.5f) * _e1041) * pow(_e1043.x, _e1045));
                let _e1049 = sky;
                let _e1052 = sky;
                let _e1058 = sun_wrap;
                let _e1059 = sky;
                let _e1069 = tb_b;
                let _e1071 = bot_mask_pow;
                bot_b = (((_e1049.close_back_bot_col.xyz * _e1052.close_back_thin_col.w) * mix(0.28f, 1f, pow(_e1058, max((_e1059.close_back_bot_col.w * 0.5f), 0.5f)))) * pow(_e1069.y, _e1071));
                let _e1075 = base_b;
                let _e1076 = back_b;
                let _e1078 = top_b;
                let _e1080 = bot_b;
                lit_b = (((_e1075 + _e1076) + _e1078) + _e1080);
                let _e1085 = ad_b;
                let _e1088 = alpha_curve;
                let _e1090 = sky;
                ca_b = (pow(smoothstep(0.03f, 0.96f, _e1085.x), _e1088) * _e1090.close_layers.y);
                let _e1097 = V;
                let _e1100 = sky;
                let _e1103 = sky;
                let _e1106 = V;
                h_fade = (smoothstep(0.03f, 0.22f, _e1097.y) * mix(_e1100.close_masks.w, _e1103.close_masks.z, clamp((_e1106.y * 2.5f), 0f, 1f)));
                let _e1116 = ca_f;
                let _e1117 = h_fade;
                ca_f_h = clamp((_e1116 * _e1117), 0f, 1f);
                let _e1123 = ca_b;
                let _e1124 = h_fade;
                ca_b_h = clamp((_e1123 * _e1124), 0f, 1f);
                let _e1130 = ca_f_h;
                let _e1131 = ca_b_h;
                let _e1133 = ca_f_h;
                close_a = clamp((_e1130 + (_e1131 * (1f - _e1133))), 0f, 1f);
                let _e1141 = lit_f;
                let _e1142 = ca_f_h;
                let _e1144 = lit_b;
                let _e1145 = ca_b_h;
                let _e1148 = ca_f_h;
                close_premul = ((_e1141 * _e1142) + ((_e1144 * _e1145) * (1f - _e1148)));
                let _e1153 = close_a;
                if (_e1153 > 0.001f) {
                    {
                        let _e1156 = close_premul;
                        let _e1157 = acc_premul;
                        let _e1159 = close_a;
                        acc_premul = (_e1156 + (_e1157 * (1f - _e1159)));
                        let _e1163 = close_a;
                        let _e1164 = acc_a;
                        let _e1166 = close_a;
                        acc_a = (_e1163 + (_e1164 * (1f - _e1166)));
                    }
                }
            }
        }
        let _e1170 = sky;
        f_start = _e1170.fog_color.w;
        let _e1174 = sky;
        let _e1177 = f_start;
        f_end = max(_e1174.fog_sky.x, (_e1177 + 0.1f));
        let _e1182 = V;
        let _e1184 = f_start;
        let _e1186 = f_end;
        let _e1187 = f_start;
        ft = clamp(((_e1182.y - _e1184) / (_e1186 - _e1187)), 0f, 1f);
        let _e1198 = V;
        below_h = (1f - smoothstep(-0.008f, 0.015f, _e1198.y));
        let _e1204 = ft;
        let _e1205 = ft;
        let _e1209 = ft;
        let _e1214 = sky;
        let _e1218 = below_h;
        fog_a = clamp(max(((1f - ((_e1204 * _e1205) * (3f - (2f * _e1209)))) * _e1214.fog_sky.y), _e1218), 0f, 1f);
        let _e1224 = V;
        let _e1225 = sky;
        let _e1233 = sky;
        scatter = pow(clamp(dot(_e1224, normalize(_e1225.sun_dir.xyz)), 0f, 1f), max(_e1233.fog_scatter.w, 1f));
        let _e1240 = sky;
        let _e1243 = sky;
        let _e1246 = scatter;
        fog_rgb = mix(_e1240.fog_color.xyz, _e1243.fog_scatter.xyz, vec3(f32(_e1246)));
        let _e1251 = fog_a;
        if (_e1251 > 0.001f) {
            {
                let _e1254 = fog_rgb;
                let _e1255 = fog_a;
                let _e1257 = acc_premul;
                let _e1259 = fog_a;
                acc_premul = ((_e1254 * _e1255) + (_e1257 * (1f - _e1259)));
                let _e1263 = fog_a;
                let _e1264 = acc_a;
                let _e1266 = fog_a;
                acc_a = (_e1263 + (_e1264 * (1f - _e1266)));
            }
        }
    }
    let _e1270 = sky;
    sky_sat_1 = clamp(_e1270.close_back_dense_col.w, 0f, 2f);
    let _e1277 = mode;
    if (_e1277 == 2i) {
        {
            let _e1280 = acc_premul;
            let _e1281 = base_lin_rgb;
            let _e1283 = acc_a;
            combined = (_e1280 + (_e1281 * (1f - _e1283)));
            let _e1288 = combined;
            c_luma = dot(_e1288, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1295 = c_luma;
            let _e1297 = combined;
            let _e1298 = sky_sat_1;
            combined = max(mix(vec3(_e1295), _e1297, vec3(_e1298)), vec3(0f));
            let _e1304 = combined;
            let _e1305 = out_rgb(_e1304);
            out_color = vec4<f32>(_e1305.x, _e1305.y, _e1305.z, 1f);
            return;
        }
    }
    let _e1311 = acc_a;
    if (_e1311 > 0.0001f) {
        let _e1314 = acc_premul;
        let _e1315 = acc_a;
        local_3 = (_e1314 / vec3(_e1315));
    } else {
        local_3 = vec3(0f);
    }
    let _e1321 = local_3;
    straight_rgb = _e1321;
    let _e1323 = straight_rgb;
    acc_luma = dot(_e1323, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e1330 = acc_luma;
    let _e1332 = straight_rgb;
    let _e1333 = sky_sat_1;
    straight_rgb = max(mix(vec3(_e1330), _e1332, vec3(_e1333)), vec3(0f));
    let _e1339 = straight_rgb;
    let _e1340 = out_rgb(_e1339);
    enc = _e1340;
    let _e1342 = enc;
    let _e1343 = acc_a;
    let _e1344 = (_e1342 * _e1343);
    let _e1345 = acc_a;
    out_color = vec4<f32>(_e1344.x, _e1344.y, _e1344.z, _e1345);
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
