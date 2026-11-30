diagnostic(off, derivative_uniformity);

struct InspectorPush {
    params: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

@group(0) @binding(0) 
var src_tex_tex: texture_2d<f32>;
@group(0) @binding(16) 
var src_tex_smp: sampler;
@group(2) @binding(0) 
var<uniform> pc: InspectorPush;
var<private> v_uv_1: vec2<f32>;
var<private> out_color: vec4<f32>;

fn linearize_depth(z: f32) -> f32 {
    var z_1: f32;
    var near_p: f32;
    var local: f32;
    var far_p: f32;

    z_1 = z;
    let _e9 = pc;
    near_p = max(_e9.params.y, 0.05f);
    let _e15 = pc;
    if (_e15.params.z > 0.5f) {
        {
            let _e20 = z_1;
            if (_e20 <= 0.00001f) {
                local = 100000f;
            } else {
                let _e24 = near_p;
                let _e25 = z_1;
                local = (_e24 / _e25);
            }
            let _e28 = local;
            return _e28;
        }
    }
    let _e29 = pc;
    let _e32 = near_p;
    far_p = max(_e29.params.w, (_e32 + 1f));
    let _e37 = near_p;
    let _e38 = far_p;
    let _e40 = far_p;
    let _e41 = z_1;
    let _e42 = far_p;
    let _e43 = near_p;
    return ((_e37 * _e38) / max((_e40 - (_e41 * (_e42 - _e43))), 0.0001f));
}

fn main_1() {
    var mode: i32;
    var s: vec4<f32>;
    var rgb: vec3<f32>;
    var dm: f32;
    var d_norm: f32;
    var ramp: vec3<f32>;
    var ao: f32;
    var sh: f32;
    var v: vec2<f32>;
    var col: vec3<f32>;

    let _e7 = pc;
    mode = i32((_e7.params.x + 0.5f));
    let _e14 = v_uv_1;
    let _e15 = textureSample(src_tex_tex, src_tex_smp, _e14);
    s = _e15;
    let _e17 = mode;
    if (_e17 == 0i) {
        {
            let _e20 = s;
            rgb = clamp(_e20.xyz, vec3(0f), vec3(1f));
            let _e28 = rgb;
            out_color = vec4<f32>(_e28.x, _e28.y, _e28.z, 1f);
            return;
        }
    }
    let _e34 = mode;
    let _e37 = mode;
    if ((_e34 == 1i) || (_e37 == 5i)) {
        {
            let _e41 = s;
            let _e43 = linearize_depth(_e41.x);
            dm = _e43;
            let _e47 = dm;
            d_norm = clamp((1f - (log2((1f + _e47)) / 10.5f)), 0f, 1f);
            let _e65 = d_norm;
            ramp = mix(vec3<f32>(0.06f, 0.14f, 0.3f), vec3<f32>(0.95f, 0.96f, 1f), vec3(_e65));
            let _e69 = ramp;
            out_color = vec4<f32>(_e69.x, _e69.y, _e69.z, 1f);
            return;
        }
    }
    let _e75 = mode;
    if (_e75 == 2i) {
        {
            let _e78 = s;
            ao = clamp(_e78.x, 0f, 1f);
            let _e84 = ao;
            let _e85 = ao;
            let _e90 = ao;
            let _e94 = ao;
            out_color = vec4<f32>(_e84, ((_e85 * 0.98f) + (0.02f * (1f - _e90))), _e94, 1f);
            return;
        }
    }
    let _e97 = mode;
    if (_e97 == 3i) {
        {
            let _e100 = s;
            sh = clamp(_e100.x, 0f, 1f);
            let _e106 = sh;
            let _e107 = sh;
            let _e108 = sh;
            out_color = vec4<f32>(_e106, _e107, _e108, 1f);
            return;
        }
    }
    let _e111 = mode;
    if (_e111 == 4i) {
        {
            let _e114 = s;
            v = (_e114.xy * 40f);
            let _e120 = v;
            let _e124 = v;
            let _e129 = v;
            let _e131 = v;
            col = clamp(vec3<f32>((0.5f + _e120.x), (0.5f + _e124.y), (0.5f - (0.5f * (_e129.x + _e131.y)))), vec3(0f), vec3(1f));
            let _e143 = col;
            out_color = vec4<f32>(_e143.x, _e143.y, _e143.z, 1f);
            return;
        }
    }
    let _e149 = s;
    let _e150 = _e149.xyz;
    out_color = vec4<f32>(_e150.x, _e150.y, _e150.z, 1f);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e14 = out_color;
    return FragmentOutput(_e14);
}
