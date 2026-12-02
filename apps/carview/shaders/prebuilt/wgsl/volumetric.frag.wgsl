diagnostic(off, derivative_uniformity);

struct VolBeam {
    origin_range: vec4<f32>,
    dir_power: vec4<f32>,
    color_cos: vec4<f32>,
}

struct VolumetricUbo {
    inv_view_proj: mat4x4<f32>,
    shadow_matrix: mat4x4<f32>,
    shadow_matrix_mid: mat4x4<f32>,
    shadow_matrix_far: mat4x4<f32>,
    eye_time: vec4<f32>,
    sun_dir_vis: vec4<f32>,
    sun_col_str: vec4<f32>,
    fog_col_dens: vec4<f32>,
    shadow_p: vec4<f32>,
    up_eyey: vec4<f32>,
    height_p: vec4<f32>,
    beams: array<VolBeam, 8>,
}

struct VolPush {
    proj_params: vec4<f32>,
    vol_params: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_vol: vec4<f32>,
}

@group(0) @binding(0) 
var depth_tex_tex: texture_2d<f32>;
@group(0) @binding(16) 
var depth_tex_smp: sampler;
@group(0) @binding(1) 
var shadow_map_tex: texture_depth_2d;
@group(0) @binding(17) 
var shadow_map_smp: sampler_comparison;
@group(0) @binding(2) 
var vol_in_tex: texture_2d<f32>;
@group(0) @binding(18) 
var vol_in_smp: sampler;
@group(0) @binding(3) 
var<uniform> vol: VolumetricUbo;
@group(2) @binding(0) 
var<uniform> pc: VolPush;
var<private> v_uv_1: vec2<f32>;
var<private> out_vol: vec4<f32>;
var<private> gl_FragCoord_1: vec4<f32>;

fn is_sky_z(z: f32) -> bool {
    var z_1: f32;
    var local: bool;

    z_1 = z;
    let _e40 = pc;
    if (_e40.proj_params.z > 0.5f) {
        let _e45 = z_1;
        local = (_e45 <= 0.0001f);
    } else {
        let _e48 = z_1;
        local = (_e48 >= 0.9999f);
    }
    let _e52 = local;
    return _e52;
}

fn linear_depth_m(z_2: f32) -> f32 {
    var z_3: f32;
    var near_p: f32;
    var local_1: f32;
    var far_p: f32;

    z_3 = z_2;
    let _e40 = pc;
    near_p = max(_e40.proj_params.x, 0.05f);
    let _e46 = pc;
    if (_e46.proj_params.z > 0.5f) {
        {
            let _e51 = z_3;
            if (_e51 <= 0.00001f) {
                local_1 = 100000f;
            } else {
                let _e55 = near_p;
                let _e56 = z_3;
                local_1 = (_e55 / _e56);
            }
            let _e59 = local_1;
            return _e59;
        }
    }
    let _e60 = pc;
    let _e63 = near_p;
    far_p = max(_e60.proj_params.y, (_e63 + 1f));
    let _e68 = near_p;
    let _e69 = far_p;
    let _e71 = far_p;
    let _e72 = z_3;
    let _e73 = far_p;
    let _e74 = near_p;
    return ((_e68 * _e69) / max((_e71 - (_e72 * (_e73 - _e74))), 0.0001f));
}

fn ign(px: vec2<f32>) -> f32 {
    var px_1: vec2<f32>;

    px_1 = px;
    let _e41 = px_1;
    return fract((52.982918f * fract(dot(_e41, vec2<f32>(0.06711056f, 0.00583715f)))));
}

fn hg_phase(cos_theta: f32, g: f32) -> f32 {
    var cos_theta_1: f32;
    var g_1: f32;
    var g2_: f32;
    var denom: f32;

    cos_theta_1 = cos_theta;
    g_1 = g;
    let _e42 = g_1;
    let _e43 = g_1;
    g2_ = (_e42 * _e43);
    let _e47 = g2_;
    let _e50 = g_1;
    let _e52 = cos_theta_1;
    denom = max(((1f + _e47) - ((2f * _e50) * _e52)), 0.02f);
    let _e59 = g2_;
    let _e64 = denom;
    let _e66 = denom;
    return ((1f - _e59) / ((12.566371f * _e64) * sqrt(_e66)));
}

