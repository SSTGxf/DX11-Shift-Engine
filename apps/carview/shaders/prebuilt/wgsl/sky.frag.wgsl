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
            hi = max(_e134.atmo_haze.w, (_e137 + 0.05f));
            let _e142 = sky;
            atmo_pow = max(_e142.atmo_top.w, 0.04f);
            let _e148 = V;
            let _e150 = lo;
            let _e152 = hi;
            let _e153 = lo;
            h_u = clamp(((_e148.y - _e150) / max((_e152 - _e153), 0.05f)), 0f, 1f);
            let _e162 = h_u;
            let _e163 = atmo_pow;
            h_t = pow(_e162, _e163);
            let _e166 = sky;
            let _e169 = sky;
            let _e172 = h_t;
            base_rgb = mix(_e166.atmo_bottom.xyz, _e169.atmo_top.xyz, vec3(f32(_e172)));
            let _e177 = sky;
            S = normalize(_e177.haze_dir.xyz);
            let _e182 = S;
            let _e185 = S;
            horiz_s = vec3<f32>(_e182.x, 0f, _e185.z);
            let _e189 = horiz_s;
            hl = length(_e189);
            let _e192 = hl;
            if (_e192 > 0.0001f) {
                let _e195 = horiz_s;
                let _e198 = hl;
                let _e201 = horiz_s;
                let _e203 = hl;
                local_1 = vec3<f32>((-(_e195.z) / _e198), 0f, (_e201.x / _e203));
            } else {
                local_1 = vec3<f32>(1f, 0f, 0f);
            }
            let _e211 = local_1;
            T = _e211;
            let _e213 = V;
            let _e214 = S;
            let _e220 = sky;
            let _e225 = V;
            let _e226 = T;
            haze_dot = (clamp(dot(_e213, _e214), 0f, 1f) * clamp((1f + ((_e220.atmo_haze_p.z - 1f) * abs(dot(_e225, _e226)))), 0.15f, 4f));
            let _e236 = sky;
            let _e239 = haze_dot;
            let _e242 = sky;
            let _e252 = sky;
            haze_t = (clamp((_e236.atmo_haze_p.y * pow(max(_e239, 0f), max(_e242.atmo_haze_p.x, 0.5f))), 0f, 1f) * _e252.atmo_haze_p.w);
            let _e257 = base_rgb;
            let _e258 = sky;
            let _e261 = haze_t;
            let _e270 = sky;
            lin_rgb = (clamp(mix(_e257, _e258.atmo_haze.xyz, vec3(f32(_e261))), vec3(0f), vec3(1f)) * f32(_e270.sun_dir.w));
            let _e276 = V;
            if (_e276.y < 0f) {
                {
                    let _e284 = V;
                    below_t = (1f - smoothstep(-0.055f, 0f, _e284.y));
                    let _e289 = lin_rgb;
                    let _e290 = sky;
                    let _e293 = below_t;
                    lin_rgb = mix(_e289, _e290.fog_color.xyz, vec3(_e293));
                }
            }
            let _e296 = lin_rgb;
            sky_lum_d = dot(_e296, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e304 = gl_FragCoord_1;
            let _e309 = textureSample(tex_dither_tex, tex_dither_smp, (_e304.xy / vec2(128f)));
            let _e314 = sky_lum_d;
            dither = ((_e309.x - 0.5f) * (0.0015f * _e314));
            let _e318 = lin_rgb;
            let _e319 = dither;
            lin_rgb = max((_e318 + vec3(_e319)), vec3(0f));
            let _e325 = lin_rgb;
            base_lin_rgb = _e325;
            let _e326 = mode;
            if (_e326 == 0i) {
                {
                    let _e329 = sky;
                    sky_sat = clamp(_e329.close_back_dense_col.w, 0f, 2f);
                    let _e336 = lin_rgb;
                    sky_luma = dot(_e336, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
                    let _e343 = sky_luma;
                    let _e345 = lin_rgb;
                    let _e346 = sky_sat;
                    lin_rgb = max(mix(vec3(_e343), _e345, vec3(_e346)), vec3(0f));
                    let _e352 = lin_rgb;
                    let _e353 = out_rgb(_e352);
                    out_color = vec4<f32>(_e353.x, _e353.y, _e353.z, 1f);
                    return;
                }
            }
        }
    }
    {
        let _e364 = sky;
        D = normalize(_e364.sun_obj_dir.xyz);
        let _e369 = sky;
        rad = max(_e369.sun_obj_dir.w, 0.005f);
        let _e375 = V;
        let _e376 = D;
        cos_ang = dot(_e375, _e376);
        let _e379 = cos_ang;
        let _e382 = sky;
        if ((_e379 > 0f) && (_e382.sun_obj_col.w > 0.001f)) {
            {
                let _e388 = D;
                if (abs(_e388.y) < 0.99f) {
                    local_2 = vec3<f32>(0f, 1f, 0f);
                } else {
                    local_2 = vec3<f32>(1f, 0f, 0f);
                }
                let _e402 = local_2;
                up_ref = _e402;
                let _e404 = up_ref;
                let _e405 = D;
                right_d = normalize(cross(_e404, _e405));
                let _e409 = D;
                let _e410 = right_d;
                up_d = cross(_e409, _e410);
                let _e413 = V;
                let _e414 = cos_ang;
                let _e419 = D;
                proj = ((_e413 / vec3(max(_e414, 0.0001f))) - _e419);
                let _e422 = proj;
                let _e423 = right_d;
                let _e425 = proj;
                let _e426 = up_d;
                let _e430 = rad;
                duv = ((vec2<f32>(dot(_e422, _e423), -(dot(_e425, _e426))) / vec2((_e430 * 2f))) + vec2(0.5f));
                let _e439 = duv;
                let _e443 = duv;
                let _e448 = duv;
                let _e453 = duv;
                if ((((_e439.x >= 0f) && (_e443.x <= 1f)) && (_e448.y >= 0f)) && (_e453.y <= 1f)) {
                    {
                        let _e458 = duv;
                        let _e459 = textureSample(tex_disc_tex, tex_disc_smp, _e458);
                        tex = _e459;
                        let _e461 = tex;
                        let _e469 = sky;
                        disc_rgb = (pow(max(_e461.xyz, vec3(0f)), vec3(2.2f)) * _e469.sun_obj_col.xyz);
                        let _e474 = tex;
                        let _e476 = sky;
                        let _e483 = V;
                        disc_a = clamp(((_e474.w * _e476.sun_obj_col.w) * smoothstep(-0.02f, 0.04f, _e483.y)), 0f, 1f);
                        let _e491 = disc_rgb;
                        let _e492 = disc_a;
                        let _e494 = acc_premul;
                        let _e496 = disc_a;
                        acc_premul = ((_e491 * _e492) + (_e494 * (1f - _e496)));
                        let _e500 = disc_a;
                        let _e501 = acc_a;
                        let _e503 = disc_a;
                        acc_a = (_e500 + (_e501 * (1f - _e503)));
                    }
                }
            }
        }
        let _e507 = sky;
        let _e512 = V;
        if ((_e507.fog_sky.z > 0.5f) && (_e512.y > -0.01f)) {
            {
                let _e518 = V;
                let _e520 = V;
                plane_uv = ((_e518.xz / vec2((max(_e520.y, 0f) + 0.14f))) * 0.22f);
                let _e534 = V;
                horizon_t = smoothstep(-0.01f, 0.24f, _e534.y);
                let _e538 = sky;
                far_exp = clamp((_e538.far_thin.w * 0.03f), 0.35f, 3f);
                let _e552 = sky;
                let _e557 = sky;
                let _e562 = sky;
                if ((_e552.far_params.w > 0.001f) && ((_e557.far_back_dense.w > 0.001f) || (_e562.far_back_thin.w > 0.001f))) {
                    {
                        let _e569 = plane_uv;
                        let _e572 = sky;
                        uv_b_diff = ((_e569 * 5f) + (_e572.far_scroll.zw * 0.4f));
                        let _e579 = plane_uv;
                        let _e582 = sky;
                        let _e586 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e579 * 1.01f) + _e582.far_scroll.zw));
                        mb1_ = _e586.x;
                        let _e589 = plane_uv;
                        let _e592 = sky;
                        let _e596 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e589 * 3.2f) + _e592.far_scroll.zw));
                        mb2_ = _e596.x;
                        let _e599 = uv_b_diff;
                        let _e600 = textureSample(tex_far_back_tex, tex_far_back_smp, _e599);
                        let _e603 = mb1_;
                        let _e604 = mb2_;
                        raw_b = (_e600.x * (0.5f * (_e603 + _e604)));
                        let _e609 = raw_b;
                        let _e611 = sky;
                        dens_b = clamp(((_e609 - (1f - _e611.far_params.w)) * 1.8f), 0f, 1f);
                        let _e622 = dens_b;
                        if (_e622 > 0.001f) {
                            let _e625 = dens_b;
                            let _e626 = far_exp;
                            let _e628 = sky;
                            let _e631 = sky;
                            let _e634 = horizon_t;
                            let _e637 = horizon_t;
                            local_3 = (((pow(_e625, _e626) * mix(_e628.far_back_thin.w, _e631.far_back_dense.w, _e634)) * _e637) * 0.55f);
                        } else {
                            local_3 = 0f;
                        }
                        let _e643 = local_3;
                        alpha_b = _e643;
                        let _e644 = sky;
                        let _e647 = sky;
                        let _e651 = sky;
                        let _e654 = dens_b;
                        col_b = mix((_e644.far_back_thin.xyz * _e647.far_dense.w), _e651.far_back_dense.xyz, vec3(_e654));
                    }
                }
                let _e662 = sky;
                let _e667 = sky;
                let _e672 = sky;
                if ((_e662.far_params.z > 0.001f) && ((_e667.far_params.x > 0.001f) || (_e672.far_params.y > 0.001f))) {
                    {
                        let _e679 = plane_uv;
                        let _e682 = sky;
                        uv_f_diff = ((_e679 * 5f) + (_e682.far_scroll.xy * 0.4f));
                        let _e689 = plane_uv;
                        let _e692 = sky;
                        let _e696 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e689 * 1.01f) + _e692.far_scroll.xy));
                        mf1_ = _e696.x;
                        let _e699 = plane_uv;
                        let _e702 = sky;
                        let _e706 = textureSample(tex_far_mask_tex, tex_far_mask_smp, ((_e699 * 3.2f) + _e702.far_scroll.xy));
                        mf2_ = _e706.x;
                        let _e709 = uv_f_diff;
                        let _e710 = textureSample(tex_far_front_tex, tex_far_front_smp, _e709);
                        let _e713 = mf1_;
                        let _e714 = mf2_;
                        raw_f = (_e710.x * (0.5f * (_e713 + _e714)));
                        let _e719 = raw_f;
                        let _e721 = sky;
                        dens_f = clamp(((_e719 - (1f - _e721.far_params.z)) * 1.8f), 0f, 1f);
                        let _e732 = dens_f;
                        if (_e732 > 0.001f) {
                            let _e735 = dens_f;
                            let _e736 = far_exp;
                            let _e738 = sky;
                            let _e741 = sky;
                            let _e744 = horizon_t;
                            let _e747 = horizon_t;
                            local_4 = (((pow(_e735, _e736) * mix(_e738.far_params.y, _e741.far_params.x, _e744)) * _e747) * 0.65f);
                        } else {
                            local_4 = 0f;
                        }
                        let _e753 = local_4;
                        alpha_f = _e753;
                        let _e754 = sky;
                        let _e757 = sky;
                        let _e761 = sky;
                        let _e764 = dens_f;
                        col_f = mix((_e754.far_thin.xyz * _e757.far_dense.w), _e761.far_dense.xyz, vec3(_e764));
                    }
                }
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
                let _e807 = sky;
                let _e812 = sky;
                if ((_e807.close_layers.x > 0.001f) || (_e812.close_layers.y > 0.001f)) {
                    {
                        let _e819 = V;
                        let _e821 = V;
                        az = (1f - ((atan2(_e819.z, _e821.x) / kTwoPi) + 0.5f));
                        let _e830 = V;
                        elev_v = clamp((1f - (asin(clamp(_e830.y, 0f, 1f)) / 1.5707964f)), 0.002f, 0.996f);
                        let _e845 = az;
                        let _e846 = dpdx(_e845);
                        let _e852 = elev_v;
                        let _e853 = dpdx(_e852);
                        cuv_dx = vec2<f32>((fract((_e846 + 0.5f)) - 0.5f), _e853);
                        let _e856 = az;
                        let _e857 = dpdy(_e856);
                        let _e863 = elev_v;
                        let _e864 = dpdy(_e863);
                        cuv_dy = vec2<f32>((fract((_e857 + 0.5f)) - 0.5f), _e864);
                        let _e867 = az;
                        let _e868 = sky;
                        let _e873 = elev_v;
                        cuv_f = vec2<f32>(fract((_e867 + _e868.close_layers.z)), _e873);
                        let _e876 = az;
                        let _e877 = sky;
                        let _e882 = elev_v;
                        cuv_b = vec2<f32>(fract((_e876 + _e877.close_layers.w)), _e882);
                        let _e885 = sky;
                        if (_e885.close_layers.x > 0.001f) {
                            let _e890 = cuv_f;
                            let _e891 = cuv_dx;
                            let _e892 = cuv_dy;
                            let _e893 = textureSampleGrad(tex_close_ad_f_tex, tex_close_ad_f_smp, _e890, _e891, _e892);
                            local_5 = _e893.xy;
                        } else {
                            local_5 = vec2(0f);
                        }
                        let _e898 = local_5;
                        ad_f = _e898;
                        let _e900 = sky;
                        if (_e900.close_layers.y > 0.001f) {
                            let _e905 = cuv_b;
                            let _e906 = cuv_dx;
                            let _e907 = cuv_dy;
                            let _e908 = textureSampleGrad(tex_close_ad_b_tex, tex_close_ad_b_smp, _e905, _e906, _e907);
                            local_6 = _e908.xy;
                        } else {
                            local_6 = vec2(0f);
                        }
                        let _e913 = local_6;
                        ad_b = _e913;
                        let _e915 = ad_f;
                        let _e919 = sky;
                        has_f = ((_e915.x > 0.03f) && (_e919.close_layers.x > 0.001f));
                        let _e926 = ad_b;
                        let _e930 = sky;
                        has_b = ((_e926.x > 0.03f) && (_e930.close_layers.y > 0.001f));
                        let _e937 = has_f;
                        let _e938 = has_b;
                        if (_e937 || _e938) {
                            {
                                let _e940 = V;
                                let _e941 = D;
                                sun_dot = clamp(dot(_e940, _e941), 0f, 1f);
                                let _e947 = V;
                                let _e948 = D;
                                sun_wrap = clamp(((dot(_e947, _e948) * 0.5f) + 0.5f), 0f, 1f);
                                let _e958 = sun_dot;
                                let _e959 = sky;
                                back_phase = pow(_e958, max(_e959.close_back_col.w, 0.5f));
                                let _e968 = sun_wrap;
                                let _e969 = sky;
                                top_phase = mix(0.42f, 1f, pow(_e968, max((_e969.close_top_col.w * 0.5f), 0.5f)));
                                let _e979 = sky;
                                top_mask_pow = max(_e979.close_masks.x, 0.25f);
                                let _e985 = sky;
                                bot_mask_pow = max(_e985.close_masks.y, 0.25f);
                                let _e991 = sky;
                                alpha_curve = clamp((_e991.close_intens.w * 0.1f), 0.45f, 2.2f);
                                let _e1003 = V;
                                let _e1006 = sky;
                                let _e1009 = sky;
                                let _e1012 = V;
                                h_fade = (smoothstep(-0.005f, 0.16f, _e1003.y) * mix(_e1006.close_masks.w, _e1009.close_masks.z, clamp((_e1012.y * 2.5f), 0f, 1f)));
                                let _e1027 = has_f;
                                if _e1027 {
                                    {
                                        let _e1028 = cuv_f;
                                        let _e1029 = cuv_dx;
                                        let _e1030 = cuv_dy;
                                        let _e1031 = textureSampleGrad(tex_close_am_f_tex, tex_close_am_f_smp, _e1028, _e1029, _e1030);
                                        am_f = _e1031.x;
                                        let _e1034 = cuv_f;
                                        let _e1035 = cuv_dx;
                                        let _e1036 = cuv_dy;
                                        let _e1037 = textureSampleGrad(tex_close_tb_f_tex, tex_close_tb_f_smp, _e1034, _e1035, _e1036);
                                        tb_f = _e1037.xy;
                                        let _e1040 = sky;
                                        let _e1043 = sky;
                                        let _e1047 = sky;
                                        let _e1050 = sky;
                                        let _e1054 = am_f;
                                        base_f = mix((_e1040.close_dense_col.xyz * _e1043.close_dense_col.w), (_e1047.close_thin_col.xyz * _e1050.close_thin_col.w), vec3(_e1054));
                                        let _e1058 = sky;
                                        let _e1061 = sky;
                                        let _e1065 = back_phase;
                                        let _e1068 = ad_f;
                                        back_f = (((_e1058.close_back_col.xyz * _e1061.close_intens.x) * _e1065) * (1f - _e1068.y));
                                        let _e1073 = sky;
                                        let _e1076 = sky;
                                        let _e1080 = top_phase;
                                        let _e1082 = tb_f;
                                        let _e1084 = top_mask_pow;
                                        top_f = (((_e1073.close_top_col.xyz * _e1076.close_intens.y) * _e1080) * pow(_e1082.x, _e1084));
                                        let _e1088 = sky;
                                        let _e1091 = sky;
                                        let _e1097 = sun_wrap;
                                        let _e1098 = sky;
                                        let _e1108 = tb_f;
                                        let _e1110 = bot_mask_pow;
                                        bot_f = (((_e1088.close_bot_col.xyz * _e1091.close_intens.z) * mix(0.36f, 1f, pow(_e1097, max((_e1098.close_bot_col.w * 0.5f), 0.5f)))) * pow(_e1108.y, _e1110));
                                        let _e1114 = base_f;
                                        let _e1115 = back_f;
                                        let _e1117 = top_f;
                                        let _e1119 = bot_f;
                                        lit_f = (((_e1114 + _e1115) + _e1117) + _e1119);
                                        let _e1123 = ad_f;
                                        let _e1126 = alpha_curve;
                                        let _e1128 = sky;
                                        ca_f = (pow(smoothstep(0.03f, 0.96f, _e1123.x), _e1126) * _e1128.close_layers.x);
                                    }
                                }
                                let _e1132 = ca_f;
                                let _e1133 = h_fade;
                                ca_f_h = clamp((_e1132 * _e1133), 0f, 1f);
                                let _e1144 = has_b;
                                let _e1145 = ca_f_h;
                                if (_e1144 && (_e1145 < 0.985f)) {
                                    {
                                        let _e1149 = cuv_b;
                                        let _e1150 = cuv_dx;
                                        let _e1151 = cuv_dy;
                                        let _e1152 = textureSampleGrad(tex_close_am_b_tex, tex_close_am_b_smp, _e1149, _e1150, _e1151);
                                        am_b = _e1152.x;
                                        let _e1155 = cuv_b;
                                        let _e1156 = cuv_dx;
                                        let _e1157 = cuv_dy;
                                        let _e1158 = textureSampleGrad(tex_close_tb_b_tex, tex_close_tb_b_smp, _e1155, _e1156, _e1157);
                                        tb_b = _e1158.xy;
                                        let _e1161 = sky;
                                        let _e1164 = sky;
                                        let _e1168 = sky;
                                        let _e1171 = sky;
                                        let _e1175 = am_b;
                                        base_b = mix((_e1161.close_back_dense_col.xyz * _e1164.close_dense_col.w), (_e1168.close_back_thin_col.xyz * _e1171.close_thin_col.w), vec3(_e1175));
                                        let _e1179 = sky;
                                        let _e1182 = sky;
                                        let _e1186 = back_phase;
                                        let _e1189 = ad_b;
                                        back_b = (((_e1179.close_back_col.xyz * _e1182.close_intens.x) * _e1186) * (1f - _e1189.y));
                                        let _e1194 = sky;
                                        let _e1197 = sky;
                                        let _e1201 = top_phase;
                                        let _e1203 = tb_b;
                                        let _e1205 = top_mask_pow;
                                        top_b = (((_e1194.close_top_col.xyz * _e1197.close_intens.y) * _e1201) * pow(_e1203.x, _e1205));
                                        let _e1209 = sky;
                                        let _e1212 = sky;
                                        let _e1218 = sun_wrap;
                                        let _e1219 = sky;
                                        let _e1229 = tb_b;
                                        let _e1231 = bot_mask_pow;
                                        bot_b = (((_e1209.close_back_bot_col.xyz * _e1212.close_back_thin_col.w) * mix(0.36f, 1f, pow(_e1218, max((_e1219.close_back_bot_col.w * 0.5f), 0.5f)))) * pow(_e1229.y, _e1231));
                                        let _e1235 = base_b;
                                        let _e1236 = back_b;
                                        let _e1238 = top_b;
                                        let _e1240 = bot_b;
                                        lit_b = (((_e1235 + _e1236) + _e1238) + _e1240);
                                        let _e1244 = ad_b;
                                        let _e1247 = alpha_curve;
                                        let _e1249 = sky;
                                        ca_b = (pow(smoothstep(0.03f, 0.96f, _e1244.x), _e1247) * _e1249.close_layers.y);
                                    }
                                }
                                let _e1253 = ca_b;
                                let _e1254 = h_fade;
                                ca_b_h = clamp((_e1253 * _e1254), 0f, 1f);
                                let _e1260 = ca_f_h;
                                let _e1261 = ca_b_h;
                                let _e1263 = ca_f_h;
                                close_a = clamp((_e1260 + (_e1261 * (1f - _e1263))), 0f, 1f);
                                let _e1271 = lit_f;
                                let _e1272 = ca_f_h;
                                let _e1274 = lit_b;
                                let _e1275 = ca_b_h;
                                let _e1278 = ca_f_h;
                                close_premul = ((_e1271 * _e1272) + ((_e1274 * _e1275) * (1f - _e1278)));
                                let _e1283 = close_a;
                                if (_e1283 > 0.001f) {
                                    {
                                        let _e1286 = close_premul;
                                        let _e1287 = acc_premul;
                                        let _e1289 = close_a;
                                        acc_premul = (_e1286 + (_e1287 * (1f - _e1289)));
                                        let _e1293 = close_a;
                                        let _e1294 = acc_a;
                                        let _e1296 = close_a;
                                        acc_a = (_e1293 + (_e1294 * (1f - _e1296)));
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        let _e1300 = sky;
        f_start = min(_e1300.fog_color.w, -0.01f);
        let _e1307 = sky;
        let _e1310 = f_start;
        f_end = max(_e1307.fog_sky.x, max((_e1310 + 0.12f), 0.14f));
        let _e1317 = V;
        let _e1319 = f_start;
        let _e1321 = f_end;
        let _e1322 = f_start;
        ft = clamp(((_e1317.y - _e1319) / (_e1321 - _e1322)), 0f, 1f);
        let _e1330 = ft;
        let _e1331 = ft;
        let _e1335 = ft;
        let _e1340 = sky;
        skirt_a = ((1f - ((_e1330 * _e1331) * (3f - (2f * _e1335)))) * clamp(_e1340.fog_sky.y, 0f, 1f));
        let _e1352 = V;
        let _e1356 = sky;
        below_h = ((1f - smoothstep(-0.02f, 0f, _e1352.y)) * clamp(_e1356.fog_sky.y, 0f, 1f));
        let _e1364 = skirt_a;
        let _e1365 = below_h;
        fog_a = clamp(max(_e1364, _e1365), 0f, 1f);
        let _e1371 = V;
        let _e1372 = sky;
        let _e1380 = sky;
        scatter = pow(clamp(dot(_e1371, normalize(_e1372.sun_dir.xyz)), 0f, 1f), max(_e1380.fog_scatter.w, 1f));
        let _e1387 = sky;
        let _e1390 = sky;
        let _e1393 = scatter;
        fog_rgb = mix(_e1387.fog_color.xyz, _e1390.fog_scatter.xyz, vec3(f32(_e1393)));
        let _e1398 = fog_a;
        if (_e1398 > 0.001f) {
            {
                let _e1401 = fog_rgb;
                let _e1402 = fog_a;
                let _e1404 = acc_premul;
                let _e1406 = fog_a;
                acc_premul = ((_e1401 * _e1402) + (_e1404 * (1f - _e1406)));
                let _e1410 = fog_a;
                let _e1411 = acc_a;
                let _e1413 = fog_a;
                acc_a = (_e1410 + (_e1411 * (1f - _e1413)));
            }
        }
    }
    let _e1417 = sky;
    sky_sat_1 = clamp(_e1417.close_back_dense_col.w, 0f, 2f);
    let _e1424 = mode;
    if (_e1424 == 2i) {
        {
            let _e1427 = acc_premul;
            let _e1428 = base_lin_rgb;
            let _e1430 = acc_a;
            combined = (_e1427 + (_e1428 * (1f - _e1430)));
            let _e1435 = combined;
            c_luma = dot(_e1435, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
            let _e1442 = c_luma;
            let _e1444 = combined;
            let _e1445 = sky_sat_1;
            combined = max(mix(vec3(_e1442), _e1444, vec3(_e1445)), vec3(0f));
            let _e1451 = combined;
            let _e1452 = out_rgb(_e1451);
            out_color = vec4<f32>(_e1452.x, _e1452.y, _e1452.z, 1f);
            return;
        }
    }
    let _e1458 = acc_a;
    if (_e1458 > 0.0001f) {
        let _e1461 = acc_premul;
        let _e1462 = acc_a;
        local_7 = (_e1461 / vec3(_e1462));
    } else {
        local_7 = vec3(0f);
    }
    let _e1468 = local_7;
    straight_rgb = _e1468;
    let _e1470 = straight_rgb;
    acc_luma = dot(_e1470, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e1477 = acc_luma;
    let _e1479 = straight_rgb;
    let _e1480 = sky_sat_1;
    straight_rgb = max(mix(vec3(_e1477), _e1479, vec3(_e1480)), vec3(0f));
    let _e1486 = straight_rgb;
    let _e1487 = out_rgb(_e1486);
    enc = _e1487;
    let _e1489 = enc;
    let _e1490 = acc_a;
    let _e1491 = (_e1489 * _e1490);
    let _e1492 = acc_a;
    out_color = vec4<f32>(_e1491.x, _e1491.y, _e1491.z, _e1492);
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
