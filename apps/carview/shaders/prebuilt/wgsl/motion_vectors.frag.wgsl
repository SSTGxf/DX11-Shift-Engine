diagnostic(off, derivative_uniformity);

struct MotionPush {
    prev_vp_inv_curr_vp: mat4x4<f32>,
    params: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_motion: vec4<f32>,
}

@group(0) @binding(0) 
var depth_tex_tex: texture_2d<f32>;
@group(0) @binding(16) 
var depth_tex_smp: sampler;
@group(2) @binding(0) 
var<uniform> pc: MotionPush;
var<private> v_uv_1: vec2<f32>;
var<private> out_motion: vec4<f32>;

fn linear_depth_m(z: f32, near_p: f32, rev_z: bool) -> f32 {
    var z_1: f32;
    var near_p_1: f32;
    var rev_z_1: bool;
    var np: f32;
    var local: f32;
    var far_p: f32 = 16000f;

    z_1 = z;
    near_p_1 = near_p;
    rev_z_1 = rev_z;
    let _e15 = near_p_1;
    np = max(_e15, 0.05f);
    let _e19 = rev_z_1;
    if _e19 {
        {
            let _e20 = z_1;
            if (_e20 <= 0.00001f) {
                local = 100000f;
            } else {
                let _e24 = np;
                let _e25 = z_1;
                local = (_e24 / _e25);
            }
            let _e28 = local;
            return _e28;
        }
    }
    let _e31 = np;
    let _e32 = far_p;
    let _e34 = far_p;
    let _e35 = z_1;
    let _e36 = far_p;
    let _e37 = np;
    return ((_e31 * _e32) / max((_e34 - (_e35 * (_e36 - _e37))), 0.0001f));
}

fn compute_edge_reactive(uv: vec2<f32>, lin_d: f32, near_p_2: f32, rev_z_2: bool) -> f32 {
    var uv_1: vec2<f32>;
    var lin_d_1: f32;
    var near_p_3: f32;
    var rev_z_3: bool;
    var texel: vec2<f32>;
    var dl: f32;
    var dr: f32;
    var dt: f32;
    var db: f32;
    var max_dd: f32;
    var d_safe: f32;

    uv_1 = uv;
    lin_d_1 = lin_d;
    near_p_3 = near_p_2;
    rev_z_3 = rev_z_2;
    let _e19 = textureDimensions(depth_tex_tex, 0i);
    texel = (vec2(1f) / max(vec2<f32>(vec2<i32>(_e19)), vec2(1f)));
    let _e28 = uv_1;
    let _e29 = texel;
    let _e39 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e28 - vec2<f32>(_e29.x, 0f)), vec2(0.001f), vec2(0.999f)));
    let _e41 = near_p_3;
    let _e42 = rev_z_3;
    let _e43 = linear_depth_m(_e39.x, _e41, _e42);
    dl = _e43;
    let _e45 = uv_1;
    let _e46 = texel;
    let _e56 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e45 + vec2<f32>(_e46.x, 0f)), vec2(0.001f), vec2(0.999f)));
    let _e58 = near_p_3;
    let _e59 = rev_z_3;
    let _e60 = linear_depth_m(_e56.x, _e58, _e59);
    dr = _e60;
    let _e62 = uv_1;
    let _e64 = texel;
    let _e73 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e62 - vec2<f32>(0f, _e64.y)), vec2(0.001f), vec2(0.999f)));
    let _e75 = near_p_3;
    let _e76 = rev_z_3;
    let _e77 = linear_depth_m(_e73.x, _e75, _e76);
    dt = _e77;
    let _e79 = uv_1;
    let _e81 = texel;
    let _e90 = textureSample(depth_tex_tex, depth_tex_smp, clamp((_e79 + vec2<f32>(0f, _e81.y)), vec2(0.001f), vec2(0.999f)));
    let _e92 = near_p_3;
    let _e93 = rev_z_3;
    let _e94 = linear_depth_m(_e90.x, _e92, _e93);
    db = _e94;
    let _e96 = dl;
    let _e97 = lin_d_1;
    let _e100 = dr;
    let _e101 = lin_d_1;
    let _e105 = dt;
    let _e106 = lin_d_1;
    let _e109 = db;
    let _e110 = lin_d_1;
    max_dd = max(max(abs((_e96 - _e97)), abs((_e100 - _e101))), max(abs((_e105 - _e106)), abs((_e109 - _e110))));
    let _e116 = lin_d_1;
    d_safe = max(_e116, 0.05f);
    let _e120 = d_safe;
    let _e123 = d_safe;
    let _e126 = max_dd;
    return smoothstep((_e120 * 0.04f), (_e123 * 0.2f), _e126);
}

