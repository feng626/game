diagnostic(off, derivative_uniformity);
@binding(0) @group(1) var source_0 : texture_2d<f32>;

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
@binding(3) @group(0) var lin_0 : sampler;

fn texSize_0( t_0 : texture_2d<f32>) -> vec2<u32>
{
    var w_0 : u32;
    var h_0 : u32;
    {var dim = textureDimensions((t_0));((w_0)) = dim.x;((h_0)) = dim.y;};
    return vec2<u32>(w_0, h_0);
}

fn luminous_0( rgb_0 : vec3<f32>,  threshold_0 : f32) -> vec3<f32>
{
    var _S1 : f32 = max(rgb_0.x, max(rgb_0.y, rgb_0.z));
    var shoulder_0 : f32 = threshold_0 * 0.47699999809265137f;
    var _S2 : f32 = _S1 - threshold_0;
    var x_0 : f32 = clamp(_S2 + shoulder_0, 0.0f, 2.0f * shoulder_0);
    return rgb_0 * vec3<f32>((min(max(_S2, 0.25f * x_0 * x_0 / shoulder_0), 5.8000001907348633f) / max(0.0010000000474974513f, _S1)));
}

struct pixelOutput_0
{
    @location(0) output_0 : vec4<f32>,
};

struct pixelInput_0
{
    @location(0) uv_0 : vec2<f32>,
};

@fragment
fn spreadLight( _S3 : pixelInput_0, @builtin(position) p_0 : vec4<f32>) -> pixelOutput_0
{
    var _S4 : vec2<u32> = texSize_0(source_0);
    var _S5 : u32 = _S4.x;
    var _S6 : vec2<f32> = vec2<f32>(1.0f) / vec2<f32>(f32(_S5), f32(_S4.y));
    var j_0 : i32;
    var i_0 : i32;
    var sum_0 : vec3<f32>;
    if(_S5 == u32(f_0.size_0.x))
    {
        var _S7 : f32 = mix(1.1970000267028809f, 0.42399999499320984f, f_0.sunlight_0.w);
        var _S8 : vec3<f32> = vec3<f32>(vec3<i32>(i32(0)));
        j_0 = i32(-1);
        sum_0 = _S8;
        loop
        {
            if((j_0 <= i32(1)))
            {
            }
            else
            {
                break;
            }
            i_0 = i32(-1);
            loop
            {
                if((i_0 <= i32(1)))
                {
                }
                else
                {
                    break;
                }
                var sum_1 : vec3<f32> = sum_0 + luminous_0((textureSampleLevel((source_0), (lin_0), (_S3.uv_0 + _S6 * vec2<f32>(f32(i_0), f32(j_0))), (0.0f))).xyz, _S7);
                i_0 = i_0 + i32(2);
                sum_0 = sum_1;
            }
            j_0 = j_0 + i32(2);
        }
        var _S9 : pixelOutput_0 = pixelOutput_0( vec4<f32>(sum_0 * vec3<f32>(0.25f), 0.0f) );
        return _S9;
    }
    var _S10 : vec3<f32> = (textureSampleLevel((source_0), (lin_0), (_S3.uv_0), (0.0f))).xyz * vec3<f32>(4.0f);
    j_0 = i32(-1);
    sum_0 = _S10;
    loop
    {
        if((j_0 <= i32(1)))
        {
        }
        else
        {
            break;
        }
        i_0 = i32(-1);
        loop
        {
            if((i_0 <= i32(1)))
            {
            }
            else
            {
                break;
            }
            var sum_2 : vec3<f32> = sum_0 + (textureSampleLevel((source_0), (lin_0), (_S3.uv_0 + _S6 * vec2<f32>(f32(i_0), f32(j_0))), (0.0f))).xyz * vec3<f32>(2.0f);
            i_0 = i_0 + i32(2);
            sum_0 = sum_2;
        }
        j_0 = j_0 + i32(2);
    }
    j_0 = i32(-1);
    loop
    {
        if((j_0 <= i32(1)))
        {
        }
        else
        {
            break;
        }
        var _S11 : f32 = f32(i32(2) * j_0);
        var sum_3 : vec3<f32> = sum_0 + (textureSampleLevel((source_0), (lin_0), (_S3.uv_0 + _S6 * vec2<f32>(_S11, 0.0f)), (0.0f))).xyz + (textureSampleLevel((source_0), (lin_0), (_S3.uv_0 + _S6 * vec2<f32>(0.0f, _S11)), (0.0f))).xyz;
        j_0 = j_0 + i32(2);
        sum_0 = sum_3;
    }
    var _S12 : pixelOutput_0 = pixelOutput_0( vec4<f32>(sum_0 * vec3<f32>(0.0625f), 0.0f) );
    return _S12;
}

