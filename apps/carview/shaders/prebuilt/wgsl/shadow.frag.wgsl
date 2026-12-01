diagnostic(off, derivative_uniformity);

struct Draw {
    model: mat4x4<f32>,
    sun: vec4<f32>,
    up: vec4<f32>,
    tint: vec4<f32>,
    params: vec4<f32>,
}

const kFlagTextured: u32 = 1u;

@group(1) @binding(0) 
var albedo_tex: texture_2d<f32>;
@group(1) @binding(16) 
var albedo_smp: sampler;
@group(2) @binding(0) 
var<uniform> draw: Draw;
var<private> v_uv0_1: vec2<f32>;

fn main_1() {
    var flags: u32;

    let _e15 = draw;
    flags = u32(round(_e15.params.y));
    let _e21 = flags;
    let _e25 = v_uv0_1;
    let _e26 = draw;
    let _e30 = textureSample(albedo_tex, albedo_smp, (_e25 * _e26.tint.xy));
    if (((_e21 & kFlagTextured) != 0u) && (_e30.w < 0.42f)) {
        discard;
    } else {
        return;
    }
}

@fragment 
fn main(@location(2) v_uv0_: vec2<f32>) {
    v_uv0_1 = v_uv0_;
    main_1();
    return;
}
