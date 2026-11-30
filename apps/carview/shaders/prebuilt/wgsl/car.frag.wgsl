diagnostic(off, derivative_uniformity);

struct Constants {
    view_projection: mat4x4<f32>,
    light_direction: vec4<f32>,
    paint: vec4<f32>,
    eye: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

const kKindTextured: f32 = 0f;
const kKindPaint: f32 = 1f;
const kKindGlass: f32 = 2f;

@group(0) @binding(0) 
var atlas_tex: texture_2d<f32>;
@group(0) @binding(16) 
var atlas_smp: sampler;
@group(2) @binding(0) 
var<uniform> pc: Constants;
var<private> v_position_1: vec3<f32>;
var<private> v_normal_1: vec3<f32>;
var<private> v_uv_1: vec2<f32>;
var<private> v_extra_1: vec2<f32>;
var<private> out_color: vec4<f32>;

fn main_1() {
    var texel: vec4<f32>;
    var view: vec3<f32>;
    var normal: vec3<f32>;
    var light: vec3<f32>;
    var diffuse: f32;
    var occlusion: f32;
    var half_vector: vec3<f32>;
    var highlight: f32;
    var kind: f32;
    var base: vec3<f32>;
    var shine: f32 = 0.15f;
    var color: vec3<f32>;

    let _e19 = v_uv_1;
    let _e20 = textureSample(atlas_tex, atlas_smp, _e19);
    texel = _e20;
    let _e22 = pc;
    let _e25 = v_position_1;
    view = normalize((_e22.eye.xyz - _e25));
    let _e29 = v_normal_1;
    normal = normalize(_e29);
    let _e32 = normal;
    let _e33 = view;
    if (dot(_e32, _e33) < 0f) {
        let _e37 = normal;
        normal = -(_e37);
    }
    let _e39 = pc;
    light = normalize(_e39.light_direction.xyz);
    let _e44 = normal;
    let _e45 = light;
    diffuse = max(dot(_e44, _e45), 0f);
    let _e50 = v_extra_1;
    occlusion = clamp(_e50.x, 0.25f, 1f);
    let _e56 = view;
    let _e57 = light;
    half_vector = normalize((_e56 + _e57));
    let _e61 = normal;
    let _e62 = half_vector;
    highlight = pow(max(dot(_e61, _e62), 0f), 60f);
    let _e69 = v_extra_1;
    kind = _e69.y;
    let _e72 = texel;
    base = _e72.xyz;
    let _e77 = kind;
    if (abs((_e77 - kKindPaint)) < 0.5f) {
        {
            let _e82 = pc;
            let _e85 = texel;
            let _e87 = texel;
            base = mix(_e82.paint.xyz, _e85.xyz, vec3(_e87.w));
            shine = 0.6f;
        }
    } else {
        let _e92 = kind;
        if (abs((_e92 - kKindGlass)) < 0.5f) {
            {
                let _e97 = texel;
                base = (_e97.xyz * 0.35f);
                shine = 0.9f;
            }
        }
    }
    let _e102 = base;
    let _e104 = occlusion;
    let _e107 = diffuse;
    let _e111 = occlusion;
    let _e116 = shine;
    let _e117 = highlight;
    color = ((_e102 * ((0.3f * _e104) + ((0.8f * _e107) * mix(0.6f, 1f, _e111)))) + vec3((_e116 * _e117)));
    let _e122 = color;
    out_color = vec4<f32>(_e122.x, _e122.y, _e122.z, 1f);
    return;
}

@fragment 
fn main(@location(0) v_position: vec3<f32>, @location(1) v_normal: vec3<f32>, @location(2) v_uv: vec2<f32>, @location(3) v_extra: vec2<f32>) -> FragmentOutput {
    v_position_1 = v_position;
    v_normal_1 = v_normal;
    v_uv_1 = v_uv;
    v_extra_1 = v_extra;
    main_1();
    let _e38 = out_color;
    return FragmentOutput(_e38);
}
