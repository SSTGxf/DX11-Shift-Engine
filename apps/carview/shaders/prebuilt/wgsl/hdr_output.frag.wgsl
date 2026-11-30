diagnostic(off, derivative_uniformity);

struct HdrPush {
    p0_: vec4<f32>,
    p1_: vec4<f32>,
    p2_: vec4<u32>,
    p3_: vec4<f32>,
}

struct FragmentOutput {
    @location(0) output_color: vec4<f32>,
}

const kOutputSdrPreview: u32 = 0u;
const kOutputScRgb: u32 = 1u;
const kOutputPq: u32 = 2u;
const kPatternNone: u32 = 0u;
const kPatternBlack: u32 = 1u;
const kPatternPaperWhite: u32 = 2u;
const kPatternPeak: u32 = 3u;
const kPatternTop: f32 = 0.62f;
const kPatternBottom: f32 = 0.88f;

@group(0) @binding(0) 
var stand_in_tex: texture_2d<f32>;
@group(0) @binding(16) 
var stand_in_smp: sampler;
@group(2) @binding(0) 
var<uniform> pc: HdrPush;
var<private> v_uv_1: vec2<f32>;
var<private> output_color: vec4<f32>;
var<private> gl_FragCoord_1: vec4<f32>;

fn max3_(v: vec3<f32>) -> f32 {
    var v_1: vec3<f32>;

    v_1 = v;
    let _e22 = v_1;
    let _e24 = v_1;
    let _e26 = v_1;
    return max(_e22.x, max(_e24.y, _e26.z));
}

fn srgb_to_linear(c: vec3<f32>) -> vec3<f32> {
    var c_1: vec3<f32>;

    c_1 = c;
    let _e22 = c_1;
    c_1 = clamp(_e22, vec3(0f), vec3(1f));
    let _e28 = c_1;
    let _e32 = c_1;
    let _e42 = c_1;
    return select((_e28 / vec3(12.92f)), pow(((_e32 + vec3(0.055f)) / vec3(1.055f)), vec3(2.4f)), (_e42 > vec3(0.04045f)));
}

fn encode_srgb(linear: vec3<f32>) -> vec3<f32> {
    var linear_1: vec3<f32>;

    linear_1 = linear;
    let _e22 = linear_1;
    linear_1 = clamp(_e22, vec3(0f), vec3(1f));
    let _e28 = linear_1;
    let _e32 = linear_1;
    let _e42 = linear_1;
    return select((_e28 * 12.92f), ((1.055f * pow(_e32, vec3(0.41666666f))) - vec3(0.055f)), (_e42 > vec3(0.0031308f)));
}

fn sdr_level(code: f32) -> f32 {
    var code_1: f32;
    var local: f32;
    var local_1: f32;
    var linear_2: f32;

    code_1 = code;
    let _e22 = pc;
    if (_e22.p1_.x > 0f) {
        let _e27 = code_1;
        let _e28 = pc;
        local_1 = pow(_e27, _e28.p1_.x);
    } else {
        let _e32 = code_1;
        if (_e32 <= 0.04045f) {
            let _e35 = code_1;
            local = (_e35 / 12.92f);
        } else {
            let _e38 = code_1;
            local = pow(((_e38 + 0.055f) / 1.055f), 2.4f);
        }
        let _e46 = local;
        local_1 = _e46;
    }
    let _e48 = local_1;
    linear_2 = _e48;
    let _e50 = linear_2;
    let _e51 = pc;
    return (_e50 * _e51.p0_.x);
}

fn in_rect(uv: vec2<f32>, center: vec2<f32>, half_size: vec2<f32>) -> bool {
    var uv_1: vec2<f32>;
    var center_1: vec2<f32>;
    var half_size_1: vec2<f32>;

    uv_1 = uv;
    center_1 = center;
    half_size_1 = half_size;
    let _e26 = uv_1;
    let _e27 = center_1;
    let _e30 = half_size_1;
    return all((abs((_e26 - _e27)) < _e30));
}

