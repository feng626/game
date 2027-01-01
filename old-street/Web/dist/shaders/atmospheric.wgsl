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
@binding(1) @group(1) var gbuffer_0 : texture_2d<f32>;

@binding(4) @group(0) var pointS_0 : sampler;

@binding(2) @group(1) var closeMap_0 : texture_depth_2d;

@binding(5) @group(0) var shadowS_0 : sampler_comparison;

@binding(4) @group(1) var studioDepth_0 : texture_depth_2d;

fn ray_0( uv_0 : vec2<f32>) -> vec3<f32>
{
    var v_0 : vec2<f32> = (uv_0 - vec2<f32>(0.5f)) * vec2<f32>(2.0f, -2.0f) * vec2<f32>(f_0.eyeTan_0.w);
    return f_0.directionAspect_0.xyz + f_0.rightTime_0.xyz * vec3<f32>(v_0.x) * vec3<f32>(f_0.directionAspect_0.w) + f_0.upSun_0.xyz * vec3<f32>(v_0.y);
}

fn townNoise_0( p_0 : vec2<f32>) -> f32
{
    var p3_0 : vec3<f32> = fract(p_0.xyx * vec3<f32>(0.1031000018119812f));
    var p3_1 : vec3<f32> = p3_0 + vec3<f32>(dot(p3_0, p3_0.yzx + vec3<f32>(33.330001831054688f)));
    return fract((p3_1.x + p3_1.y) * p3_1.z);
}

fn sodaRoomVisible_0() -> bool
{
    if(((f_0.biteLight_0.z) <= 1.0f))
    {
        return false;
    }
    var _S1 : bool;
    if(((f_0.biteLight_0.w) <= 0.0f))
    {
        if(((f_0.anchor_0.y) > 5.0f))
        {
            _S1 = true;
        }
        else
        {
            _S1 = ((f_0.world_0.x) > 4.7100000381469727f);
        }
    }
    else
    {
        _S1 = false;
    }
    if(_S1)
    {
        return false;
    }
    var offset_0 : vec3<f32> = f_0.anchor_0.xyz - vec3<f32>(3.7699999809265137f, -1.809999942779541f, 0.34099999070167542f * f_0.anchor_0.w);
    return ((dot(offset_0, offset_0)) <= 1764.0f);
}

fn shadowUv_0( mat_0 : mat4x4<f32>,  p_1 : vec3<f32>) -> vec3<f32>
{
    return (((mat_0) * (vec4<f32>(p_1, 1.0f)))).xyz * vec3<f32>(0.5f, -0.5f, 1.0f) + vec3<f32>(0.5f, 0.5f, 0.0f);
}

fn boundary_0( q_0 : vec3<f32>) -> f32
{
    var _S2 : f32 = q_0.x;
    var _S3 : f32 = q_0.y;
    return min(min(_S2, 1.0f - _S2), min(_S3, 1.0f - _S3));
}

fn shopDay_0( q_1 : vec2<f32>,  slope_0 : vec2<f32>,  feather_0 : f32,  door_0 : vec4<f32>) -> f32
{
    var _S4 : f32 = q_1.y;
    var lintel_0 : f32 = 1.0f - smoothstep(2.7300000190734863f - feather_0, 2.8599998950958252f + feather_0, _S4);
    var angle_0 : vec2<f32> = mix(vec2<f32>(0.29399999976158142f, 0.23899999260902405f), vec2<f32>(1.4830000400543213f, 1.5750000476837158f), vec2<f32>(door_0.x));
    var _S5 : vec2<f32> = vec2<f32>(0.50800001621246338f);
    var opening_1 : vec2<f32> = vec2<f32>(0.98500001430511475f) - _S5 * cos(angle_0);
    var _S6 : f32 = q_1.x;
    var atTip_0 : vec2<f32> = vec2<f32>(_S6) + vec2<f32>(slope_0.x) * (vec2<f32>(0.050999999046325684f) + _S5 * sin(angle_0));
    var _S7 : f32 = abs(_S6);
    var gap_0 : f32 = 1.0f - smoothstep(- feather_0, feather_0, max(_S7 - 0.98500001430511475f, max(- atTip_0.x - opening_1.x, atTip_0.y - opening_1.y)));
    var board_0 : vec2<f32> = q_1 + vec2<f32>(0.24199999868869781f) * slope_0;
    var _S8 : f32 = abs(board_0.x);
    var lip_0 : f32 = 0.27300000190734863f - 0.052000001072883606f * _S8 + 0.63999998569488525f * smoothstep(0.086999997496604919f, 0.33100000023841858f, _S8);
    var poster_0 : f32 = mix(smoothstep(lip_0 - feather_0, lip_0 + feather_0, board_0.y), 1.0f, door_0.y);
    var _S9 : f32 = door_0.w;
    var inset_0 : f32;
    if((_S9 > 0.0f))
    {
        var screen_0 : vec2<f32> = (q_1 - vec2<f32>(door_0.z, 0.25299999117851257f)) / (vec2<f32>(0.12700000405311584f, 0.096000000834465027f) + vec2<f32>((0.2370000034570694f * _S9)) + vec2<f32>(feather_0));
        inset_0 = _S9 * (1.0f - smoothstep(0.47999998927116394f, 1.1299999952316284f, dot(screen_0, screen_0)));
    }
    else
    {
        inset_0 = 0.0f;
    }
    return saturate(lintel_0 * max(gap_0 * poster_0, max(smoothstep(1.0390000343322754f - feather_0, 1.0789999961853027f + feather_0, _S4) * (1.0f - smoothstep(2.4820001125335693f - feather_0, 2.6110000610351562f + feather_0, _S7)) * 0.56999999284744263f, inset_0)));
}

fn shopDay_1( p_2 : vec3<f32>,  door_1 : vec4<f32>) -> f32
{
    var _S10 : f32 = max(0.0f, - p_2.y);
    const slope_1 : vec2<f32> = vec2<f32>(0.15960000455379486f, 0.43799999356269836f);
    return shopDay_0(p_2.xz + vec2<f32>(_S10) * slope_1, slope_1, 0.045000001788139343f + 0.11900000274181366f * _S10, door_1);
}

