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
                let _e578 = plane_uv;
                let _e581 = sky;
                uv_b_diff = ((_e578 * 5f) + (_e581.far_scroll.zw * 0.4f));
                let _e588 = plane_uv;
                let _e591 = sky;
                let _e595 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e588 * 1.01f) + _e591.far_scroll.zw));
                mb1_ = _e595.x;
                let _e598 = plane_uv;
                let _e601 = sky;
                let _e605 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e598 * 3.2f) + _e601.far_scroll.zw));
                mb2_ = _e605.x;
                let _e608 = uv_b_diff;
                let _e609 = textureSample(tex_far_back_tex, tex_far_back_smp, _e608);
                let _e612 = mb1_;
                let _e613 = mb2_;
                raw_b = (_e609.x * (0.5f * (_e612 + _e613)));
                let _e618 = raw_b;
                let _e620 = sky;
                dens_b = clamp(((_e618 - (1f - _e620.far_params.w)) * 1.8f), 0f, 1f);
                let _e631 = sky;
                far_exp = clamp((_e631.far_thin.w * 0.03f), 0.35f, 3f);
                let _e640 = dens_b;
                let _e641 = far_exp;
                let _e643 = sky;
                let _e646 = sky;
                let _e649 = horizon_t;
                let _e652 = horizon_t;
                alpha_b = (((pow(_e640, _e641) * mix(_e643.far_back_thin.w, _e646.far_back_dense.w, _e649)) * _e652) * 0.55f);
                let _e657 = sky;
                let _e660 = sky;
                let _e664 = sky;
                let _e667 = dens_b;
                col_b = mix((_e657.far_back_thin.xyz * _e660.far_dense.w), _e664.far_back_dense.xyz, vec3(_e667));
                let _e671 = plane_uv;
                let _e674 = sky;
                uv_f_diff = ((_e671 * 5f) + (_e674.far_scroll.xy * 0.4f));
                let _e681 = plane_uv;
                let _e684 = sky;
                let _e688 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e681 * 1.01f) + _e684.far_scroll.xy));
                mf1_ = _e688.x;
                let _e691 = plane_uv;
                let _e694 = sky;
                let _e698 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e691 * 3.2f) + _e694.far_scroll.xy));
                mf2_ = _e698.x;
                let _e701 = uv_f_diff;
                let _e702 = textureSample(tex_far_front_tex, tex_far_front_smp, _e701);
                let _e705 = mf1_;
                let _e706 = mf2_;
                raw_f = (_e702.x * (0.5f * (_e705 + _e706)));
                let _e711 = raw_f;
                let _e713 = sky;
                dens_f = clamp(((_e711 - (1f - _e713.far_params.z)) * 1.8f), 0f, 1f);
                let _e724 = dens_f;
                let _e725 = far_exp;
                let _e727 = sky;
                let _e730 = sky;
                let _e733 = horizon_t;
                let _e736 = horizon_t;
                alpha_f = (((pow(_e724, _e725) * mix(_e727.far_params.y, _e730.far_params.x, _e733)) * _e736) * 0.65f);
                let _e741 = sky;
                let _e744 = sky;
                let _e748 = sky;
                let _e751 = dens_f;
                col_f = mix((_e741.far_thin.xyz * _e744.far_dense.w), _e748.far_dense.xyz, vec3(_e751));
                let _e755 = alpha_f;
                let _e756 = alpha_b;
                let _e758 = alpha_f;
                far_a = clamp((_e755 + (_e756 * (1f - _e758))), 0f, 1f);
                let _e766 = col_f;
                let _e767 = alpha_f;
                let _e769 = col_b;
                let _e770 = alpha_b;
                let _e773 = alpha_f;
                far_premul = ((_e766 * _e767) + ((_e769 * _e770) * (1f - _e773)));
                let _e778 = far_a;
                if (_e778 > 0.001f) {
                    {
                        let _e781 = far_premul;
                        let _e782 = acc_premul;
                        let _e784 = far_a;
                        acc_premul = (_e781 + (_e782 * (1f - _e784)));
                        let _e788 = far_a;
                        let _e789 = acc_a;
                        let _e791 = far_a;
                        acc_a = (_e788 + (_e789 * (1f - _e791)));
                    }
                }
                let _e796 = V;
                let _e798 = V;
                az = (1f - ((atan2(_e796.z, _e798.x) / kTwoPi) + 0.5f));
                let _e807 = V;
                elev_v = clamp((1f - (asin(clamp(_e807.y, 0f, 1f)) / 1.5707964f)), 0.002f, 0.996f);
                let _e822 = az;
                let _e823 = dpdx(_e822);
                let _e829 = elev_v;
                let _e830 = dpdx(_e829);
                cuv_dx = vec2<f32>((fract((_e823 + 0.5f)) - 0.5f), _e830);
                let _e833 = az;
                let _e834 = dpdy(_e833);
                let _e840 = elev_v;
                let _e841 = dpdy(_e840);
                cuv_dy = vec2<f32>((fract((_e834 + 0.5f)) - 0.5f), _e841);
                let _e844 = V;
                let _e845 = D;
                sun_dot = clamp(dot(_e844, _e845), 0f, 1f);
                let _e851 = V;
                let _e852 = D;
                sun_wrap = clamp(((dot(_e851, _e852) * 0.5f) + 0.5f), 0f, 1f);
                let _e862 = sun_dot;
                let _e863 = sky;
                back_phase = pow(_e862, max(_e863.close_back_col.w, 0.5f));
                let _e872 = sun_wrap;
                let _e873 = sky;
                top_phase = mix(0.32f, 1f, pow(_e872, max((_e873.close_top_col.w * 0.5f), 0.5f)));
                let _e883 = sky;
                top_mask_pow = max(_e883.close_masks.x, 0.25f);
                let _e889 = sky;
                bot_mask_pow = max(_e889.close_masks.y, 0.25f);
                let _e895 = sky;
                alpha_curve = clamp((_e895.close_intens.w * 0.1f), 0.45f, 2.2f);
                let _e904 = az;
                let _e905 = sky;
                let _e910 = elev_v;
                cuv_f = vec2<f32>(fract((_e904 + _e905.close_layers.z)), _e910);
                let _e913 = cuv_f;
                let _e914 = cuv_dx;
                let _e915 = cuv_dy;
                let _e916 = textureSampleGrad(tex_close_ad_f_tex, tex_close_ad_f_smp, _e913, _e914, _e915);
                ad_f = _e916.xy;
                let _e919 = cuv_f;
                let _e920 = cuv_dx;
                let _e921 = cuv_dy;
                let _e922 = textureSampleGrad(tex_close_am_f_tex, tex_close_am_f_smp, _e919, _e920, _e921);
                am_f = _e922.x;
                let _e925 = cuv_f;
                let _e926 = cuv_dx;
                let _e927 = cuv_dy;
                let _e928 = textureSampleGrad(tex_close_tb_f_tex, tex_close_tb_f_smp, _e925, _e926, _e927);
                tb_f = _e928.xy;
                let _e931 = sky;
                let _e934 = sky;
                let _e938 = sky;
                let _e941 = sky;
                let _e945 = am_f;
                base_f = mix((_e931.close_dense_col.xyz * _e934.close_dense_col.w), (_e938.close_thin_col.xyz * _e941.close_thin_col.w), vec3(_e945));
                let _e949 = sky;
                let _e952 = sky;
                let _e956 = back_phase;
                let _e959 = ad_f;
                back_f = (((_e949.close_back_col.xyz * _e952.close_intens.x) * _e956) * (1f - _e959.y));
                let _e964 = sky;
                let _e967 = sky;
                let _e971 = top_phase;
                let _e973 = tb_f;
                let _e975 = top_mask_pow;
                top_f = (((_e964.close_top_col.xyz * _e967.close_intens.y) * _e971) * pow(_e973.x, _e975));
                let _e979 = sky;
                let _e982 = sky;
                let _e988 = sun_wrap;
                let _e989 = sky;
                let _e999 = tb_f;
                let _e1001 = bot_mask_pow;
                bot_f = (((_e979.close_bot_col.xyz * _e982.close_intens.z) * mix(0.28f, 1f, pow(_e988, max((_e989.close_bot_col.w * 0.5f), 0.5f)))) * pow(_e999.y, _e1001));
                let _e1005 = base_f;
                let _e1006 = back_f;
                let _e1008 = top_f;
                let _e1010 = bot_f;
                lit_f = (((_e1005 + _e1006) + _e1008) + _e1010);
                let _e1015 = ad_f;
                let _e1018 = alpha_curve;
                let _e1020 = sky;
                ca_f = (pow(smoothstep(0.03f, 0.96f, _e1015.x), _e1018) * _e1020.close_layers.x);
                let _e1025 = az;
                let _e1026 = sky;
                let _e1031 = elev_v;
                cuv_b = vec2<f32>(fract((_e1025 + _e1026.close_layers.w)), _e1031);
                let _e1034 = cuv_b;
                let _e1035 = cuv_dx;
                let _e1036 = cuv_dy;
                let _e1037 = textureSampleGrad(tex_close_ad_b_tex, tex_close_ad_b_smp, _e1034, _e1035, _e1036);
                ad_b = _e1037.xy;
                let _e1040 = cuv_b;
                let _e1041 = cuv_dx;
                let _e1042 = cuv_dy;
                let _e1043 = textureSampleGrad(tex_close_am_b_tex, tex_close_am_b_smp, _e1040, _e1041, _e1042);
                am_b = _e1043.x;
                let _e1046 = cuv_b;
                let _e1047 = cuv_dx;
                let _e1048 = cuv_dy;
                let _e1049 = textureSampleGrad(tex_close_tb_b_tex, tex_close_tb_b_smp, _e1046, _e1047, _e1048);
                tb_b = _e1049.xy;
                let _e1052 = sky;
                let _e1055 = sky;
                let _e1059 = sky;
                let _e1062 = sky;
                let _e1066 = am_b;
                base_b = mix((_e1052.close_back_dense_col.xyz * _e1055.close_dense_col.w), (_e1059.close_back_thin_col.xyz * _e1062.close_thin_col.w), vec3(_e1066));
                let _e1070 = sky;
                let _e1073 = sky;
                let _e1077 = back_phase;
                let _e1080 = ad_b;
                back_b = (((_e1070.close_back_col.xyz * _e1073.close_intens.x) * _e1077) * (1f - _e1080.y));
                let _e1085 = sky;
                let _e1088 = sky;
                let _e1092 = top_phase;
                let _e1094 = tb_b;
                let _e1096 = top_mask_pow;
                top_b = (((_e1085.close_top_col.xyz * _e1088.close_intens.y) * _e1092) * pow(_e1094.x, _e1096));
                let _e1100 = sky;
                let _e1103 = sky;
                let _e1109 = sun_wrap;
                let _e1110 = sky;
                let _e1120 = tb_b;
                let _e1122 = bot_mask_pow;
                bot_b = (((_e1100.close_back_bot_col.xyz * _e1103.close_back_thin_col.w) * mix(0.28f, 1f, pow(_e1109, max((_e1110.close_back_bot_col.w * 0.5f), 0.5f)))) * pow(_e1120.y, _e1122));
                let _e1126 = base_b;
                let _e1127 = back_b;
                let _e1129 = top_b;
                let _e1131 = bot_b;
                lit_b = (((_e1126 + _e1127) + _e1129) + _e1131);
                let _e1136 = ad_b;
                let _e1139 = alpha_curve;
                let _e1141 = sky;
                ca_b = (pow(smoothstep(0.03f, 0.96f, _e1136.x), _e1139) * _e1141.close_layers.y);
                let _e1149 = V;
                let _e1152 = sky;
                let _e1155 = sky;
                let _e1158 = V;
                h_fade = (smoothstep(-0.005f, 0.16f, _e1149.y) * mix(_e1152.close_masks.w, _e1155.close_masks.z, clamp((_e1158.y * 2.5f), 0f, 1f)));
                let _e1168 = ca_f;
                let _e1169 = h_fade;
                ca_f_h = clamp((_e1168 * _e1169), 0f, 1f);
                let _e1175 = ca_b;
                let _e1176 = h_fade;
                ca_b_h = clamp((_e1175 * _e1176), 0f, 1f);
                let _e1182 = ca_f_h;
                let _e1183 = ca_b_h;
                let _e1185 = ca_f_h;
                close_a = clamp((_e1182 + (_e1183 * (1f - _e1185))), 0f, 1f);
                let _e1193 = lit_f;
                let _e1194 = ca_f_h;
                let _e1196 = lit_b;
                let _e1197 = ca_b_h;
                let _e1200 = ca_f_h;
                close_premul = ((_e1193 * _e1194) + ((_e1196 * _e1197) * (1f - _e1200)));
                let _e1205 = close_a;
                if (_e1205 > 0.001f) {
                    {
                        let _e1208 = close_premul;
                        let _e1209 = acc_premul;
                        let _e1211 = close_a;
                        acc_premul = (_e1208 + (_e1209 * (1f - _e1211)));
                        let _e1215 = close_a;
                        let _e1216 = acc_a;
                        let _e1218 = close_a;
                        acc_a = (_e1215 + (_e1216 * (1f - _e1218)));
                    }
                }
            }
        }
        let _e1222 = sky;
        f_start = min(_e1222.fog_color.w, -0.01f);
        let _e1229 = sky;
        let _e1232 = f_start;
        f_end = max(_e1229.fog_sky.x, max((_e1232 + 0.12f), 0.14f));
        let _e1239 = V;
        let _e1241 = f_start;
        let _e1243 = f_end;
        let _e1244 = f_start;
        ft = clamp(((_e1239.y - _e1241) / (_e1243 - _e1244)), 0f, 1f);
        let _e1252 = ft;
        let _e1253 = ft;
        let _e1257 = ft;
        let _e1262 = sky;
        skirt_a = ((1f - ((_e1252 * _e1253) * (3f - (2f * _e1257)))) * clamp(_e1262.fog_sky.y, 0f, 1f));
        let _e1274 = V;
        let _e1278 = sky;
        below_h = ((1f - smoothstep(-0.02f, 0f, _e1274.y)) * clamp(_e1278.fog_sky.y, 0f, 1f));
        let _e1286 = skirt_a;
        let _e1287 = below_h;
        fog_a = clamp(max(_e1286, _e1287), 0f, 1f);
        let _e1293 = V;
        let _e1294 = sky;
        let _e1302 = sky;
        scatter = pow(clamp(dot(_e1293, normalize(_e1294.sun_dir.xyz)), 0f, 1f), max(_e1302.fog_scatter.w, 1f));
        let _e1309 = sky;
        let _e1312 = sky;
        let _e1315 = scatter;
        fog_rgb = mix(_e1309.fog_color.xyz, _e1312.fog_scatter.xyz, vec3(f32(_e1315)));
        let _e1320 = fog_a;
        if (_e1320 > 0.001f) {
            {
                let _e1323 = fog_rgb;
                let _e1324 = fog_a;
                let _e1326 = acc_premul;
                let _e1328 = fog_a;
                acc_premul = ((_e1323 * _e1324) + (_e1326 * (1f - _e1328)));
                let _e1332 = fog_a;
                let _e1333 = acc_a;
                let _e1335 = fog_a;
                acc_a = (_e1332 + (_e1333 * (1f - _e1335)));
            }
        }
    }
    let _e1339 = sky;
    sky_sat_1 = clamp(_e1339.close_back_dense_col.w, 0f, 2f);
    let _e1346 = mode;
    if (_e1346 == 2i) {
        {
            let _e1349 = acc_premul;
            let _e1350 = base_lin_rgb;
            let _e1352 = acc_a;
            combined = (_e1349 + (_e1350 * (1f - _e1352)));
            let _e1357 = combined;
            c_luma = dot(_e1357, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1364 = c_luma;
            let _e1366 = combined;
            let _e1367 = sky_sat_1;
            combined = max(mix(vec3(_e1364), _e1366, vec3(_e1367)), vec3(0f));
            let _e1373 = combined;
            let _e1374 = out_rgb(_e1373);
            out_color = vec4<f32>(_e1374.x, _e1374.y, _e1374.z, 1f);
            return;
        }
    }
    let _e1380 = acc_a;
    if (_e1380 > 0.0001f) {
        let _e1383 = acc_premul;
        let _e1384 = acc_a;
        local_3 = (_e1383 / vec3(_e1384));
    } else {
        local_3 = vec3(0f);
    }
    let _e1390 = local_3;
    straight_rgb = _e1390;
    let _e1392 = straight_rgb;
    acc_luma = dot(_e1392, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e1399 = acc_luma;
    let _e1401 = straight_rgb;
    let _e1402 = sky_sat_1;
    straight_rgb = max(mix(vec3(_e1399), _e1401, vec3(_e1402)), vec3(0f));
    let _e1408 = straight_rgb;
    let _e1409 = out_rgb(_e1408);
    enc = _e1409;
    let _e1411 = enc;
    let _e1412 = acc_a;
    let _e1413 = (_e1411 * _e1412);
    let _e1414 = acc_a;
    out_color = vec4<f32>(_e1413.x, _e1413.y, _e1413.z, _e1414);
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