fn sample_csm_vol(p: vec3<f32>) -> f32 {
    var p_1: vec3<f32>;
    var three_c: bool;
    var local_2: f32;
    var inv_c: f32;
    var sn: vec4<f32>;
    var uv: vec2<f32>;
    var sm: vec4<f32>;
    var uv_1: vec2<f32>;
    var sf: vec4<f32>;
    var local_3: f32;
    var x_off: f32;
    var uv_2: vec2<f32>;

    p_1 = p;
    let _e40 = vol;
    if (_e40.shadow_p.x < 0.5f) {
        return 1f;
    }
    let _e46 = vol;
    three_c = (_e46.shadow_p.y > 0.5f);
    let _e52 = three_c;
    if _e52 {
        local_2 = 0.33333334f;
    } else {
        local_2 = 0.5f;
    }
    let _e58 = local_2;
    inv_c = _e58;
    let _e60 = vol;
    let _e62 = p_1;
    sn = (_e60.shadow_matrix * vec4<f32>(_e62.x, _e62.y, _e62.z, 1f));
    let _e70 = sn;
    let _e73 = sn;
    let _e79 = sn;
    let _e84 = sn;
    if (((max(abs(_e70.x), abs(_e73.y)) < 0.98f) && (_e79.z > 0f)) && (_e84.z < 1f)) {
        {
            let _e89 = sn;
            let _e95 = inv_c;
            let _e97 = sn;
            uv = vec2<f32>((((_e89.x * 0.5f) + 0.5f) * _e95), ((_e97.y * 0.5f) + 0.5f));
            let _e105 = uv;
            let _e106 = sn;
            let _e110 = vec3<f32>(_e105.x, _e105.y, _e106.z);
            let _e113 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e110.xy, _e110.z);
            return _e113;
        }
    }
    let _e114 = three_c;
    if _e114 {
        {
            let _e115 = vol;
            let _e117 = p_1;
            sm = (_e115.shadow_matrix_mid * vec4<f32>(_e117.x, _e117.y, _e117.z, 1f));
            let _e125 = sm;
            let _e128 = sm;
            let _e134 = sm;
            let _e139 = sm;
            if (((max(abs(_e125.x), abs(_e128.y)) < 0.98f) && (_e134.z > 0f)) && (_e139.z < 1f)) {
                {
                    let _e144 = sm;
                    let _e150 = inv_c;
                    let _e152 = inv_c;
                    let _e154 = sm;
                    uv_1 = vec2<f32>(((((_e144.x * 0.5f) + 0.5f) * _e150) + _e152), ((_e154.y * 0.5f) + 0.5f));
                    let _e162 = uv_1;
                    let _e163 = sm;
                    let _e167 = vec3<f32>(_e162.x, _e162.y, _e163.z);
                    let _e170 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e167.xy, _e167.z);
                    return _e170;
                }
            }
        }
    }
    let _e171 = vol;
    let _e173 = p_1;
    sf = (_e171.shadow_matrix_far * vec4<f32>(_e173.x, _e173.y, _e173.z, 1f));
    let _e181 = sf;
    let _e184 = sf;
    let _e190 = sf;
    let _e195 = sf;
    if (((max(abs(_e181.x), abs(_e184.y)) < 0.98f) && (_e190.z > 0f)) && (_e195.z < 1f)) {
        {
            let _e200 = three_c;
            if _e200 {
                let _e202 = inv_c;
                local_3 = (2f * _e202);
            } else {
                local_3 = 0.5f;
            }
            let _e206 = local_3;
            x_off = _e206;
            let _e208 = sf;
            let _e214 = inv_c;
            let _e216 = x_off;
            let _e218 = sf;
            uv_2 = vec2<f32>(((((_e208.x * 0.5f) + 0.5f) * _e214) + _e216), ((_e218.y * 0.5f) + 0.5f));
            let _e226 = uv_2;
            let _e227 = sf;
            let _e231 = vec3<f32>(_e226.x, _e226.y, _e227.z);
            let _e234 = textureSampleCompare(shadow_map_tex, shadow_map_smp, _e231.xy, _e231.z);
            return _e234;
        }
    }
    return 1f;
}

