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
fn distantPane_0( params_0 : u32) -> bool
{
    return params_0 == u32(3540033036);
}

fn sashPane_0( params_1 : u32) -> bool
{
    return params_1 == u32(4287179536);
}

fn linedPane_0( params_2 : u32) -> bool
{
    return ((params_2 & (u32(16777215)))) == u32(1207574);
}

fn printField_0( uv_0 : vec2<f32>) -> vec3<f32>
{
    var number_0 : f32 = floor(uv_0.x * 0.5f + 9.9999997473787516e-05f);
    return vec3<f32>(saturate(uv_0 - vec2<f32>(number_0 * 2.0f, 0.0f)), number_0);
}

fn revealWeight_0( q_0 : vec2<f32>,  span_0 : f32) -> f32
{
    var _S1 : vec2<f32> = vec2<f32>(0.5f);
    var d_0 : vec2<f32> = _S1 - abs(q_0 - _S1);
    return smoothstep(-0.0060000000521540642f, 0.059000000357627869f + min(0.043999999761581421f, span_0 * 0.31000000238418579f), min(d_0.x, d_0.y));
}

fn eveningRoom_0( uv_1 : vec2<f32>,  footprint_0 : f32) -> vec3<f32>
{
    var field_0 : vec3<f32> = printField_0(uv_1);
    var p_0 : vec2<f32> = field_0.xy;
    var seed_0 : f32 = fract(0.6180340051651001f * field_0.z + 0.21299999952316284f);
    var q_1 : vec2<f32> = p_0 - vec2<f32>(0.2630000114440918f + 0.48399999737739563f * seed_0, 0.65799999237060547f);
    var _S2 : f32 = p_0.x;
    var _S3 : f32 = p_0.y;
    var edge_0 : f32 = 0.037000000476837158f + 0.29499998688697815f * seed_0 + 0.027000000700354576f * cos(6.2829999923706055f * _S3);
    return mix(vec3<f32>(0.008999999612569809f, 0.012000000104308128f, 0.023000000044703484f), mix(mix(vec3<f32>(0.64800000190734863f, 0.22100000083446503f, 0.057999998331069946f), vec3<f32>(1.1339999437332153f, 0.64200001955032349f, 0.2370000034570694f), vec3<f32>(smoothstep(0.39100000262260437f, 0.76899999380111694f, seed_0))), vec3<f32>(0.22599999606609344f, 0.41699999570846558f, 0.67799997329711914f), vec3<f32>(smoothstep(0.75400000810623169f, 0.83799999952316284f, seed_0))), vec3<f32>((smoothstep(0.24500000476837158f, 0.45399999618530273f, seed_0) * (1.0f - smoothstep(0.85199999809265137f, 0.91500002145767212f, seed_0))))) * vec3<f32>(((0.12700000405311584f + 0.87300002574920654f * revealWeight_0(p_0, footprint_0)) * (0.36500000953674316f + 0.63499999046325684f * saturate(1.0f - dot(q_1, q_1) * 2.4700000286102295f)) * (1.0f - (1.0f - smoothstep(0.052000001072883606f, 0.32699999213218689f, footprint_0)) * (0.36000001430511475f * (1.0f - smoothstep(edge_0 - 0.024000000208616257f, edge_0 + 0.024000000208616257f + footprint_0, mix(_S2, 1.0f - _S2, step(0.49200001358985901f, seed_0)))) + 0.52399998903274536f * (1.0f - smoothstep(0.017000000923871994f, 0.035999998450279236f + 0.43000000715255737f * footprint_0, min(abs(_S3 - 0.73100000619888306f), abs(_S2 - 0.5f))))))));
}

struct pixelOutput_0
{
    @location(0) output_0 : vec4<f32>,
};

struct pixelInput_0
{
    @location(0) wp_0 : vec3<f32>,
    @location(1) normal_0 : vec3<f32>,
    @location(2) uv_2 : vec2<f32>,
    @location(3) color_0 : vec4<f32>,
    @location(4) local_0 : vec4<f32>,
    @interpolate(flat) @location(5) params_3 : u32,
    @interpolate(flat) @location(6) cut_0 : f32,
    @interpolate(flat) @location(7) mark_0 : vec4<f32>,
};

