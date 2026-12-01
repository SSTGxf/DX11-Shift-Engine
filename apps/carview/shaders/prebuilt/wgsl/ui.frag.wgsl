diagnostic(off, derivative_uniformity);

struct Font {
    segments: array<vec4<f32>>,
}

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
@group(0) @binding(0) 
var<storage> global: Font;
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
    let _e17 = s_1;
    let _e19 = s_1;
    ba = (_e17.zw - _e19.xy);
    let _e23 = x_1;
    let _e24 = s_1;
    pa = (_e23 - _e24.xy);
    let _e28 = ba;
    let _e29 = ba;
    l = dot(_e28, _e29);
    let _e32 = l;
    if (_e32 > 0f) {
        let _e35 = pa;
        let _e36 = ba;
        let _e38 = l;
        local = clamp((dot(_e35, _e36) / _e38), 0f, 1f);
    } else {
        local = 0f;
    }
    let _e45 = local;
    t = _e45;
    let _e47 = pa;
    let _e48 = t;
    let _e49 = ba;
    return length((_e47 - (_e48 * _e49)));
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
    let _e22 = r_2;
    let _e24 = r_2;
    c = (0.5f * (_e22.xy + _e24.zw));
    let _e30 = r_2;
    let _e32 = r_2;
    let _e36 = inset_1;
    h = ((0.5f * (_e30.zw - _e32.xy)) - vec2(_e36));
    let _e40 = radius_1;
    let _e41 = h;
    let _e43 = h;
    rr = min(_e40, min(_e41.x, _e43.y));
    let _e48 = x_3;
    let _e49 = c;
    let _e52 = h;
    let _e54 = rr;
    d = ((abs((_e48 - _e49)) - _e52) + vec2(_e54));
    let _e58 = d;
    let _e63 = d;
    let _e65 = d;
    let _e71 = rr;
    return ((length(max(_e58, vec2(0f))) + min(max(_e63.x, _e65.y), 0f)) - _e71);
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
    var best: f32 = 1000000000f;
    var first: u32;
    var count: u32;
    var i: u32;
    var t_2: vec2<f32>;
    var d_3: vec2<f32>;
    var cs: f32;
    var sn: f32;
    var lp: vec2<f32>;
    var e: vec2<f32>;
    var flags: u32;
    var tuv: vec2<f32>;
    var half_tx: vec2<f32>;
    var span: vec2<f32>;
    var inset_2: vec2<f32>;
    var t_3: vec2<f32>;
    var d_4: vec2<f32>;
    var cs_1: f32;
    var sn_1: f32;
    var lp_1: vec2<f32>;
    var e_1: vec2<f32>;
    var t0_: vec2<f32>;
    var s0_: vec4<f32>;
    var flags_1: u32;
    var half_tx_1: vec2<f32>;
    var span_1: vec2<f32>;
    var inset_3: vec2<f32>;
    var s1_: vec4<f32>;
    var a_1: f32;
    var additive: bool;
    var local_1: f32;

    let _e13 = cw_1;
    c0_ = unpack4x8unorm(_e13.x).zyxw;
    let _e18 = cw_1;
    c1_ = unpack4x8unorm(_e18.y).zyxw;
    let _e23 = c0_;
    color = _e23;
    let _e27 = cw_1;
    kind = _e27.z;
    let _e30 = kind;
    if (_e30 == 0u) {
        {
            let _e33 = pix_1;
            let _e34 = rect_1;
            let _e35 = p_1;
            let _e37 = p_1;
            let _e39 = round_rect(_e33, _e34, _e35.x, _e37.z);
            d_1 = _e39;
            let _e41 = p_1;
            if (_e41.y > 0f) {
                let _e45 = d_1;
                let _e47 = p_1;
                let _e53 = p_1;
                d_1 = (abs((_e45 + (0.5f * _e47.y))) - (0.5f * _e53.y));
            }
            let _e57 = c0_;
            let _e58 = c1_;
            let _e59 = pix_1;
            let _e61 = rect_1;
            let _e65 = rect_1;
            let _e67 = rect_1;
            color = mix(_e57, _e58, vec4(clamp(((_e59.y - _e61.y) / max(1f, (_e65.w - _e67.y))), 0f, 1f)));
            let _e77 = q_1;
            if (_e77.x > 0f) {
                {
                    let _e81 = q_1;
                    let _e83 = d_1;
                    let _e86 = q_1;
                    t_1 = clamp(((_e81.x - _e83) / (2f * _e86.x)), 0f, 1f);
                    let _e94 = t_1;
                    let _e95 = t_1;
                    let _e99 = t_1;
                    cov = ((_e94 * _e95) * (3f - (2f * _e99)));
                }
            } else {
                {
                    let _e104 = d_1;
                    cov = clamp((0.5f - _e104), 0f, 1f);
                }
            }
        }
    } else {
        let _e109 = kind;
        if (_e109 == 1u) {
            {
                let _e113 = pix_1;
                let _e114 = p_1;
                let _e115 = seg_dist(_e113, _e114);
                let _e116 = q_1;
                cov = clamp((0.5f - (_e115 - _e116.x)), 0f, 1f);
            }
        } else {
            let _e123 = kind;
            if (_e123 == 2u) {
                {
                    let _e126 = pix_1;
                    let _e127 = p_1;
                    d_2 = (_e126 - _e127.xy);
                    let _e131 = d_2;
                    let _e133 = d_2;
                    a = atan2(_e131.x, -(_e133.y));
                    let _e138 = a;
                    let _e139 = q_1;
                    let _e141 = (_e138 - _e139.x);
                    rel = (_e141 - (floor((_e141 / 6.2831855f)) * 6.2831855f));
                    let _e151 = rel;
                    let _e152 = q_1;
                    let _e154 = q_1;
                    if (_e151 <= (_e152.y - _e154.x)) {
                        {
                            let _e158 = d_2;
                            let _e160 = p_1;
                            let _e164 = p_1;
                            dist = (abs((length(_e158) - _e160.z)) - _e164.w);
                        }
                    } else {
                        let _e167 = q_1;
                        if (_e167.z > 0f) {
                            {
                                let _e171 = rel;
                                let _e172 = q_1;
                                let _e174 = q_1;
                                let _e181 = rel;
                                let _e184 = d_2;
                                past = (min((_e171 - (_e172.y - _e174.x)), (6.2831855f - _e181)) * length(_e184));
                                let _e188 = d_2;
                                let _e190 = p_1;
                                let _e194 = p_1;
                                let _e197 = past;
                                dist = max((abs((length(_e188) - _e190.z)) - _e194.w), _e197);
                            }
                        } else {
                            {
                                let _e199 = p_1;
                                let _e201 = p_1;
                                let _e203 = q_1;
                                let _e206 = q_1;
                                e0_ = (_e199.xy + (_e201.z * vec2<f32>(sin(_e203.x), -(cos(_e206.x)))));
                                let _e214 = p_1;
                                let _e216 = p_1;
                                let _e218 = q_1;
                                let _e221 = q_1;
                                e1_ = (_e214.xy + (_e216.z * vec2<f32>(sin(_e218.y), -(cos(_e221.y)))));
                                let _e229 = pix_1;
                                let _e230 = e0_;
                                let _e233 = pix_1;
                                let _e234 = e1_;
                                let _e238 = p_1;
                                dist = (min(length((_e229 - _e230)), length((_e233 - _e234))) - _e238.w);
                            }
                        }
                    }
                    let _e242 = dist;
                    cov = clamp((0.5f - _e242), 0f, 1f);
                }
            } else {
                let _e247 = kind;
                if (_e247 == 3u) {
                    {
                        let _e250 = pix_1;
                        let _e251 = p_1;
                        let _e254 = p_1;
                        u = ((_e250 - _e251.xy) / vec2(_e254.z));
                        let _e260 = u;
                        let _e262 = q_1;
                        let _e265 = u;
                        u.x = (_e260.x - (_e262.z * (10f - _e265.y)));
                        let _e272 = q_1;
                        first = u32(_e272.x);
                        let _e276 = q_1;
                        count = u32(_e276.y);
                        let _e280 = first;
                        i = _e280;
                        loop {
                            let _e282 = i;
                            let _e283 = first;
                            let _e284 = count;
                            if !((_e282 < (_e283 + _e284))) {
                                break;
                            }
                            let _e291 = best;
                            let _e292 = u;
                            let _e293 = i;
                            let _e295 = global.segments[_e293];
                            let _e296 = seg_dist(_e292, _e295);
                            best = min(_e291, _e296);
                            continuing {
                                let _e288 = i;
                                i = (_e288 + 1u);
                            }
                        }
                        let _e299 = best;
                        let _e300 = p_1;
                        let _e303 = p_1;
                        cov = clamp((0.5f - ((_e299 - _e300.w) * _e303.z)), 0f, 1f);
                    }
                } else {
                    let _e310 = kind;
                    if (_e310 == 4u) {
                        {
                            let _e314 = p_1;
                            if (_e314.y > 0f) {
                                {
                                    let _e318 = pix_1;
                                    let _e320 = rect_1;
                                    let _e322 = rect_1;
                                    d_3 = (_e318 - (0.5f * (_e320.xy + _e322.zw)));
                                    let _e328 = p_1;
                                    cs = cos(_e328.w);
                                    let _e332 = p_1;
                                    sn = sin(_e332.w);
                                    let _e336 = cs;
                                    let _e337 = d_3;
                                    let _e340 = sn;
                                    let _e341 = d_3;
                                    let _e345 = sn;
                                    let _e347 = d_3;
                                    let _e350 = cs;
                                    let _e351 = d_3;
                                    lp = vec2<f32>(((_e336 * _e337.x) + (_e340 * _e341.y)), ((-(_e345) * _e347.x) + (_e350 * _e351.y)));
                                    let _e357 = lp;
                                    let _e359 = p_1;
                                    t_2 = ((_e357 / (2f * _e359.yz)) + vec2(0.5f));
                                    let _e366 = lp;
                                    let _e368 = p_1;
                                    e = (abs(_e366) - _e368.yz);
                                    let _e373 = e;
                                    let _e375 = e;
                                    cov = clamp((0.5f - max(_e373.x, _e375.y)), 0f, 1f);
                                }
                            } else {
                                {
                                    let _e382 = pix_1;
                                    let _e383 = rect_1;
                                    let _e386 = rect_1;
                                    let _e388 = rect_1;
                                    t_2 = ((_e382 - _e383.xy) / max((_e386.zw - _e388.xy), vec2(1f)));
                                    let _e396 = pix_1;
                                    let _e397 = rect_1;
                                    let _e398 = p_1;
                                    let _e401 = round_rect(_e396, _e397, _e398.x, 0f);
                                    cov = clamp((0.5f - _e401), 0f, 1f);
                                }
                            }
                            let _e406 = cw_1;
                            flags = _e406.w;
                            let _e409 = flags;
                            if ((_e409 & 64u) != 0u) {
                                {
                                    let _e414 = m_1;
                                    let _e416 = t_2;
                                    let _e419 = m_1;
                                    let _e421 = t_2;
                                    let _e425 = r_3;
                                    let _e428 = m_1;
                                    let _e430 = t_2;
                                    let _e433 = m_1;
                                    let _e435 = t_2;
                                    let _e439 = r_3;
                                    tuv = vec2<f32>((((_e414.x * _e416.x) + (_e419.y * _e421.y)) + _e425.x), (((_e428.z * _e430.x) + (_e433.w * _e435.y)) + _e439.y));
                                    let _e444 = flags;
                                    if ((_e444 & 2u) != 0u) {
                                        {
                                            let _e451 = textureDimensions(atlas_tex, 0i);
                                            half_tx = (vec2(0.5f) / max(vec2<f32>(vec2<i32>(_e451)), vec2(1f)));
                                            let _e460 = q_1;
                                            let _e462 = q_1;
                                            span = max((_e460.zw - _e462.xy), vec2(0f));
                                            let _e469 = half_tx;
                                            let _e470 = span;
                                            inset_2 = min(_e469, (_e470 * 0.45f));
                                            let _e475 = q_1;
                                            let _e477 = inset_2;
                                            let _e479 = q_1;
                                            let _e481 = inset_2;
                                            let _e483 = tuv;
                                            let _e486 = textureSample(atlas_tex, atlas_smp, mix((_e475.xy + _e477), (_e479.zw - _e481), fract(_e483)));
                                            let _e487 = c0_;
                                            color = (_e486 * _e487);
                                        }
                                    } else {
                                        let _e489 = flags;
                                        if ((_e489 & 1u) != 0u) {
                                            {
                                                let _e494 = tuv;
                                                let _e498 = tuv;
                                                let _e503 = tuv;
                                                let _e508 = tuv;
                                                if ((((_e494.x < 0f) || (_e498.x > 1f)) || (_e503.y < 0f)) || (_e508.y > 1f)) {
                                                    {
                                                        color = vec4(0f);
                                                    }
                                                } else {
                                                    {
                                                        let _e515 = q_1;
                                                        let _e517 = q_1;
                                                        let _e519 = tuv;
                                                        let _e521 = textureSample(atlas_tex, atlas_smp, mix(_e515.xy, _e517.zw, _e519));
                                                        let _e522 = c0_;
                                                        color = (_e521 * _e522);
                                                    }
                                                }
                                            }
                                        } else {
                                            {
                                                let _e524 = q_1;
                                                let _e526 = q_1;
                                                let _e528 = tuv;
                                                let _e535 = textureSample(atlas_tex, atlas_smp, mix(_e524.xy, _e526.zw, clamp(_e528, vec2(0f), vec2(1f))));
                                                let _e536 = c0_;
                                                color = (_e535 * _e536);
                                            }
                                        }
                                    }
                                }
                            } else {
                                {
                                    let _e538 = q_1;
                                    let _e540 = q_1;
                                    let _e542 = t_2;
                                    let _e549 = textureSample(atlas_tex, atlas_smp, mix(_e538.xy, _e540.zw, clamp(_e542, vec2(0f), vec2(1f))));
                                    let _e550 = c0_;
                                    color = (_e549 * _e550);
                                }
                            }
                        }
                    } else {
                        let _e552 = kind;
                        if (_e552 == 5u) {
                            {
                                let _e556 = p_1;
                                if (_e556.y > 0f) {
                                    {
                                        let _e560 = pix_1;
                                        let _e562 = rect_1;
                                        let _e564 = rect_1;
                                        d_4 = (_e560 - (0.5f * (_e562.xy + _e564.zw)));
                                        let _e570 = p_1;
                                        cs_1 = cos(_e570.w);
                                        let _e574 = p_1;
                                        sn_1 = sin(_e574.w);
                                        let _e578 = cs_1;
                                        let _e579 = d_4;
                                        let _e582 = sn_1;
                                        let _e583 = d_4;
                                        let _e587 = sn_1;
                                        let _e589 = d_4;
                                        let _e592 = cs_1;
                                        let _e593 = d_4;
                                        lp_1 = vec2<f32>(((_e578 * _e579.x) + (_e582 * _e583.y)), ((-(_e587) * _e589.x) + (_e592 * _e593.y)));
                                        let _e599 = lp_1;
                                        let _e601 = p_1;
                                        t_3 = ((_e599 / (2f * _e601.yz)) + vec2(0.5f));
                                        let _e608 = lp_1;
                                        let _e610 = p_1;
                                        e_1 = (abs(_e608) - _e610.yz);
                                        let _e615 = e_1;
                                        let _e617 = e_1;
                                        cov = clamp((0.5f - max(_e615.x, _e617.y)), 0f, 1f);
                                    }
                                } else {
                                    {
                                        let _e624 = pix_1;
                                        let _e625 = rect_1;
                                        let _e628 = rect_1;
                                        let _e630 = rect_1;
                                        t_3 = ((_e624 - _e625.xy) / max((_e628.zw - _e630.xy), vec2(1f)));
                                        let _e638 = pix_1;
                                        let _e639 = rect_1;
                                        let _e640 = p_1;
                                        let _e643 = round_rect(_e638, _e639, _e640.x, 0f);
                                        cov = clamp((0.5f - _e643), 0f, 1f);
                                    }
                                }
                                let _e648 = t_3;
                                let _e650 = m_1;
                                let _e653 = m_1;
                                let _e656 = t_3;
                                let _e658 = m_1;
                                let _e661 = m_1;
                                t0_ = vec2<f32>(((_e648.x * _e650.x) + _e653.z), ((_e656.y * _e658.y) + _e661.w));
                                let _e667 = cw_1;
                                flags_1 = _e667.w;
                                let _e670 = flags_1;
                                if ((_e670 & 2u) != 0u) {
                                    {
                                        let _e677 = textureDimensions(atlas_tex, 0i);
                                        half_tx_1 = (vec2(0.5f) / max(vec2<f32>(vec2<i32>(_e677)), vec2(1f)));
                                        let _e686 = q_1;
                                        let _e688 = q_1;
                                        span_1 = max((_e686.zw - _e688.xy), vec2(0f));
                                        let _e695 = half_tx_1;
                                        let _e696 = span_1;
                                        inset_3 = min(_e695, (_e696 * 0.45f));
                                        let _e701 = q_1;
                                        let _e703 = inset_3;
                                        let _e705 = q_1;
                                        let _e707 = inset_3;
                                        let _e709 = t0_;
                                        let _e712 = textureSample(atlas_tex, atlas_smp, mix((_e701.xy + _e703), (_e705.zw - _e707), fract(_e709)));
                                        s0_ = _e712;
                                    }
                                } else {
                                    let _e713 = flags_1;
                                    if ((_e713 & 1u) != 0u) {
                                        {
                                            let _e718 = t0_;
                                            let _e722 = t0_;
                                            let _e727 = t0_;
                                            let _e732 = t0_;
                                            if ((((_e718.x < 0f) || (_e722.x > 1f)) || (_e727.y < 0f)) || (_e732.y > 1f)) {
                                                {
                                                    s0_ = vec4(0f);
                                                }
                                            } else {
                                                {
                                                    let _e739 = q_1;
                                                    let _e741 = q_1;
                                                    let _e743 = t0_;
                                                    let _e745 = textureSample(atlas_tex, atlas_smp, mix(_e739.xy, _e741.zw, _e743));
                                                    s0_ = _e745;
                                                }
                                            }
                                        }
                                    } else {
                                        {
                                            let _e746 = q_1;
                                            let _e748 = q_1;
                                            let _e750 = t0_;
                                            let _e757 = textureSample(atlas_tex, atlas_smp, mix(_e746.xy, _e748.zw, clamp(_e750, vec2(0f), vec2(1f))));
                                            s0_ = _e757;
                                        }
                                    }
                                }
                                let _e758 = r_3;
                                let _e760 = r_3;
                                let _e762 = t_3;
                                let _e769 = textureSample(atlas_tex, atlas_smp, mix(_e758.xy, _e760.zw, clamp(_e762, vec2(0f), vec2(1f))));
                                s1_ = _e769;
                                let _e771 = c0_;
                                let _e772 = s0_;
                                let _e774 = s1_;
                                color = ((_e771 * _e772) * _e774);
                            }
                        }
                    }
                }
            }
        }
    }
    let _e776 = color;
    let _e778 = cov;
    a_1 = (_e776.w * _e778);
    let _e781 = cw_1;
    additive = ((_e781.w & 32u) != 0u);
    let _e788 = color;
    let _e790 = a_1;
    let _e791 = (_e788.xyz * _e790);
    let _e792 = additive;
    if _e792 {
        local_1 = 0f;
    } else {
        let _e794 = a_1;
        local_1 = _e794;
    }
    let _e796 = local_1;
    out_color = vec4<f32>(_e791.x, _e791.y, _e791.z, _e796);
    return;
}

@fragment 
fn main(@location(0) pix: vec2<f32>, @location(1) @interpolate(flat) rect: vec4<f32>, @location(2) @interpolate(flat) p: vec4<f32>, @location(3) @interpolate(flat) q: vec4<f32>, @location(4) @interpolate(flat) r: vec4<f32>, @location(5) @interpolate(flat) m: vec4<f32>, @location(6) @interpolate(flat) cw: vec4<u32>) -> FragmentOutput {
    pix_1 = pix;
    rect_1 = rect;
    p_1 = p;
    q_1 = q;
    r_3 = r;
    m_1 = m;
    cw_1 = cw;
    main_1();
    let _e39 = out_color;
    return FragmentOutput(_e39);
}
