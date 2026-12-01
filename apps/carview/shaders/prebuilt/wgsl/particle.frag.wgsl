diagnostic(off, derivative_uniformity);

struct Frame {
    view_projection: mat4x4<f32>,
    eye: vec4<f32>,
    key_light: vec4<f32>,
    fill_light: vec4<f32>,
    options: vec4<f32>,
    tint_light: vec4<f32>,
    reflect_tint: vec4<f32>,
    transparent_view_projection: mat4x4<f32>,
    stripe: vec4<f32>,
    shadow_matrix: mat4x4<f32>,
    shadow: vec4<f32>,
    shadow_bias: vec4<f32>,
    world_fade: vec4<f32>,
    drive: vec4<f32>,
    sun_color: vec4<f32>,
    sky_color: vec4<f32>,
    ground_color: vec4<f32>,
    fog_color: vec4<f32>,
    fog_scatter: vec4<f32>,
    fog_params: vec4<f32>,
    car_light_top: vec4<f32>,
    car_light_bot: vec4<f32>,
    shadow_matrix_far: mat4x4<f32>,
    shadow_far_bias: vec4<f32>,
    env_basis_x: vec4<f32>,
    env_basis_y: vec4<f32>,
    env_basis_z: vec4<f32>,
    paint_two_tone: vec4<f32>,
    paint_finish: vec4<f32>,
    damage_dirt: vec4<f32>,
    damage_zones: vec4<f32>,
    car_sun_color: vec4<f32>,
    shadow_matrix_mid: mat4x4<f32>,
    shadow_mid_bias: vec4<f32>,
    phase_b_params: vec4<f32>,
}

struct HeadlightBeam {
    proj: mat4x4<f32>,
    origin_range: vec4<f32>,
    dir_power: vec4<f32>,
    color: vec4<f32>,
}

struct Headlights {
    count_night: vec4<f32>,
    beams: array<HeadlightBeam, 16>,
}

struct ParticlePush {
    viewport_near: vec4<f32>,
    sun_dir: vec4<f32>,
    up_dir: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

@id(0) override kLinearOut: bool = false;
@id(1) override kReverseZ: bool = false;

@group(0) @binding(0) 
var<uniform> frame: Frame;
@group(0) @binding(2) 
var shadow_map_tex: texture_depth_2d;
@group(0) @binding(18) 
var shadow_map_smp: sampler_comparison;
@group(0) @binding(3) 
var headlight_cookie_tex: texture_2d<f32>;
@group(0) @binding(19) 
var headlight_cookie_smp: sampler;
@group(0) @binding(4) 
var<uniform> headlights: Headlights;
@group(1) @binding(0) 
var particle_atlas_tex: texture_2d<f32>;
@group(1) @binding(16) 
var particle_atlas_smp: sampler;
@group(1) @binding(1) 
var scene_depth_tex: texture_2d<f32>;
@group(1) @binding(17) 
var scene_depth_smp: sampler;
@group(2) @binding(0) 
var<uniform> push_c: ParticlePush;
var<private> v_world_pos_1: vec3<f32>;
var<private> v_uv_1: vec2<f32>;
var<private> v_color_1: vec4<f32>;
var<private> v_light_1: vec4<f32>;
var<private> v_extra_1: vec4<f32>;
var<private> v_local_uv_1: vec2<f32>;
var<private> v_shadow_near_1: vec4<f32>;
var<private> out_color: vec4<f32>;
var<private> gl_FragCoord_1: vec4<f32>;

fn sample_cascade(s: vec4<f32>, x_off: f32, inv_c: f32) -> f32 {
    var s_1: vec4<f32>;
    var x_off_1: f32;
    var inv_c_1: f32;
    var uv: vec2<f32>;
    var u_lo: f32;
    var u_hi: f32;
    var uvc: vec2<f32>;

    s_1 = s;
    x_off_1 = x_off;
    inv_c_1 = inv_c;
    let _e107 = s_1;
    let _e113 = inv_c_1;
    let _e115 = x_off_1;
    let _e117 = s_1;
    uv = vec2<f32>(((((_e107.x * 0.5f) + 0.5f) * _e113) + _e115), ((_e117.y * 0.5f) + 0.5f));
    let _e125 = x_off_1;
    let _e126 = frame;
    let _e129 = inv_c_1;
    u_lo = (_e125 + (_e126.shadow.y * _e129));
    let _e133 = x_off_1;
    let _e134 = inv_c_1;
    let _e136 = frame;
    let _e139 = inv_c_1;
    u_hi = ((_e133 + _e134) - (_e136.shadow.y * _e139));
    let _e143 = uv;
    let _e145 = u_lo;
    let _e146 = u_hi;
    let _e148 = uv;
    uvc = vec2<f32>(clamp(_e143.x, _e145, _e146), clamp(_e148.y, 0.0005f, 0.9995f));
    let _e155 = uvc;
    let _e156 = s_1;
    let _e160 = vec3<f32>(_e155.x, _e155.y, _e156.z);
    let _e163 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e160.xy, _e160.z);
    return _e163;
}

