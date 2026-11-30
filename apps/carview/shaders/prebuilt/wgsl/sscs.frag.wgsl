diagnostic(off, derivative_uniformity);

struct SscsPush {
    proj_params: vec4<f32>,
    sun_view: vec4<f32>,
    sscs_params: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_shadow: vec4<f32>,
}

@group(0) @binding(0) 
var depth_tex_tex: texture_2d<f32>;
@group(0) @binding(16) 
var depth_tex_smp: sampler;
@group(2) @binding(0) 
var<uniform> pc: SscsPush;
var<private> v_uv_1: vec2<f32>;
var<private> out_shadow: vec4<f32>;
var<private> gl_FragCoord_1: vec4<f32>;

fn linear_depth(uv: vec2<f32>) -> f32 {
    var uv_1: vec2<f32>;
    var z: f32;
    var near_p: f32;
    var local: f32;
    var far_p: f32;

    uv_1 = uv;
    let _e13 = uv_1;
    let _e19 = textureSample(depth_tex_tex, depth_tex_smp, clamp(_e13, vec2(0.0005f), vec2(0.9995f)));
    z = _e19.x;
    let _e22 = pc;
    near_p = max(_e22.proj_params.z, 0.05f);
    let _e28 = pc;
    if (_e28.sscs_params.z > 0.5f) {
        {
            let _e33 = z;
            if (_e33 <= 0.00001f) {
                local = 100000f;
            } else {
                let _e37 = near_p;
                let _e38 = z;
                local = (_e37 / _e38);
            }
            let _e41 = local;
            return _e41;
        }
    }
    let _e42 = pc;
    let _e45 = near_p;
    far_p = max(_e42.proj_params.w, (_e45 + 1f));
    let _e50 = near_p;
    let _e51 = far_p;
    let _e53 = far_p;
    let _e54 = z;
    let _e55 = far_p;
    let _e56 = near_p;
    return ((_e50 * _e51) / max((_e53 - (_e54 * (_e55 - _e56))), 0.0001f));
}

fn view_pos_from_depth(uv_2: vec2<f32>, d: f32) -> vec3<f32> {
    var uv_3: vec2<f32>;
    var d_1: f32;
    var ndc: vec2<f32>;
    var local_1: f32;
    var p00_: f32;
    var local_2: f32;
    var p11_: f32;

    uv_3 = uv_2;
    d_1 = d;
    let _e15 = uv_3;
    ndc = ((_e15 * 2f) - vec2(1f));
    let _e22 = pc;
    if (abs(_e22.proj_params.x) > 0.0001f) {
        let _e28 = pc;
        local_1 = _e28.proj_params.x;
    } else {
        local_1 = 1f;
    }
    let _e33 = local_1;
    p00_ = _e33;
    let _e35 = pc;
    if (abs(_e35.proj_params.y) > 0.0001f) {
        let _e41 = pc;
        local_2 = _e41.proj_params.y;
    } else {
        local_2 = -1f;
    }
    let _e47 = local_2;
    p11_ = _e47;
    let _e49 = ndc;
    let _e51 = d_1;
    let _e53 = p00_;
    let _e55 = ndc;
    let _e57 = d_1;
    let _e59 = p11_;
    let _e61 = d_1;
    return vec3<f32>(((_e49.x * _e51) / _e53), ((_e55.y * _e57) / _e59), -(_e61));
}

fn project_view_to_uv(p: vec3<f32>) -> vec2<f32> {
    var p_1: vec3<f32>;
    var d_2: f32;
    var ndc_1: vec2<f32>;

    p_1 = p;
    let _e13 = p_1;
    d_2 = max(-(_e13.z), 0.0001f);
    let _e19 = p_1;
    let _e21 = pc;
    let _e25 = d_2;
    let _e27 = p_1;
    let _e29 = pc;
    let _e33 = d_2;
    ndc_1 = vec2<f32>(((_e19.x * _e21.proj_params.x) / _e25), ((_e27.y * _e29.proj_params.y) / _e33));
    let _e37 = ndc_1;
    return ((_e37 * 0.5f) + vec2(0.5f));
}

fn ign(px: vec2<f32>) -> f32 {
    var px_1: vec2<f32>;

    px_1 = px;
    let _e14 = px_1;
    return fract((52.982918f * fract(dot(_e14, vec2<f32>(0.06711056f, 0.00583715f)))));
}

