diagnostic(off, derivative_uniformity);
struct _MatrixStorage_float4x4std140_0
{
    @align(16) data_0 : array<vec4<f32>, i32(4)>,
};

struct Frame_std140_0
{
    @align(16) camera_0 : _MatrixStorage_float4x4std140_0,
    @align(16) nearLight_0 : _MatrixStorage_float4x4std140_0,
    @align(16) farLight_0 : _MatrixStorage_float4x4std140_0,
    @align(16) moveLight_0 : _MatrixStorage_float4x4std140_0,
    @align(16) streetLight_0 : _MatrixStorage_float4x4std140_0,
    @align(16) eyeTan_0 : vec4<f32>,
    @align(16) directionAspect_0 : vec4<f32>,
    @align(16) rightTime_0 : vec4<f32>,
    @align(16) upSun_0 : vec4<f32>,
    @align(16) sunlight_0 : vec4<f32>,
    @align(16) size_0 : vec4<f32>,
    @align(16) effects_0 : vec4<f32>,
    @align(16) world_0 : vec4<f32>,
    @align(16) anchor_0 : vec4<f32>,
    @align(16) opening_0 : vec4<f32>,
    @align(16) projection_0 : vec4<f32>,
    @align(16) puppet_0 : vec4<f32>,
    @align(16) doorway_0 : vec4<f32>,
    @align(16) gust_0 : vec4<f32>,
    @align(16) waterHull_0 : vec4<f32>,
    @align(16) waterRing_0 : vec4<f32>,
    @align(16) loft_0 : vec4<f32>,
    @align(16) ripple_0 : vec4<f32>,
    @align(16) pulse_0 : vec4<f32>,
    @align(16) lights_0 : array<vec4<f32>, i32(5)>,
    @align(16) blob_0 : array<vec4<f32>, i32(32)>,
    @align(16) release_0 : vec4<f32>,
    @align(16) studioLight_0 : _MatrixStorage_float4x4std140_0,
    @align(16) studio_0 : vec4<f32>,
    @align(16) plaster_0 : vec4<f32>,
    @align(16) scuff_0 : array<vec4<f32>, i32(6)>,
    @align(16) studioDaylight_0 : f32,
    @align(4) clean_0 : f32,
    @align(16) biteAir_0 : array<vec4<f32>, i32(2)>,
    @align(16) biteLight_0 : vec4<f32>,
    @align(16) catchUV_0 : vec4<f32>,
    @align(16) settling_0 : array<vec4<f32>, i32(4)>,
    @align(16) dustLight_0 : vec4<f32>,
    @align(16) dustBounds_0 : vec4<f32>,
    @align(16) atmosphere_0 : vec4<f32>,
    @align(16) optics_0 : vec4<f32>,
    @align(16) sunDisk_0 : vec4<f32>,
    @align(16) heaters_0 : array<vec4<f32>, i32(4)>,
};

@binding(0) @group(0) var<uniform> f_0 : Frame_std140_0;
@binding(0) @group(1) var valley_0 : texture_2d<f32>;

@binding(3) @group(0) var lin_0 : sampler;

fn ray_0( uv_0 : vec2<f32>) -> vec3<f32>
{
    var v_0 : vec2<f32> = (uv_0 - vec2<f32>(0.5f)) * vec2<f32>(2.0f, -2.0f) * vec2<f32>(f_0.eyeTan_0.w);
    return f_0.directionAspect_0.xyz + f_0.rightTime_0.xyz * vec3<f32>(v_0.x) * vec3<f32>(f_0.directionAspect_0.w) + f_0.upSun_0.xyz * vec3<f32>(v_0.y);
}

fn invTone_0( c_0 : vec3<f32>) -> vec3<f32>
{
    var b_0 : vec3<f32> = vec3<f32>(0.029999999329447746f) - vec3<f32>(0.5899999737739563f) * c_0;
    var a_0 : vec3<f32> = vec3<f32>(2.5099999904632568f) - vec3<f32>(2.4300000667572021f) * c_0;
    return (sqrt(max(vec3<f32>(0.0f), b_0 * b_0 + vec3<f32>(0.56000000238418579f) * a_0 * c_0)) - b_0) / max(vec3<f32>(2.0f) * a_0, vec3<f32>(0.019999999552965164f));
}

fn seededCell_0( cell_0 : vec2<f32>) -> f32
{
    var k_0 : vec3<f32> = fract(cell_0.xyx * vec3<f32>(0.1031000018119812f, 0.10989999771118164f, 0.30230000615119934f));
    var k_1 : vec3<f32> = k_0 + vec3<f32>(dot(k_0, k_0.zyx + vec3<f32>(33.331001281738281f)));
    return fract((k_1.x + k_1.y) * k_1.z);
}