fn main_1() {
    var enc: f32;
    var skip_reactive: bool;
    var is_player: bool;
    var rev_z_4: bool;
    var near_p_4: f32;
    var z_2: f32;
    var lin_d_2: f32;
    var obb_center: vec3<f32>;
    var qxy: vec2<f32>;
    var qz_hx: vec2<f32>;
    var hy_hz: vec2<f32>;
    var inv_proj: vec2<f32>;
    var qxyz: vec3<f32>;
    var qw: f32;
    var half_ext: vec3<f32>;
    var ndc: vec2<f32>;
    var view_pos: vec3<f32>;
    var rel: vec3<f32>;
    var t: vec3<f32>;
    var local_p: vec3<f32>;
    var clip: vec4<f32>;
    var px: f32;
    var py: f32;
    var pw: f32;
    var vel: vec2<f32> = vec2(0f);
    var prev_uv: vec2<f32>;
    var vlen: f32;
    var local_1: f32;
    var edge_reactive: f32;
    var local_2: f32;
    var local_3: f32;
    var speed_reactive: f32;
    var wheel_reactive: f32 = 0f;
    var norm_p: vec3<f32>;
    var low_y: f32;
    var outer_x: f32;
    var axle_z: f32;
    var reactive: f32;
    var mode_bits: f32;
    var rev_z_5: bool;
    var skip_reactive_1: bool;
    var near_p_5: f32;
    var z_3: f32;
    var lin_d_3: f32;
    var unjit_uv: vec2<f32>;
    var ndc_1: vec2<f32>;
    var clip_1: vec4<f32>;
    var prev_clip: vec4<f32>;
    var vel_1: vec2<f32> = vec2(0f);
    var prev_uv_1: vec2<f32>;
    var vlen_1: f32;
    var local_4: f32;
    var edge_reactive_1: f32;
    var speed_reactive_1: f32;
    var reactive_1: f32;

    let _e9 = pc;
    if (_e9.params.w < 0f) {
        {
            let _e14 = pc;
            enc = -(_e14.params.w);
            let _e19 = enc;
            skip_reactive = (_e19 >= 4000f);
            let _e23 = skip_reactive;
            if _e23 {
                let _e24 = enc;
                enc = (_e24 - 4000f);
            }
            let _e27 = enc;
            is_player = (_e27 >= 2000f);
            let _e31 = is_player;
            if _e31 {
                let _e32 = enc;
                enc = (_e32 - 2000f);
            }
            let _e35 = enc;
            rev_z_4 = (_e35 >= 1000f);
            let _e39 = rev_z_4;
            if _e39 {
                let _e40 = enc;
                enc = (_e40 - 1000f);
            }
            let _e43 = enc;
            near_p_4 = max(_e43, 0.05f);
            let _e47 = v_uv_1;
            let _e48 = textureSample(depth_tex_tex, depth_tex_smp, _e47);
            z_2 = _e48.x;
            let _e51 = z_2;
            let _e52 = near_p_4;
            let _e53 = rev_z_4;
            let _e54 = linear_depth_m(_e51, _e52, _e53);
            lin_d_2 = _e54;
            let _e56 = lin_d_2;
            if (_e56 > 5000f) {
                discard;
            }
            let _e62 = pc.prev_vp_inv_curr_vp[3];
            obb_center = _e62.xyz;
            let _e68 = pc.prev_vp_inv_curr_vp[3];
            qxy = unpack2x16float(bitcast<u32>(_e68.w));
            let _e73 = pc;
            qz_hx = unpack2x16float(bitcast<u32>(_e73.params.x));
            let _e79 = pc;
            hy_hz = unpack2x16float(bitcast<u32>(_e79.params.y));
            let _e85 = pc;
            inv_proj = unpack2x16float(bitcast<u32>(_e85.params.z));
            let _e91 = qxy;
            let _e93 = qxy;
            let _e95 = qz_hx;
            qxyz = vec3<f32>(_e91.x, _e93.y, _e95.x);
            let _e100 = qxyz;
            let _e101 = qxyz;
            qw = sqrt(max((1f - dot(_e100, _e101)), 0f));
            let _e108 = qz_hx;
            let _e110 = hy_hz;
            let _e112 = hy_hz;
            half_ext = max(vec3<f32>(_e108.y, _e110.x, _e112.y), vec3(0.05f));
            let _e119 = v_uv_1;
            ndc = ((_e119 * 2f) - vec2(1f));
            let _e126 = ndc;
            let _e128 = inv_proj;
            let _e131 = lin_d_2;
            let _e133 = ndc;
            let _e135 = inv_proj;
            let _e138 = lin_d_2;
            let _e140 = lin_d_2;
            view_pos = vec3<f32>(((_e126.x * _e128.x) * _e131), ((_e133.y * _e135.y) * _e138), -(_e140));
            let _e144 = view_pos;
            let _e145 = obb_center;
            rel = (_e144 - _e145);
            let _e149 = qxyz;
            let _e151 = rel;
            t = (2f * cross(-(_e149), _e151));
            let _e155 = rel;
            let _e156 = qw;
            let _e157 = t;
            let _e160 = qxyz;
            let _e162 = t;
            local_p = ((_e155 + (_e156 * _e157)) + cross(-(_e160), _e162));
            let _e166 = local_p;
            let _e168 = half_ext;
            if any((abs(_e166) > _e168)) {
                discard;
            }
            let _e171 = ndc;
            let _e172 = z_2;
            clip = vec4<f32>(_e171.x, _e171.y, _e172, 1f);
            let _e181 = pc.prev_vp_inv_curr_vp[0];
            let _e182 = clip;
            px = dot(_e181, _e182);
            let _e188 = pc.prev_vp_inv_curr_vp[1];
            let _e189 = clip;
            py = dot(_e188, _e189);
            let _e195 = pc.prev_vp_inv_curr_vp[2];
            let _e196 = clip;
            pw = dot(_e195, _e196);
            let _e202 = pw;
            if (abs(_e202) >= 0.000001f) {
                {
                    let _e206 = px;
                    let _e207 = py;
                    let _e209 = pw;
                    prev_uv = (((vec2<f32>(_e206, _e207) / vec2(_e209)) * 0.5f) + vec2(0.5f));
                    let _e218 = v_uv_1;
                    let _e219 = prev_uv;
                    vel = (_e218 - _e219);
                    let _e221 = vel;
                    vlen = length(_e221);
                    let _e224 = vlen;
                    if (_e224 > 0.25f) {
                        let _e227 = vel;
                        let _e229 = vlen;
                        vel = (_e227 * (0.25f / _e229));
                    }
                }
            }
            let _e232 = skip_reactive;
            if _e232 {
                local_1 = 0f;
            } else {
                let _e234 = v_uv_1;
                let _e235 = lin_d_2;
                let _e236 = near_p_4;
                let _e237 = rev_z_4;
                let _e238 = compute_edge_reactive(_e234, _e235, _e236, _e237);
                local_1 = _e238;
            }
            let _e240 = local_1;
            edge_reactive = _e240;
            let _e242 = vel;
            let _e244 = is_player;
            if _e244 {
                local_2 = 18f;
            } else {
                local_2 = 14f;
            }
            let _e248 = local_2;
            let _e253 = is_player;
            if _e253 {
                local_3 = 0.35f;
            } else {
                local_3 = 0.45f;
            }
            let _e257 = local_3;
            speed_reactive = (clamp((length(_e242) * _e248), 0f, 1f) * _e257);
            let _e262 = skip_reactive;
            if !(_e262) {
                {
                    let _e264 = local_p;
                    let _e265 = half_ext;
                    norm_p = (_e264 / _e265);
                    let _e272 = norm_p;
                    low_y = (1f - smoothstep(-0.15f, 0.15f, _e272.y));
                    let _e279 = norm_p;
                    outer_x = smoothstep(0.45f, 0.72f, abs(_e279.x));
                    let _e286 = norm_p;
                    let _e293 = norm_p;
                    axle_z = (smoothstep(0.2f, 0.42f, abs(_e286.z)) * (1f - smoothstep(0.84f, 0.96f, abs(_e293.z))));
                    let _e300 = low_y;
                    let _e301 = outer_x;
                    let _e303 = axle_z;
                    wheel_reactive = (((_e300 * _e301) * _e303) * 0.75f);
                }
            }
            let _e307 = edge_reactive;
            let _e308 = speed_reactive;
            let _e310 = wheel_reactive;
            reactive = clamp(max(max(_e307, _e308), _e310), 0f, 1f);
            let _e316 = vel;
            let _e317 = reactive;
            let _e318 = lin_d_2;
            out_motion = vec4<f32>(_e316.x, _e316.y, _e317, _e318);
            return;
        }
    }
    let _e322 = pc;
    mode_bits = floor((_e322.params.z + 0.5f));
    let _e329 = mode_bits;
    rev_z_5 = ((_e329 - (floor((_e329 / 2f)) * 2f)) > 0.5f);
    let _e338 = mode_bits;
    skip_reactive_1 = (_e338 >= 1.5f);
    let _e342 = pc;
    near_p_5 = max(_e342.params.w, 0.05f);
    let _e348 = v_uv_1;
    let _e349 = textureSample(depth_tex_tex, depth_tex_smp, _e348);
    z_3 = _e349.x;
    let _e352 = z_3;
    let _e353 = near_p_5;
    let _e354 = rev_z_5;
    let _e355 = linear_depth_m(_e352, _e353, _e354);
    lin_d_3 = _e355;
    let _e357 = v_uv_1;
    let _e358 = pc;
    unjit_uv = (_e357 - _e358.params.xy);
    let _e363 = unjit_uv;
    ndc_1 = ((_e363 * 2f) - vec2(1f));
    let _e370 = ndc_1;
    let _e371 = z_3;
    clip_1 = vec4<f32>(_e370.x, _e370.y, _e371, 1f);
    let _e377 = pc;
    let _e379 = clip_1;
    prev_clip = (_e377.prev_vp_inv_curr_vp * _e379);
    let _e385 = prev_clip;
    if (abs(_e385.w) >= 0.000001f) {
        {
            let _e390 = prev_clip;
            let _e392 = prev_clip;
            prev_uv_1 = (((_e390.xy / vec2(_e392.w)) * 0.5f) + vec2(0.5f));
            let _e402 = unjit_uv;
            let _e403 = prev_uv_1;
            vel_1 = (_e402 - _e403);
            let _e405 = vel_1;
            vlen_1 = length(_e405);
            let _e408 = vlen_1;
            if (_e408 > 0.25f) {
                let _e411 = vel_1;
                let _e413 = vlen_1;
                vel_1 = (_e411 * (0.25f / _e413));
            }
        }
    }
    let _e416 = skip_reactive_1;
    if _e416 {
        local_4 = 0f;
    } else {
        let _e418 = v_uv_1;
        let _e419 = lin_d_3;
        let _e420 = near_p_5;
        let _e421 = rev_z_5;
        let _e422 = compute_edge_reactive(_e418, _e419, _e420, _e421);
        local_4 = _e422;
    }
    let _e424 = local_4;
    edge_reactive_1 = _e424;
    let _e426 = vel_1;
    speed_reactive_1 = (clamp((length(_e426) * 18f), 0f, 1f) * 0.35f);
    let _e436 = edge_reactive_1;
    let _e437 = speed_reactive_1;
    reactive_1 = clamp(max(_e436, _e437), 0f, 1f);
    let _e443 = vel_1;
    let _e444 = reactive_1;
    let _e445 = lin_d_3;
    out_motion = vec4<f32>(_e443.x, _e443.y, _e444, _e445);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e16 = out_motion;
    return FragmentOutput(_e16);
}