fn main_1() {
    var sun_vis: f32;
    var strength: f32;
    var center_d: f32;
    var P: vec3<f32>;
    var sun_v: vec3<f32>;
    var slen: f32;
    var ray_len: f32;
    var near_p_1: f32;
    var safe_t: f32;
    var steps: i32;
    var local_3: f32;
    var jitter: f32;
    var bias: f32;
    var thickness: f32;
    var occ: f32 = 0f;
    var i: i32 = 0i;
    var t: f32;
    var frac: f32;
    var ray_p: vec3<f32>;
    var ray_uv: vec2<f32>;
    var scene_d: f32;
    var ray_d: f32;
    var delta: f32;
    var thick_fade: f32;
    var step_fade: f32;
    var edge_d: vec2<f32>;
    var edge_fade: f32;
    var dist_fade: f32;
    var lit: f32;

    let _e11 = pc;
    sun_vis = clamp(_e11.sun_view.w, 0f, 1f);
    let _e18 = pc;
    strength = clamp(_e18.sscs_params.y, 0f, 1f);
    let _e25 = sun_vis;
    let _e28 = strength;
    if ((_e25 < 0.01f) || (_e28 < 0.01f)) {
        {
            out_shadow = vec4(1f);
            return;
        }
    }
    let _e34 = v_uv_1;
    let _e35 = linear_depth(_e34);
    center_d = _e35;
    let _e37 = center_d;
    if (_e37 > 140f) {
        {
            out_shadow = vec4(1f);
            return;
        }
    }
    let _e42 = v_uv_1;
    let _e43 = center_d;
    let _e44 = view_pos_from_depth(_e42, _e43);
    P = _e44;
    let _e46 = pc;
    sun_v = _e46.sun_view.xyz;
    let _e50 = sun_v;
    slen = length(_e50);
    let _e53 = slen;
    if (_e53 < 0.0001f) {
        {
            out_shadow = vec4(1f);
            return;
        }
    }
    let _e58 = sun_v;
    let _e59 = slen;
    sun_v = (_e58 / vec3(_e59));
    let _e62 = center_d;
    ray_len = clamp((_e62 * 0.032f), 0.32f, 1.8f);
    let _e69 = pc;
    near_p_1 = max(_e69.proj_params.z, 0.05f);
    let _e75 = P;
    let _e77 = sun_v;
    let _e79 = ray_len;
    let _e82 = near_p_1;
    if ((_e75.z + (_e77.z * _e79)) > (-(_e82) * 1.15f)) {
        {
            let _e87 = near_p_1;
            let _e91 = P;
            let _e94 = sun_v;
            safe_t = (((-(_e87) * 1.15f) - _e91.z) / max(_e94.z, 0.0001f));
            let _e100 = ray_len;
            let _e101 = safe_t;
            ray_len = min(_e100, max(_e101, 0f));
        }
    }
    let _e105 = ray_len;
    if (_e105 < 0.04f) {
        {
            out_shadow = vec4(1f);
            return;
        }
    }
    let _e110 = pc;
    steps = clamp(i32((_e110.sscs_params.x + 0.5f)), 6i, 16i);
    let _e121 = pc;
    if (_e121.sscs_params.w > 0.5f) {
        let _e126 = gl_FragCoord_1;
        let _e128 = ign(_e126.xy);
        let _e129 = pc;
        local_3 = fract((_e128 + (_e129.sscs_params.w * 0.618034f)));
    } else {
        local_3 = 0.25f;
    }
    let _e138 = local_3;
    jitter = _e138;
    let _e141 = center_d;
    bias = clamp((0.048f + (_e141 * 0.0042f)), 0.048f, 0.25f);
    let _e150 = center_d;
    thickness = clamp((0.115f + (_e150 * 0.011f)), 0.115f, 0.48f);
    loop {
        let _e162 = i;
        let _e163 = steps;
        if !((_e162 < _e163)) {
            break;
        }
        {
            let _e169 = i;
            let _e173 = jitter;
            let _e177 = steps;
            t = (((f32(_e169) + 0.35f) + (_e173 * 0.65f)) / f32(_e177));
            let _e181 = t;
            let _e184 = t;
            frac = (_e181 * (0.45f + (0.55f * _e184)));
            let _e189 = P;
            let _e190 = sun_v;
            let _e191 = ray_len;
            let _e192 = frac;
            ray_p = (_e189 + (_e190 * (_e191 * _e192)));
            let _e197 = ray_p;
            let _e198 = project_view_to_uv(_e197);
            ray_uv = _e198;
            let _e200 = ray_uv;
            let _e204 = ray_uv;
            let _e209 = ray_uv;
            let _e214 = ray_uv;
            if ((((_e200.x <= 0.002f) || (_e204.x >= 0.998f)) || (_e209.y <= 0.002f)) || (_e214.y >= 0.998f)) {
                break;
            }
            let _e219 = ray_uv;
            let _e220 = linear_depth(_e219);
            scene_d = _e220;
            let _e222 = ray_p;
            ray_d = -(_e222.z);
            let _e226 = ray_d;
            let _e227 = scene_d;
            delta = (_e226 - _e227);
            let _e230 = delta;
            let _e231 = bias;
            let _e233 = delta;
            let _e234 = thickness;
            if ((_e230 > _e231) && (_e233 < _e234)) {
                {
                    let _e238 = thickness;
                    let _e241 = thickness;
                    let _e242 = delta;
                    thick_fade = (1f - smoothstep((_e238 * 0.55f), _e241, _e242));
                    let _e249 = frac;
                    step_fade = (1f - smoothstep(0.65f, 1f, _e249));
                    let _e253 = ray_uv;
                    let _e256 = ray_uv;
                    edge_d = min(_e253, (vec2(1f) - _e256));
                    let _e262 = edge_d;
                    let _e264 = edge_d;
                    edge_fade = smoothstep(0f, 0.04f, min(_e262.x, _e264.y));
                    let _e269 = occ;
                    let _e270 = thick_fade;
                    let _e271 = step_fade;
                    let _e273 = edge_fade;
                    occ = max(_e269, ((_e270 * _e271) * _e273));
                    let _e276 = occ;
                    if (_e276 > 0.96f) {
                        break;
                    }
                }
            }
        }
        continuing {
            let _e166 = i;
            i = (_e166 + 1i);
        }
    }
    let _e282 = center_d;
    dist_fade = (1f - smoothstep(55f, 135f, _e282));
    let _e287 = occ;
    let _e288 = strength;
    let _e290 = sun_vis;
    let _e292 = dist_fade;
    lit = (1f - clamp((((_e287 * _e288) * _e290) * _e292), 0f, 0.68f));
    let _e299 = lit;
    let _e300 = lit;
    let _e301 = lit;
    out_shadow = vec4<f32>(_e299, _e300, _e301, 1f);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e20 = out_shadow;
    return FragmentOutput(_e20);
}
