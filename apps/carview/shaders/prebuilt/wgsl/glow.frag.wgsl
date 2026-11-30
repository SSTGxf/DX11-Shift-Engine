diagnostic(off, derivative_uniformity);

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

@id(0) override kLinearOut: bool = false;

@group(1) @binding(0) 
var glow_tex_0_tex: texture_2d<f32>;
@group(1) @binding(1) 
var glow_tex_1_tex: texture_2d<f32>;
@group(1) @binding(2) 
var glow_tex_2_tex: texture_2d<f32>;
@group(1) @binding(3) 
var glow_tex_3_tex: texture_2d<f32>;
@group(1) @binding(4) 
var glow_tex_4_tex: texture_2d<f32>;
@group(1) @binding(5) 
var glow_tex_5_tex: texture_2d<f32>;
@group(1) @binding(6) 
var glow_tex_6_tex: texture_2d<f32>;
@group(1) @binding(16) 
var glow_tex_smp: sampler;
var<private> v_uv_1: vec2<f32>;
var<private> v_color_1: vec4<f32>;
var<private> v_tex_1: i32;
var<private> v_world_corona_1: f32;
var<private> out_color: vec4<f32>;

fn main_1() {
    var d: vec2<f32>;
    var r2_: f32;
    var r: f32;
    var radial_fade: f32;
    var col: vec3<f32>;
    var halo: f32;
    var core: f32;
    var mask: f32;
    var t: vec4<f32>;
    var tex_lin: vec3<f32>;

    let _e14 = v_color_1;
    if (_e14.w <= 0.001f) {
        discard;
    }
    let _e18 = v_uv_1;
    d = ((_e18 * 2f) - vec2(1f));
    let _e25 = d;
    let _e26 = d;
    r2_ = dot(_e25, _e26);
    let _e29 = r2_;
    if (_e29 >= 1f) {
        discard;
    }
    let _e32 = r2_;
    r = sqrt(_e32);
    let _e38 = r;
    radial_fade = (1f - smoothstep(0.72f, 1f, _e38));
    let _e43 = v_world_corona_1;
    if (_e43 >= 0.5f) {
        {
            let _e47 = r;
            halo = (pow(max((1f - _e47), 0f), 2.6f) * 0.65f);
            let _e56 = r2_;
            core = (exp((-(_e56) * 22f)) * 0.9f);
            let _e64 = halo;
            let _e65 = core;
            let _e67 = radial_fade;
            mask = ((_e64 + _e65) * _e67);
            let _e70 = mask;
            if (_e70 <= 0.001f) {
                discard;
            }
            let _e73 = v_color_1;
            let _e75 = mask;
            col = (_e73.xyz * _e75);
            if kLinearOut {
                let _e77 = col;
                col = min(_e77, vec3(3.5f));
            }
        }
    } else {
        {
            let _e82 = v_tex_1;
            if (_e82 == 0i) {
                let _e85 = v_uv_1;
                let _e86 = textureSample(glow_tex_0_tex, glow_tex_smp, _e85);
                t = _e86;
            } else {
                let _e87 = v_tex_1;
                if (_e87 == 1i) {
                    let _e90 = v_uv_1;
                    let _e91 = textureSample(glow_tex_1_tex, glow_tex_smp, _e90);
                    t = _e91;
                } else {
                    let _e92 = v_tex_1;
                    if (_e92 == 2i) {
                        let _e95 = v_uv_1;
                        let _e96 = textureSample(glow_tex_2_tex, glow_tex_smp, _e95);
                        t = _e96;
                    } else {
                        let _e97 = v_tex_1;
                        if (_e97 == 3i) {
                            let _e100 = v_uv_1;
                            let _e101 = textureSample(glow_tex_3_tex, glow_tex_smp, _e100);
                            t = _e101;
                        } else {
                            let _e102 = v_tex_1;
                            if (_e102 == 4i) {
                                let _e105 = v_uv_1;
                                let _e106 = textureSample(glow_tex_4_tex, glow_tex_smp, _e105);
                                t = _e106;
                            } else {
                                let _e107 = v_tex_1;
                                if (_e107 == 5i) {
                                    let _e110 = v_uv_1;
                                    let _e111 = textureSample(glow_tex_5_tex, glow_tex_smp, _e110);
                                    t = _e111;
                                } else {
                                    let _e112 = v_uv_1;
                                    let _e113 = textureSample(glow_tex_6_tex, glow_tex_smp, _e112);
                                    t = _e113;
                                }
                            }
                        }
                    }
                }
            }
            let _e114 = t;
            let _e127 = radial_fade;
            tex_lin = (pow(max((_e114.xyz - vec3(0.007843138f)), vec3(0f)), vec3(2.2f)) * _e127);
            let _e130 = tex_lin;
            let _e132 = tex_lin;
            let _e134 = tex_lin;
            if (max(_e130.x, max(_e132.y, _e134.z)) <= 0.0005f) {
                discard;
            }
            let _e140 = tex_lin;
            let _e141 = v_color_1;
            col = (_e140 * _e141.xyz);
            if kLinearOut {
                let _e144 = col;
                col = min(_e144, vec3(64f));
            }
        }
    }
    let _e148 = col;
    let _e149 = v_color_1;
    out_color = vec4<f32>(_e148.x, _e148.y, _e148.z, clamp(_e149.w, 0f, 1f));
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>, @location(1) v_color: vec4<f32>, @location(2) @interpolate(flat) v_tex: i32, @location(3) @interpolate(flat) v_world_corona: f32) -> FragmentOutput {
    v_uv_1 = v_uv;
    v_color_1 = v_color;
    v_tex_1 = v_tex;
    v_world_corona_1 = v_world_corona;
    main_1();
    let _e37 = out_color;
    return FragmentOutput(_e37);
}