fn main_1() {
    var mode: i32;
    var d_c: f32;
    var acc: vec4<f32>;
    var wsum: f32 = 2f;
    var step_uv: vec2<f32>;
    var offs: array<vec2<f32>, 4> = array<vec2<f32>, 4>(vec2<f32>(-1f, 0f), vec2<f32>(1f, 0f), vec2<f32>(0f, -1f), vec2<f32>(0f, 1f));
    var z_tol: f32;
    var i: i32 = 0i;
    var suv: vec2<f32>;
    var sd: f32;
    var w: f32;
    var z_4: f32;
    var sky: bool;
    var ndc: vec2<f32>;
    var wp: vec4<f32>;
    var local_4: f32;
    var world_pt: vec3<f32>;
    var eye: vec3<f32>;
    var ray_vec: vec3<f32>;
    var rlen: f32;
    var ray_dir: vec3<f32>;
    var scene_dist: f32 = 260f;
    var hp: vec4<f32>;
    var hit_pt: vec3<f32>;
    var sun_dir: vec3<f32>;
    var sun_vis: f32;
    var night: f32;
    var beam_count: i32;
    var world_up: vec3<f32>;
    var sun_elev: f32;
    var golden_hour: f32;
    var cos_sun: f32;
    var sun_phase: f32;
    var steps: i32;
    var jitter: f32;
    var bp: vec2<i32>;
    var bayer16_: array<f32, 16> = array<f32, 16>(0.03125f, 0.53125f, 0.15625f, 0.65625f, 0.78125f, 0.28125f, 0.90625f, 0.40625f, 0.21875f, 0.71875f, 0.09375f, 0.59375f, 0.96875f, 0.46875f, 0.84375f, 0.34375f);
    var max_march: f32;
    var local_5: f32;
    var min_march: f32;
    var base_dens: f32;
    var h_start: f32;
    var h_span: f32;
    var h_fade_amt: f32;
    var scatter_acc: vec3<f32> = vec3(0f);
    var transmittance: f32 = 1f;
    var prev_d: f32;
    var view_proj: mat4x4<f32> = mat4x4<f32>(vec4<f32>(1f, 0f, 0f, 0f), vec4<f32>(0f, 1f, 0f, 0f), vec4<f32>(0f, 0f, 1f, 0f), vec4<f32>(0f, 0f, 0f, 1f));
    var beam_oc: array<vec4<f32>, 8>;
    var eval_beams: bool;
    var bi: i32 = 0i;
    var i_1: i32 = 0i;
    var u: f32;
    var d: f32;
    var ds: f32;
    var P: vec3<f32>;
    var world_y: f32;
    var hu: f32;
    var h_smooth: f32;
    var dens: f32;
    var step_in: vec3<f32>;
    var lit: f32;
    var shaft_gain: f32;
    var pc_p: vec4<f32>;
    var local_6: f32;
    var depth_p: f32;
    var bi_1: i32;
    var orig: vec3<f32>;
    var range: f32;
    var to_p: vec3<f32>;
    var d2_: f32;
    var dist: f32;
    var ldir: vec3<f32>;
    var ang_cos: f32;
    var cone_cos: f32;
    var beam_vis: f32;
    var oc: vec4<f32>;
    var local_7: f32;
    var depth_o: f32;
    var min_end_d: f32;
    var kProbes: array<f32, 3>;
    var pi: i32;
    var qc: vec4<f32>;
    var quv: vec2<f32>;
    var qz: f32;
    var q_d: f32;
    var s_d: f32;
    var bias: f32;
    var occ: f32;
    var cone_w: f32;
    var near_w: f32;
    var dist_w: f32;
    var beam_phase: f32;
    var raw_p: f32;
    var power: f32;
    var ext: f32;

    let _e38 = pc;
    mode = i32((_e38.vol_params.z + 0.5f));
    let _e45 = mode;
    if (_e45 == 1i) {
        {
            let _e48 = v_uv_1;
            let _e49 = textureSample(depth_tex_tex, depth_tex_smp, _e48);
            let _e51 = linear_depth_m(_e49.x);
            d_c = _e51;
            let _e53 = v_uv_1;
            let _e54 = textureSample(vol_in_tex, vol_in_smp, _e53);
            acc = (_e54 * 2f);
            let _e60 = pc;
            let _e63 = pc;
            step_uv = vec2<f32>(_e60.vol_params.y, _e63.vol_params.w);
            let _e84 = d_c;
            z_tol = max((_e84 * 0.08f), 2.5f);
            loop {
                let _e92 = i;
                if !((_e92 < 4i)) {
                    break;
                }
                {
                    let _e99 = v_uv_1;
                    let _e100 = i;
                    let _e102 = offs[_e100];
                    let _e103 = step_uv;
                    suv = clamp((_e99 + (_e102 * _e103)), vec2(0.001f), vec2(0.999f));
                    let _e112 = suv;
                    let _e113 = textureSample(depth_tex_tex, depth_tex_smp, _e112);
                    let _e115 = linear_depth_m(_e113.x);
                    sd = _e115;
                    let _e117 = sd;
                    let _e118 = d_c;
                    let _e122 = z_tol;
                    w = exp((-(abs((_e117 - _e118))) / _e122));
                    let _e126 = acc;
                    let _e127 = suv;
                    let _e128 = textureSample(vol_in_tex, vol_in_smp, _e127);
                    let _e129 = w;
                    acc = (_e126 + (_e128 * _e129));
                    let _e132 = wsum;
                    let _e133 = w;
                    wsum = (_e132 + _e133);
                }
                continuing {
                    let _e96 = i;
                    i = (_e96 + 1i);
                }
            }
            let _e135 = acc;
            let _e136 = wsum;
            out_vol = (_e135 / vec4(max(_e136, 0.0001f)));
            return;
        }
    }
    let _e141 = v_uv_1;
    let _e142 = textureSample(depth_tex_tex, depth_tex_smp, _e141);
    z_4 = _e142.x;
    let _e145 = z_4;
    let _e146 = is_sky_z(_e145);
    sky = _e146;
    let _e148 = v_uv_1;
    ndc = ((_e148 * 2f) - vec2(1f));
    let _e155 = vol;
    let _e157 = ndc;
    wp = (_e155.inv_view_proj * vec4<f32>(_e157.x, _e157.y, 0.5f, 1f));
    let _e165 = wp;
    let _e167 = wp;
    let _e174 = wp;
    if (_e174.w >= 0f) {
        local_4 = 1f;
    } else {
        local_4 = -1f;
    }
    let _e182 = local_4;
    world_pt = ((_e165.xyz / vec3(max(abs(_e167.w), 0.00001f))) * _e182);
    let _e185 = vol;
    eye = _e185.eye_time.xyz;
    let _e189 = world_pt;
    let _e190 = eye;
    ray_vec = (_e189 - _e190);
    let _e193 = ray_vec;
    rlen = length(_e193);
    let _e196 = rlen;
    if (_e196 < 0.0001f) {
        {
            out_vol = vec4<f32>(0f, 0f, 0f, 1f);
            return;
        }
    }
    let _e204 = ray_vec;
    let _e205 = rlen;
    ray_dir = (_e204 / vec3(_e205));
    let _e211 = sky;
    if !(_e211) {
        {
            let _e213 = vol;
            let _e215 = ndc;
            let _e216 = z_4;
            hp = (_e213.inv_view_proj * vec4<f32>(_e215.x, _e215.y, _e216, 1f));
            let _e223 = hp;
            if (abs(_e223.w) > 0.000001f) {
                {
                    let _e228 = hp;
                    let _e230 = hp;
                    hit_pt = (_e228.xyz / vec3(_e230.w));
                    let _e235 = hit_pt;
                    let _e236 = eye;
                    scene_dist = min(length((_e235 - _e236)), 260f);
                }
            } else {
                {
                    let _e241 = z_4;
                    let _e242 = linear_depth_m(_e241);
                    scene_dist = min(_e242, 260f);
                }
            }
        }
    }
    let _e245 = vol;
    sun_dir = normalize(_e245.sun_dir_vis.xyz);
    let _e250 = vol;
    sun_vis = clamp(_e250.sun_dir_vis.w, 0f, 1f);
    let _e257 = vol;
    night = clamp(_e257.shadow_p.z, 0f, 1f);
    let _e264 = vol;
    beam_count = clamp(i32((_e264.shadow_p.w + 0.5f)), 0i, 8i);
    let _e274 = vol;
    world_up = normalize(_e274.up_eyey.xyz);
    let _e279 = sun_dir;
    let _e280 = world_up;
    sun_elev = clamp(dot(_e279, _e280), 0f, 1f);
    let _e289 = sun_elev;
    let _e292 = sun_vis;
    golden_hour = ((1f - smoothstep(0.06f, 0.65f, _e289)) * _e292);
    let _e295 = ray_dir;
    let _e296 = sun_dir;
    cos_sun = dot(_e295, _e296);
    let _e300 = cos_sun;
    let _e302 = hg_phase(_e300, 0.72f);
    let _e305 = cos_sun;
    let _e307 = hg_phase(_e305, 0.25f);
    sun_phase = mix(0.22f, ((_e302 * 1.35f) + (_e307 * 0.45f)), 0.85f);
    let _e314 = pc;
    steps = clamp(i32((_e314.vol_params.x + 0.5f)), 8i, 32i);
    let _e325 = vol;
    if (_e325.height_p.w > 0.0001f) {
        {
            let _e331 = gl_FragCoord_1;
            let _e333 = ign(_e331.xy);
            let _e334 = vol;
            jitter = fract((_e333 + (_e334.height_p.w * 0.618034f)));
        }
    } else {
        {
            let _e341 = gl_FragCoord_1;
            bp = (vec2<i32>(_e341.xy) & vec2(3i));
            let _e366 = bp;
            let _e370 = bp;
            let _e374 = bayer16_[((_e366.y * 4i) + _e370.x)];
            jitter = _e374;
        }
    }
    let _e375 = scene_dist;
    max_march = min(_e375, 240f);
    let _e379 = night;
    let _e382 = beam_count;
    if ((_e379 > 0.02f) && (_e382 > 0i)) {
        local_5 = 2f;
    } else {
        local_5 = 8f;
    }
    let _e389 = local_5;
    min_march = _e389;
    let _e391 = max_march;
    let _e392 = min_march;
    if (_e391 <= _e392) {
        {
            out_vol = vec4<f32>(0f, 0f, 0f, 1f);
            return;
        }
    }
    let _e399 = vol;
    let _e404 = golden_hour;
    let _e408 = night;
    base_dens = clamp((((_e399.fog_col_dens.w * 0.45f) + (_e404 * 0.0014f)) + (_e408 * 0.0016f)), 0.0003f, 0.0065f);
    let _e416 = vol;
    h_start = _e416.height_p.x;
    let _e420 = vol;
    let _e423 = h_start;
    h_span = max((_e420.height_p.y - _e423), 20f);
    let _e428 = vol;
    h_fade_amt = clamp(_e428.height_p.z, 0f, 0.95f);
    let _e440 = min_march;
    prev_d = _e440;
    let _e451 = night;
    let _e454 = beam_count;
    eval_beams = ((_e451 > 0.02f) && (_e454 > 0i));
    let _e459 = eval_beams;
    if _e459 {
        {
            let _e460 = vol;
            view_proj = _naga_inverse_4x4_f32(_e460.inv_view_proj);
            loop {
                let _e465 = bi;
                let _e466 = beam_count;
                if !((_e465 < _e466)) {
                    break;
                }
                {
                    let _e472 = bi;
                    let _e474 = view_proj;
                    let _e475 = bi;
                    let _e478 = vol.beams[_e475];
                    let _e480 = _e478.origin_range.xyz;
                    beam_oc[_e472] = (_e474 * vec4<f32>(_e480.x, _e480.y, _e480.z, 1f));
                }
                continuing {
                    let _e469 = bi;
                    bi = (_e469 + 1i);
                }
            }
        }
    }
    loop {
        let _e489 = i_1;
        let _e490 = steps;
        if !((_e489 < _e490)) {
            break;
        }
        {
            let _e496 = i_1;
            let _e498 = jitter;
            let _e500 = steps;
            u = ((f32(_e496) + _e498) / f32(_e500));
            let _e504 = min_march;
            let _e505 = max_march;
            let _e506 = u;
            let _e509 = u;
            d = mix(_e504, _e505, (_e506 * (0.28f + (0.72f * _e509))));
            let _e515 = d;
            let _e516 = prev_d;
            ds = max((_e515 - _e516), 0.15f);
            let _e521 = d;
            prev_d = _e521;
            let _e522 = eye;
            let _e523 = ray_dir;
            let _e524 = d;
            P = (_e522 + (_e523 * _e524));
            let _e528 = P;
            let _e529 = eye;
            let _e531 = world_up;
            let _e533 = vol;
            world_y = (dot((_e528 - _e529), _e531) + _e533.up_eyey.w);
            let _e538 = world_y;
            let _e539 = h_start;
            let _e541 = h_span;
            hu = clamp(((_e538 - _e539) / _e541), 0f, 1f);
            let _e547 = hu;
            let _e548 = hu;
            let _e552 = hu;
            h_smooth = ((_e547 * _e548) * (3f - (2f * _e552)));
            let _e557 = base_dens;
            let _e559 = h_smooth;
            let _e560 = h_fade_amt;
            dens = (_e557 * (1f - ((_e559 * _e560) * 0.75f)));
            step_in = vec3(0f);
            let _e570 = sun_vis;
            let _e573 = d;
            if ((_e570 > 0.01f) && (_e573 > 8f)) {
                {
                    let _e577 = P;
                    let _e578 = sample_csm_vol(_e577);
                    lit = _e578;
                    let _e580 = vol;
                    let _e585 = golden_hour;
                    shaft_gain = (_e580.sun_col_str.w * (0.35f + (1.45f * _e585)));
                    let _e590 = step_in;
                    let _e591 = vol;
                    let _e594 = lit;
                    let _e595 = sun_phase;
                    let _e597 = shaft_gain;
                    step_in = (_e590 + (_e591.sun_col_str.xyz * ((_e594 * _e595) * _e597)));
                }
            }
            let _e601 = eval_beams;
            let _e602 = d;
            let _e606 = d;
            let _e607 = scene_dist;
            if ((_e601 && (_e602 < 120f)) && (_e606 < _e607)) {
                {
                    let _e610 = view_proj;
                    let _e611 = P;
                    pc_p = (_e610 * vec4<f32>(_e611.x, _e611.y, _e611.z, 1f));
                    let _e619 = pc_p;
                    if (_e619.w > 0.05f) {
                        let _e623 = pc_p;
                        let _e625 = pc_p;
                        let _e628 = linear_depth_m((_e623.z / _e625.w));
                        local_6 = _e628;
                    } else {
                        let _e629 = d;
                        local_6 = _e629;
                    }
                    let _e631 = local_6;
                    depth_p = _e631;
                    bi_1 = 0i;
                    loop {
                        let _e635 = bi_1;
                        let _e636 = beam_count;
                        if !((_e635 < _e636)) {
                            break;
                        }
                        {
                            let _e642 = bi_1;
                            let _e645 = vol.beams[_e642];
                            orig = _e645.origin_range.xyz;
                            let _e649 = bi_1;
                            let _e652 = vol.beams[_e649];
                            range = max(_e652.origin_range.w, 1f);
                            let _e658 = P;
                            let _e659 = orig;
                            to_p = (_e658 - _e659);
                            let _e662 = to_p;
                            let _e663 = to_p;
                            d2_ = dot(_e662, _e663);
                            let _e666 = d2_;
                            let _e667 = range;
                            let _e668 = range;
                            let _e671 = d2_;
                            if ((_e666 >= (_e667 * _e668)) || (_e671 < 0.25f)) {
                                continue;
                            }
                            let _e675 = d2_;
                            dist = sqrt(_e675);
                            let _e678 = to_p;
                            let _e679 = dist;
                            ldir = (_e678 / vec3(_e679));
                            let _e683 = ldir;
                            let _e684 = bi_1;
                            let _e687 = vol.beams[_e684];
                            ang_cos = dot(_e683, _e687.dir_power.xyz);
                            let _e692 = bi_1;
                            let _e695 = vol.beams[_e692];
                            cone_cos = _e695.color_cos.w;
                            let _e699 = ang_cos;
                            let _e700 = cone_cos;
                            if (_e699 <= _e700) {
                                continue;
                            }
                            beam_vis = 1f;
                            let _e704 = bi_1;
                            let _e706 = beam_oc[_e704];
                            oc = _e706;
                            let _e708 = oc;
                            if (_e708.w > 0.05f) {
                                let _e712 = oc;
                                let _e714 = oc;
                                let _e717 = linear_depth_m((_e712.z / _e714.w));
                                local_7 = _e717;
                            } else {
                                local_7 = 0f;
                            }
                            let _e720 = local_7;
                            depth_o = _e720;
                            let _e722 = depth_o;
                            let _e723 = depth_p;
                            min_end_d = min(_e722, _e723);
                            kProbes = array<f32, 3>(0.25f, 0.55f, 0.82f);
                            pi = 0i;
                            loop {
                                let _e733 = pi;
                                if !((_e733 < 3i)) {
                                    break;
                                }
                                {
                                    let _e740 = oc;
                                    let _e741 = pc_p;
                                    let _e742 = pi;
                                    let _e744 = kProbes[_e742];
                                    qc = mix(_e740, _e741, vec4(_e744));
                                    let _e748 = qc;
                                    if (_e748.w <= 0.1f) {
                                        continue;
                                    }
                                    let _e752 = qc;
                                    let _e754 = qc;
                                    quv = (((_e752.xy / vec2(_e754.w)) * 0.5f) + vec2(0.5f));
                                    let _e764 = quv;
                                    let _e768 = quv;
                                    let _e773 = quv;
                                    let _e778 = quv;
                                    if ((((_e764.x <= 0.002f) || (_e768.x >= 0.998f)) || (_e773.y <= 0.002f)) || (_e778.y >= 0.998f)) {
                                        continue;
                                    }
                                    let _e783 = quv;
                                    let _e784 = textureSample(depth_tex_tex, depth_tex_smp, _e783);
                                    qz = _e784.x;
                                    let _e787 = qz;
                                    let _e788 = is_sky_z(_e787);
                                    if _e788 {
                                        continue;
                                    }
                                    let _e789 = qc;
                                    let _e791 = qc;
                                    let _e794 = linear_depth_m((_e789.z / _e791.w));
                                    q_d = _e794;
                                    let _e796 = qz;
                                    let _e797 = linear_depth_m(_e796);
                                    s_d = _e797;
                                    let _e799 = s_d;
                                    let _e800 = min_end_d;
                                    let _e804 = s_d;
                                    let _e808 = depth_o;
                                    let _e809 = depth_p;
                                    if (((_e799 < (_e800 - 0.35f)) && (_e804 < 7.5f)) && (_e808 < _e809)) {
                                        continue;
                                    }
                                    let _e813 = q_d;
                                    bias = max(0.35f, (_e813 * 0.035f));
                                    let _e818 = bias;
                                    let _e819 = bias;
                                    let _e821 = q_d;
                                    let _e826 = q_d;
                                    let _e827 = s_d;
                                    occ = smoothstep(_e818, (_e819 + max(1.2f, (_e821 * 0.08f))), (_e826 - _e827));
                                    let _e831 = beam_vis;
                                    let _e833 = occ;
                                    beam_vis = (_e831 * (1f - _e833));
                                    let _e836 = beam_vis;
                                    if (_e836 < 0.02f) {
                                        break;
                                    }
                                }
                                continuing {
                                    let _e737 = pi;
                                    pi = (_e737 + 1i);
                                }
                            }
                            let _e839 = beam_vis;
                            if (_e839 < 0.02f) {
                                continue;
                            }
                            let _e842 = cone_cos;
                            let _e843 = cone_cos;
                            let _e847 = ang_cos;
                            cone_w = smoothstep(_e842, mix(_e843, 1f, 0.58f), _e847);
                            let _e850 = cone_w;
                            let _e851 = cone_w;
                            cone_w = (_e850 * _e851);
                            let _e855 = dist;
                            near_w = smoothstep(2f, 7f, _e855);
                            let _e859 = dist;
                            let _e860 = range;
                            let _e870 = d2_;
                            dist_w = (pow(clamp((1f - (_e859 / _e860)), 0f, 1f), 1.8f) / (1f + (0.028f * _e870)));
                            let _e877 = ray_dir;
                            let _e878 = ldir;
                            let _e881 = hg_phase(dot(_e877, _e878), 0.48f);
                            let _e885 = ray_dir;
                            let _e887 = ldir;
                            let _e890 = hg_phase(dot(-(_e885), _e887), 0.52f);
                            beam_phase = ((0.22f + (0.42f * _e881)) + (0.65f * _e890));
                            let _e894 = bi_1;
                            let _e897 = vol.beams[_e894];
                            raw_p = max(_e897.dir_power.w, 0f);
                            let _e903 = raw_p;
                            let _e909 = raw_p;
                            let _e919 = night;
                            power = (((min(_e903, 2f) * 0.35f) + (log2((1f + max((_e909 - 2f), 0f))) * 0.14f)) * _e919);
                            let _e922 = step_in;
                            let _e923 = bi_1;
                            let _e926 = vol.beams[_e923];
                            let _e929 = cone_w;
                            let _e930 = near_w;
                            let _e932 = dist_w;
                            let _e934 = beam_phase;
                            let _e936 = power;
                            let _e938 = beam_vis;
                            step_in = (_e922 + (_e926.color_cos.xyz * ((((((_e929 * _e930) * _e932) * _e934) * _e936) * _e938) * 1.15f)));
                        }
                        continuing {
                            let _e639 = bi_1;
                            bi_1 = (_e639 + 1i);
                        }
                    }
                }
            }
            let _e944 = dens;
            let _e946 = ds;
            ext = exp((-(_e944) * _e946));
            let _e950 = scatter_acc;
            let _e951 = transmittance;
            let _e952 = step_in;
            let _e954 = dens;
            let _e955 = ds;
            scatter_acc = (_e950 + ((_e951 * _e952) * (_e954 * _e955)));
            let _e959 = transmittance;
            let _e960 = ext;
            transmittance = (_e959 * _e960);
            let _e962 = transmittance;
            if (_e962 < 0.08f) {
                break;
            }
        }
        continuing {
            let _e493 = i_1;
            i_1 = (_e493 + 1i);
        }
    }
    let _e965 = scatter_acc;
    let _e970 = clamp(_e965, vec3(0f), vec3(2f));
    out_vol = vec4<f32>(_e970.x, _e970.y, _e970.z, 1f);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e51 = out_vol;
    return FragmentOutput(_e51);
}

