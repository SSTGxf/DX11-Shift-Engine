diagnostic(off, derivative_uniformity);

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

const kPi: f32 = 3.1415927f;

var<private> pix_1: vec2<f32>;
var<private> rect_1: vec4<f32>;
var<private> p_1: vec4<f32>;
var<private> q_1: vec4<f32>;
var<private> r_3: vec4<f32>;
var<private> m_1: vec4<f32>;
var<private> cw_1: vec4<u32>;
var<private> v_t_1: vec2<f32>;
var<private> v_c0_1: vec4<f32>;
var<private> v_c1_1: vec4<f32>;
var<private> v_rot_1: vec2<f32>;
@group(0) @binding(0) 
var stroke_sdf_tex: texture_2d<f32>;
@group(0) @binding(16) 
var stroke_sdf_smp: sampler;
@group(0) @binding(1) 
var atlas_tex: texture_2d<f32>;
@group(0) @binding(17) 
var atlas_smp: sampler;
var<private> out_color: vec4<f32>;

fn seg_dist(x: vec2<f32>, s: vec4<f32>) -> f32 {
    var x_1: vec2<f32>;
    var s_1: vec4<f32>;
    var ba: vec2<f32>;
    var pa: vec2<f32>;
    var l: f32;
    var local: f32;
    var t: f32;

    x_1 = x;
    s_1 = s;
    let _e21 = s_1;
    let _e23 = s_1;
    ba = (_e21.zw - _e23.xy);
    let _e27 = x_1;
    let _e28 = s_1;
    pa = (_e27 - _e28.xy);
    let _e32 = ba;
    let _e33 = ba;
    l = dot(_e32, _e33);
    let _e36 = l;
    if (_e36 > 0f) {
        let _e39 = pa;
        let _e40 = ba;
        let _e42 = l;
        local = clamp((dot(_e39, _e40) / _e42), 0f, 1f);
    } else {
        local = 0f;
    }
    let _e49 = local;
    t = _e49;
    let _e51 = pa;
    let _e52 = t;
    let _e53 = ba;
    return length((_e51 - (_e52 * _e53)));
}

fn round_rect(x_2: vec2<f32>, r_1: vec4<f32>, radius: f32, inset: f32) -> f32 {
    var x_3: vec2<f32>;
    var r_2: vec4<f32>;
    var radius_1: f32;
    var inset_1: f32;
    var c: vec2<f32>;
    var h: vec2<f32>;
    var rr: f32;
    var d: vec2<f32>;

    x_3 = x_2;
    r_2 = r_1;
    radius_1 = radius;
    inset_1 = inset;
    let _e26 = r_2;
    let _e28 = r_2;
    c = (0.5f * (_e26.xy + _e28.zw));
    let _e34 = r_2;
    let _e36 = r_2;
    let _e40 = inset_1;
    h = ((0.5f * (_e34.zw - _e36.xy)) - vec2(_e40));
    let _e44 = radius_1;
    let _e45 = h;
    let _e47 = h;
    rr = min(_e44, min(_e45.x, _e47.y));
    let _e52 = x_3;
    let _e53 = c;
    let _e56 = h;
    let _e58 = rr;
    d = ((abs((_e52 - _e53)) - _e56) + vec2(_e58));
    let _e62 = d;
    let _e67 = d;
    let _e69 = d;
    let _e75 = rr;
    return ((length(max(_e62, vec2(0f))) + min(max(_e67.x, _e69.y), 0f)) - _e75);
}

