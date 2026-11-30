diagnostic(off, derivative_uniformity);

struct MblurTilePush {
    params: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_vel: vec2<f32>,
}

@group(0) @binding(0) 
var src_vel_tex: texture_2d<f32>;
@group(0) @binding(16) 
var src_vel_smp: sampler;
@group(2) @binding(0) 
var<uniform> pc: MblurTilePush;
var<private> v_uv_1: vec2<f32>;
var<private> out_vel: vec2<f32>;

fn main_1() {
    var mode: i32;
    var inv_src: vec2<f32>;
    var tile_origin: vec2<f32>;
    var best_v: vec2<f32> = vec2(0f);
    var best_len2_: f32 = 0f;
    var protect_m: f32;
    var y: i32 = 0i;
    var x: i32;
    var suv: vec2<f32>;
    var mv: vec4<f32>;
    var local: f32;
    var car_w: f32;
    var v: vec2<f32>;
    var l2_: f32;
    var best_v_1: vec2<f32> = vec2(0f);
    var best_len2_1: f32 = 0f;
    var dy: i32 = -1i;
    var dx: i32;
    var suv_1: vec2<f32>;
    var v_1: vec2<f32>;
    var l2_1: f32;

    let _e7 = pc;
    mode = i32((_e7.params.z + 0.5f));
    let _e14 = pc;
    inv_src = _e14.params.xy;
    let _e18 = mode;
    if (_e18 == 0i) {
        {
            let _e21 = v_uv_1;
            let _e22 = inv_src;
            tile_origin = (_e21 - (_e22 * 6f));
            let _e32 = pc;
            protect_m = max(_e32.params.w, 0f);
            loop {
                let _e40 = y;
                if !((_e40 < 4i)) {
                    break;
                }
                {
                    x = 0i;
                    loop {
                        let _e49 = x;
                        if !((_e49 < 4i)) {
                            break;
                        }
                        {
                            let _e56 = tile_origin;
                            let _e57 = x;
                            let _e59 = y;
                            let _e62 = inv_src;
                            suv = clamp((_e56 + (vec2<f32>(f32(_e57), f32(_e59)) * (_e62 * 4f))), vec2(0.001f), vec2(0.999f));
                            let _e73 = suv;
                            let _e74 = textureSample(src_vel_tex, src_vel_smp, _e73);
                            mv = _e74;
                            let _e76 = protect_m;
                            if (_e76 > 0.1f) {
                                let _e79 = protect_m;
                                let _e82 = protect_m;
                                let _e85 = mv;
                                local = smoothstep((_e79 * 0.72f), (_e82 * 1.35f), _e85.w);
                            } else {
                                local = 1f;
                            }
                            let _e90 = local;
                            car_w = _e90;
                            let _e92 = mv;
                            let _e94 = car_w;
                            v = (_e92.xy * _e94);
                            let _e97 = v;
                            let _e98 = v;
                            l2_ = dot(_e97, _e98);
                            let _e101 = l2_;
                            let _e102 = best_len2_;
                            if (_e101 > _e102) {
                                {
                                    let _e104 = l2_;
                                    best_len2_ = _e104;
                                    let _e105 = v;
                                    best_v = _e105;
                                }
                            }
                        }
                        continuing {
                            let _e53 = x;
                            x = (_e53 + 1i);
                        }
                    }
                }
                continuing {
                    let _e44 = y;
                    y = (_e44 + 1i);
                }
            }
            let _e106 = best_v;
            out_vel = _e106;
            return;
        }
    }
    loop {
        let _e115 = dy;
        if !((_e115 <= 1i)) {
            break;
        }
        {
            dx = -1i;
            loop {
                let _e125 = dx;
                if !((_e125 <= 1i)) {
                    break;
                }
                {
                    let _e132 = v_uv_1;
                    let _e133 = dx;
                    let _e135 = dy;
                    let _e138 = inv_src;
                    suv_1 = clamp((_e132 + (vec2<f32>(f32(_e133), f32(_e135)) * _e138)), vec2(0.001f), vec2(0.999f));
                    let _e147 = suv_1;
                    let _e148 = textureSample(src_vel_tex, src_vel_smp, _e147);
                    v_1 = _e148.xy;
                    let _e151 = v_1;
                    let _e152 = v_1;
                    l2_1 = dot(_e151, _e152);
                    let _e155 = l2_1;
                    let _e156 = best_len2_1;
                    if (_e155 > _e156) {
                        {
                            let _e158 = l2_1;
                            best_len2_1 = _e158;
                            let _e159 = v_1;
                            best_v_1 = _e159;
                        }
                    }
                }
                continuing {
                    let _e129 = dx;
                    dx = (_e129 + 1i);
                }
            }
        }
        continuing {
            let _e119 = dy;
            dy = (_e119 + 1i);
        }
    }
    let _e160 = best_v_1;
    out_vel = _e160;
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e14 = out_vel;
    return FragmentOutput(_e14);
}