fn coveredBay_0( number_0 : i32) -> bool
{
    var _S11 : bool;
    if((number_0 >= i32(0)))
    {
        _S11 = (number_0 <= i32(2));
    }
    else
    {
        _S11 = false;
    }
    if(_S11)
    {
        _S11 = true;
    }
    else
    {
        _S11 = number_0 == i32(4);
    }
    if(_S11)
    {
        _S11 = true;
    }
    else
    {
        _S11 = number_0 == i32(6);
    }
    if(_S11)
    {
        _S11 = true;
    }
    else
    {
        _S11 = number_0 == i32(8);
    }
    return _S11;
}

fn airborneDust_0( eye_0 : vec3<f32>,  look_0 : vec3<f32>,  depth_0 : f32,  center_0 : vec3<f32>,  extent_0 : vec3<f32>) -> f32
{
    var start_0 : vec3<f32> = (eye_0 - center_0) / extent_0;
    var d_0 : vec3<f32> = look_0 / extent_0;
    var speed_0 : f32 = length(d_0);
    var axis_0 : vec3<f32> = d_0 / vec3<f32>(max(speed_0, 9.9999997473787516e-05f));
    var k_0 : f32 = - dot(start_0, axis_0);
    var a_0 : vec3<f32> = start_0 + vec3<f32>(k_0) * axis_0;
    var h2_0 : f32 = 1.0f - dot(a_0, a_0);
    if((h2_0 <= 9.9999997473787516e-05f))
    {
        return 0.0f;
    }
    var r_0 : f32 = sqrt(h2_0);
    var _S12 : vec2<f32> = vec2<f32>(r_0);
    var l_0 : vec2<f32> = clamp(vec2<f32>(- k_0, depth_0 * speed_0 - k_0), vec2<f32>(- r_0), _S12) / _S12;
    var u_0 : vec2<f32> = l_0 * l_0;
    var integral_0 : vec2<f32> = l_0 * (vec2<f32>(1.0f) + u_0 * (vec2<f32>(-0.66666668653488159f) + u_0 * vec2<f32>(0.20000000298023224f)));
    return max(0.0f, (integral_0.y - integral_0.x) * r_0 * h2_0 * h2_0);
}

fn cinemaGate_0( p_3 : vec3<f32>) -> vec3<f32>
{
    var offset_1 : vec3<f32> = p_3 - f_0.anchor_0.xyz;
    var _S13 : vec2<f32> = offset_1.xy;
    var along_0 : f32 = dot(_S13, f_0.projection_0.xy);
    var spot_0 : vec2<f32> = vec2<f32>(dot(_S13, vec2<f32>(f_0.projection_0.y, - f_0.projection_0.x)), (offset_1.z - 0.17299999296665192f * f_0.world_0.x) / 0.62999999523162842f) / vec2<f32>(max(0.024000000208616257f, 0.18600000441074371f * f_0.world_0.x + 0.44600000977516174f * max(0.0f, along_0)));
    var box_0 : vec2<f32> = abs(spot_0) - vec2<f32>(0.81400001049041748f);
    return vec3<f32>(spot_0, f_0.projection_0.z * (smoothstep(0.34099999070167542f, 0.59600001573562622f, along_0 / f_0.world_0.x) * (1.0f - smoothstep(0.86699998378753662f, 1.0f, along_0 / min(119.0f, f_0.world_0.x * 6.179999828338623f)))) * (1.0f - smoothstep(0.10499999672174454f, 0.24300000071525574f, length(max(box_0, vec2<f32>(0.0f))) + min(max(box_0.x, box_0.y), 0.0f))));
}

fn cinemaBeam_0( p_4 : vec3<f32>) -> f32
{
    return cinemaGate_0(p_4).z;
}

struct pixelOutput_0
{
    @location(0) output_0 : vec4<f32>,
};

struct pixelInput_0
{
    @location(0) uv_1 : vec2<f32>,
};