fn moonRay_0() -> vec3<f32>
{
    return normalize(vec3<f32>(-0.37099999189376831f, 1.0f, 0.31200000643730164f));
}

fn festivalSky_0( d_0 : vec3<f32>,  horizon_0 : vec3<f32>,  h_0 : f32,  a_1 : f32,  time_0 : f32) -> vec3<f32>
{
    var rise_0 : f32 = smoothstep(-0.10199999809265137f, 0.68999999761581421f, h_0);
    var starsMask_0 : f32 = smoothstep(0.064999997615814209f, 0.25999999046325684f, h_0);
    var layer_0 : f32 = saturate(0.2460000067949295f + 0.82999998331069946f * dot(horizon_0, vec3<f32>(0.28799998760223389f, 0.57700002193450928f, 0.13500000536441803f)) + 0.070000000298023224f * horizon_0.z);
    var _S1 : vec3<f32> = mix(mix(vec3<f32>(0.048000000417232513f, 0.061999998986721039f, 0.13199999928474426f), vec3<f32>(0.0080000003799796104f, 0.017000000923871994f, 0.052000001072883606f), vec3<f32>(rise_0)), vec3<f32>(0.014000000432133675f, 0.028000000864267349f, 0.057000000029802322f), vec3<f32>((1.0f - smoothstep(-0.28999999165534973f, -0.045000001788139343f, h_0))));
    var sky_0 : vec3<f32> = mix(_S1, _S1 * vec3<f32>(layer_0), vec3<f32>((1.0f - smoothstep(0.14000000059604645f, 0.2800000011920929f, h_0))));
    sky_0[i32(2)] = 0.041000001132488251f + (mix(0.1289999932050705f, 0.043000001460313797f, rise_0) - 0.041000001132488251f) * (smoothstep(-0.2800000011920929f, -0.071000002324581146f, h_0) * (0.65399998426437378f + 0.34599998593330383f * layer_0));
    var point_0 : vec2<f32> = vec2<f32>(a_1 * 97.900001525878906f, h_0 * 102.70999908447266f);
    var cell_1 : vec2<f32> = floor(point_0);
    var chance_0 : f32 = seededCell_0(cell_1);
    var subtle_0 : f32 = length(d_0 - moonRay_0());
    var _S2 : vec3<f32> = mix(sky_0 + vec3<f32>(0.057000000029802322f, 0.017000000923871994f, 0.008999999612569809f) * vec3<f32>(exp(-17.799999237060547f * abs(h_0))) * vec3<f32>((0.43999999761581421f + 0.56000000238418579f * abs(sin(a_1 * 6.7100000381469727f)))) + vec3<f32>((starsMask_0 * ((1.0f - smoothstep(0.0030000000260770321f, 0.1289999932050705f, length(fract(point_0) - (vec2<f32>(seededCell_0(cell_1 + vec2<f32>(17.889999389648438f)), seededCell_0(cell_1 + vec2<f32>(4.1700000762939453f))) * vec2<f32>(0.6600000262260437f) + vec2<f32>(0.17000000178813934f))))) * smoothstep(0.96899998188018799f, 0.99599999189376831f, chance_0)) * (0.71799999475479126f + 0.19699999690055847f * cos(time_0 * 1.3880000114440918f + chance_0 * 1207.0f)))) * vec3<f32>(0.91600000858306885f, 0.91699999570846558f, 1.0f) + vec3<f32>(0.16599999368190765f, 0.17900000512599945f, 0.24300000071525574f) * vec3<f32>(exp(-10.899999618530273f * subtle_0)) + vec3<f32>(0.35400000214576721f, 0.3059999942779541f, 0.2370000034570694f) * vec3<f32>(exp(-32.0f * subtle_0)), vec3<f32>(2.5299999713897705f, 1.3930000066757202f, 0.75599998235702515f), vec3<f32>((1.0f - smoothstep(0.04309999942779541f, 0.046000000089406967f, subtle_0))));
    sky_0 = _S2;
    return _S2;
}

struct Pixel_0
{
    @location(0) hdr_0 : vec4<f32>,
    @location(1) aux_0 : vec4<f32>,
};

struct pixelInput_0
{
    @location(0) uv_1 : vec2<f32>,
};