@fragment
fn reflected( _S4 : pixelInput_0, @builtin(position) p_1 : vec4<f32>) -> pixelOutput_0
{
    var _S5 : f32 = _S4.wp_0.z;
    if((_S5 < -16.879999160766602f))
    {
        discard;
    }
    var kind_0 : u32 = ((_S4.params_3) & (u32(255)));
    var _S6 : vec3<f32> = vec3<f32>(1.0f);
    var color_1 : vec3<f32> = pow(clamp(_S4.color_0.xyz, vec3<f32>(0.0099999997764825821f), _S6), vec3<f32>(2.2100000381469727f)) * vec3<f32>((0.44999998807907104f + saturate(dot(normalize(_S4.normal_0), f_0.sunlight_0.xyz)) * 1.8400000333786011f));
    var _S7 : bool = kind_0 == u32(16);
    var color_2 : vec3<f32>;
    if(_S7)
    {
        color_2 = mix(color_1, vec3<f32>(0.1289999932050705f, 0.18999999761581421f, 0.25f), vec3<f32>(0.55000001192092896f));
    }
    else
    {
        color_2 = color_1;
    }
    var _S8 : bool = kind_0 == u32(18);
    if(_S8)
    {
        color_2 = color_2 * vec3<f32>(2.4100000858306885f);
    }
    var fog_0 : f32 = 1.0f - exp(- length(_S4.wp_0 - f_0.eyeTan_0.xyz) * 0.0026100000832229853f * (1.0f - 0.62999999523162842f * f_0.effects_0.w));
    var night_0 : f32 = f_0.sunlight_0.w;
    if((night_0 > 0.0f))
    {
        var nocturne_0 : vec3<f32> = color_2 * vec3<f32>(0.054999999701976776f, 0.082000002264976501f, 0.21299999952316284f);
        var _S9 : bool;
        if(distantPane_0(_S4.params_3))
        {
            _S9 = true;
        }
        else
        {
            _S9 = sashPane_0(_S4.params_3);
        }
        if(_S9)
        {
            _S9 = true;
        }
        else
        {
            _S9 = linedPane_0(_S4.params_3);
        }
        var nocturne_1 : vec3<f32>;
        if(_S9)
        {
            nocturne_1 = nocturne_0 + eveningRoom_0(_S4.uv_2, 0.18000000715255737f) * vec3<f32>(1.1299999952316284f);
        }
        else
        {
            if(_S7)
            {
                _S9 = (_S5 > -14.0f);
            }
            else
            {
                _S9 = false;
            }
            if(_S9)
            {
                nocturne_1 = nocturne_0 + vec3<f32>(0.43999999761581421f, 0.21799999475479126f, 0.05299999937415123f);
            }
            else
            {
                nocturne_1 = nocturne_0;
            }
        }
        if(_S8)
        {
            _S9 = true;
        }
        else
        {
            _S9 = kind_0 == u32(28);
        }
        if(_S9)
        {
            _S9 = true;
        }
        else
        {
            _S9 = kind_0 == u32(24);
        }
        if(_S9)
        {
            nocturne_1 = nocturne_1 + min(color_2 * vec3<f32>(2.1700000762939453f), _S6);
        }
        if((_S4.params_3) == u32(3976240662))
        {
            nocturne_1 = nocturne_1 + vec3<f32>(0.84899997711181641f, 0.414000004529953f, 0.1379999965429306f);
        }
        if((_S4.params_3) == u32(4278233877))
        {
            nocturne_1 = nocturne_1 + vec3<f32>(1.2799999713897705f, 0.69700002670288086f, 0.19599999487400055f);
        }
        if((_S4.params_3) == u32(4278234133))
        {
            nocturne_1 = nocturne_1 + vec3<f32>(0.53600001335144043f, 0.164000004529953f, 0.046000000089406967f);
        }
        color_2 = mix(color_2, nocturne_1, vec3<f32>(night_0));
    }
    var _S10 : pixelOutput_0 = pixelOutput_0( vec4<f32>(mix(color_2, mix(vec3<f32>(0.46000000834465027f, 0.62999999523162842f, 0.81000000238418579f), vec3<f32>(0.014999999664723873f, 0.037000000476837158f, 0.097000002861022949f), vec3<f32>(night_0)), vec3<f32>(fog_0)), 1.0f) );
    return _S10;
}