@fragment
fn atmospheric( _S14 : pixelInput_0, @builtin(position) p_5 : vec4<f32>) -> pixelOutput_0
{
    var texel_0 : vec2<f32> = f_0.size_0.zw;
    var look_1 : vec3<f32> = ray_0(_S14.uv_1);
    var _S15 : vec2<f32> = vec2<f32>(0.5f);
    var site_0 : vec2<f32> = (floor(_S14.uv_1 * f_0.size_0.xy) + _S15) * texel_0;
    var samp_0 : vec4<f32> = (textureSampleLevel((gbuffer_0), (pointS_0), (site_0), (0.0f)));
    var N_0 : vec3<f32> = samp_0.xyz;
    var z_0 : f32 = samp_0.w;
    var _S16 : vec2<f32> = p_5.xy;
    var _S17 : f32 = townNoise_0(floor(_S16));
    var _S18 : bool;
    if((z_0 < (max(28.0f, f_0.world_0.x * 5.5999999046325684f))))
    {
        _S18 = ((dot(N_0, N_0)) > 0.30000001192092896f);
    }
    else
    {
        _S18 = false;
    }
    var j_0 : i32;
    var i_0 : i32;
    var occlusion_0 : f32;
    var endDepth_0 : f32;
    if(_S18)
    {
        var a_1 : f32 = 6.2831854820251465f * fract(52.981998443603516f * fract(dot(_S16, vec2<f32>(0.067110560834407806f, 0.0058371499180793762f))));
        var _S19 : vec2<f32> = vec2<f32>(cos(a_1), sin(a_1));
        var radius_0 : f32 = clamp(z_0 * 0.14800000190734863f, 0.041000001132488251f, 0.51999998092651367f * max(1.0f, f_0.world_0.x * 0.36000001430511475f));
        var _S20 : vec2<f32> = vec2<f32>((radius_0 / (2.0f * f_0.eyeTan_0.w * max(0.059999998658895493f, z_0)))) * (vec2<f32>(1.0f) / vec2<f32>(f_0.directionAspect_0.w, 1.0f));
        var _S21 : vec3<f32> = ray_0(site_0) * vec3<f32>(z_0);
        var _S22 : f32 = max(0.00028000000747852027f, z_0 * (0.00042999998549930751f + f_0.size_0.w * 0.31400001049041748f));
        if(((f_0.optics_0.w) > 1.5f))
        {
            j_0 = i32(21);
        }
        else
        {
            j_0 = i32(14);
        }
        var stride_0 : f32 = 1.0f / f32(j_0);
        var dir_0 : vec2<f32> = _S19;
        i_0 = i32(0);
        occlusion_0 = 0.0f;
        endDepth_0 = 0.0f;
        loop
        {
            if((i_0 < j_0))
            {
            }
            else
            {
                break;
            }
            var d_1 : f32 = (f32(i_0) + 0.54000002145767212f) * stride_0;
            var uv_2 : vec2<f32> = (floor((site_0 + dir_0 * vec2<f32>((d_1 * d_1 * 0.96299999952316284f + 0.032999999821186066f)) * _S20) * f_0.size_0.xy) + _S15) * texel_0;
            var s_0 : vec4<f32> = (textureSampleLevel((gbuffer_0), (pointS_0), (uv_2), (0.0f)));
            var D_0 : vec3<f32> = ray_0(uv_2) * vec3<f32>(s_0.w) - _S21;
            var len2_0 : f32 = dot(D_0, D_0) + _S22 * _S22;
            var inv_0 : f32 = inverseSqrt(len2_0);
            var range_0 : f32 = saturate(1.0f - len2_0 * inv_0 / radius_0);
            var hit_0 : f32 = max(0.0f, (dot(D_0, N_0) - _S22 * 0.8399999737739563f) * inv_0 - 0.032999999821186066f) * range_0;
            var fine_0 : f32 = occlusion_0 + hit_0 * range_0 * saturate(0.93999999761581421f - dot(s_0.xyz, N_0) * 0.81999999284744263f);
            var wide_0 : f32 = endDepth_0 + hit_0;
            var _S23 : f32 = dir_0.x;
            var _S24 : f32 = dir_0.y;
            var _S25 : vec2<f32> = vec2<f32>(-0.73736900091171265f * _S23 - 0.67549002170562744f * _S24, 0.67549002170562744f * _S23 - 0.73736900091171265f * _S24);
            var _S26 : i32 = i_0 + i32(1);
            dir_0 = _S25;
            i_0 = _S26;
            occlusion_0 = fine_0;
            endDepth_0 = wide_0;
        }
        var energy_0 : f32 = stride_0 * (1.7699999809265137f * endDepth_0 + 1.9800000190734863f * occlusion_0);
        occlusion_0 = min(0.74599999189376831f, energy_0 / (1.0f + 0.43500000238418579f * energy_0));
    }
    else
    {
        occlusion_0 = 0.0f;
    }
    if(((f_0.eyeTan_0.y) < 0.25f))
    {
        _S18 = ((f_0.eyeTan_0.y) > -5.7600002288818359f);
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        _S18 = ((abs(f_0.eyeTan_0.x)) < 2.9500000476837158f);
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        _S18 = ((look_1.y) > -0.15000000596046448f);
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        _S18 = ((f_0.world_0.y) > 0.5f);
    }
    else
    {
        _S18 = false;
    }
    var light_0 : f32;
    var scatter_0 : f32;
    if(_S18)
    {
        var _S27 : f32 = look_1.y;
        var _S28 : f32 = min(z_0, min(6.0f, (0.2800000011920929f - f_0.eyeTan_0.y) / max(0.0010000000474974513f, _S27)));
        var origin_0 : vec3<f32> = f_0.eyeTan_0.xyz;
        var origin_1 : vec3<f32>;
        if(sodaRoomVisible_0())
        {
            var run_0 : f32 = look_1.x * _S28;
            var _S29 : f32 = origin_0.x;
            var west_0 : f32 = saturate(0.5f + (2.684999942779541f - _S29 - 0.5f * run_0) / max(0.11500000208616257f, abs(run_0)));
            var _S30 : f32 = 1.0f - smoothstep(2.684999942779541f, 2.9500000476837158f, _S29);
            if((run_0 < 0.0f))
            {
                origin_1 = origin_0 + look_1 * vec3<f32>((_S28 * (1.0f - west_0)));
            }
            else
            {
                origin_1 = origin_0;
            }
            var len_0 : f32 = _S28 * west_0;
            endDepth_0 = _S30;
            light_0 = len_0;
        }
        else
        {
            endDepth_0 = 1.0f;
            light_0 = _S28;
            origin_1 = origin_0;
        }
        if((light_0 > 0.0f))
        {
            var start_1 : vec3<f32> = shadowUv_0(mat4x4<f32>(f_0.nearLight_0.data_0[i32(0)][i32(0)], f_0.nearLight_0.data_0[i32(0)][i32(1)], f_0.nearLight_0.data_0[i32(0)][i32(2)], f_0.nearLight_0.data_0[i32(0)][i32(3)], f_0.nearLight_0.data_0[i32(1)][i32(0)], f_0.nearLight_0.data_0[i32(1)][i32(1)], f_0.nearLight_0.data_0[i32(1)][i32(2)], f_0.nearLight_0.data_0[i32(1)][i32(3)], f_0.nearLight_0.data_0[i32(2)][i32(0)], f_0.nearLight_0.data_0[i32(2)][i32(1)], f_0.nearLight_0.data_0[i32(2)][i32(2)], f_0.nearLight_0.data_0[i32(2)][i32(3)], f_0.nearLight_0.data_0[i32(3)][i32(0)], f_0.nearLight_0.data_0[i32(3)][i32(1)], f_0.nearLight_0.data_0[i32(3)][i32(2)], f_0.nearLight_0.data_0[i32(3)][i32(3)]), origin_1);
            var _S31 : vec3<f32> = (shadowUv_0(mat4x4<f32>(f_0.nearLight_0.data_0[i32(0)][i32(0)], f_0.nearLight_0.data_0[i32(0)][i32(1)], f_0.nearLight_0.data_0[i32(0)][i32(2)], f_0.nearLight_0.data_0[i32(0)][i32(3)], f_0.nearLight_0.data_0[i32(1)][i32(0)], f_0.nearLight_0.data_0[i32(1)][i32(1)], f_0.nearLight_0.data_0[i32(1)][i32(2)], f_0.nearLight_0.data_0[i32(1)][i32(3)], f_0.nearLight_0.data_0[i32(2)][i32(0)], f_0.nearLight_0.data_0[i32(2)][i32(1)], f_0.nearLight_0.data_0[i32(2)][i32(2)], f_0.nearLight_0.data_0[i32(2)][i32(3)], f_0.nearLight_0.data_0[i32(3)][i32(0)], f_0.nearLight_0.data_0[i32(3)][i32(1)], f_0.nearLight_0.data_0[i32(3)][i32(2)], f_0.nearLight_0.data_0[i32(3)][i32(3)]), origin_1 + look_1 * vec3<f32>(light_0)) - start_1) / vec3<f32>(12.0f);
            i_0 = i32(0);
            scatter_0 = 0.0f;
            loop
            {
                if((i_0 < i32(12)))
                {
                }
                else
                {
                    break;
                }
                var q_2 : vec3<f32> = start_1 + _S31 * vec3<f32>((f32(i_0) + _S17));
                var scatter_1 : f32 = scatter_0 + (textureSampleCompareLevel((closeMap_0), (shadowS_0), (q_2.xy), (q_2.z))) * step(0.0010000000474974513f, boundary_0(q_2));
                i_0 = i_0 + i32(1);
                scatter_0 = scatter_1;
            }
            var scatter_2 : f32 = scatter_0 * (0.0017500000540167093f * light_0 * (0.46000000834465027f + 1.8600000143051147f * pow(saturate(dot(normalize(look_1), f_0.sunlight_0.xyz)), 6.0f)));
            if(((f_0.world_0.x) < 1.3799999952316284f))
            {
                _S18 = (_S27 > 0.035000000149011612f);
            }
            else
            {
                _S18 = false;
            }
            if(_S18)
            {
                var scatter_3 : f32 = scatter_2 * (0.84200000762939453f + 0.48100000619888306f * shopDay_1(origin_1 + look_1 * vec3<f32>((light_0 * 0.56000000238418579f)), f_0.doorway_0));
                var age_0 : f32 = f_0.gust_0.y;
                if(((f_0.gust_0.z) > 0.0f))
                {
                    _S18 = (age_0 < 1.6100000143051147f);
                }
                else
                {
                    _S18 = false;
                }
                if(_S18)
                {
                    var debrisCenter_0 : vec3<f32> = vec3<f32>(f_0.gust_0.x, 0.067000001668930054f - 0.56999999284744263f * age_0, 0.38600000739097595f + 0.10300000011920929f * age_0);
                    var d_2 : vec3<f32> = (f_0.eyeTan_0.xyz + vec3<f32>(clamp(dot(debrisCenter_0 - f_0.eyeTan_0.xyz, look_1) / max(0.0099999997764825821f, dot(look_1, look_1)), 0.0f, z_0)) * look_1 - debrisCenter_0) / vec3<f32>((0.61100000143051147f + 0.16699999570846558f * age_0));
                    var dust_0 : f32 = saturate(1.0f - dot(d_2, d_2));
                    scatter_0 = scatter_3 + 0.035999998450279236f * f_0.gust_0.z * dust_0 * dust_0 * (1.0f - smoothstep(0.15000000596046448f, 1.5499999523162842f, age_0));
                }
                else
                {
                    scatter_0 = scatter_3;
                }
            }
            else
            {
                scatter_0 = scatter_2;
            }
            scatter_0 = scatter_0 * endDepth_0;
        }
        else
        {
            scatter_0 = 0.0f;
        }
    }
    else
    {
        scatter_0 = 0.0f;
    }
    if(((f_0.atmosphere_0.x) > 0.5f))
    {
        _S18 = ((f_0.optics_0.w) > 0.5f);
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        var hall_0 : i32 = i32(floor((f_0.anchor_0.y - 9.0f) / 12.0f));
        if(coveredBay_0(hall_0))
        {
            _S18 = hall_0 != i32(8);
        }
        else
        {
            _S18 = false;
        }
        if(_S18)
        {
            var _S32 : f32 = max(0.0f, 6.0f - abs(f_0.anchor_0.y - (15.0f + 12.0f * f32(hall_0))));
            var _S33 : f32 = min(z_0, 7.0999999046325684f);
            var nearQ_0 : vec3<f32> = shadowUv_0(mat4x4<f32>(f_0.nearLight_0.data_0[i32(0)][i32(0)], f_0.nearLight_0.data_0[i32(0)][i32(1)], f_0.nearLight_0.data_0[i32(0)][i32(2)], f_0.nearLight_0.data_0[i32(0)][i32(3)], f_0.nearLight_0.data_0[i32(1)][i32(0)], f_0.nearLight_0.data_0[i32(1)][i32(1)], f_0.nearLight_0.data_0[i32(1)][i32(2)], f_0.nearLight_0.data_0[i32(1)][i32(3)], f_0.nearLight_0.data_0[i32(2)][i32(0)], f_0.nearLight_0.data_0[i32(2)][i32(1)], f_0.nearLight_0.data_0[i32(2)][i32(2)], f_0.nearLight_0.data_0[i32(2)][i32(3)], f_0.nearLight_0.data_0[i32(3)][i32(0)], f_0.nearLight_0.data_0[i32(3)][i32(1)], f_0.nearLight_0.data_0[i32(3)][i32(2)], f_0.nearLight_0.data_0[i32(3)][i32(3)]), f_0.eyeTan_0.xyz);
            var _S34 : vec3<f32> = (shadowUv_0(mat4x4<f32>(f_0.nearLight_0.data_0[i32(0)][i32(0)], f_0.nearLight_0.data_0[i32(0)][i32(1)], f_0.nearLight_0.data_0[i32(0)][i32(2)], f_0.nearLight_0.data_0[i32(0)][i32(3)], f_0.nearLight_0.data_0[i32(1)][i32(0)], f_0.nearLight_0.data_0[i32(1)][i32(1)], f_0.nearLight_0.data_0[i32(1)][i32(2)], f_0.nearLight_0.data_0[i32(1)][i32(3)], f_0.nearLight_0.data_0[i32(2)][i32(0)], f_0.nearLight_0.data_0[i32(2)][i32(1)], f_0.nearLight_0.data_0[i32(2)][i32(2)], f_0.nearLight_0.data_0[i32(2)][i32(3)], f_0.nearLight_0.data_0[i32(3)][i32(0)], f_0.nearLight_0.data_0[i32(3)][i32(1)], f_0.nearLight_0.data_0[i32(3)][i32(2)], f_0.nearLight_0.data_0[i32(3)][i32(3)]), f_0.eyeTan_0.xyz + look_1 * vec3<f32>(_S33)) - nearQ_0) * vec3<f32>(0.125f);
            j_0 = i32(0);
            endDepth_0 = 0.0f;
            loop
            {
                if((j_0 < i32(8)))
                {
                }
                else
                {
                    break;
                }
                var q_3 : vec3<f32> = nearQ_0 + _S34 * vec3<f32>((f32(j_0) + _S17));
                var lit_0 : f32 = endDepth_0 + (textureSampleCompareLevel((closeMap_0), (shadowS_0), (q_3.xy), (q_3.z))) * smoothstep(0.019999999552965164f, 0.11999999731779099f, boundary_0(q_3));
                j_0 = j_0 + i32(1);
                endDepth_0 = lit_0;
            }
            var sun_0 : f32 = saturate(dot(normalize(look_1), f_0.sunlight_0.xyz));
            scatter_0 = scatter_0 + 0.00069299997994676232f * (smoothstep(0.14000000059604645f, 1.1200000047683716f, _S32) * (1.0f - f_0.atmosphere_0.w)) * endDepth_0 * _S33 * (0.61299997568130493f + 1.2799999713897705f * sun_0 * sun_0);
        }
    }
    if(((f_0.studio_0.w) >= 0.0f))
    {
        var visible_0 : f32 = f_0.studioDaylight_0;
        var _S35 : f32 = min(z_0, 5.3299999237060547f);
        var uv0_0 : vec3<f32> = shadowUv_0(mat4x4<f32>(f_0.studioLight_0.data_0[i32(0)][i32(0)], f_0.studioLight_0.data_0[i32(0)][i32(1)], f_0.studioLight_0.data_0[i32(0)][i32(2)], f_0.studioLight_0.data_0[i32(0)][i32(3)], f_0.studioLight_0.data_0[i32(1)][i32(0)], f_0.studioLight_0.data_0[i32(1)][i32(1)], f_0.studioLight_0.data_0[i32(1)][i32(2)], f_0.studioLight_0.data_0[i32(1)][i32(3)], f_0.studioLight_0.data_0[i32(2)][i32(0)], f_0.studioLight_0.data_0[i32(2)][i32(1)], f_0.studioLight_0.data_0[i32(2)][i32(2)], f_0.studioLight_0.data_0[i32(2)][i32(3)], f_0.studioLight_0.data_0[i32(3)][i32(0)], f_0.studioLight_0.data_0[i32(3)][i32(1)], f_0.studioLight_0.data_0[i32(3)][i32(2)], f_0.studioLight_0.data_0[i32(3)][i32(3)]), f_0.eyeTan_0.xyz);
        var _S36 : vec3<f32> = shadowUv_0(mat4x4<f32>(f_0.studioLight_0.data_0[i32(0)][i32(0)], f_0.studioLight_0.data_0[i32(0)][i32(1)], f_0.studioLight_0.data_0[i32(0)][i32(2)], f_0.studioLight_0.data_0[i32(0)][i32(3)], f_0.studioLight_0.data_0[i32(1)][i32(0)], f_0.studioLight_0.data_0[i32(1)][i32(1)], f_0.studioLight_0.data_0[i32(1)][i32(2)], f_0.studioLight_0.data_0[i32(1)][i32(3)], f_0.studioLight_0.data_0[i32(2)][i32(0)], f_0.studioLight_0.data_0[i32(2)][i32(1)], f_0.studioLight_0.data_0[i32(2)][i32(2)], f_0.studioLight_0.data_0[i32(2)][i32(3)], f_0.studioLight_0.data_0[i32(3)][i32(0)], f_0.studioLight_0.data_0[i32(3)][i32(1)], f_0.studioLight_0.data_0[i32(3)][i32(2)], f_0.studioLight_0.data_0[i32(3)][i32(3)]), f_0.eyeTan_0.xyz + vec3<f32>(_S35) * look_1) - uv0_0;
        j_0 = i32(0);
        endDepth_0 = 0.0f;
        loop
        {
            if((j_0 < i32(7)))
            {
            }
            else
            {
                break;
            }
            var u_1 : f32 = (f32(j_0) + _S17) * 0.1428571492433548f;
            var q_4 : vec3<f32> = f_0.eyeTan_0.xyz + look_1 * vec3<f32>((u_1 * _S35));
            var _S37 : f32 = q_4.x;
            var _S38 : f32 = q_4.y;
            var _S39 : f32 = q_4.z;
            var inside_0 : f32 = smoothstep(0.0f, 0.2199999988079071f, min(min(_S37 + 5.820000171661377f, -2.75f - _S37), min(_S38 + 5.429999828338623f, -0.27300000190734863f - _S38))) * (1.0f - smoothstep(2.6700000762939453f, 3.0099999904632568f, _S39));
            if((inside_0 <= 0.0f))
            {
                j_0 = j_0 + i32(1);
                continue;
            }
            var uv_3 : vec3<f32> = uv0_0 + _S36 * vec3<f32>(u_1);
            endDepth_0 = endDepth_0 + inside_0 * (0.19599999487400055f + 0.80400002002716064f * smoothstep(-2.9300000667572021f, -2.3399999141693115f, _S38 + 0.2199999988079071f * (2.9700000286102295f - _S39))) * (textureSampleCompareLevel((studioDepth_0), (shadowS_0), (uv_3.xy), (uv_3.z - 0.00015999999595806003f)));
            j_0 = j_0 + i32(1);
        }
        var glare_0 : f32 = saturate(dot(normalize(look_1), f_0.studio_0.xyz));
        scatter_0 = scatter_0 + visible_0 * (0.0039699999615550041f + 0.016300000250339508f * glare_0 * glare_0) * endDepth_0 * _S35;
    }
    if(((f_0.studioDaylight_0) > 0.0f))
    {
        _S18 = ((f_0.plaster_0.w) < 1.2699999809265137f);
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        var age_1 : f32 = f_0.plaster_0.w;
        var at_0 : vec3<f32> = f_0.plaster_0.xyz;
        var radius_1 : vec3<f32> = vec3<f32>(0.14200000464916229f, 0.22800000011920929f, 0.17599999904632568f) + vec3<f32>(smoothstep(0.0f, 0.49000000953674316f, age_1)) * vec3<f32>(0.21199999749660492f, 0.2070000022649765f, 0.21199999749660492f);
        var drift_0 : vec3<f32> = vec3<f32>(0.074000000953674316f + 0.19699999690055847f * age_1, 0.030999999493360519f * age_1, 0.0f);
        at_0[i32(2)] = at_0[i32(2)] + (0.18899999558925629f * age_1 - 0.31400001049041748f * age_1 * age_1);
        scatter_0 = scatter_0 + f_0.studioDaylight_0 * (airborneDust_0(f_0.eyeTan_0.xyz, look_1, z_0, at_0 + drift_0, radius_1) + 0.75999999046325684f * airborneDust_0(f_0.eyeTan_0.xyz, look_1, z_0, at_0 - drift_0, radius_1 * vec3<f32>(1.090999960899353f))) * (smoothstep(0.0f, 0.064000003039836884f, age_1) * (1.0f - smoothstep(0.19200000166893005f, 1.2699999809265137f, age_1))) * 0.12800000607967377f;
    }
    if(((f_0.biteLight_0.x + f_0.biteLight_0.y) > 0.0f))
    {
        i_0 = i32(0);
        endDepth_0 = 0.0f;
        loop
        {
            if((i_0 < i32(2)))
            {
            }
            else
            {
                break;
            }
            var puff_0 : vec4<f32> = f_0.biteAir_0[i_0];
            var _S40 : i32 = i_0;
            if(((f_0.biteLight_0[_S40]) <= 0.0f))
            {
                i_0 = i_0 + i32(1);
                continue;
            }
            var _S41 : vec3<f32> = puff_0.xyz;
            var leg_0 : vec3<f32> = cross(look_1, _S41 - f_0.eyeTan_0.xyz);
            var _S42 : f32 = puff_0.w;
            if(((dot(leg_0, leg_0)) >= (_S42 * _S42 * dot(look_1, look_1))))
            {
                i_0 = i_0 + i32(1);
                continue;
            }
            endDepth_0 = endDepth_0 + f_0.biteLight_0[_S40] * airborneDust_0(f_0.eyeTan_0.xyz, look_1, z_0, _S41, vec3<f32>(_S42) * vec3<f32>(1.0f, 0.95999997854232788f, 0.69300001859664917f));
            i_0 = i_0 + i32(1);
        }
        var rim_0 : f32 = saturate(dot(normalize(look_1), f_0.sunlight_0.xyz));
        scatter_0 = scatter_0 + min(0.14599999785423279f, endDepth_0) * (0.68300002813339233f + 0.41699999570846558f * rim_0 * rim_0);
    }
    if(((f_0.scuff_0[i32(0)].w) > 0.0f))
    {
        var _S43 : f32 = clamp(f_0.world_0.x, 0.18000000715255737f, 0.67000001668930054f);
        j_0 = i32(0);
        endDepth_0 = 0.0f;
        loop
        {
            if((j_0 < i32(6)))
            {
            }
            else
            {
                break;
            }
            var mark_0 : vec4<f32> = f_0.scuff_0[j_0];
            var _S44 : f32 = f_0.scuff_0[j_0].w;
            if((_S44 <= 0.0f))
            {
                break;
            }
            var age_2 : f32 = 1.0f - _S44;
            var light_1 : f32 = endDepth_0 + smoothstep(0.0f, 0.14399999380111694f, age_2) * _S44 * _S44 * airborneDust_0(f_0.eyeTan_0.xyz, look_1, z_0, mark_0.xyz, vec3<f32>((_S43 * (0.10700000077486038f + 0.16200000047683716f * age_2))) * vec3<f32>(0.93699997663497925f, 1.1679999828338623f, 0.62900000810623169f));
            j_0 = j_0 + i32(1);
            endDepth_0 = light_1;
        }
        var sun_1 : f32 = saturate(dot(normalize(look_1), f_0.sunlight_0.xyz));
        scatter_0 = scatter_0 + min(0.1809999942779541f, endDepth_0 * (0.082999996840953827f + 0.076999999582767487f * sun_1 * sun_1)) * (1.0f - f_0.sunlight_0.w);
    }
    if(((f_0.pulse_0.y) > 0.0f))
    {
        _S18 = ((f_0.world_0.y) > 0.5f);
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        _S18 = ((f_0.world_0.x) < 1.3200000524520874f);
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        var age_3 : f32 = f_0.pulse_0.y;
        var backlight_0 : f32 = saturate(dot(normalize(look_1), f_0.sunlight_0.xyz));
        var scatterGain_0 : f32 = (0.2800000011920929f + 0.72000002861022949f * backlight_0 * backlight_0) * (1.0f - f_0.sunlight_0.w);
        if(((f_0.pulse_0.z) < 0.017999999225139618f))
        {
            endDepth_0 = -1.0f;
        }
        else
        {
            endDepth_0 = 1.0f;
        }
        var _S45 : vec3<f32> = vec3<f32>(age_3);
        var leg_1 : vec3<f32> = vec3<f32>(f_0.pulse_0.zw, 0.10100000351667404f) + vec3<f32>(endDepth_0 * 0.21299999952316284f, -0.13400000333786011f, 0.24400000274181366f) * _S45;
        var _S46 : f32 = airborneDust_0(f_0.eyeTan_0.xyz, look_1, z_0, leg_1, vec3<f32>(0.11900000274181366f, 0.10100000351667404f, 0.10599999874830246f) + _S45 * vec3<f32>(0.33100000023841858f, 0.23399999737739563f, 0.31799998879432678f)) * (smoothstep(0.0f, 0.064000003039836884f, age_3) * (1.0f - smoothstep(0.090999998152256012f, 0.75800001621246338f, age_3))) * (0.079000003635883331f + 0.16200000047683716f * shopDay_1(leg_1, f_0.doorway_0));
        if((age_3 > 0.38899999856948853f))
        {
            var t_0 : f32 = age_3 - 0.38899999856948853f;
            var _S47 : f32 = smoothstep(0.0f, 0.072999998927116394f, t_0) * (1.0f - smoothstep(0.11900000274181366f, 1.2599999904632568f, t_0));
            var _S48 : vec3<f32> = vec3<f32>(0.26199999451637268f, 0.19900000095367432f, 0.079000003635883331f) + vec3<f32>(t_0) * vec3<f32>(0.460999995470047f, 0.37099999189376831f, 0.39100000262260437f);
            j_0 = i32(-1);
            light_0 = _S46;
            loop
            {
                if((j_0 <= i32(1)))
                {
                }
                else
                {
                    break;
                }
                var q_5 : vec3<f32> = vec3<f32>(0.017999999225139618f + f32(j_0) * (0.28700000047683716f + 0.21400000154972076f * t_0), -2.119999885559082f - 0.11599999666213989f * t_0, 0.043000001460313797f + 0.23600000143051147f * t_0);
                var light_2 : f32 = light_0 + airborneDust_0(f_0.eyeTan_0.xyz, look_1, z_0, q_5, _S48) * _S47 * (0.061000000685453415f + 0.18799999356269836f * shopDay_1(q_5, f_0.doorway_0));
                j_0 = j_0 + i32(2);
                light_0 = light_2;
            }
        }
        else
        {
            light_0 = _S46;
        }
        scatter_0 = scatter_0 + scatterGain_0 * light_0;
    }
    if(((f_0.loft_0.z) > 0.0f))
    {
        _S18 = ((f_0.loft_0.w) >= 0.0f);
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        _S18 = ((f_0.loft_0.w) < 2.440000057220459f);
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        var age_4 : f32 = f_0.loft_0.w;
        var _S49 : f32 = min(z_0, 4.7300000190734863f);
        j_0 = i32(0);
        endDepth_0 = 0.0f;
        loop
        {
            if((j_0 < i32(6)))
            {
            }
            else
            {
                break;
            }
            var p_6 : vec3<f32> = f_0.eyeTan_0.xyz + look_1 * vec3<f32>(((f32(j_0) + _S17) * _S49 / 6.0f));
            var drop_0 : f32 = 1.5789999961853027f - p_6.z;
            var local_0 : vec2<f32> = p_6.xy - mix(f_0.loft_0.xy, vec2<f32>(0.0f, -2.0980000495910645f), vec2<f32>(0.57999998331069946f));
            local_0[i32(1)] = local_0[i32(1)] - 0.087999999523162842f * drop_0;
            var radius_2 : f32 = 0.26800000667572021f + 0.36599999666213989f * smoothstep(0.0f, 0.67699998617172241f, age_4) + 0.13500000536441803f * drop_0;
            var _S50 : f32 = max(0.0f, age_4 - 0.071999996900558472f * (1.0f + sin(p_6.x * 11.600000381469727f + p_6.y * 7.0199999809265137f)));
            var low_0 : f32 = 3.9000000953674316f * _S50 * _S50;
            var dust_1 : f32 = endDepth_0 + (1.0f - smoothstep(0.46000000834465027f * radius_2, max(0.0020000000949949026f, radius_2), length(local_0))) * smoothstep(-0.28999999165534973f, 0.079999998211860657f, drop_0) * (1.0f - smoothstep(low_0, low_0 + 0.28999999165534973f, drop_0));
            j_0 = j_0 + i32(1);
            endDepth_0 = dust_1;
        }
        scatter_0 = scatter_0 + 0.020999999716877937f * endDepth_0 * _S49 * (1.0f - smoothstep(0.38999998569488525f, 2.440000057220459f, age_4));
    }
    if(((f_0.opening_0.w) > 0.0010000000474974513f))
    {
        _S18 = ((f_0.eyeTan_0.y) < (f_0.opening_0.y));
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        var _S51 : f32 = look_1.y;
        var _S52 : f32 = min(min(z_0, 1.5299999713897705f), (f_0.opening_0.y - f_0.eyeTan_0.y) / max(9.9999997473787516e-05f, _S51));
        j_0 = i32(0);
        light_0 = 0.0f;
        loop
        {
            if((j_0 < i32(7)))
            {
            }
            else
            {
                break;
            }
            var p_7 : vec3<f32> = f_0.eyeTan_0.xyz + look_1 * vec3<f32>(((f32(j_0) + _S17) * _S52 / 7.0f));
            var distance_0 : f32 = f_0.opening_0.y - p_7.y;
            var local_1 : vec2<f32> = (p_7.xz - (f_0.opening_0.xz - vec2<f32>(0.14100000262260437f, 0.3190000057220459f) * vec2<f32>(distance_0))) / (vec2<f32>(0.11500000208616257f, 0.093999996781349182f) + vec2<f32>((0.10300000011920929f * distance_0)));
            var light_3 : f32 = light_0 + saturate(1.0f - dot(local_1, local_1) * 0.54900002479553223f) * (1.0f - smoothstep(0.33100000023841858f, 0.86400002241134644f, distance_0));
            j_0 = j_0 + i32(1);
            light_0 = light_3;
        }
        const _S53 : vec2<f32> = vec2<f32>(0.52399998903274536f, 0.64600002765655518f);
        var origin_2 : vec2<f32> = f_0.eyeTan_0.xz + _S53 * vec2<f32>((f_0.opening_0.y - f_0.eyeTan_0.y)) - vec2<f32>(0.071000002324581146f, 0.26100000739097595f);
        var slope_2 : vec2<f32> = look_1.xz - _S53 * vec2<f32>(_S51);
        var t_1 : f32 = clamp(- dot(origin_2, slope_2) / max(9.9999997473787516e-05f, dot(slope_2, slope_2)), 0.0f, _S52);
        var local_2 : vec2<f32> = origin_2 + slope_2 * vec2<f32>(t_1);
        var dist_0 : f32 = f_0.opening_0.y - (f_0.eyeTan_0.y + _S51 * t_1);
        scatter_0 = scatter_0 + 0.020999999716877937f * light_0 * _S52 * f_0.opening_0.w + 0.048999998718500137f * (smoothstep(0.041999999433755875f, 0.22599999606609344f, dist_0) * smoothstep(0.050999999046325684f, 0.38100001215934753f, _S52)) * (saturate(1.0f - dot(local_2, local_2) * 23.0f) * (1.0f - smoothstep(0.414000004529953f, 0.72100001573562622f, dist_0))) * (0.36000001430511475f + 0.63999998569488525f * (1.0f - smoothstep(0.016000000759959221f, 0.11599999666213989f, abs(local_2.x + 0.48100000619888306f * local_2.y - 0.020999999716877937f)))) * (1.0f - smoothstep(0.25f, 0.73000001907348633f, f_0.opening_0.w));
    }
    if(((f_0.projection_0.w) > 0.5f))
    {
        _S18 = ((f_0.eyeTan_0.z) > 1.0369999408721924f);
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        _S18 = ((f_0.eyeTan_0.y) < -0.56999999284744263f);
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        var _S54 : f32 = min(z_0, 4.4600000381469727f);
        var _S55 : f32 = look_1.y;
        if(((abs(_S55)) > 9.9999997473787516e-06f))
        {
            var limits_0 : vec2<f32> = (vec2<f32>(-4.2600002288818359f, -3.0360000133514404f) - vec2<f32>(f_0.eyeTan_0.y)) / vec2<f32>(_S55);
            var _S56 : f32 = limits_0.x;
            var _S57 : f32 = limits_0.y;
            var _S58 : f32 = max(0.0f, min(_S56, _S57));
            endDepth_0 = min(_S54, max(_S56, _S57));
            light_0 = _S58;
        }
        else
        {
            if(((f_0.eyeTan_0.y) < -4.2600002288818359f))
            {
                _S18 = true;
            }
            else
            {
                _S18 = ((f_0.eyeTan_0.y) > -3.0360000133514404f);
            }
            if(_S18)
            {
                endDepth_0 = 0.0f;
            }
            else
            {
                endDepth_0 = _S54;
            }
            light_0 = 0.0f;
        }
        var span_0 : f32 = endDepth_0 - light_0;
        if((span_0 > 0.0f))
        {
            var flicker_0 : f32 = 1.0f + 0.024000000208616257f * sin(floor(f_0.rightTime_0.w * 12.0f) * 7.4499998092651367f);
            j_0 = i32(0);
            var light_4 : f32 = 0.0f;
            loop
            {
                if((j_0 < i32(8)))
                {
                }
                else
                {
                    break;
                }
                var world_1 : vec3<f32> = f_0.eyeTan_0.xyz + look_1 * vec3<f32>((light_0 + (f32(j_0) + _S17) * span_0 * 0.125f));
                var u_2 : f32 = saturate((world_1.y + 4.2600002288818359f) / 1.2239999771118164f);
                var _S59 : vec2<f32> = vec2<f32>(u_2);
                var beam_0 : vec2<f32> = abs((world_1.xz - mix(vec2<f32>(0.60399997234344482f, 2.1410000324249268f), vec2<f32>(-0.53100001811981201f, 2.1930000782012939f), _S59)) / (vec2<f32>(0.061999998986721039f) + vec2<f32>(1.7539999485015869f, 0.60399997234344482f) * _S59));
                var light_5 : f32 = light_4 + (1.0f - smoothstep(0.83099997043609619f, 1.0240000486373901f, max(beam_0.x, beam_0.y))) * (1.0f - 0.62800002098083496f * u_2);
                j_0 = j_0 + i32(1);
                light_4 = light_5;
            }
            var toward_0 : f32 = saturate(0.5f - 0.5f * dot(normalize(look_1), normalize(vec3<f32>(-1.1349999904632568f, 1.2239999771118164f, 0.052000001072883606f))));
            scatter_0 = scatter_0 + 0.035000000149011612f * flicker_0 * light_4 * span_0 * (0.18000000715255737f + 0.43999999761581421f * toward_0 * toward_0);
        }
    }
    if(((f_0.projection_0.z) > 0.0099999997764825821f))
    {
        var _S60 : f32 = min(z_0, 8.8000001907348633f * f_0.world_0.x);
        j_0 = i32(0);
        light_0 = 0.0f;
        loop
        {
            if((j_0 < i32(8)))
            {
            }
            else
            {
                break;
            }
            var light_6 : f32 = light_0 + cinemaBeam_0(f_0.eyeTan_0.xyz + look_1 * vec3<f32>((_S60 * (_S17 + f32(j_0)) * 0.125f)));
            j_0 = j_0 + i32(1);
            light_0 = light_6;
        }
        scatter_0 = scatter_0 + 0.010999999940395355f * light_0 * _S60 / f_0.world_0.x;
    }
    var _S61 : pixelOutput_0 = pixelOutput_0( vec4<f32>(occlusion_0, scatter_0, 0.0f, z_0) );
    return _S61;
}