@fragment
fn sky( _S3 : pixelInput_0, @builtin(position) p_0 : vec4<f32>) -> Pixel_0
{
    var d_1 : vec3<f32> = normalize(ray_0(_S3.uv_1));
    var _S4 : f32 = d_1.y;
    var a_2 : f32 = atan2(d_1.x, _S4);
    var _S5 : f32 = d_1.z;
    var h_1 : f32 = asin(_S5);
    var _S6 : f32 = 0.51200002431869507f - h_1 * 1.3769999742507935f;
    var t_0 : vec2<f32> = vec2<f32>(0.5f + sin(a_2 + 0.043999999761581421f) * 0.47400000691413879f, _S6);
    t_0[i32(1)] = min(0.61400002241134644f, _S6);
    t_0[i32(1)] = mix(t_0.y, min(t_0.y, 0.55400002002716064f), smoothstep(0.10000000149011612f, 0.74000000953674316f, abs(_S4)));
    var fromBay_0 : f32 = smoothstep(108.0f, 422.0f, f_0.anchor_0.y);
    var c_1 : vec3<f32> = mix(mix(mix(mix(mix(vec3<f32>(0.74000000953674316f, 0.82999998331069946f, 0.9100000262260437f), vec3<f32>(0.18999999761581421f, 0.52999997138977051f, 0.87000000476837158f), vec3<f32>(smoothstep(0.054999999701976776f, 0.95999997854232788f, h_1))), mix((textureSampleLevel((valley_0), (lin_0), (t_0), (0.0f))).xyz, mix(vec3<f32>(0.65600001811981201f, 0.78799998760223389f, 0.85100001096725464f), vec3<f32>(0.73299998044967651f, 0.68400001525878906f, 0.66200000047683716f), vec3<f32>(f_0.effects_0.w)), vec3<f32>((1.0f - smoothstep(-0.064000003039836884f, -0.0080000003799796104f, h_1)))), vec3<f32>((smoothstep(0.0f, 0.11999999731779099f, min(t_0.x, 1.0f - t_0.x)) * smoothstep(-0.25f, 0.079999998211860657f, t_0.y)))), (textureSampleLevel((valley_0), (lin_0), (clamp(vec2<f32>(0.5f + 0.37000000476837158f * sin(a_2 * 1.2599999904632568f), 0.42899999022483826f - h_1 * 1.0420000553131104f), vec2<f32>(0.086000002920627594f, 0.012000000104308128f), vec2<f32>(0.91299998760223389f, 0.52999997138977051f))), (0.0f))).xyz, vec3<f32>(((1.0f - smoothstep(0.0f, 0.061000000685453415f, min(t_0.x, 1.0f - t_0.x))) * smoothstep(0.035999998450279236f, 0.18299999833106995f, h_1) * (1.0f - smoothstep(0.41999998688697815f, 0.68000000715255737f, h_1)) * 0.82999998331069946f))), vec3<f32>(0.63999998569488525f, 0.78799998760223389f, 0.88899999856948853f), vec3<f32>((0.41999998688697815f * (1.0f - smoothstep(-0.19099999964237213f, 0.090999998152256012f, h_1))))), vec3<f32>(0.54000002145767212f, 0.72000002861022949f, 0.77999997138977051f), vec3<f32>(smoothstep(0.11100000143051147f, 0.34999999403953552f, - h_1)));
    var day_0 : f32 = f_0.effects_0.w;
    var q_0 : f32 = smoothstep(-0.18999999761581421f, 0.73000001907348633f, h_1);
    var gold_0 : f32 = pow(saturate(dot(d_1, normalize(vec3<f32>(0.15999999642372131f, 1.0f, 0.23399999737739563f)))), 19.0f);
    var _S7 : f32 = day_0 * gold_0;
    var _S8 : f32 = abs(h_1);
    var c_2 : vec3<f32> = mix(mix(mix(mix(c_1, c_1 * vec3<f32>(0.99400001764297485f, 0.98900002241134644f, 1.031999945640564f) + vec3<f32>(0.11299999803304672f, 0.052000001072883606f, 0.017000000923871994f), vec3<f32>((day_0 * 0.46000000834465027f))), mix(vec3<f32>(1.0f, 0.73000001907348633f, 0.48899999260902405f), vec3<f32>(0.40999999642372131f, 0.5910000205039978f, 0.81999999284744263f), vec3<f32>(q_0)), vec3<f32>((day_0 * (0.56000000238418579f - 0.18000000715255737f * q_0)))) + vec3<f32>(_S7) * vec3<f32>(0.31400001049041748f, 0.24199999868869781f, 0.15399999916553497f), mix(vec3<f32>(0.5339999794960022f, 0.72500002384185791f, 0.78899997472763062f), vec3<f32>(0.64899998903274536f, 0.71399998664855957f, 0.72899997234344482f), vec3<f32>(day_0)), vec3<f32>((fromBay_0 * (1.0f - smoothstep(-0.1289999932050705f, -0.027000000700354576f, h_1))))), vec3<f32>(0.85399997234344482f, 0.74900001287460327f, 0.65100002288818359f), vec3<f32>((day_0 * exp(-42.0f * _S8) * 0.62999999523162842f)));
    var solar_0 : f32 = pow(saturate(dot(d_1, f_0.sunlight_0.xyz)), 15.0f);
    var c_3 : vec3<f32> = mix(c_2, c_2 * vec3<f32>(0.75f, 0.6600000262260437f, 0.68000000715255737f), vec3<f32>((f_0.world_0.z * 0.56999999284744263f))) + vec3<f32>(1.0f, 0.8399999737739563f, 0.56999999284744263f) * vec3<f32>(0.31999999284744263f) * vec3<f32>(solar_0);
    var _S9 : bool;
    if((day_0 > 0.0f))
    {
        _S9 = ((f_0.sunlight_0.w) < 1.0f);
    }
    else
    {
        _S9 = false;
    }
    var baySky_0 : vec3<f32>;
    if(_S9)
    {
        var halo_0 : f32 = gold_0 + (1.0f - gold_0) * solar_0;
        var _S10 : vec3<f32> = max(c_3 - vec3<f32>(0.81999999284744263f, 0.75999999046325684f, 0.75999999046325684f), vec3<f32>(0.0f));
        var _S11 : vec3<f32> = min(_S10, vec3<f32>(0.15999999642372131f));
        var _S12 : vec3<f32> = vec3<f32>(1.0f);
        baySky_0 = (c_3 - vec3<f32>((day_0 * (3.0f - day_0 * (3.0f - day_0)) * (1.0f - f_0.world_0.z) * halo_0)) * vec3<f32>(0.75999999046325684f, 0.75999999046325684f, 0.8399999737739563f) * (_S10 - _S11 * (_S12 - vec3<f32>(3.125f) * _S11))) * (_S12 + vec3<f32>((fromBay_0 * (1.0f - halo_0) * smoothstep(0.048000000417232513f, 0.42100000381469727f, h_1))) * vec3<f32>(-0.25f, -0.078000001609325409f, 0.046999998390674591f));
    }
    else
    {
        baySky_0 = c_3;
    }
    var radiance_0 : vec3<f32> = invTone_0(min(baySky_0 * baySky_0 * vec3<f32>(0.94999998807907104f), vec3<f32>(0.99400001764297485f)));
    var radiance_1 : vec3<f32>;
    if(((f_0.sunlight_0.w) > 0.0010000000474974513f))
    {
        var w_0 : f32 = saturate(f_0.sunlight_0.w);
        var _S13 : f32 = 1.0f - w_0;
        var _S14 : f32 = w_0 * _S13;
        radiance_1 = mix(radiance_0, festivalSky_0(d_1, c_3, h_1, a_2, f_0.rightTime_0.w), vec3<f32>((w_0 * (2.0f - w_0)))) + vec3<f32>(_S14) * vec3<f32>(0.82999998331069946f, 0.27599999308586121f, 0.067000001668930054f) * vec3<f32>(exp(-8.6099996566772461f * _S8)) + vec3<f32>((_S7 * _S14)) * vec3<f32>(0.82999998331069946f, 0.24899999797344208f, 0.041999999433755875f) + vec3<f32>((4.0f * w_0 * _S13 * (smoothstep(-0.092000000178813934f, 0.017000000923871994f, h_1) * (1.0f - smoothstep(0.079999998211860657f, 0.29300001263618469f, h_1))) * (0.46000000834465027f + 0.54000002145767212f * fromBay_0))) * mix(vec3<f32>(0.19300000369548798f, 0.061000000685453415f, 0.020999999716877937f), vec3<f32>(0.057000000029802322f, 0.046000000089406967f, 0.12700000405311584f), vec3<f32>(smoothstep(0.014000000432133675f, 0.18000000715255737f, h_1)));
    }
    else
    {
        radiance_1 = radiance_0;
    }
    if(((f_0.atmosphere_0.x) > 0.5f))
    {
        radiance_1 = mix(radiance_1 * vec3<f32>((1.0f - 0.20999999344348907f * f_0.atmosphere_0.y)), mix(vec3<f32>(0.052000001072883606f, 0.20399999618530273f, 0.23800000548362732f), vec3<f32>(0.34400001168251038f, 0.9309999942779541f, 0.88200002908706665f), vec3<f32>(smoothstep(-0.20999999344348907f, 0.95999997854232788f, _S5))), vec3<f32>(f_0.atmosphere_0.z));
    }
    var o_0 : Pixel_0;
    o_0.hdr_0 = vec4<f32>(radiance_1, 0.0014306152006611228f);
    o_0.aux_0 = vec4<f32>(0.0f, 0.0f, 0.0f, 699.0f);
    return o_0;
}

