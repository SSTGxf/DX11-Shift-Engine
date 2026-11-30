diagnostic(off, derivative_uniformity);

struct FxaaPush {
    rcp_frame: vec4<f32>,
}

struct FragmentOutput {
    @location(0) out_color: vec4<f32>,
}

@group(0) @binding(0) 
var src_tex_tex: texture_2d<f32>;
@group(0) @binding(16) 
var src_tex_smp: sampler;
@group(2) @binding(0) 
var<uniform> pc: FxaaPush;
var<private> v_uv_1: vec2<f32>;
var<private> out_color: vec4<f32>;

fn fxaa_luma(rgb: vec3<f32>) -> f32 {
    var rgb_1: vec3<f32>;

    rgb_1 = rgb;
    let _e9 = rgb_1;
    return dot(_e9, vec3<f32>(0.299f, 0.587f, 0.114f));
}

fn main_1() {
    var rcp: vec2<f32>;
    var center: vec4<f32>;
    var lumaM: f32;
    var lumaN: f32;
    var lumaS: f32;
    var lumaW: f32;
    var lumaE: f32;
    var rangeMin: f32;
    var rangeMax: f32;
    var range: f32;
    var local: f32;
    var edgeThresh: f32;
    var lumaNW: f32;
    var lumaNE: f32;
    var lumaSW: f32;
    var lumaSE: f32;
    var lumaNS: f32;
    var lumaWE: f32;
    var subpixRcpRange: f32;
    var subpixNSWE: f32;
    var edgeHorz1_: f32;
    var edgeVert1_: f32;
    var lumaNESE: f32;
    var lumaNWNE: f32;
    var edgeHorz2_: f32;
    var edgeVert2_: f32;
    var lumaNWSW: f32;
    var lumaSWSE: f32;
    var edgeHorz4_: f32;
    var edgeVert4_: f32;
    var edgeHorz3_: f32;
    var edgeVert3_: f32;
    var edgeHorz: f32;
    var edgeVert: f32;
    var subpixNWSWNESE: f32;
    var lengthSign: f32;
    var horzSpan: bool;
    var subpixA: f32;
    var subpixB: f32;
    var gradientN: f32;
    var gradientS: f32;
    var lumaNN: f32;
    var lumaSS: f32;
    var pairN: bool;
    var gradient: f32;
    var subpixC: f32;
    var posB: vec2<f32>;
    var local_1: f32;
    var local_2: f32;
    var offNP: vec2<f32>;
    var posN: vec2<f32>;
    var posP: vec2<f32>;
    var subpixD: f32;
    var lumaEndN: f32;
    var subpixE: f32;
    var lumaEndP: f32;
    var gradientScaled: f32;
    var lumaMM: f32;
    var subpixF: f32;
    var lumaMLTZero: bool;
    var doneN: bool;
    var doneP: bool;
    var kSteps: array<f32, 4> = array<f32, 4>(2f, 2f, 4f, 8f);
    var s: i32 = 0i;
    var local_3: f32;
    var dstN: f32;
    var local_4: f32;
    var dstP: f32;
    var goodSpanN: bool;
    var spanLength: f32;
    var goodSpanP: bool;
    var spanLengthRcp: f32;
    var directionN: bool;
    var dst: f32;
    var local_5: bool;
    var goodSpan: bool;
    var subpixG: f32;
    var pixelOffset: f32;
    var local_6: f32;
    var subpixH: f32;
    var local_7: f32;
    var pixelOffsetGood: f32;
    var pixelOffsetSubpix: f32;
    var posM: vec2<f32>;

    let _e7 = pc;
    rcp = _e7.rcp_frame.xy;
    let _e11 = v_uv_1;
    let _e12 = textureSample(src_tex_tex, src_tex_smp, _e11);
    center = _e12;
    let _e14 = center;
    let _e16 = fxaa_luma(_e14.xyz);
    lumaM = _e16;
    let _e18 = v_uv_1;
    let _e23 = textureSample(src_tex_tex, src_tex_smp, _e18, vec2<i32>(0i, -1i));
    let _e25 = fxaa_luma(_e23.xyz);
    lumaN = _e25;
    let _e27 = v_uv_1;
    let _e31 = textureSample(src_tex_tex, src_tex_smp, _e27, vec2<i32>(0i, 1i));
    let _e33 = fxaa_luma(_e31.xyz);
    lumaS = _e33;
    let _e35 = v_uv_1;
    let _e40 = textureSample(src_tex_tex, src_tex_smp, _e35, vec2<i32>(-1i, 0i));
    let _e42 = fxaa_luma(_e40.xyz);
    lumaW = _e42;
    let _e44 = v_uv_1;
    let _e48 = textureSample(src_tex_tex, src_tex_smp, _e44, vec2<i32>(1i, 0i));
    let _e50 = fxaa_luma(_e48.xyz);
    lumaE = _e50;
    let _e52 = lumaM;
    let _e53 = lumaN;
    let _e54 = lumaS;
    let _e56 = lumaW;
    let _e57 = lumaE;
    rangeMin = min(_e52, min(min(_e53, _e54), min(_e56, _e57)));
    let _e62 = lumaM;
    let _e63 = lumaN;
    let _e64 = lumaS;
    let _e66 = lumaW;
    let _e67 = lumaE;
    rangeMax = max(_e62, max(max(_e63, _e64), max(_e66, _e67)));
    let _e72 = rangeMax;
    let _e73 = rangeMin;
    range = (_e72 - _e73);
    let _e76 = pc;
    if (_e76.rcp_frame.w > 0f) {
        let _e81 = pc;
        local = _e81.rcp_frame.w;
    } else {
        local = 0.125f;
    }
    let _e86 = local;
    edgeThresh = _e86;
    let _e88 = range;
    let _e90 = rangeMax;
    let _e91 = edgeThresh;
    if (_e88 < max(0.0312f, (_e90 * _e91))) {
        {
            let _e95 = center;
            out_color = _e95;
            return;
        }
    }
    let _e96 = v_uv_1;
    let _e102 = textureSample(src_tex_tex, src_tex_smp, _e96, vec2<i32>(-1i, -1i));
    let _e104 = fxaa_luma(_e102.xyz);
    lumaNW = _e104;
    let _e106 = v_uv_1;
    let _e111 = textureSample(src_tex_tex, src_tex_smp, _e106, vec2<i32>(1i, -1i));
    let _e113 = fxaa_luma(_e111.xyz);
    lumaNE = _e113;
    let _e115 = v_uv_1;
    let _e120 = textureSample(src_tex_tex, src_tex_smp, _e115, vec2<i32>(-1i, 1i));
    let _e122 = fxaa_luma(_e120.xyz);
    lumaSW = _e122;
    let _e124 = v_uv_1;
    let _e128 = textureSample(src_tex_tex, src_tex_smp, _e124, vec2<i32>(1i, 1i));
    let _e130 = fxaa_luma(_e128.xyz);
    lumaSE = _e130;
    let _e132 = lumaN;
    let _e133 = lumaS;
    lumaNS = (_e132 + _e133);
    let _e136 = lumaW;
    let _e137 = lumaE;
    lumaWE = (_e136 + _e137);
    let _e141 = range;
    subpixRcpRange = (1f / _e141);
    let _e144 = lumaNS;
    let _e145 = lumaWE;
    subpixNSWE = (_e144 + _e145);
    let _e150 = lumaM;
    let _e152 = lumaNS;
    edgeHorz1_ = ((-2f * _e150) + _e152);
    let _e157 = lumaM;
    let _e159 = lumaWE;
    edgeVert1_ = ((-2f * _e157) + _e159);
    let _e162 = lumaNE;
    let _e163 = lumaSE;
    lumaNESE = (_e162 + _e163);
    let _e166 = lumaNW;
    let _e167 = lumaNE;
    lumaNWNE = (_e166 + _e167);
    let _e172 = lumaE;
    let _e174 = lumaNESE;
    edgeHorz2_ = ((-2f * _e172) + _e174);
    let _e179 = lumaN;
    let _e181 = lumaNWNE;
    edgeVert2_ = ((-2f * _e179) + _e181);
    let _e184 = lumaNW;
    let _e185 = lumaSW;
    lumaNWSW = (_e184 + _e185);
    let _e188 = lumaSW;
    let _e189 = lumaSE;
    lumaSWSE = (_e188 + _e189);
    let _e192 = edgeHorz1_;
    let _e196 = edgeHorz2_;
    edgeHorz4_ = ((abs(_e192) * 2f) + abs(_e196));
    let _e200 = edgeVert1_;
    let _e204 = edgeVert2_;
    edgeVert4_ = ((abs(_e200) * 2f) + abs(_e204));
    let _e210 = lumaW;
    let _e212 = lumaNWSW;
    edgeHorz3_ = ((-2f * _e210) + _e212);
    let _e217 = lumaS;
    let _e219 = lumaSWSE;
    edgeVert3_ = ((-2f * _e217) + _e219);
    let _e222 = edgeHorz3_;
    let _e224 = edgeHorz4_;
    edgeHorz = (abs(_e222) + _e224);
    let _e227 = edgeVert3_;
    let _e229 = edgeVert4_;
    edgeVert = (abs(_e227) + _e229);
    let _e232 = lumaNWSW;
    let _e233 = lumaNESE;
    subpixNWSWNESE = (_e232 + _e233);
    let _e236 = rcp;
    lengthSign = _e236.x;
    let _e239 = edgeHorz;
    let _e240 = edgeVert;
    horzSpan = (_e239 >= _e240);
    let _e243 = subpixNSWE;
    let _e246 = subpixNWSWNESE;
    subpixA = ((_e243 * 2f) + _e246);
    let _e249 = horzSpan;
    if !(_e249) {
        let _e251 = lumaW;
        lumaN = _e251;
    }
    let _e252 = horzSpan;
    if !(_e252) {
        let _e254 = lumaE;
        lumaS = _e254;
    }
    let _e255 = horzSpan;
    if _e255 {
        let _e256 = rcp;
        lengthSign = _e256.y;
    }
    let _e258 = subpixA;
    let _e263 = lumaM;
    subpixB = ((_e258 * 0.083333336f) - _e263);
    let _e266 = lumaN;
    let _e267 = lumaM;
    gradientN = (_e266 - _e267);
    let _e270 = lumaS;
    let _e271 = lumaM;
    gradientS = (_e270 - _e271);
    let _e274 = lumaN;
    let _e275 = lumaM;
    lumaNN = (_e274 + _e275);
    let _e278 = lumaS;
    let _e279 = lumaM;
    lumaSS = (_e278 + _e279);
    let _e282 = gradientN;
    let _e284 = gradientS;
    pairN = (abs(_e282) >= abs(_e284));
    let _e288 = gradientN;
    let _e290 = gradientS;
    gradient = max(abs(_e288), abs(_e290));
    let _e294 = pairN;
    if _e294 {
        let _e295 = lengthSign;
        lengthSign = -(_e295);
    }
    let _e297 = subpixB;
    let _e299 = subpixRcpRange;
    subpixC = clamp((abs(_e297) * _e299), 0f, 1f);
    let _e305 = v_uv_1;
    posB = _e305;
    let _e307 = horzSpan;
    if _e307 {
        let _e308 = rcp;
        local_1 = _e308.x;
    } else {
        local_1 = 0f;
    }
    let _e312 = local_1;
    let _e313 = horzSpan;
    if _e313 {
        local_2 = 0f;
    } else {
        let _e315 = rcp;
        local_2 = _e315.y;
    }
    let _e318 = local_2;
    offNP = vec2<f32>(_e312, _e318);
    let _e321 = horzSpan;
    if !(_e321) {
        let _e324 = posB;
        let _e326 = lengthSign;
        posB.x = (_e324.x + (_e326 * 0.5f));
    }
    let _e330 = horzSpan;
    if _e330 {
        let _e332 = posB;
        let _e334 = lengthSign;
        posB.y = (_e332.y + (_e334 * 0.5f));
    }
    let _e338 = posB;
    let _e339 = offNP;
    posN = (_e338 - _e339);
    let _e342 = posB;
    let _e343 = offNP;
    posP = (_e342 + _e343);
    let _e348 = subpixC;
    subpixD = ((-2f * _e348) + 3f);
    let _e353 = posN;
    let _e354 = textureSample(src_tex_tex, src_tex_smp, _e353);
    let _e356 = fxaa_luma(_e354.xyz);
    lumaEndN = _e356;
    let _e358 = subpixC;
    let _e359 = subpixC;
    subpixE = (_e358 * _e359);
    let _e362 = posP;
    let _e363 = textureSample(src_tex_tex, src_tex_smp, _e362);
    let _e365 = fxaa_luma(_e363.xyz);
    lumaEndP = _e365;
    let _e367 = pairN;
    if !(_e367) {
        let _e369 = lumaSS;
        lumaNN = _e369;
    }
    let _e370 = gradient;
    gradientScaled = (_e370 * 0.25f);
    let _e376 = lumaM;
    let _e377 = lumaNN;
    lumaMM = (_e376 - (_e377 * 0.5f));
    let _e382 = subpixD;
    let _e383 = subpixE;
    subpixF = (_e382 * _e383);
    let _e386 = lumaMM;
    lumaMLTZero = (_e386 < 0f);
    let _e390 = lumaEndN;
    let _e391 = lumaNN;
    lumaEndN = (_e390 - (_e391 * 0.5f));
    let _e395 = lumaEndP;
    let _e396 = lumaNN;
    lumaEndP = (_e395 - (_e396 * 0.5f));
    let _e400 = lumaEndN;
    let _e402 = gradientScaled;
    doneN = (abs(_e400) >= _e402);
    let _e405 = lumaEndP;
    let _e407 = gradientScaled;
    doneP = (abs(_e405) >= _e407);
    let _e410 = doneN;
    if !(_e410) {
        let _e412 = posN;
        let _e413 = offNP;
        posN = (_e412 - (_e413 * 1.5f));
    }
    let _e417 = doneP;
    if !(_e417) {
        let _e419 = posP;
        let _e420 = offNP;
        posP = (_e419 + (_e420 * 1.5f));
    }
    loop {
        let _e432 = s;
        if !((_e432 < 4i)) {
            break;
        }
        {
            let _e439 = doneN;
            let _e440 = doneP;
            if (_e439 && _e440) {
                break;
            }
            let _e442 = doneN;
            if !(_e442) {
                let _e444 = posN;
                let _e445 = textureSample(src_tex_tex, src_tex_smp, _e444);
                let _e447 = fxaa_luma(_e445.xyz);
                let _e448 = lumaNN;
                lumaEndN = (_e447 - (_e448 * 0.5f));
            }
            let _e452 = doneP;
            if !(_e452) {
                let _e454 = posP;
                let _e455 = textureSample(src_tex_tex, src_tex_smp, _e454);
                let _e457 = fxaa_luma(_e455.xyz);
                let _e458 = lumaNN;
                lumaEndP = (_e457 - (_e458 * 0.5f));
            }
            let _e462 = lumaEndN;
            let _e464 = gradientScaled;
            doneN = (abs(_e462) >= _e464);
            let _e466 = lumaEndP;
            let _e468 = gradientScaled;
            doneP = (abs(_e466) >= _e468);
            let _e470 = doneN;
            if !(_e470) {
                let _e472 = posN;
                let _e473 = offNP;
                let _e474 = s;
                let _e476 = kSteps[_e474];
                posN = (_e472 - (_e473 * _e476));
            }
            let _e479 = doneP;
            if !(_e479) {
                let _e481 = posP;
                let _e482 = offNP;
                let _e483 = s;
                let _e485 = kSteps[_e483];
                posP = (_e481 + (_e482 * _e485));
            }
        }
        continuing {
            let _e436 = s;
            s = (_e436 + 1i);
        }
    }
    let _e488 = horzSpan;
    if _e488 {
        let _e489 = v_uv_1;
        let _e491 = posN;
        local_3 = (_e489.x - _e491.x);
    } else {
        let _e494 = v_uv_1;
        let _e496 = posN;
        local_3 = (_e494.y - _e496.y);
    }
    let _e500 = local_3;
    dstN = _e500;
    let _e502 = horzSpan;
    if _e502 {
        let _e503 = posP;
        let _e505 = v_uv_1;
        local_4 = (_e503.x - _e505.x);
    } else {
        let _e508 = posP;
        let _e510 = v_uv_1;
        local_4 = (_e508.y - _e510.y);
    }
    let _e514 = local_4;
    dstP = _e514;
    let _e516 = lumaEndN;
    let _e519 = lumaMLTZero;
    goodSpanN = ((_e516 < 0f) != _e519);
    let _e522 = dstP;
    let _e523 = dstN;
    spanLength = (_e522 + _e523);
    let _e526 = lumaEndP;
    let _e529 = lumaMLTZero;
    goodSpanP = ((_e526 < 0f) != _e529);
    let _e533 = spanLength;
    spanLengthRcp = (1f / max(_e533, 0.000001f));
    let _e538 = dstN;
    let _e539 = dstP;
    directionN = (_e538 < _e539);
    let _e542 = dstN;
    let _e543 = dstP;
    dst = min(_e542, _e543);
    let _e546 = directionN;
    if _e546 {
        let _e547 = goodSpanN;
        local_5 = _e547;
    } else {
        let _e548 = goodSpanP;
        local_5 = _e548;
    }
    let _e550 = local_5;
    goodSpan = _e550;
    let _e552 = subpixF;
    let _e553 = subpixF;
    subpixG = (_e552 * _e553);
    let _e556 = dst;
    let _e557 = spanLengthRcp;
    pixelOffset = ((_e556 * -(_e557)) + 0.5f);
    let _e563 = subpixG;
    let _e564 = pc;
    if (_e564.rcp_frame.z > 0f) {
        let _e569 = pc;
        local_6 = _e569.rcp_frame.z;
    } else {
        local_6 = 0.75f;
    }
    let _e574 = local_6;
    subpixH = (_e563 * _e574);
    let _e577 = goodSpan;
    if _e577 {
        let _e578 = pixelOffset;
        local_7 = _e578;
    } else {
        local_7 = 0f;
    }
    let _e581 = local_7;
    pixelOffsetGood = _e581;
    let _e583 = pixelOffsetGood;
    let _e584 = subpixH;
    pixelOffsetSubpix = max(_e583, _e584);
    let _e587 = v_uv_1;
    posM = _e587;
    let _e589 = horzSpan;
    if !(_e589) {
        let _e592 = posM;
        let _e594 = pixelOffsetSubpix;
        let _e595 = lengthSign;
        posM.x = (_e592.x + (_e594 * _e595));
    }
    let _e598 = horzSpan;
    if _e598 {
        let _e600 = posM;
        let _e602 = pixelOffsetSubpix;
        let _e603 = lengthSign;
        posM.y = (_e600.y + (_e602 * _e603));
    }
    let _e606 = posM;
    let _e607 = textureSample(src_tex_tex, src_tex_smp, _e606);
    let _e608 = _e607.xyz;
    let _e609 = center;
    out_color = vec4<f32>(_e608.x, _e608.y, _e608.z, _e609.w);
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    main_1();
    let _e14 = out_color;
    return FragmentOutput(_e14);
}