fn _naga_inverse_4x4_f32(m: mat4x4<f32>) -> mat4x4<f32> {
   let sub_factor00: f32 = m[2][2] * m[3][3] - m[3][2] * m[2][3];
   let sub_factor01: f32 = m[2][1] * m[3][3] - m[3][1] * m[2][3];
   let sub_factor02: f32 = m[2][1] * m[3][2] - m[3][1] * m[2][2];
   let sub_factor03: f32 = m[2][0] * m[3][3] - m[3][0] * m[2][3];
   let sub_factor04: f32 = m[2][0] * m[3][2] - m[3][0] * m[2][2];
   let sub_factor05: f32 = m[2][0] * m[3][1] - m[3][0] * m[2][1];
   let sub_factor06: f32 = m[1][2] * m[3][3] - m[3][2] * m[1][3];
   let sub_factor07: f32 = m[1][1] * m[3][3] - m[3][1] * m[1][3];
   let sub_factor08: f32 = m[1][1] * m[3][2] - m[3][1] * m[1][2];
   let sub_factor09: f32 = m[1][0] * m[3][3] - m[3][0] * m[1][3];
   let sub_factor10: f32 = m[1][0] * m[3][2] - m[3][0] * m[1][2];
   let sub_factor11: f32 = m[1][1] * m[3][3] - m[3][1] * m[1][3];
   let sub_factor12: f32 = m[1][0] * m[3][1] - m[3][0] * m[1][1];
   let sub_factor13: f32 = m[1][2] * m[2][3] - m[2][2] * m[1][3];
   let sub_factor14: f32 = m[1][1] * m[2][3] - m[2][1] * m[1][3];
   let sub_factor15: f32 = m[1][1] * m[2][2] - m[2][1] * m[1][2];
   let sub_factor16: f32 = m[1][0] * m[2][3] - m[2][0] * m[1][3];
   let sub_factor17: f32 = m[1][0] * m[2][2] - m[2][0] * m[1][2];
   let sub_factor18: f32 = m[1][0] * m[2][1] - m[2][0] * m[1][1];

   var adj: mat4x4<f32>;
   adj[0][0] =   (m[1][1] * sub_factor00 - m[1][2] * sub_factor01 + m[1][3] * sub_factor02);
   adj[1][0] = - (m[1][0] * sub_factor00 - m[1][2] * sub_factor03 + m[1][3] * sub_factor04);
   adj[2][0] =   (m[1][0] * sub_factor01 - m[1][1] * sub_factor03 + m[1][3] * sub_factor05);
   adj[3][0] = - (m[1][0] * sub_factor02 - m[1][1] * sub_factor04 + m[1][2] * sub_factor05);
   adj[0][1] = - (m[0][1] * sub_factor00 - m[0][2] * sub_factor01 + m[0][3] * sub_factor02);
   adj[1][1] =   (m[0][0] * sub_factor00 - m[0][2] * sub_factor03 + m[0][3] * sub_factor04);
   adj[2][1] = - (m[0][0] * sub_factor01 - m[0][1] * sub_factor03 + m[0][3] * sub_factor05);
   adj[3][1] =   (m[0][0] * sub_factor02 - m[0][1] * sub_factor04 + m[0][2] * sub_factor05);
   adj[0][2] =   (m[0][1] * sub_factor06 - m[0][2] * sub_factor07 + m[0][3] * sub_factor08);
   adj[1][2] = - (m[0][0] * sub_factor06 - m[0][2] * sub_factor09 + m[0][3] * sub_factor10);
   adj[2][2] =   (m[0][0] * sub_factor11 - m[0][1] * sub_factor09 + m[0][3] * sub_factor12);
   adj[3][2] = - (m[0][0] * sub_factor08 - m[0][1] * sub_factor10 + m[0][2] * sub_factor12);
   adj[0][3] = - (m[0][1] * sub_factor13 - m[0][2] * sub_factor14 + m[0][3] * sub_factor15);
   adj[1][3] =   (m[0][0] * sub_factor13 - m[0][2] * sub_factor16 + m[0][3] * sub_factor17);
   adj[2][3] = - (m[0][0] * sub_factor14 - m[0][1] * sub_factor16 + m[0][3] * sub_factor18);
   adj[3][3] =   (m[0][0] * sub_factor15 - m[0][1] * sub_factor17 + m[0][2] * sub_factor18);

   let det = (m[0][0] * adj[0][0] + m[0][1] * adj[1][0] + m[0][2] * adj[2][0] + m[0][3] * adj[3][0]);

   return adj * (1 / det);
}