fn main_1() {
    var c0_: vec4<f32>;
    var c1_: vec4<f32>;
    var color: vec4<f32>;
    var cov: f32 = 0f;
    var kind: u32;
    var d_1: f32;
    var t_1: f32;
    var d_2: vec2<f32>;
    var a: f32;
    var rel: f32;
    var dist: f32;
    var past: f32;
    var e0_: vec2<f32>;
    var e1_: vec2<f32>;
    var u: vec2<f32>;
    var cell: vec2<f32>;
    var best: f32;
    var t_2: vec2<f32>;
    var d_3: vec2<f32>;
    var lp: vec2<f32>;
    var e: vec2<f32>;
    var local_1: f32;
    var flags: u32;
    var tuv: vec2<f32>;
    var half_tx: vec2<f32>;
    var span: vec2<f32>;
    var inset_2: vec2<f32>;
    var t_3: vec2<f32>;
    var d_4: vec2<f32>;
    var lp_1: vec2<f32>;
    var e_1: vec2<f32>;
    var local_2: f32;
    var t0_: vec2<f32>;
    var s0_: vec4<f32>;
    var flags_1: u32;
    var half_tx_1: vec2<f32>;
    var span_1: vec2<f32>;
    var inset_3: vec2<f32>;
    var s1_: vec4<f32>;
    var a_1: f32;
    var additive: bool;
    var local_3: f32;

    let _e17 = v_c0_1;
    c0_ = _e17;
    let _e19 = v_c1_1;
    c1_ = _e19;
    let _e21 = c0_;
    color = _e21;
    let _e25 = cw_1;
    kind = _e25.z;
    let _e28 = kind;
    if (_e28 == 0u) {
        {
            let _e31 = pix_1;
            let _e32 = rect_1;
            let _e33 = p_1;
            let _e35 = p_1;
            let _e37 = round_rect(_e31, _e32, _e33.x, _e35.z);
            d_1 = _e37;
            let _e39 = p_1;
            if (_e39.y > 0f) {
                let _e43 = d_1;
                let _e45 = p_1;
                let _e51 = p_1;
                d_1 = (abs((_e43 + (0.5f * _e45.y))) - (0.5f * _e51.y));
            }
            let _e55 = c0_;
            let _e56 = c1_;
            let _e57 = v_t_1;
            color = mix(_e55, _e56, vec4(clamp(_e57.y, 0f, 1f)));
            let _e64 = q_1;
            if (_e64.x > 0f) {
                {
                    let _e68 = q_1;
                    let _e70 = d_1;
                    let _e73 = q_1;
                    t_1 = clamp(((_e68.x - _e70) / (2f * _e73.x)), 0f, 1f);
                    let _e81 = t_1;
                    let _e82 = t_1;
                    let _e86 = t_1;
                    cov = ((_e81 * _e82) * (3f - (2f * _e86)));
                }
            } else {
                {
                    let _e91 = d_1;
                    cov = clamp((0.5f - _e91), 0f, 1f);
                }
            }
        }
    } else {
        let _e96 = kind;
        if (_e96 == 1u) {
            {
                let _e100 = pix_1;
                let _e101 = p_1;
                let _e102 = seg_dist(_e100, _e101);
                let _e103 = q_1;
                cov = clamp((0.5f - (_e102 - _e103.x)), 0f, 1f);
            }
        } else {
            let _e110 = kind;
            if (_e110 == 2u) {
                {
                    let _e113 = pix_1;
                    let _e114 = p_1;
                    d_2 = (_e113 - _e114.xy);
                    let _e118 = d_2;
                    let _e120 = d_2;
                    a = atan2(_e118.x, -(_e120.y));
                    let _e125 = a;
                    let _e126 = q_1;
                    let _e128 = (_e125 - _e126.x);
                    rel = (_e128 - (floor((_e128 / 6.2831855f)) * 6.2831855f));
                    let _e138 = rel;
                    let _e139 = q_1;
                    let _e141 = q_1;
                    if (_e138 <= (_e139.y - _e141.x)) {
                        {
                            let _e145 = d_2;
                            let _e147 = p_1;
                            let _e151 = p_1;
                            dist = (abs((length(_e145) - _e147.z)) - _e151.w);
                        }
                    } else {
                        let _e154 = q_1;
                        if (_e154.z > 0f) {
                            {
                                let _e158 = rel;
                                let _e159 = q_1;
                                let _e161 = q_1;
                                let _e168 = rel;
                                let _e171 = d_2;
                                past = (min((_e158 - (_e159.y - _e161.x)), (6.2831855f - _e168)) * length(_e171));
                                let _e175 = d_2;
                                let _e177 = p_1;
                                let _e181 = p_1;
                                let _e184 = past;
                                dist = max((abs((length(_e175) - _e177.z)) - _e181.w), _e184);
                            }
                        } else {
                            {
                                let _e186 = p_1;
                                let _e188 = p_1;
                                let _e190 = q_1;
                                let _e193 = q_1;
                                e0_ = (_e186.xy + (_e188.z * vec2<f32>(sin(_e190.x), -(cos(_e193.x)))));
                                let _e201 = p_1;
                                let _e203 = p_1;
                                let _e205 = q_1;
                                let _e208 = q_1;
                                e1_ = (_e201.xy + (_e203.z * vec2<f32>(sin(_e205.y), -(cos(_e208.y)))));
                                let _e216 = pix_1;
                                let _e217 = e0_;
                                let _e220 = pix_1;
                                let _e221 = e1_;
                                let _e225 = p_1;
                                dist = (min(length((_e216 - _e217)), length((_e220 - _e221))) - _e225.w);
                            }
                        }
                    }
                    let _e229 = dist;
                    cov = clamp((0.5f - _e229), 0f, 1f);
                }
            } else {
                let _e234 = kind;
                if (_e234 == 3u) {
                    {
                        let _e237 = pix_1;
                        let _e238 = p_1;
                        let _e241 = p_1;
                        u = ((_e237 - _e238.xy) / vec2(_e241.z));
                        let _e247 = u;
                        let _e249 = q_1;
                        let _e252 = u;
                        u.x = (_e247.x - (_e249.z * (10f - _e252.y)));
                        let _e257 = u;
                        cell = ((_e257 - vec2<f32>(-3.5f, -3.5f)) / vec2<f32>(15f, 18f));
                        let _e269 = cell;
                        let _e273 = cell;
                        let _e278 = cell;
                        let _e283 = cell;
                        if ((((_e269.x >= 0f) && (_e273.x <= 1f)) && (_e278.y >= 0f)) && (_e283.y <= 1f)) {
                            {
                                let _e288 = r_3;
                                let _e290 = r_3;
                                let _e292 = cell;
                                let _e295 = textureSampleLevel(stroke_sdf_tex, stroke_sdf_smp, mix(_e288.xy, _e290.zw, _e292), 0f);
                                best = (_e295.x * 3.5f);
                                let _e301 = best;
                                let _e302 = p_1;
                                let _e305 = p_1;
                                cov = clamp((0.5f - ((_e301 - _e302.w) * _e305.z)), 0f, 1f);
                            }
                        }
                    }
                } else {
                    let _e312 = kind;
                    if (_e312 == 4u) {
                        {
                            let _e316 = p_1;
                            if (_e316.y > 0f) {
                                {
                                    let _e320 = pix_1;
                                    let _e322 = rect_1;
                                    let _e324 = rect_1;
                                    d_3 = (_e320 - (0.5f * (_e322.xy + _e324.zw)));
                                    let _e330 = v_rot_1;
                                    let _e332 = d_3;
                                    let _e335 = v_rot_1;
                                    let _e337 = d_3;
                                    let _e341 = v_rot_1;
                                    let _e344 = d_3;
                                    let _e347 = v_rot_1;
                                    let _e349 = d_3;
                                    lp = vec2<f32>(((_e330.x * _e332.x) + (_e335.y * _e337.y)), ((-(_e341.y) * _e344.x) + (_e347.x * _e349.y)));
                                    let _e355 = lp;
                                    let _e357 = p_1;
                                    t_2 = ((_e355 / (2f * _e357.yz)) + vec2(0.5f));
                                    let _e364 = lp;
                                    let _e366 = p_1;
                                    e = (abs(_e364) - _e366.yz);
                                    let _e371 = e;
                                    let _e373 = e;
                                    cov = clamp((0.5f - max(_e371.x, _e373.y)), 0f, 1f);
                                }
                            } else {
                                {
                                    let _e380 = v_t_1;
                                    t_2 = _e380;
                                    let _e381 = p_1;
                                    if (_e381.x > 0f) {
                                        let _e386 = pix_1;
                                        let _e387 = rect_1;
                                        let _e388 = p_1;
                                        let _e391 = round_rect(_e386, _e387, _e388.x, 0f);
                                        local_1 = clamp((0.5f - _e391), 0f, 1f);
                                    } else {
                                        local_1 = 1f;
                                    }
                                    let _e398 = local_1;
                                    cov = _e398;
                                }
                            }
                            let _e399 = cw_1;
                            flags = _e399.w;
                            let _e402 = flags;
                            if ((_e402 & 64u) != 0u) {
                                {
                                    let _e407 = m_1;
                                    let _e409 = t_2;
                                    let _e412 = m_1;
                                    let _e414 = t_2;
                                    let _e418 = r_3;
                                    let _e421 = m_1;
                                    let _e423 = t_2;
                                    let _e426 = m_1;
                                    let _e428 = t_2;
                                    let _e432 = r_3;
                                    tuv = vec2<f32>((((_e407.x * _e409.x) + (_e412.y * _e414.y)) + _e418.x), (((_e421.z * _e423.x) + (_e426.w * _e428.y)) + _e432.y));
                                    let _e437 = flags;
                                    if ((_e437 & 2u) != 0u) {
                                        {
                                            let _e444 = textureDimensions(atlas_tex, 0i);
                                            half_tx = (vec2(0.5f) / max(vec2<f32>(vec2<i32>(_e444)), vec2(1f)));
                                            let _e453 = q_1;
                                            let _e455 = q_1;
                                            span = max((_e453.zw - _e455.xy), vec2(0f));
                                            let _e462 = half_tx;
                                            let _e463 = span;
                                            inset_2 = min(_e462, (_e463 * 0.45f));
                                            let _e468 = q_1;
                                            let _e470 = inset_2;
                                            let _e472 = q_1;
                                            let _e474 = inset_2;
                                            let _e476 = tuv;
                                            let _e480 = textureSampleLevel(atlas_tex, atlas_smp, mix((_e468.xy + _e470), (_e472.zw - _e474), fract(_e476)), 0f);
                                            let _e481 = c0_;
                                            color = (_e480 * _e481);
                                        }
                                    } else {
                                        let _e483 = flags;
                                        if ((_e483 & 1u) != 0u) {
                                            {
                                                let _e488 = tuv;
                                                let _e492 = tuv;
                                                let _e497 = tuv;
                                                let _e502 = tuv;
                                                if ((((_e488.x < 0f) || (_e492.x > 1f)) || (_e497.y < 0f)) || (_e502.y > 1f)) {
                                                    {
                                                        color = vec4(0f);
                                                    }
                                                } else {
                                                    {
                                                        let _e509 = q_1;
                                                        let _e511 = q_1;
                                                        let _e513 = tuv;
                                                        let _e516 = textureSampleLevel(atlas_tex, atlas_smp, mix(_e509.xy, _e511.zw, _e513), 0f);
                                                        let _e517 = c0_;
                                                        color = (_e516 * _e517);
                                                    }
                                                }
                                            }
                                        } else {
                                            {
                                                let _e519 = q_1;
                                                let _e521 = q_1;
                                                let _e523 = tuv;
                                                let _e531 = textureSampleLevel(atlas_tex, atlas_smp, mix(_e519.xy, _e521.zw, clamp(_e523, vec2(0f), vec2(1f))), 0f);
                                                let _e532 = c0_;
                                                color = (_e531 * _e532);
                                            }
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e534 = q_1;
                                    let _e536 = q_1;
                                    let _e538 = t_2;
                                    let _e546 = textureSampleLevel(atlas_tex, atlas_smp, mix(_e534.xy, _e536.zw, clamp(_e538, vec2(0f), vec2(1f))), 0f);
                                    let _e547 = c0_;
                                    color = (_e546 * _e547);
                                }
                            }
                        }
                    } else {
                        let _e549 = kind;
                        if (_e549 == 5u) {
                            {
                                let _e553 = p_1;
                                if (_e553.y > 0f) {
                                    {
                                        let _e557 = pix_1;
                                        let _e559 = rect_1;
                                        let _e561 = rect_1;
                                        d_4 = (_e557 - (0.5f * (_e559.xy + _e561.zw)));
                                        let _e567 = v_rot_1;
                                        let _e569 = d_4;
                                        let _e572 = v_rot_1;
                                        let _e574 = d_4;
                                        let _e578 = v_rot_1;
                                        let _e581 = d_4;
                                        let _e584 = v_rot_1;
                                        let _e586 = d_4;
                                        lp_1 = vec2<f32>(((_e567.x * _e569.x) + (_e572.y * _e574.y)), ((-(_e578.y) * _e581.x) + (_e584.x * _e586.y)));
                                        let _e592 = lp_1;
                                        let _e594 = p_1;
                                        t_3 = ((_e592 / (2f * _e594.yz)) + vec2(0.5f));
                                        let _e601 = lp_1;
                                        let _e603 = p_1;
                                        e_1 = (abs(_e601) - _e603.yz);
                                        let _e608 = e_1;
                                        let _e610 = e_1;
                                        cov = clamp((0.5f - max(_e608.x, _e610.y)), 0f, 1f);
                                    }
                                } else {
                                    {
                                        let _e617 = v_t_1;
                                        t_3 = _e617;
                                        let _e618 = p_1;
                                        if (_e618.x > 0f) {
                                            let _e623 = pix_1;
                                            let _e624 = rect_1;
                                            let _e625 = p_1;
                                            let _e628 = round_rect(_e623, _e624, _e625.x, 0f);
                                            local_2 = clamp((0.5f - _e628), 0f, 1f);
                                        } else {
                                            local_2 = 1f;
                                        }
                                        let _e635 = local_2;
                                        cov = _e635;
                                    }
                                }
                                let _e636 = t_3;
                                let _e638 = m_1;
                                let _e641 = m_1;
                                let _e644 = t_3;
                                let _e646 = m_1;
                                let _e649 = m_1;
                                t0_ = vec2<f32>(((_e636.x * _e638.x) + _e641.z), ((_e644.y * _e646.y) + _e649.w));
                                let _e655 = cw_1;
                                flags_1 = _e655.w;
                                let _e658 = flags_1;
                                if ((_e658 & 2u) != 0u) {
                                    {
                                        let _e665 = textureDimensions(atlas_tex, 0i);
                                        half_tx_1 = (vec2(0.5f) / max(vec2<f32>(vec2<i32>(_e665)), vec2(1f)));
                                        let _e674 = q_1;
                                        let _e676 = q_1;
                                        span_1 = max((_e674.zw - _e676.xy), vec2(0f));
                                        let _e683 = half_tx_1;
                                        let _e684 = span_1;
                                        inset_3 = min(_e683, (_e684 * 0.45f));
                                        let _e689 = q_1;
                                        let _e691 = inset_3;
                                        let _e693 = q_1;
                                        let _e695 = inset_3;
                                        let _e697 = t0_;
                                        let _e701 = textureSampleLevel(atlas_tex, atlas_smp, mix((_e689.xy + _e691), (_e693.zw - _e695), fract(_e697)), 0f);
                                        s0_ = _e701;
                                    }
                                } else {
                                    let _e702 = flags_1;
                                    if ((_e702 & 1u) != 0u) {
                                        {
                                            let _e707 = t0_;
                                            let _e711 = t0_;
                                            let _e716 = t0_;
                                            let _e721 = t0_;
                                            if ((((_e707.x < 0f) || (_e711.x > 1f)) || (_e716.y < 0f)) || (_e721.y > 1f)) {
                                                {
                                                    s0_ = vec4(0f);
                                                }
                                            } else {
                                                {
                                                    let _e728 = q_1;
                                                    let _e730 = q_1;
                                                    let _e732 = t0_;
                                                    let _e735 = textureSampleLevel(atlas_tex, atlas_smp, mix(_e728.xy, _e730.zw, _e732), 0f);
                                                    s0_ = _e735;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e736 = q_1;
                                            let _e738 = q_1;
                                            let _e740 = t0_;
                                            let _e748 = textureSampleLevel(atlas_tex, atlas_smp, mix(_e736.xy, _e738.zw, clamp(_e740, vec2(0f), vec2(1f))), 0f);
                                            s0_ = _e748;
                                        }
                                    }
                                }
                                let _e749 = r_3;
                                let _e751 = r_3;
                                let _e753 = t_3;
                                let _e761 = textureSampleLevel(atlas_tex, atlas_smp, mix(_e749.xy, _e751.zw, clamp(_e753, vec2(0f), vec2(1f))), 0f);
                                s1_ = _e761;
                                let _e763 = c0_;
                                let _e764 = s0_;
                                let _e766 = s1_;
                                color = ((_e763 * _e764) * _e766);
                            }
                        }
                    }
                }
            }
        }
    }
    let _e768 = color;
    let _e770 = cov;
    a_1 = (_e768.w * _e770);
    let _e773 = cw_1;
    additive = ((_e773.w & 32u) != 0u);
    let _e780 = color;
    let _e782 = a_1;
    let _e783 = (_e780.xyz * _e782);
    let _e784 = additive;
    if _e784 {
        local_3 = 0f;
    } else {
        let _e786 = a_1;
        local_3 = _e786;
    }
    let _e788 = local_3;
    out_color = vec4<f32>(_e783.x, _e783.y, _e783.z, _e788);
    return;
}

@fragment 
fn main(@location(0) pix: vec2<f32>, @location(1) @interpolate(flat) rect: vec4<f32>, @location(2) @interpolate(flat) p: vec4<f32>, @location(3) @interpolate(flat) q: vec4<f32>, @location(4) @interpolate(flat) r: vec4<f32>, @location(5) @interpolate(flat) m: vec4<f32>, @location(6) @interpolate(flat) cw: vec4<u32>, @location(7) v_t: vec2<f32>, @location(8) @interpolate(flat) v_c0_: vec4<f32>, @location(9) @interpolate(flat) v_c1_: vec4<f32>, @location(10) @interpolate(flat) v_rot: vec2<f32>) -> FragmentOutput {
    pix_1 = pix;
    rect_1 = rect;
    p_1 = p;
    q_1 = q;
    r_3 = r;
    m_1 = m;
    cw_1 = cw;
    v_t_1 = v_t;
    v_c0_1 = v_c0_;
    v_c1_1 = v_c1_;
    v_rot_1 = v_rot;
    main_1();
    let _e57 = out_color;
    return FragmentOutput(_e57);
}