fn particle_shadow(p: vec3<f32>) -> f32 {
    var p_1: vec3<f32>;
    var three_c: bool;
    var local: f32;
    var inv_c_2: f32;
    var sn: vec4<f32>;
    var edge_n: f32;
    var near_ok: bool;
    var local_1: f32;
    var lit_n: f32;
    var sm: vec4<f32>;
    var edge_m: f32;
    var mid_ok: bool;
    var local_2: f32;
    var lit_m: f32;
    var sf: vec4<f32>;
    var edge_f: f32;
    var local_3: f32;
    var lit_f: f32;
    var sf_1: vec4<f32>;
    var edge_f_1: f32;
    var local_4: f32;
    var lit_f_1: f32;
    var local_5: f32;
    var blend: f32;

    p_1 = p;
    let _e103 = frame;
    if (_e103.shadow.x < 0.5f) {
        return 1f;
    }
    let _e109 = frame;
    three_c = (_e109.shadow_mid_bias.y > 0.5f);
    let _e115 = three_c;
    if _e115 {
        local = 0.33333334f;
    } else {
        local = 0.5f;
    }
    let _e121 = local;
    inv_c_2 = _e121;
    let _e123 = v_shadow_near_1;
    sn = _e123;
    let _e125 = sn;
    let _e128 = sn;
    edge_n = max(abs(_e125.x), abs(_e128.y));
    let _e133 = edge_n;
    let _e136 = sn;
    let _e141 = sn;
    if (((_e133 < 0.85f) && (_e136.z > 0f)) && (_e141.z < 1f)) {
        {
            let _e146 = sn;
            let _e148 = inv_c_2;
            let _e149 = sample_cascade(_e146, 0f, _e148);
            return clamp(_e149, 0f, 1f);
        }
    }
    let _e153 = edge_n;
    let _e156 = sn;
    let _e161 = sn;
    near_ok = (((_e153 < 1f) && (_e156.z > 0f)) && (_e161.z < 1f));
    let _e167 = near_ok;
    if _e167 {
        let _e168 = sn;
        let _e170 = inv_c_2;
        let _e171 = sample_cascade(_e168, 0f, _e170);
        local_1 = _e171;
    } else {
        local_1 = 1f;
    }
    let _e174 = local_1;
    lit_n = _e174;
    let _e176 = three_c;
    if _e176 {
        {
            let _e177 = frame;
            let _e179 = p_1;
            sm = (_e177.shadow_matrix_mid * vec4<f32>(_e179.x, _e179.y, _e179.z, 1f));
            let _e187 = sm;
            let _e190 = sm;
            edge_m = max(abs(_e187.x), abs(_e190.y));
            let _e195 = edge_m;
            let _e198 = sm;
            let _e203 = sm;
            mid_ok = (((_e195 < 1f) && (_e198.z > 0f)) && (_e203.z < 1f));
            let _e209 = mid_ok;
            if _e209 {
                let _e210 = sm;
                let _e211 = inv_c_2;
                let _e212 = inv_c_2;
                let _e213 = sample_cascade(_e210, _e211, _e212);
                local_2 = _e213;
            } else {
                local_2 = 1f;
            }
            let _e216 = local_2;
            lit_m = _e216;
            let _e218 = near_ok;
            if _e218 {
                let _e219 = lit_n;
                let _e220 = lit_m;
                let _e223 = edge_n;
                return clamp(mix(_e219, _e220, smoothstep(0.85f, 1f, _e223)), 0f, 1f);
            }
            let _e229 = mid_ok;
            let _e230 = edge_m;
            if (_e229 && (_e230 < 0.85f)) {
                let _e234 = lit_m;
                return clamp(_e234, 0f, 1f);
            }
            let _e238 = frame;
            if (_e238.shadow_far_bias.y > 0.5f) {
                {
                    let _e243 = frame;
                    let _e245 = p_1;
                    sf = (_e243.shadow_matrix_far * vec4<f32>(_e245.x, _e245.y, _e245.z, 1f));
                    let _e253 = sf;
                    let _e256 = sf;
                    edge_f = max(abs(_e253.x), abs(_e256.y));
                    let _e261 = edge_f;
                    let _e264 = sf;
                    let _e269 = sf;
                    if (((_e261 < 1f) && (_e264.z > 0f)) && (_e269.z < 1f)) {
                        let _e274 = sf;
                        let _e276 = inv_c_2;
                        let _e278 = inv_c_2;
                        let _e279 = sample_cascade(_e274, (2f * _e276), _e278);
                        local_3 = _e279;
                    } else {
                        local_3 = 1f;
                    }
                    let _e282 = local_3;
                    lit_f = _e282;
                    let _e284 = mid_ok;
                    if _e284 {
                        let _e285 = lit_m;
                        let _e286 = lit_f;
                        let _e289 = edge_m;
                        return clamp(mix(_e285, _e286, smoothstep(0.85f, 1f, _e289)), 0f, 1f);
                    }
                    let _e295 = lit_f;
                    return clamp(_e295, 0f, 1f);
                }
            }
            let _e299 = lit_m;
            return clamp(_e299, 0f, 1f);
        }
    }
    let _e303 = frame;
    if (_e303.shadow_far_bias.y > 0.5f) {
        {
            let _e308 = frame;
            let _e310 = p_1;
            sf_1 = (_e308.shadow_matrix_far * vec4<f32>(_e310.x, _e310.y, _e310.z, 1f));
            let _e318 = sf_1;
            let _e321 = sf_1;
            edge_f_1 = max(abs(_e318.x), abs(_e321.y));
            let _e326 = edge_f_1;
            let _e329 = sf_1;
            let _e334 = sf_1;
            if (((_e326 < 1f) && (_e329.z > 0f)) && (_e334.z < 1f)) {
                let _e339 = sf_1;
                let _e342 = sample_cascade(_e339, 0.5f, 0.5f);
                local_4 = _e342;
            } else {
                local_4 = 1f;
            }
            let _e345 = local_4;
            lit_f_1 = _e345;
            let _e347 = near_ok;
            if _e347 {
                let _e350 = edge_n;
                local_5 = smoothstep(0.85f, 1f, _e350);
            } else {
                local_5 = 1f;
            }
            let _e354 = local_5;
            blend = _e354;
            let _e356 = lit_n;
            let _e357 = lit_f_1;
            let _e358 = blend;
            return clamp(mix(_e356, _e357, _e358), 0f, 1f);
        }
    }
    let _e363 = lit_n;
    return clamp(_e363, 0f, 1f);
}