fn pattern_scrgb(pixel: vec2<f32>, size: vec2<f32>) -> vec3<f32> {
    var pixel_1: vec2<f32>;
    var size_1: vec2<f32>;
    var uv_2: vec2<f32>;
    var square: vec2<f32>;
    var i: i32 = 0i;

    pixel_1 = pixel;
    size_1 = size;
    let _e26 = pixel_1;
    let _e27 = size_1;
    uv_2 = (_e26 / _e27);
    let _e30 = uv_2;
    let _e33 = uv_2;
    if ((_e30.y < kPatternTop) || (_e33.y > kPatternBottom)) {
        return vec3(0f);
    }
    let _e40 = uv_2;
    uv_2.y = ((_e40.y - kPatternTop) / 0.26f);
    let _e47 = size_1;
    let _e53 = size_1;
    square = vec2<f32>(((_e47.y * 0.26f) / _e53.x), 1f);
    let _e59 = pc;
    if (_e59.p2_.y == kPatternBlack) {
        {
            loop {
                let _e65 = i;
                if !((_e65 < 6i)) {
                    break;
                }
                {
                    let _e72 = uv_2;
                    let _e73 = i;
                    let _e81 = square;
                    let _e84 = in_rect(_e72, vec2<f32>(((f32(_e73) + 0.5f) / 6f), 0.5f), (_e81 * 0.3f));
                    if _e84 {
                        {
                            let _e85 = i;
                            let _e91 = sdr_level((f32((_e85 + 1i)) / 100f));
                            return vec3(_e91);
                        }
                    }
                }
                continuing {
                    let _e69 = i;
                    i = (_e69 + 1i);
                }
            }
            return vec3(0f);
        }
    }
    let _e95 = pc;
    if (_e95.p2_.y == kPatternPaperWhite) {
        {
            let _e99 = uv_2;
            let _e103 = square;
            let _e106 = in_rect(_e99, vec2<f32>(0.2f, 0.5f), (_e103 * 0.35f));
            if _e106 {
                {
                    let _e108 = sdr_level(1f);
                    return vec3(_e108);
                }
            }
            let _e110 = uv_2;
            let _e114 = uv_2;
            let _e119 = uv_2;
            let _e124 = uv_2;
            if ((((_e110.y > 0.3f) && (_e114.y < 0.7f)) && (_e119.x > 0.4f)) && (_e124.x < 0.95f)) {
                {
                    let _e129 = uv_2;
                    let _e140 = sdr_level((floor((((_e129.x - 0.4f) / 0.55f) * 11f)) / 10f));
                    return vec3(_e140);
                }
            }
            let _e143 = sdr_level(0.5f);
            return vec3(_e143);
        }
    }
    let _e145 = pc;
    if (_e145.p2_.y == kPatternPeak) {
        {
            let _e149 = uv_2;
            let _e153 = square;
            let _e156 = in_rect(_e149, vec2<f32>(0.5f, 0.5f), (_e153 * 0.3f));
            if _e156 {
                {
                    let _e157 = pc;
                    return vec3(_e157.p1_.w);
                }
            }
            return vec3(125f);
        }
    }
    return vec3(0f);
}

fn encode_output(scrgb: vec3<f32>) -> vec4<f32> {
    var scrgb_1: vec3<f32>;
    var kBt709ToBt2020_: mat3x3<f32> = mat3x3<f32>(vec3<f32>(0.627404f, 0.069097f, 0.0163916f), vec3<f32>(0.329282f, 0.91954f, 0.0880132f), vec3<f32>(0.0433136f, 0.0113612f, 0.895595f));
    var y: vec3<f32>;
    var m1_: f32 = 0.15930176f;
    var m2_: f32 = 78.84375f;
    var c1_: f32 = 0.8359375f;
    var c2_: f32 = 18.851563f;
    var c3_: f32 = 18.6875f;
    var p: vec3<f32>;
    var norm: vec3<f32>;
    var mapped: vec3<f32>;

    scrgb_1 = scrgb;
    let _e24 = pc;
    if (_e24.p2_.x == kOutputScRgb) {
        {
            let _e28 = scrgb_1;
            return vec4<f32>(_e28.x, _e28.y, _e28.z, 1f);
        }
    }
    let _e34 = pc;
    if (_e34.p2_.x == kOutputPq) {
        {
            let _e52 = kBt709ToBt2020_;
            let _e53 = scrgb_1;
            y = clamp(((_e52 * _e53) * 0.008f), vec3(0f), vec3(1f));
            let _e91 = y;
            let _e92 = m1_;
            p = pow(_e91, vec3(_e92));
            let _e96 = c1_;
            let _e97 = c2_;
            let _e98 = p;
            let _e103 = c3_;
            let _e104 = p;
            let _e109 = m2_;
            let _e111 = pow(((vec3(_e96) + (_e97 * _e98)) / (vec3(1f) + (_e103 * _e104))), vec3(_e109));
            return vec4<f32>(_e111.x, _e111.y, _e111.z, 1f);
        }
    }
    let _e117 = scrgb_1;
    let _e118 = pc;
    norm = max((_e117 / vec3(max(_e118.p0_.x, 0.0001f))), vec3(0f));
    let _e129 = norm;
    let _e132 = norm;
    mapped = (_e129 / (vec3(1f) + (max((_e132 - vec3(1f)), vec3(0f)) * 0.35f)));
    let _e144 = mapped;
    let _e145 = encode_srgb(_e144);
    return vec4<f32>(_e145.x, _e145.y, _e145.z, 1f);
}

