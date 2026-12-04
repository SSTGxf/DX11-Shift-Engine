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
    var uv_b_diff: vec2<f32>;
    var mb1_: f32;
    var mb2_: f32;
    var raw_b: f32;
    var dens_b: f32;
    var far_exp: f32;
    var local_3: f32;
    var alpha_b: f32;
    var col_b: vec3<f32>;
    var uv_f_diff: vec2<f32>;
    var mf1_: f32;
    var mf2_: f32;
    var raw_f: f32;
    var dens_f: f32;
    var local_4: f32;
    var alpha_f: f32;
    var col_f: vec3<f32>;
    var far_a: f32;
    var far_premul: vec3<f32>;
    var az: f32;
    var elev_v: f32;
    var cuv_dx: vec2<f32>;
    var cuv_dy: vec2<f32>;
    var cuv_f: vec2<f32>;
    var cuv_b: vec2<f32>;
    var ad_f: vec2<f32>;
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
    var lit_f: vec3<f32> = vec3(0f);
    var ca_f: f32 = 0f;
    var am_f: f32;
    var tb_f: vec2<f32>;
    var base_f: vec3<f32>;
    var back_f: vec3<f32>;
    var top_f: vec3<f32>;
    var bot_f: vec3<f32>;
    var lit_b: vec3<f32> = vec3(0f);
    var ca_b: f32 = 0f;
    var am_b: f32;
    var tb_b: vec2<f32>;
    var base_b: vec3<f32>;
    var back_b: vec3<f32>;
    var top_b: vec3<f32>;
    var bot_b: vec3<f32>;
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
    var local_5: vec3<f32>;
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
                if (_e640 > 0.001f) {
                    let _e643 = dens_b;
                    let _e644 = far_exp;
                    let _e646 = sky;
                    let _e649 = sky;
                    let _e652 = horizon_t;
                    let _e655 = horizon_t;
                    local_3 = (((pow(_e643, _e644) * mix(_e646.far_back_thin.w, _e649.far_back_dense.w, _e652)) * _e655) * 0.55f);
                } else {
                    local_3 = 0f;
                }
                let _e661 = local_3;
                alpha_b = _e661;
                let _e663 = sky;
                let _e666 = sky;
                let _e670 = sky;
                let _e673 = dens_b;
                col_b = mix((_e663.far_back_thin.xyz * _e666.far_dense.w), _e670.far_back_dense.xyz, vec3(_e673));
                let _e677 = plane_uv;
                let _e680 = sky;
                uv_f_diff = ((_e677 * 5f) + (_e680.far_scroll.xy * 0.4f));
                let _e687 = plane_uv;
                let _e690 = sky;
                let _e694 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e687 * 1.01f) + _e690.far_scroll.xy));
                mf1_ = _e694.x;
                let _e697 = plane_uv;
                let _e700 = sky;
                let _e704 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e697 * 3.2f) + _e700.far_scroll.xy));
                mf2_ = _e704.x;
                let _e707 = uv_f_diff;
                let _e708 = textureSample(tex_far_front_tex, tex_far_front_smp, _e707);
                let _e711 = mf1_;
                let _e712 = mf2_;
                raw_f = (_e708.x * (0.5f * (_e711 + _e712)));
                let _e717 = raw_f;
                let _e719 = sky;
                dens_f = clamp(((_e717 - (1f - _e719.far_params.z)) * 1.8f), 0f, 1f);
                let _e730 = dens_f;
                if (_e730 > 0.001f) {
                    let _e733 = dens_f;
                    let _e734 = far_exp;
                    let _e736 = sky;
                    let _e739 = sky;
                    let _e742 = horizon_t;
                    let _e745 = horizon_t;
                    local_4 = (((pow(_e733, _e734) * mix(_e736.far_params.y, _e739.far_params.x, _e742)) * _e745) * 0.65f);
                } else {
                    local_4 = 0f;
                }
                let _e751 = local_4;
                alpha_f = _e751;
                let _e753 = sky;
                let _e756 = sky;
                let _e760 = sky;
                let _e763 = dens_f;
                col_f = mix((_e753.far_thin.xyz * _e756.far_dense.w), _e760.far_dense.xyz, vec3(_e763));
                let _e767 = alpha_f;
                let _e768 = alpha_b;
                let _e770 = alpha_f;
                far_a = clamp((_e767 + (_e768 * (1f - _e770))), 0f, 1f);
                let _e778 = col_f;
                let _e779 = alpha_f;
                let _e781 = col_b;
                let _e782 = alpha_b;
                let _e785 = alpha_f;
                far_premul = ((_e778 * _e779) + ((_e781 * _e782) * (1f - _e785)));
                let _e790 = far_a;
                if (_e790 > 0.001f) {
                    {
                        let _e793 = far_premul;
                        let _e794 = acc_premul;
                        let _e796 = far_a;
                        acc_premul = (_e793 + (_e794 * (1f - _e796)));
                        let _e800 = far_a;
                        let _e801 = acc_a;
                        let _e803 = far_a;
                        acc_a = (_e800 + (_e801 * (1f - _e803)));
                    }
                }
                let _e808 = V;
                let _e810 = V;
                az = (1f - ((atan2(_e808.z, _e810.x) / kTwoPi) + 0.5f));
                let _e819 = V;
                elev_v = clamp((1f - (asin(clamp(_e819.y, 0f, 1f)) / 1.5707964f)), 0.002f, 0.996f);
                let _e834 = az;
                let _e835 = dpdx(_e834);
                let _e841 = elev_v;
                let _e842 = dpdx(_e841);
                cuv_dx = vec2<f32>((fract((_e835 + 0.5f)) - 0.5f), _e842);
                let _e845 = az;
                let _e846 = dpdy(_e845);
                let _e852 = elev_v;
                let _e853 = dpdy(_e852);
                cuv_dy = vec2<f32>((fract((_e846 + 0.5f)) - 0.5f), _e853);
                let _e856 = az;
                let _e857 = sky;
                let _e862 = elev_v;
                cuv_f = vec2<f32>(fract((_e856 + _e857.close_layers.z)), _e862);
                let _e865 = az;
                let _e866 = sky;
                let _e871 = elev_v;
                cuv_b = vec2<f32>(fract((_e865 + _e866.close_layers.w)), _e871);
                let _e874 = cuv_f;
                let _e875 = cuv_dx;
                let _e876 = cuv_dy;
                let _e877 = textureSampleGrad(tex_close_ad_f_tex, tex_close_ad_f_smp, _e874, _e875, _e876);
                ad_f = _e877.xy;
                let _e880 = cuv_b;
                let _e881 = cuv_dx;
                let _e882 = cuv_dy;
                let _e883 = textureSampleGrad(tex_close_ad_b_tex, tex_close_ad_b_smp, _e880, _e881, _e882);
                ad_b = _e883.xy;
                let _e886 = ad_f;
                let _e890 = sky;
                has_f = ((_e886.x > 0.03f) && (_e890.close_layers.x > 0.001f));
                let _e897 = ad_b;
                let _e901 = sky;
                has_b = ((_e897.x > 0.03f) && (_e901.close_layers.y > 0.001f));
                let _e908 = has_f;
                let _e909 = has_b;
                if (_e908 || _e909) {
                    {
                        let _e911 = V;
                        let _e912 = D;
                        sun_dot = clamp(dot(_e911, _e912), 0f, 1f);
                        let _e918 = V;
                        let _e919 = D;
                        sun_wrap = clamp(((dot(_e918, _e919) * 0.5f) + 0.5f), 0f, 1f);
                        let _e929 = sun_dot;
                        let _e930 = sky;
                        back_phase = pow(_e929, max(_e930.close_back_col.w, 0.5f));
                        let _e939 = sun_wrap;
                        let _e940 = sky;
                        top_phase = mix(0.32f, 1f, pow(_e939, max((_e940.close_top_col.w * 0.5f), 0.5f)));
                        let _e950 = sky;
                        top_mask_pow = max(_e950.close_masks.x, 0.25f);
                        let _e956 = sky;
                        bot_mask_pow = max(_e956.close_masks.y, 0.25f);
                        let _e962 = sky;
                        alpha_curve = clamp((_e962.close_intens.w * 0.1f), 0.45f, 2.2f);
                        let _e976 = has_f;
                        if _e976 {
                            {
                                let _e977 = cuv_f;
                                let _e978 = cuv_dx;
                                let _e979 = cuv_dy;
                                let _e980 = textureSampleGrad(tex_close_am_f_tex, tex_close_am_f_smp, _e977, _e978, _e979);
                                am_f = _e980.x;
                                let _e983 = cuv_f;
                                let _e984 = cuv_dx;
                                let _e985 = cuv_dy;
                                let _e986 = textureSampleGrad(tex_close_tb_f_tex, tex_close_tb_f_smp, _e983, _e984, _e985);
                                tb_f = _e986.xy;
                                let _e989 = sky;
                                let _e992 = sky;
                                let _e996 = sky;
                                let _e999 = sky;
                                let _e1003 = am_f;
                                base_f = mix((_e989.close_dense_col.xyz * _e992.close_dense_col.w), (_e996.close_thin_col.xyz * _e999.close_thin_col.w), vec3(_e1003));
                                let _e1007 = sky;
                                let _e1010 = sky;
                                let _e1014 = back_phase;
                                let _e1017 = ad_f;
                                back_f = (((_e1007.close_back_col.xyz * _e1010.close_intens.x) * _e1014) * (1f - _e1017.y));
                                let _e1022 = sky;
                                let _e1025 = sky;
                                let _e1029 = top_phase;
                                let _e1031 = tb_f;
                                let _e1033 = top_mask_pow;
                                top_f = (((_e1022.close_top_col.xyz * _e1025.close_intens.y) * _e1029) * pow(_e1031.x, _e1033));
                                let _e1037 = sky;
                                let _e1040 = sky;
                                let _e1046 = sun_wrap;
                                let _e1047 = sky;
                                let _e1057 = tb_f;
                                let _e1059 = bot_mask_pow;
                                bot_f = (((_e1037.close_bot_col.xyz * _e1040.close_intens.z) * mix(0.28f, 1f, pow(_e1046, max((_e1047.close_bot_col.w * 0.5f), 0.5f)))) * pow(_e1057.y, _e1059));
                                let _e1063 = base_f;
                                let _e1064 = back_f;
                                let _e1066 = top_f;
                                let _e1068 = bot_f;
                                lit_f = (((_e1063 + _e1064) + _e1066) + _e1068);
                                let _e1072 = ad_f;
                                let _e1075 = alpha_curve;
                                let _e1077 = sky;
                                ca_f = (pow(smoothstep(0.03f, 0.96f, _e1072.x), _e1075) * _e1077.close_layers.x);
                            }
                        }
                        let _e1086 = has_b;
                        if _e1086 {
                            {
                                let _e1087 = cuv_b;
                                let _e1088 = cuv_dx;
                                let _e1089 = cuv_dy;
                                let _e1090 = textureSampleGrad(tex_close_am_b_tex, tex_close_am_b_smp, _e1087, _e1088, _e1089);
                                am_b = _e1090.x;
                                let _e1093 = cuv_b;
                                let _e1094 = cuv_dx;
                                let _e1095 = cuv_dy;
                                let _e1096 = textureSampleGrad(tex_close_tb_b_tex, tex_close_tb_b_smp, _e1093, _e1094, _e1095);
                                tb_b = _e1096.xy;
                                let _e1099 = sky;
                                let _e1102 = sky;
                                let _e1106 = sky;
                                let _e1109 = sky;
                                let _e1113 = am_b;
                                base_b = mix((_e1099.close_back_dense_col.xyz * _e1102.close_dense_col.w), (_e1106.close_back_thin_col.xyz * _e1109.close_thin_col.w), vec3(_e1113));
                                let _e1117 = sky;
                                let _e1120 = sky;
                                let _e1124 = back_phase;
                                let _e1127 = ad_b;
                                back_b = (((_e1117.close_back_col.xyz * _e1120.close_intens.x) * _e1124) * (1f - _e1127.y));
                                let _e1132 = sky;
                                let _e1135 = sky;
                                let _e1139 = top_phase;
                                let _e1141 = tb_b;
                                let _e1143 = top_mask_pow;
                                top_b = (((_e1132.close_top_col.xyz * _e1135.close_intens.y) * _e1139) * pow(_e1141.x, _e1143));
                                let _e1147 = sky;
                                let _e1150 = sky;
                                let _e1156 = sun_wrap;
                                let _e1157 = sky;
                                let _e1167 = tb_b;
                                let _e1169 = bot_mask_pow;
                                bot_b = (((_e1147.close_back_bot_col.xyz * _e1150.close_back_thin_col.w) * mix(0.28f, 1f, pow(_e1156, max((_e1157.close_back_bot_col.w * 0.5f), 0.5f)))) * pow(_e1167.y, _e1169));
                                let _e1173 = base_b;
                                let _e1174 = back_b;
                                let _e1176 = top_b;
                                let _e1178 = bot_b;
                                lit_b = (((_e1173 + _e1174) + _e1176) + _e1178);
                                let _e1182 = ad_b;
                                let _e1185 = alpha_curve;
                                let _e1187 = sky;
                                ca_b = (pow(smoothstep(0.03f, 0.96f, _e1182.x), _e1185) * _e1187.close_layers.y);
                            }
                        }
                        let _e1194 = V;
                        let _e1197 = sky;
                        let _e1200 = sky;
                        let _e1203 = V;
                        h_fade = (smoothstep(-0.005f, 0.16f, _e1194.y) * mix(_e1197.close_masks.w, _e1200.close_masks.z, clamp((_e1203.y * 2.5f), 0f, 1f)));
                        let _e1213 = ca_f;
                        let _e1214 = h_fade;
                        ca_f_h = clamp((_e1213 * _e1214), 0f, 1f);
                        let _e1220 = ca_b;
                        let _e1221 = h_fade;
                        ca_b_h = clamp((_e1220 * _e1221), 0f, 1f);
                        let _e1227 = ca_f_h;
                        let _e1228 = ca_b_h;
                        let _e1230 = ca_f_h;
                        close_a = clamp((_e1227 + (_e1228 * (1f - _e1230))), 0f, 1f);
                        let _e1238 = lit_f;
                        let _e1239 = ca_f_h;
                        let _e1241 = lit_b;
                        let _e1242 = ca_b_h;
                        let _e1245 = ca_f_h;
                        close_premul = ((_e1238 * _e1239) + ((_e1241 * _e1242) * (1f - _e1245)));
                        let _e1250 = close_a;
                        if (_e1250 > 0.001f) {
                            {
                                let _e1253 = close_premul;
                                let _e1254 = acc_premul;
                                let _e1256 = close_a;
                                acc_premul = (_e1253 + (_e1254 * (1f - _e1256)));
                                let _e1260 = close_a;
                                let _e1261 = acc_a;
                                let _e1263 = close_a;
                                acc_a = (_e1260 + (_e1261 * (1f - _e1263)));
                            }
                        }
                    }
                }
            }
        }
        let _e1267 = sky;
        f_start = min(_e1267.fog_color.w, -0.01f);
        let _e1274 = sky;
        let _e1277 = f_start;
        f_end = max(_e1274.fog_sky.x, max((_e1277 + 0.12f), 0.14f));
        let _e1284 = V;
        let _e1286 = f_start;
        let _e1288 = f_end;
        let _e1289 = f_start;
        ft = clamp(((_e1284.y - _e1286) / (_e1288 - _e1289)), 0f, 1f);
        let _e1297 = ft;
        let _e1298 = ft;
        let _e1302 = ft;
        let _e1307 = sky;
        skirt_a = ((1f - ((_e1297 * _e1298) * (3f - (2f * _e1302)))) * clamp(_e1307.fog_sky.y, 0f, 1f));
        let _e1319 = V;
        let _e1323 = sky;
        below_h = ((1f - smoothstep(-0.02f, 0f, _e1319.y)) * clamp(_e1323.fog_sky.y, 0f, 1f));
        let _e1331 = skirt_a;
        let _e1332 = below_h;
        fog_a = clamp(max(_e1331, _e1332), 0f, 1f);
        let _e1338 = V;
        let _e1339 = sky;
        let _e1347 = sky;
        scatter = pow(clamp(dot(_e1338, normalize(_e1339.sun_dir.xyz)), 0f, 1f), max(_e1347.fog_scatter.w, 1f));
        let _e1354 = sky;
        let _e1357 = sky;
        let _e1360 = scatter;
        fog_rgb = mix(_e1354.fog_color.xyz, _e1357.fog_scatter.xyz, vec3(f32(_e1360)));
        let _e1365 = fog_a;
        if (_e1365 > 0.001f) {
            {
                let _e1368 = fog_rgb;
                let _e1369 = fog_a;
                let _e1371 = acc_premul;
                let _e1373 = fog_a;
                acc_premul = ((_e1368 * _e1369) + (_e1371 * (1f - _e1373)));
                let _e1377 = fog_a;
                let _e1378 = acc_a;
                let _e1380 = fog_a;
                acc_a = (_e1377 + (_e1378 * (1f - _e1380)));
            }
        }
    }
    let _e1384 = sky;
    sky_sat_1 = clamp(_e1384.close_back_dense_col.w, 0f, 2f);
    let _e1391 = mode;
    if (_e1391 == 2i) {
        {
            let _e1394 = acc_premul;
            let _e1395 = base_lin_rgb;
            let _e1397 = acc_a;
            combined = (_e1394 + (_e1395 * (1f - _e1397)));
            let _e1402 = combined;
            c_luma = dot(_e1402, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1409 = c_luma;
            let _e1411 = combined;
            let _e1412 = sky_sat_1;
            combined = max(mix(vec3(_e1409), _e1411, vec3(_e1412)), vec3(0f));
            let _e1418 = combined;
            let _e1419 = out_rgb(_e1418);
            out_color = vec4<f32>(_e1419.x, _e1419.y, _e1419.z, 1f);
            return;
        }
    }
    let _e1425 = acc_a;
    if (_e1425 > 0.0001f) {
        let _e1428 = acc_premul;
        let _e1429 = acc_a;
        local_5 = (_e1428 / vec3(_e1429));
    } else {
        local_5 = vec3(0f);
    }
    let _e1435 = local_5;
    straight_rgb = _e1435;
    let _e1437 = straight_rgb;
    acc_luma = dot(_e1437, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e1444 = acc_luma;
    let _e1446 = straight_rgb;
    let _e1447 = sky_sat_1;
    straight_rgb = max(mix(vec3(_e1444), _e1446, vec3(_e1447)), vec3(0f));
    let _e1453 = straight_rgb;
    let _e1454 = out_rgb(_e1453);
    enc = _e1454;
    let _e1456 = enc;
    let _e1457 = acc_a;
    let _e1458 = (_e1456 * _e1457);
    let _e1459 = acc_a;
    out_color = vec4<f32>(_e1458.x, _e1458.y, _e1458.z, _e1459);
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