fn linearize_depth(d: f32, near_p: f32) -> f32 {
    var d_1: f32;
    var near_p_1: f32;
    var far_p: f32 = 16000f;

    d_1 = d;
    near_p_1 = near_p;
    if kReverseZ {
        {
            let _e105 = near_p_1;
            let _e106 = d_1;
            return (_e105 / max(_e106, 0.00001f));
        }
    }
    let _e112 = near_p_1;
    let _e113 = far_p;
    let _e115 = far_p;
    let _e116 = d_1;
    let _e117 = far_p;
    let _e118 = near_p_1;
    return ((_e112 * _e113) / max((_e115 - (_e116 * (_e117 - _e118))), 0.0001f));
}

fn encode_srgb(c: vec3<f32>) -> vec3<f32> {
    var c_1: vec3<f32>;

    c_1 = c;
    let _e103 = c_1;
    c_1 = max(_e103, vec3(0f));
    let _e107 = c_1;
    let _e111 = c_1;
    let _e123 = c_1;
    return mix((_e107 * 12.92f), ((1.055f * pow(_e111, vec3(0.41666666f))) - vec3(0.055f)), step(vec3(0.0031308f), _e123));
}

fn main_1() {
    var eye_dist: f32;
    var cock_fade: f32;
    var tex: vec4<f32>;
    var flags: u32;
    var dynamic_light: bool;
    var additive: bool;
    var tex2_slot: u32;
    var qd: vec2<f32>;
    var qr: f32;
    var quad_radial: f32;
    var quad_border: f32;
    var base_luma: f32;
    var base_peak: f32;
    var raw_soft: f32;
    var soft_m: f32;
    var grad_q: f32;
    var grad_v: f32;
    var grad_u: f32;
    var inv_grid: f32 = 0.1f;
    var pad: f32 = 0.0005859375f;
    var cell2_: vec2<f32>;
    var uv2_: vec2<f32>;
    var tex2_: vec4<f32>;
    var alpha: f32;
    var shape_mask: f32;
    var soft_tex_a: f32;
    var local_6: f32;
    var stack_atten: f32;
    var suv: vec2<f32>;
    var sd: f32;
    var near_p_2: f32;
    var z_scene: f32;
    var z_part: f32;
    var dz: f32;
    var col: vec3<f32>;
    var local_7: vec3<f32>;
    var sun_col: vec3<f32>;
    var local_8: vec3<f32>;
    var sky_col: vec3<f32>;
    var local_9: vec3<f32>;
    var gnd_col: vec3<f32>;
    var local_10: f32;
    var shadow_scale: f32;
    var local_11: f32;
    var sh: f32;
    var amb_w: f32;
    var sun_w: f32;
    var sky_w: f32;
    var lit: vec3<f32>;
    var n_beams: i32;
    var night_s: f32;
    var hl_pow: f32;
    var hl_acc: vec3<f32> = vec3(0f);
    var i: i32 = 0i;
    var to_p: vec3<f32>;
    var dist: f32;
    var range: f32;
    var lp: vec4<f32>;
    var luv: vec2<f32>;
    var cookie: f32;
    var att: f32;
    var hl_scaled: vec3<f32>;
    var fog_start: f32;
    var fog_dens: f32;
    var fog_amt: f32;
    var local_12: vec3<f32>;
    var out_c: vec3<f32>;

    let _e101 = v_color_1;
    if (_e101.w <= 0.002f) {
        discard;
    }
    let _e105 = v_extra_1;
    eye_dist = _e105.w;
    let _e108 = push_c;
    let _e113 = eye_dist;
    let _e114 = push_c;
    if ((_e108.viewport_near.w > 0.05f) && (_e113 < _e114.viewport_near.w)) {
        {
            let _e119 = push_c;
            let _e124 = push_c;
            let _e127 = eye_dist;
            cock_fade = smoothstep((_e119.viewport_near.w * 0.55f), _e124.viewport_near.w, _e127);
            let _e130 = cock_fade;
            if (_e130 <= 0.01f) {
                discard;
            }
        }
    }
    let _e133 = v_uv_1;
    let _e134 = textureSample(particle_atlas_tex, particle_atlas_smp, _e133);
    tex = _e134;
    let _e136 = v_extra_1;
    flags = u32((_e136.z + 0.5f));
    let _e142 = flags;
    dynamic_light = ((_e142 & 2u) != 0u);
    let _e148 = flags;
    additive = ((_e148 & 4u) != 0u);
    let _e154 = flags;
    tex2_slot = ((_e154 >> 3u) & 31u);
    let _e160 = v_local_uv_1;
    qd = ((_e160 * 2f) - vec2(1f));
    let _e167 = qd;
    qr = length(_e167);
    let _e173 = qr;
    quad_radial = (1f - smoothstep(0.66f, 0.98f, _e173));
    let _e180 = qd;
    let _e183 = qd;
    quad_border = (1f - smoothstep(0.96f, 1f, max(abs(_e180.x), abs(_e183.y))));
    let _e190 = tex;
    base_luma = dot(_e190.xyz, vec3<f32>(0.299f, 0.587f, 0.114f));
    let _e198 = tex;
    let _e200 = tex;
    let _e202 = tex;
    base_peak = max(_e198.x, max(_e200.y, _e202.z));
    let _e207 = v_extra_1;
    raw_soft = _e207.x;
    let _e210 = raw_soft;
    soft_m = _e210;
    let _e212 = tex2_slot;
    if (_e212 > 0u) {
        {
            let _e215 = raw_soft;
            grad_q = max((floor((_e215 * 0.25f)) - 1f), 0f);
            let _e224 = raw_soft;
            soft_m = (fract((_e224 * 0.25f)) * 4f);
            let _e230 = grad_q;
            grad_v = clamp(((_e230 + 0.5f) / 16f), 0.03f, 0.97f);
            let _e239 = base_luma;
            grad_u = clamp(_e239, 0.02f, 0.98f);
            let _e252 = tex2_slot;
            let _e256 = tex2_slot;
            cell2_ = vec2<f32>(f32((_e252 % 10u)), f32((_e256 / 10u)));
            let _e262 = cell2_;
            let _e263 = inv_grid;
            let _e265 = pad;
            let _e268 = grad_u;
            let _e269 = grad_v;
            let _e271 = inv_grid;
            let _e273 = pad;
            uv2_ = (((_e262 * _e263) + vec2(_e265)) + (vec2<f32>(_e268, _e269) * (_e271 - (2f * _e273))));
            let _e279 = uv2_;
            let _e280 = textureSample(particle_atlas_tex, particle_atlas_smp, _e279);
            tex2_ = _e280;
            let _e282 = tex;
            let _e284 = tex;
            let _e286 = tex2_;
            let _e288 = tex2_;
            let _e294 = mix(_e284.xyz, _e286.xyz, vec3(clamp(_e288.w, 0.65f, 1f)));
            tex.x = _e294.x;
            tex.y = _e294.y;
            tex.z = _e294.z;
        }
    }
    let _e301 = tex;
    let _e303 = v_color_1;
    let _e306 = quad_border;
    alpha = ((_e301.w * _e303.w) * _e306);
    let _e309 = additive;
    if _e309 {
        {
            let _e310 = tex;
            let _e314 = base_peak;
            shape_mask = (_e310.w * smoothstep(0.005f, 0.08f, max(_e314, 0.001f)));
            let _e320 = shape_mask;
            let _e321 = quad_radial;
            let _e323 = v_color_1;
            alpha = ((_e320 * _e321) * _e323.w);
        }
    } else {
        let _e326 = soft_m;
        let _e329 = v_color_1;
        if ((_e326 > 0.01f) || (_e329.w < 0.95f)) {
            {
                let _e334 = tex;
                let _e341 = quad_radial;
                soft_tex_a = (pow(clamp(_e334.w, 0f, 1f), 1.45f) * _e341);
                let _e344 = dynamic_light;
                if _e344 {
                    local_6 = 0.85f;
                } else {
                    local_6 = 0.62f;
                }
                let _e348 = local_6;
                stack_atten = _e348;
                let _e350 = soft_tex_a;
                let _e351 = v_color_1;
                let _e354 = stack_atten;
                alpha = ((_e350 * _e351.w) * _e354);
            }
        }
    }
    let _e356 = alpha;
    if (_e356 <= 0.004f) {
        discard;
    }
    let _e359 = soft_m;
    let _e362 = push_c;
    if ((_e359 > 0.01f) && (_e362.up_dir.w > 0.5f)) {
        {
            let _e369 = gl_FragCoord_1;
            let _e371 = push_c;
            suv = (_e369.xy * _e371.viewport_near.xy);
            let _e376 = suv;
            let _e377 = textureSample(scene_depth_tex, scene_depth_smp, _e376);
            sd = _e377.x;
            let _e380 = push_c;
            near_p_2 = max(_e380.viewport_near.z, 0.05f);
            let _e386 = sd;
            let _e387 = near_p_2;
            let _e388 = linearize_depth(_e386, _e387);
            z_scene = _e388;
            let _e390 = gl_FragCoord_1;
            let _e392 = near_p_2;
            let _e393 = linearize_depth(_e390.z, _e392);
            z_part = _e393;
            let _e395 = z_scene;
            let _e396 = z_part;
            dz = (_e395 - _e396);
            let _e399 = dz;
            if (_e399 <= 0f) {
                discard;
            }
            let _e402 = alpha;
            let _e404 = soft_m;
            let _e405 = dz;
            alpha = (_e402 * smoothstep(0f, _e404, f32(_e405)));
        }
    }
    let _e409 = push_c;
    if (_e409.viewport_near.w > 0.05f) {
        {
            let _e414 = alpha;
            let _e415 = push_c;
            let _e420 = push_c;
            let _e423 = eye_dist;
            alpha = (_e414 * smoothstep((_e415.viewport_near.w * 0.55f), _e420.viewport_near.w, _e423));
        }
    }
    let _e426 = alpha;
    if (_e426 <= 0.003f) {
        discard;
    }
    let _e429 = tex;
    let _e431 = v_color_1;
    col = (_e429.xyz * _e431.xyz);
    let _e435 = additive;
    if !(_e435) {
        {
            let _e437 = frame;
            if (_e437.sun_color.w >= 0f) {
                let _e442 = frame;
                local_7 = _e442.sun_color.xyz;
            } else {
                local_7 = vec3<f32>(0.9695f, 0.8358f, 0.584f);
            }
            let _e450 = local_7;
            sun_col = _e450;
            let _e452 = frame;
            if (_e452.sun_color.w >= 0f) {
                let _e457 = frame;
                local_8 = _e457.sky_color.xyz;
            } else {
                local_8 = vec3<f32>(0.1687f, 0.2229f, 0.2746f);
            }
            let _e465 = local_8;
            sky_col = _e465;
            let _e467 = frame;
            if (_e467.sun_color.w >= 0f) {
                let _e472 = frame;
                local_9 = _e472.ground_color.xyz;
            } else {
                local_9 = vec3<f32>(0.1788f, 0.1729f, 0.1024f);
            }
            let _e480 = local_9;
            gnd_col = _e480;
            let _e482 = frame;
            if (_e482.sun_color.w >= 0f) {
                let _e487 = frame;
                local_10 = clamp(_e487.sun_color.w, 0f, 1f);
            } else {
                let _e493 = frame;
                local_10 = clamp(_e493.shadow.z, 0f, 1f);
            }
            let _e500 = local_10;
            shadow_scale = _e500;
            let _e502 = dynamic_light;
            if _e502 {
                let _e504 = v_world_pos_1;
                let _e505 = particle_shadow(_e504);
                let _e506 = shadow_scale;
                let _e507 = v_light_1;
                local_11 = mix(1f, _e505, (_e506 * clamp(_e507.w, 0f, 1f)));
            } else {
                local_11 = 1f;
            }
            let _e516 = local_11;
            sh = _e516;
            let _e518 = v_light_1;
            amb_w = clamp(((_e518.x * 0.25f) + 0.12f), 0.06f, 0.85f);
            let _e528 = v_light_1;
            sun_w = clamp((_e528.y * 0.36f), 0.12f, 1.05f);
            let _e536 = v_light_1;
            sky_w = clamp((_e536.z * 0.38f), 0.12f, 1.1f);
            let _e544 = sky_col;
            let _e547 = gnd_col;
            let _e551 = sky_w;
            let _e552 = amb_w;
            let _e555 = sun_col;
            let _e556 = sun_w;
            let _e557 = sh;
            lit = ((((_e544 * 0.62f) + (_e547 * 0.38f)) * (_e551 + _e552)) + (_e555 * (_e556 * _e557)));
            let _e562 = headlights;
            n_beams = i32((_e562.count_night.x + 0.5f));
            let _e569 = headlights;
            night_s = _e569.count_night.y;
            let _e573 = v_extra_1;
            hl_pow = _e573.y;
            let _e576 = n_beams;
            let _e579 = night_s;
            let _e583 = hl_pow;
            if (((_e576 > 0i) && (_e579 > 0.01f)) && (_e583 > 0.01f)) {
                {
                    loop {
                        let _e592 = i;
                        if !((_e592 < 16i)) {
                            break;
                        }
                        {
                            let _e599 = i;
                            let _e600 = n_beams;
                            if (_e599 >= _e600) {
                                break;
                            }
                            let _e602 = v_world_pos_1;
                            let _e603 = i;
                            let _e606 = headlights.beams[_e603];
                            to_p = (_e602 - _e606.origin_range.xyz);
                            let _e611 = to_p;
                            dist = length(_e611);
                            let _e614 = i;
                            let _e617 = headlights.beams[_e614];
                            range = _e617.origin_range.w;
                            let _e621 = dist;
                            let _e622 = range;
                            let _e624 = dist;
                            if ((_e621 > _e622) || (_e624 < 0.2f)) {
                                continue;
                            }
                            let _e628 = i;
                            let _e631 = headlights.beams[_e628];
                            let _e633 = v_world_pos_1;
                            lp = (_e631.proj * vec4<f32>(_e633.x, _e633.y, _e633.z, 1f));
                            let _e641 = lp;
                            if (_e641.w <= 0.1f) {
                                continue;
                            }
                            let _e645 = lp;
                            let _e647 = lp;
                            luv = (((_e645.xy / vec2(_e647.w)) * 0.5f) + vec2(0.5f));
                            let _e657 = luv;
                            let _e661 = luv;
                            let _e666 = luv;
                            let _e671 = luv;
                            if ((((_e657.x < 0f) || (_e661.x > 1f)) || (_e666.y < 0f)) || (_e671.y > 1f)) {
                                continue;
                            }
                            let _e676 = luv;
                            let _e677 = textureSample(headlight_cookie_tex, headlight_cookie_smp, _e676);
                            cookie = _e677.x;
                            let _e681 = dist;
                            let _e682 = range;
                            att = pow(clamp(f32((1f - (_e681 / _e682))), 0f, 1f), 1.8f);
                            let _e692 = hl_acc;
                            let _e693 = i;
                            let _e696 = headlights.beams[_e693];
                            let _e699 = cookie;
                            let _e700 = att;
                            let _e702 = i;
                            let _e705 = headlights.beams[_e702];
                            hl_acc = (_e692 + (_e696.color.xyz * (((_e699 * _e700) * _e705.dir_power.w) * 0.45f)));
                        }
                        continuing {
                            let _e596 = i;
                            i = (_e596 + 1i);
                        }
                    }
                    let _e713 = hl_acc;
                    let _e714 = night_s;
                    let _e715 = hl_pow;
                    hl_scaled = (_e713 * (_e714 * clamp(_e715, 0f, 1.5f)));
                    let _e722 = lit;
                    let _e723 = hl_scaled;
                    let _e726 = hl_scaled;
                    lit = (_e722 + (_e723 / (vec3(1f) + (_e726 * 1.15f))));
                }
            }
            let _e732 = col;
            let _e733 = lit;
            let _e734 = push_c;
            col = (_e732 * (_e733 * _e734.sun_dir.w));
            let _e739 = frame;
            if (_e739.sun_color.w >= 0f) {
                {
                    let _e744 = frame;
                    fog_start = _e744.fog_color.w;
                    let _e748 = frame;
                    fog_dens = max(_e748.fog_params.x, 0f);
                    let _e755 = eye_dist;
                    let _e756 = fog_start;
                    let _e761 = fog_dens;
                    fog_amt = f32(clamp((1f - exp2((-(max((_e755 - _e756), 0f)) * _e761))), 0f, 0.85f));
                    let _e770 = col;
                    let _e771 = frame;
                    let _e774 = fog_amt;
                    col = mix(_e770, _e771.fog_color.xyz, vec3(_e774));
                }
            }
        }
    } else {
        {
            let _e777 = col;
            let _e778 = push_c;
            col = (_e777 * (_e778.sun_dir.w * 2.2f));
        }
    }
    if kLinearOut {
        let _e784 = col;
        local_12 = min(max(_e784, vec3(0f)), vec3(4f));
    } else {
        let _e791 = col;
        let _e792 = encode_srgb(_e791);
        local_12 = _e792;
    }
    let _e794 = local_12;
    out_c = _e794;
    let _e796 = out_c;
    let _e797 = alpha;
    out_color = vec4<f32>(_e796.x, _e796.y, _e796.z, clamp(_e797, 0f, 1f));
    return;
}

@fragment 
fn main(@location(0) v_world_pos: vec3<f32>, @location(1) v_uv: vec2<f32>, @location(2) v_color: vec4<f32>, @location(3) v_light: vec4<f32>, @location(4) v_extra: vec4<f32>, @location(5) v_local_uv: vec2<f32>, @location(6) v_shadow_near: vec4<f32>, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_world_pos_1 = v_world_pos;
    v_uv_1 = v_uv;
    v_color_1 = v_color;
    v_light_1 = v_light;
    v_extra_1 = v_extra;
    v_local_uv_1 = v_local_uv;
    v_shadow_near_1 = v_shadow_near;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e136 = out_color;
    return FragmentOutput(_e136);
}