fn main_1() {
    var pixel_2: vec2<i32>;
    var size_2: vec2<f32>;
    var frag: vec2<f32>;
    var sdr: vec4<f32>;
    var ui: f32;
    var linear_3: vec3<f32>;
    var reference: vec3<f32>;
    var luminance: f32;
    var brightness: f32;
    var t: f32;
    var boost: f32;
    var color: vec3<f32>;

    let _e23 = gl_FragCoord_1;
    pixel_2 = vec2<i32>(_e23.xy);
    let _e27 = pc;
    let _e32 = pc;
    size_2 = vec2<f32>(f32(max(_e27.p2_.z, 1u)), f32(max(_e32.p2_.w, 1u)));
    let _e41 = pixel_2;
    frag = (vec2<f32>(_e41) + vec2(0.5f));
    let _e47 = pixel_2;
    let _e49 = textureLoad(stand_in_tex, _e47, 0i);
    sdr = _e49;
    let _e51 = pc;
    if (abs(_e51.p3_.x) > 0.00001f) {
        {
            let _e57 = sdr;
            let _e59 = sdr;
            let _e61 = pc;
            let _e70 = clamp((_e59.xyz + vec3(_e61.p3_.x)), vec3(0f), vec3(1f));
            sdr.x = _e70.x;
            sdr.y = _e70.y;
            sdr.z = _e70.z;
        }
    }
    let _e77 = pc;
    let _e81 = pc;
    let _e86 = pc;
    let _e92 = pc;
    let _e98 = pc;
    if (((((_e77.p2_.x == kOutputSdrPreview) && (_e81.p2_.y == kPatternNone)) && (_e86.p1_.z < 0f)) && (_e92.p0_.y <= 0f)) && (_e98.p1_.x <= 0f)) {
        {
            let _e104 = sdr;
            let _e105 = _e104.xyz;
            output_color = vec4<f32>(_e105.x, _e105.y, _e105.z, 1f);
            return;
        }
    }
    let _e111 = sdr;
    ui = clamp(_e111.w, 0f, 1f);
    let _e117 = sdr;
    let _e119 = srgb_to_linear(_e117.xyz);
    linear_3 = _e119;
    let _e121 = pc;
    let _e126 = frag;
    let _e128 = pc;
    if ((_e121.p1_.z >= 0f) && (_e126.x < _e128.p1_.z)) {
        {
            let _e133 = linear_3;
            let _e134 = pc;
            reference = (_e133 * _e134.p0_.x);
            let _e139 = frag;
            let _e141 = pc;
            if (_e139.x > (_e141.p1_.z - 3f)) {
                let _e147 = pc;
                reference = vec3(_e147.p0_.x);
            }
            let _e151 = reference;
            let _e152 = encode_output(_e151);
            output_color = _e152;
            return;
        }
    }
    let _e153 = pc;
    if (_e153.p1_.x > 0f) {
        {
            let _e158 = sdr;
            let _e165 = pc;
            linear_3 = pow(clamp(_e158.xyz, vec3(0f), vec3(1f)), vec3(_e165.p1_.x));
        }
    }
    let _e170 = linear_3;
    luminance = dot(_e170, vec3<f32>(0.2126f, 0.7152f, 0.0722f));
    let _e177 = luminance;
    let _e178 = linear_3;
    let _e179 = max3_(_e178);
    let _e180 = pc;
    brightness = mix(_e177, _e179, _e180.p1_.y);
    let _e185 = brightness;
    let _e186 = pc;
    let _e190 = pc;
    t = clamp(((_e185 - _e186.p0_.z) * _e190.p0_.w), 0f, 1f);
    let _e199 = pc;
    let _e202 = t;
    let _e204 = t;
    let _e207 = ui;
    boost = (1f + (((_e199.p0_.y * _e202) * _e204) * (1f - _e207)));
    let _e212 = linear_3;
    let _e213 = pc;
    let _e216 = boost;
    color = (_e212 * (_e213.p0_.x * _e216));
    let _e220 = pc;
    if (_e220.p2_.y != kPatternNone) {
        {
            let _e224 = frag;
            let _e225 = size_2;
            let _e226 = pattern_scrgb(_e224, _e225);
            let _e227 = linear_3;
            let _e228 = pc;
            let _e232 = ui;
            color = mix(_e226, (_e227 * _e228.p0_.x), vec3(_e232));
        }
    }
    let _e235 = color;
    let _e236 = encode_output(_e235);
    output_color = _e236;
    return;
}

@fragment 
fn main(@location(0) v_uv: vec2<f32>, @builtin(position) gl_FragCoord: vec4<f32>) -> FragmentOutput {
    v_uv_1 = v_uv;
    gl_FragCoord_1 = gl_FragCoord;
    main_1();
    let _e40 = output_color;
    return FragmentOutput(_e40);
}
