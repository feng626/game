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
@binding(1) @group(1) var normals_0 : texture_2d<f32>;

@binding(4) @group(0) var pointS_0 : sampler;

@binding(0) @group(1) var hdr_0 : texture_2d<f32>;

@binding(3) @group(0) var lin_0 : sampler;

@binding(2) @group(1) var atmos_0 : texture_2d<f32>;

@binding(5) @group(1) var core_0 : texture_2d<f32>;

@binding(6) @group(1) var ring_0 : texture_2d<f32>;

@binding(7) @group(1) var outerLight_0 : texture_2d<f32>;

@binding(8) @group(1) var veil_0 : texture_2d<f32>;

@binding(3) @group(1) var subject_0 : texture_depth_2d;

@binding(4) @group(1) var targetEdge_0 : texture_depth_2d;

fn irisTap_0( image_0 : texture_2d<f32>,  uv_0 : vec2<f32>,  center_0 : f32,  reach_0 : f32,  sum_0 : ptr<function, vec3<f32>>,  weight_0 : ptr<function, f32>)
{
    var other_0 : vec4<f32> = (textureSampleLevel((image_0), (lin_0), (uv_0), (0.0f)));
    var c_0 : vec3<f32> = other_0.xyz;
    var w_0 : f32 = (1.0f - smoothstep(0.11500000208616257f, 0.44299998879432678f, abs(max(0.52999997138977051f, other_0.w * reach_0) - center_0))) * (1.0f / (1.0f + 0.10300000011920929f * max(0.0f, max(c_0.x, max(c_0.y, c_0.z)) - 2.7999999523162842f)));
    (*sum_0) = (*sum_0) + vec3<f32>(w_0) * c_0;
    (*weight_0) = (*weight_0) + w_0;
    return;
}

fn iris_0( image_1 : texture_2d<f32>,  t_0 : vec2<f32>,  raw_0 : vec4<f32>) -> vec3<f32>
{
    var sharp_0 : vec3<f32> = raw_0.xyz;
    if(((f_0.optics_0.z) <= 0.079999998211860657f))
    {
        return sharp_0;
    }
    var depth_0 : f32 = raw_0.w;
    var _S1 : f32 = max(0.0f, f_0.optics_0.x * depth_0 - 1.0f);
    var radius_0 : f32 = f_0.optics_0.z * saturate(max(0.74000000953674316f * _S1, 1.4600000381469727f * max(0.0f, 1.0f - f_0.optics_0.y * depth_0)));
    if((radius_0 < 0.10000000149011612f))
    {
        return sharp_0;
    }
    var reach_1 : f32;
    if((_S1 > 0.0f))
    {
        reach_1 = f_0.optics_0.x;
    }
    else
    {
        reach_1 = f_0.optics_0.y;
    }
    var _S2 : f32 = max(0.52999997138977051f, depth_0 * reach_1);
    var dr_0 : vec2<f32> = f_0.size_0.zw * vec2<f32>(radius_0);
    var weight_1 : f32 = 0.84299999475479126f;
    var sum_1 : vec3<f32> = sharp_0 * vec3<f32>(0.84299999475479126f);
    const v_0 : vec2<f32> = vec2<f32>(0.22300000488758087f, 0.75599998235702515f);
    const w_1 : vec2<f32> = vec2<f32>(-0.57400000095367432f, 0.57499998807907104f);
    var _S3 : vec2<f32> = dr_0 * vec2<f32>(0.78899997472763062f, 0.19799999892711639f);
    irisTap_0(image_1, t_0 + _S3, _S2, reach_1, &(sum_1), &(weight_1));
    irisTap_0(image_1, t_0 - _S3, _S2, reach_1, &(sum_1), &(weight_1));
    var _S4 : vec2<f32> = dr_0 * v_0;
    irisTap_0(image_1, t_0 + _S4, _S2, reach_1, &(sum_1), &(weight_1));
    irisTap_0(image_1, t_0 - _S4, _S2, reach_1, &(sum_1), &(weight_1));
    var _S5 : vec2<f32> = dr_0 * w_1;
    irisTap_0(image_1, t_0 + _S5, _S2, reach_1, &(sum_1), &(weight_1));
    irisTap_0(image_1, t_0 - _S5, _S2, reach_1, &(sum_1), &(weight_1));
    if(((f_0.optics_0.w) > 1.5f))
    {
        const b_0 : vec2<f32> = vec2<f32>(-0.13099999725818634f, 0.43299999833106995f);
        const c_1 : vec2<f32> = vec2<f32>(-0.42699998617172241f, 0.10599999874830246f);
        var _S6 : vec2<f32> = dr_0 * vec2<f32>(0.33199998736381531f, 0.30799999833106995f);
        irisTap_0(image_1, t_0 + _S6, _S2, reach_1, &(sum_1), &(weight_1));
        irisTap_0(image_1, t_0 - _S6, _S2, reach_1, &(sum_1), &(weight_1));
        var _S7 : vec2<f32> = dr_0 * b_0;
        irisTap_0(image_1, t_0 + _S7, _S2, reach_1, &(sum_1), &(weight_1));
        irisTap_0(image_1, t_0 - _S7, _S2, reach_1, &(sum_1), &(weight_1));
        var _S8 : vec2<f32> = dr_0 * c_1;
        irisTap_0(image_1, t_0 + _S8, _S2, reach_1, &(sum_1), &(weight_1));
        irisTap_0(image_1, t_0 - _S8, _S2, reach_1, &(sum_1), &(weight_1));
    }
    return mix(sharp_0, sum_1 / vec3<f32>(weight_1), vec3<f32>((0.93699997663497925f * smoothstep(0.10000000149011612f, 0.9100000262260437f, radius_0))));
}

fn townNoise_0( p_0 : vec2<f32>) -> f32
{
    var p3_0 : vec3<f32> = fract(p_0.xyx * vec3<f32>(0.1031000018119812f));
    var p3_1 : vec3<f32> = p3_0 + vec3<f32>(dot(p3_0, p3_0.yzx + vec3<f32>(33.330001831054688f)));
    return fract((p3_1.x + p3_1.y) * p3_1.z);
}

fn releaseLight_0( uv_1 : vec2<f32>,  depth_1 : f32) -> vec3<f32>
{
    var phase_0 : f32 = f_0.release_0.w;
    var pulse_1 : f32 = smoothstep(0.057000000029802322f, 0.35199999809265137f, phase_0) * (1.0f - smoothstep(0.4309999942779541f, 0.97600001096725464f, phase_0));
    var _S9 : vec2<f32> = (uv_1 - f_0.release_0.xy) * vec2<f32>(f_0.directionAspect_0.w, 1.0f) * vec2<f32>((2.0f * f_0.eyeTan_0.w));
    var q_0 : vec2<f32> = _S9;
    q_0[i32(1)] = q_0[i32(1)] + _S9.x * 0.12200000137090683f;
    var arm_0 : f32 = q_0.y / (0.3449999988079071f + max(-0.31400001049041748f, q_0.y));
    var _S10 : f32 = f_0.release_0.z;
    var scene_0 : f32 = _S10 * (1.0f - arm_0);
    var rel_0 : vec2<f32> = vec2<f32>(q_0.x * scene_0, arm_0 * _S10) / vec2<f32>(max(0.010999999940395355f, f_0.world_0.x));
    var radius_1 : f32 = length(rel_0);
    var _S11 : f32 = 1.0f - phase_0;
    var span_0 : f32 = radius_1 - (0.34000000357627869f + 0.55400002002716064f * (1.0f - _S11 * _S11));
    var aa_0 : f32 = clamp(f_0.size_0.w * f_0.eyeTan_0.w * 2.0f * _S10 / max(0.0099999997764825821f, f_0.world_0.x) * 1.7000000476837158f, 0.0031999999191612005f, 0.024000000208616257f);
    var width_0 : f32 = 0.026000000536441803f - 0.014999999664723873f * phase_0;
    var near_0 : f32 = 1.0f - smoothstep(width_0 - aa_0, width_0 + aa_0, abs(span_0));
    var angle_0 : f32 = 7.380000114440918f * phase_0 - 0.77999997138977051f;
    var l_0 : f32 = dot(vec2<f32>(cos(angle_0), sin(angle_0)), rel_0) / max(0.016000000759959221f, radius_1);
    return mix(vec3<f32>(0.93000000715255737f, 0.50999999046325684f, 0.1679999977350235f), vec3<f32>(1.0f, 0.96700000762939453f, 0.64999997615814209f), vec3<f32>(near_0)) * vec3<f32>((0.77999997138977051f * (smoothstep(-0.090999998152256012f, 0.90299999713897705f, l_0) * near_0 + 0.63300001621246338f * smoothstep(0.093000002205371857f, 0.92000001668930054f, - l_0) * (1.0f - smoothstep(0.0070000002160668373f - aa_0, 0.0070000002160668373f + aa_0, abs(span_0 + 0.065999999642372131f)))) * pulse_1 * smoothstep(-0.023000000044703484f, 0.035000000149011612f, (depth_1 - scene_0) / max(0.0099999997764825821f, f_0.world_0.x))));
}

fn ray_0( uv_2 : vec2<f32>) -> vec3<f32>
{
    var v_1 : vec2<f32> = (uv_2 - vec2<f32>(0.5f)) * vec2<f32>(2.0f, -2.0f) * vec2<f32>(f_0.eyeTan_0.w);
    return f_0.directionAspect_0.xyz + f_0.rightTime_0.xyz * vec3<f32>(v_1.x) * vec3<f32>(f_0.directionAspect_0.w) + f_0.upSun_0.xyz * vec3<f32>(v_1.y);
}

fn airborneDust_0( eye_0 : vec3<f32>,  look_0 : vec3<f32>,  depth_2 : f32,  center_1 : vec3<f32>,  extent_0 : vec3<f32>) -> f32
{
    var start_0 : vec3<f32> = (eye_0 - center_1) / extent_0;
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
    var l_1 : vec2<f32> = clamp(vec2<f32>(- k_0, depth_2 * speed_0 - k_0), vec2<f32>(- r_0), _S12) / _S12;
    var u_0 : vec2<f32> = l_1 * l_1;
    var integral_0 : vec2<f32> = l_1 * (vec2<f32>(1.0f) + u_0 * (vec2<f32>(-0.66666668653488159f) + u_0 * vec2<f32>(0.20000000298023224f)));
    return max(0.0f, (integral_0.y - integral_0.x) * r_0 * h2_0 * h2_0);
}

fn aces_0( c_2 : vec3<f32>) -> vec3<f32>
{
    return saturate(c_2 * (vec3<f32>(2.5099999904632568f) * c_2 + vec3<f32>(0.029999999329447746f)) / (c_2 * (vec3<f32>(2.4300000667572021f) * c_2 + vec3<f32>(0.5899999737739563f)) + vec3<f32>(0.14000000059604645f)));
}

struct pixelOutput_0
{
    @location(0) output_0 : vec4<f32>,
};

struct pixelInput_0
{
    @location(0) uv_3 : vec2<f32>,
};

@fragment
fn finalize( _S13 : pixelInput_0, @builtin(position) p_1 : vec4<f32>) -> pixelOutput_0
{
    var u_1 : vec2<f32> = f_0.size_0.zw;
    var samp_0 : vec4<f32> = (textureSampleLevel((normals_0), (pointS_0), (_S13.uv_3), (0.0f)));
    var z_0 : f32 = samp_0.w;
    var color_0 : vec3<f32> = iris_0(hdr_0, _S13.uv_3, (textureSampleLevel((hdr_0), (lin_0), (_S13.uv_3), (0.0f))));
    var i_0 : i32;
    var color_1 : vec3<f32>;
    if(((f_0.release_0.w) > 0.0f))
    {
        var t0_0 : f32 = f_0.release_0.w;
        var d_1 : vec2<f32> = _S13.uv_3 - f_0.release_0.xy;
        var fringe_0 : f32 = smoothstep(0.010999999940395355f, 0.27700001001358032f, t0_0) * (1.0f - smoothstep(0.289000004529953f, 0.87300002574920654f, t0_0)) * smoothstep(0.23499999940395355f, 0.84399998188018799f, length(d_1 * vec2<f32>(f_0.directionAspect_0.w, 1.0f)));
        if((fringe_0 > 0.0070000002160668373f))
        {
            var _S14 : f32 = townNoise_0(floor(p_1.xy));
            var _S15 : vec2<f32> = d_1 * vec2<f32>((0.0038499999791383743f * fringe_0));
            var _S16 : vec3<f32> = vec3<f32>(0.0f);
            i_0 = i32(0);
            color_1 = _S16;
            loop
            {
                if((i_0 < i32(10)))
                {
                }
                else
                {
                    break;
                }
                var sum_2 : vec3<f32> = color_1 + min((textureSampleLevel((hdr_0), (lin_0), (_S13.uv_3 - vec2<f32>((f32(i_0) + _S14)) * _S15), (0.0f))).xyz, vec3<f32>(5.380000114440918f));
                i_0 = i_0 + i32(1);
                color_1 = sum_2;
            }
            color_1 = mix(color_0, color_1 * vec3<f32>(0.10000000149011612f), vec3<f32>((fringe_0 * 0.93300002813339233f)));
        }
        else
        {
            color_1 = color_0;
        }
        color_1 = color_1 + releaseLight_0(_S13.uv_3, z_0);
    }
    else
    {
        color_1 = color_0;
    }
    i_0 = i32(-1);
    var ao_0 : f32 = 0.0f;
    var weight_2 : f32 = 0.0f;
    var light_0 : f32 = 0.0f;
    loop
    {
        if((i_0 <= i32(1)))
        {
        }
        else
        {
            break;
        }
        var j_0 : i32 = i32(-1);
        loop
        {
            if((j_0 <= i32(1)))
            {
            }
            else
            {
                break;
            }
            var d_2 : vec2<f32> = vec2<f32>(f32(i_0), f32(j_0));
            var w_2 : vec4<f32> = (textureSampleLevel((atmos_0), (lin_0), (_S13.uv_3 + d_2 * u_1 * vec2<f32>(2.0399999618530273f)), (0.0f)));
            var k_1 : f32 = 1.0f / (1.0f + abs(w_2.w - z_0) * 54.0f / (z_0 + 0.016000000759959221f) + 0.55000001192092896f * dot(d_2, d_2));
            var ao_1 : f32 = ao_0 + w_2.x * k_1;
            var weight_3 : f32 = weight_2 + k_1;
            var light_1 : f32 = light_0 + w_2.y * 0.093000002205371857f;
            j_0 = j_0 + i32(1);
            ao_0 = ao_1;
            weight_2 = weight_3;
            light_0 = light_1;
        }
        i_0 = i_0 + i32(1);
    }
    var glow_0 : vec3<f32> = (textureSampleLevel((core_0), (lin_0), (_S13.uv_3), (0.0f))).xyz * vec3<f32>(0.21299999952316284f) + (textureSampleLevel((ring_0), (lin_0), (_S13.uv_3), (0.0f))).xyz * vec3<f32>(0.36399999260902405f);
    var glow_1 : vec3<f32>;
    if(((f_0.optics_0.w) > 0.5f))
    {
        glow_1 = glow_0 + (textureSampleLevel((outerLight_0), (lin_0), (_S13.uv_3), (0.0f))).xyz * vec3<f32>(0.27000001072883606f);
    }
    else
    {
        glow_1 = glow_0;
    }
    if(((f_0.optics_0.w) > 1.5f))
    {
        glow_1 = glow_1 + (textureSampleLevel((veil_0), (lin_0), (_S13.uv_3), (0.0f))).xyz * vec3<f32>(0.15299999713897705f);
    }
    var occ_0 : f32 = clamp(1.0f - ao_0 / max(0.0010000000474974513f, weight_2), 0.20999999344348907f, 1.0f);
    var _S17 : bool;
    if(((f_0.effects_0.x) > 0.0f))
    {
        _S17 = (z_0 < (max(19.0f, f_0.world_0.x * 4.9099998474121094f)));
    }
    else
    {
        _S17 = false;
    }
    if(_S17)
    {
        _S17 = ((samp_0.z) > 0.76999998092651367f);
    }
    else
    {
        _S17 = false;
    }
    var occ_1 : f32;
    if(_S17)
    {
        var _S18 : vec3<f32> = f_0.eyeTan_0.xyz + ray_0(_S13.uv_3) * vec3<f32>(z_0);
        var toy_0 : f32 = f_0.world_0.y * smoothstep(-6.0f, -5.380000114440918f, f_0.anchor_0.y) * (1.0f - smoothstep(0.74000000953674316f, 1.440000057220459f, f_0.world_0.x));
        var door_0 : f32 = smoothstep(-0.18000000715255737f, 0.76999998092651367f, f_0.anchor_0.y);
        var room_0 : f32 = toy_0 * (1.0f - door_0);
        var local_0 : f32 = toy_0 * (1.0f - smoothstep(16.920000076293945f, 24.5f, f_0.anchor_0.y)) * (1.0f - f_0.sunlight_0.w);
        var outside_0 : f32 = local_0 * door_0;
        var _S19 : f32 = 1.0f + 4.1999998092651367f * room_0 + outside_0 * (0.62000000476837158f + 1.2400000095367432f * smoothstep(0.99099999666213989f, 0.99900001287460327f, samp_0.z));
        occ_1 = 0.0f;
        i_0 = i32(0);
        loop
        {
            if((i_0 < i32(f_0.effects_0.x)))
            {
            }
            else
            {
                break;
            }
            var offset_0 : vec3<f32> = (_S18 - f_0.blob_0[i_0].xyz) / vec3<f32>(max(f_0.blob_0[i_0].w, 0.0020000000949949026f));
            var _S20 : vec2<f32> = offset_0.xy;
            var _S21 : f32 = offset_0.z;
            var _S22 : f32 = max(occ_1, saturate(1.0f - dot(_S20, _S20)) * saturate(1.0f - max(- _S21, _S21 * _S19)));
            var _S23 : i32 = i_0 + i32(1);
            occ_1 = _S22;
            i_0 = _S23;
        }
        occ_1 = occ_0 * (1.0f - mix(occ_1, smoothstep(0.0f, 1.0f, occ_1), 0.73000001907348633f * local_0) * ((0.64999997615814209f + 0.17000000178813934f * room_0 + 0.082999996840953827f * outside_0) * (1.0f - 0.15999999642372131f * local_0 * (1.0f - occ_0))));
    }
    else
    {
        occ_1 = occ_0;
    }
    if(((f_0.dustBounds_0.z) > 0.0f))
    {
        _S17 = (all((((_S13.uv_3) >= (f_0.dustBounds_0.xy)))));
    }
    else
    {
        _S17 = false;
    }
    if(_S17)
    {
        _S17 = (all((((_S13.uv_3) <= (f_0.dustBounds_0.zw)))));
    }
    else
    {
        _S17 = false;
    }
    if(_S17)
    {
        var look_1 : vec3<f32> = ray_0(_S13.uv_3);
        i_0 = i32(0);
        var air_0 : f32 = 0.0f;
        loop
        {
            if((i_0 < i32(4)))
            {
            }
            else
            {
                break;
            }
            var _S24 : i32 = i_0;
            if(((f_0.dustLight_0[_S24]) <= 0.0f))
            {
                i_0 = i_0 + i32(1);
                continue;
            }
            var _S25 : vec3<f32> = f_0.settling_0[i_0].xyz;
            var leg_0 : vec3<f32> = cross(look_1, _S25 - f_0.eyeTan_0.xyz);
            var _S26 : f32 = f_0.settling_0[i_0].w;
            if(((dot(leg_0, leg_0)) >= (_S26 * _S26 * dot(look_1, look_1))))
            {
                i_0 = i_0 + i32(1);
                continue;
            }
            if(bool((i_0 & (i32(1)))))
            {
                ao_0 = 0.51200002431869507f;
            }
            else
            {
                ao_0 = 0.39399999380111694f;
            }
            air_0 = air_0 + f_0.dustLight_0[_S24] * airborneDust_0(f_0.eyeTan_0.xyz, look_1, z_0, _S25, vec3<f32>(_S26) * vec3<f32>(1.0f, 1.0f, ao_0));
            i_0 = i_0 + i32(1);
        }
        var sun_0 : f32 = saturate(dot(normalize(look_1), f_0.sunlight_0.xyz));
        light_0 = light_0 + 0.78299999237060547f * min(0.43500000238418579f, air_0) * (0.83099997043609619f + 0.30700001120567322f * sun_0 * sun_0);
    }
    var street_0 : f32 = mix(0.40000000596046448f, 1.0f, smoothstep(-0.69999998807907104f, 2.0f, f_0.anchor_0.y)) * (1.0f - smoothstep(56.0f, 131.0f, f_0.anchor_0.y)) * ((1.0f - f_0.sunlight_0.w) * (1.0f - f_0.effects_0.w));
    var night_0 : f32 = f_0.sunlight_0.w;
    var _S27 : vec3<f32> = vec3<f32>(night_0);
    var _S28 : vec2<f32> = vec2<f32>(0.5f);
    var v_2 : vec2<f32> = (_S13.uv_3 - _S28) * vec2<f32>(1.1000000238418579f, 0.95999997854232788f);
    var _S29 : f32 = dot(v_2, v_2);
    var color_2 : vec3<f32> = (color_1 * (vec3<f32>(occ_1) * mix(vec3<f32>(vec3<i32>(i32(1))), vec3<f32>(0.93000000715255737f, 0.97699999809265137f, 1.0399999618530273f), vec3<f32>((street_0 * (1.0f - occ_1))))) + mix(vec3<f32>(1.1000000238418579f, 0.83799999952316284f, 0.51999998092651367f), vec3<f32>(0.10300000011920929f, 0.1289999932050705f, 0.21199999749660492f), _S27) * vec3<f32>(light_0) + mix(glow_1, vec3<f32>(dot(glow_1, vec3<f32>(0.31999999284744263f, 0.55299997329711914f, 0.12700000405311584f))), vec3<f32>(0.11400000005960464f)) * mix(vec3<f32>(0.072999998927116394f, 0.068000003695487976f, 0.064000003039836884f), vec3<f32>(0.2370000034570694f, 0.1940000057220459f, 0.15399999916553497f), _S27)) * vec3<f32>((f_0.effects_0.y * (1.0f - _S29 * 0.33000001311302185f)));
    if(((f_0.gust_0.z) > 0.0f))
    {
        _S17 = ((f_0.effects_0.y) > 1.0f);
    }
    else
    {
        _S17 = false;
    }
    if(_S17)
    {
        color_1 = color_2 * (vec3<f32>(1.0f) - vec3<f32>((smoothstep(1.0f, 1.1599999666213989f, f_0.effects_0.y) * saturate(dot(color_2, vec3<f32>(0.25999999046325684f, 0.62000000476837158f, 0.11999999731779099f)) - 0.23000000417232513f))) * vec3<f32>(0.22800000011920929f, 0.17599999904632568f, 0.11100000143051147f));
    }
    else
    {
        color_1 = color_2;
    }
    const _S30 : vec3<f32> = vec3<f32>(0.25999999046325684f, 0.62000000476837158f, 0.11999999731779099f);
    var color_3 : vec3<f32> = color_1 * vec3<f32>((1.0f - street_0 * (0.068999998271465302f + 0.21600000560283661f * smoothstep(0.47999998927116394f, 2.1600000858306885f, dot(color_1, _S30)))));
    var _S31 : f32 = 1.0f - night_0;
    var _S32 : f32 = max(0.0f, max(color_3.x, max(color_3.y, color_3.z)) - 1.1790000200271606f);
    var display_0 : vec3<f32> = pow(aces_0(max(vec3<f32>(9.9999997473787516e-05f), color_3 * vec3<f32>((1.0f - _S31 * smoothstep(0.2800000011920929f, 3.7200000286102295f, f_0.anchor_0.y) * (0.38999998569488525f * _S32 / (1.7599999904632568f + _S32)))))), vec3<f32>(0.46599999070167542f));
    var lum_0 : f32 = dot(display_0, _S30);
    var clarity_0 : f32 = smoothstep(141.0f, 414.0f, f_0.anchor_0.y);
    var harbor_0 : f32 = clarity_0 * _S31;
    var display_1 : vec3<f32> = mix(vec3<f32>(lum_0), display_0, vec3<f32>((1.0180000066757202f + 0.098999999463558197f * clarity_0 - 0.15700000524520874f * harbor_0)));
    var shade_0 : f32 = 1.0f - smoothstep(0.17800000309944153f, 0.57200002670288086f, lum_0);
    var slope_0 : f32 = street_0 * (1.0f - f_0.world_0.z);
    var display_2 : vec3<f32> = ((display_1 + (display_1 - vec3<f32>(0.56199997663497925f)) * vec3<f32>((0.10899999737739563f * clarity_0 - 0.056000001728534698f * harbor_0))) * vec3<f32>(1.0180000066757202f, 1.0080000162124634f, 0.99199998378753662f) + vec3<f32>(0.0040000001899898052f, 0.0030000000260770321f, 0.008999999612569809f)) * (vec3<f32>(1.0f) + vec3<f32>(slope_0) * (vec3<f32>(-0.050999999046325684f, -0.008999999612569809f, 0.043000001460313797f) * vec3<f32>(shade_0) + vec3<f32>(0.014999999664723873f, 0.0030000000260770321f, -0.0080000003799796104f) * vec3<f32>((1.0f - shade_0))));
    var display_3 : vec3<f32> = display_2 + vec3<f32>((slope_0 * 0.075999997556209564f)) * (display_2 - vec3<f32>(0.49000000953674316f)) * vec3<f32>((1.0f - smoothstep(0.63999998569488525f, 0.98000001907348633f, lum_0))) + vec3<f32>(0.81999999284744263f, 0.43999999761581421f, 0.18000000715255737f) * vec3<f32>(f_0.effects_0.z) * vec3<f32>((0.054999999701976776f + 0.44999998807907104f * _S29));
    var display_4 : vec3<f32>;
    if((harbor_0 > 0.0f))
    {
        var _S33 : f32 = max(display_3.x, max(display_3.y, display_3.z));
        var _S34 : f32 = max(0.0f, _S33 - 0.83600002527236938f);
        display_4 = display_3 * vec3<f32>((1.0f - harbor_0 * max(0.0f, _S33 - (0.83600002527236938f + _S34 * inverseSqrt(1.0f + 39.0625f * _S34 * _S34))) / max(0.83600002527236938f, _S33)));
    }
    else
    {
        display_4 = display_3;
    }
    if(((f_0.ripple_0.w) > 0.0f))
    {
        _S17 = ((f_0.pulse_0.x) < 1.1699999570846558f);
    }
    else
    {
        _S17 = false;
    }
    if(_S17)
    {
        var _S35 : vec3<f32> = ray_0(_S13.uv_3);
        var delta_0 : f32 = length((f_0.eyeTan_0.xyz + _S35 * vec3<f32>(z_0) - f_0.ripple_0.xyz) / vec3<f32>(f_0.ripple_0.w)) - f_0.pulse_0.x;
        display_4 = display_4 + mix(vec3<f32>(1.0f, 0.83600002527236938f, 0.41299998760223389f), vec3<f32>(0.36399999260902405f, 1.0f, 0.86400002241134644f), _S27) * vec3<f32>((((1.0f - smoothstep(0.00139999995008111f, 0.0078999996185302734f, abs(delta_0))) * 0.37000000476837158f + (1.0f - smoothstep(0.012000000104308128f, 0.083999998867511749f, abs(delta_0 + 0.037000000476837158f))) * 0.11500000208616257f) * (1.0f - smoothstep(0.76999998092651367f, 1.1200000047683716f, f_0.pulse_0.x)))) * vec3<f32>((1.0f - 0.54000002145767212f * smoothstep(0.090000003576278687f, 0.33000001311302185f, abs(dot(normalize(_S35), samp_0.xyz)))));
    }
    var raw_1 : f32 = (textureSampleLevel((subject_0), (pointS_0), (_S13.uv_3), (0i)));
    if(((f_0.clean_0) < 0.5f))
    {
        _S17 = (raw_1 < 0.99998998641967773f);
    }
    else
    {
        _S17 = false;
    }
    if(_S17)
    {
        var hidden_0 : f32 = smoothstep(0.030999999493360519f, 0.11299999803304672f, (f_0.world_0.x * 0.064999997615814209f / max(9.9999997473787516e-06f, 1.0f - raw_1) - z_0) / f_0.world_0.x);
        if((hidden_0 > 0.0020000000949949026f))
        {
            var px_0 : vec2<f32> = u_1 * vec2<f32>(max(2.1099998950958252f, f_0.size_0.y * 0.002529999939724803f));
            var _S36 : vec2<f32> = vec2<f32>(px_0.x, 0.0f);
            var _S37 : vec2<f32> = vec2<f32>(0.0f, px_0.y);
            display_4 = mix(display_4, mix(vec3<f32>(1.0f, 0.78799998760223389f, 0.38899999856948853f), vec3<f32>(0.51700001955032349f, 1.0f, 0.88400000333786011f), _S27), vec3<f32>(((0.081000000238418579f + 0.027000000700354576f * sin(f_0.rightTime_0.w * 3.7400000095367432f) + step(0.99998998641967773f, max(max((textureSampleLevel((subject_0), (pointS_0), (_S13.uv_3 + _S36), (0i))), (textureSampleLevel((subject_0), (pointS_0), (_S13.uv_3 + _S37), (0i)))), max((textureSampleLevel((subject_0), (pointS_0), (_S13.uv_3 - _S36), (0i))), (textureSampleLevel((subject_0), (pointS_0), (_S13.uv_3 - _S37), (0i)))))) * 0.81199997663497925f) * hidden_0)));
        }
    }
    if(((f_0.catchUV_0.w) > 0.0f))
    {
        var offset_1 : vec2<f32> = (_S13.uv_3 - f_0.catchUV_0.xy) * f_0.catchUV_0.zw;
        var radial_0 : f32 = dot(offset_1, offset_1);
        if((radial_0 < 0.23499999940395355f))
        {
            var p_2 : vec2<f32> = offset_1 + _S28;
            var texel_0 : f32 = max(1.2100000381469727f * f_0.size_0.w, 0.0017300000181421638f) * f_0.catchUV_0.w;
            var rawPart_0 : f32 = (textureSampleLevel((targetEdge_0), (pointS_0), (p_2), (0i)));
            var _S38 : vec2<f32> = vec2<f32>(texel_0, 0.0f);
            var _S39 : vec2<f32> = vec2<f32>(0.0f, texel_0);
            var cover_0 : f32 = 0.25f * dot(step(vec4<f32>((textureSampleLevel((targetEdge_0), (pointS_0), (p_2 - _S38), (0i))), (textureSampleLevel((targetEdge_0), (pointS_0), (p_2 + _S38), (0i))), (textureSampleLevel((targetEdge_0), (pointS_0), (p_2 - _S39), (0i))), (textureSampleLevel((targetEdge_0), (pointS_0), (p_2 + _S39), (0i)))), vec4<f32>(0.99998998641967773f)), vec4<f32>(1.0f));
            var feather_0 : f32 = 1.0f - smoothstep(0.097000002861022949f, 0.23499999940395355f, radial_0);
            if((rawPart_0 < 0.99998998641967773f))
            {
                var ink_0 : f32 = saturate((1.0f - cover_0) * 2.5999999046325684f);
                display_4 = mix(display_4, mix(vec3<f32>(1.0f, 0.8399999737739563f, 0.28999999165534973f), vec3<f32>(1.0f, 0.97000002861022949f, 0.73000001907348633f), vec3<f32>(ink_0)), vec3<f32>((feather_0 * mix(0.046999998390674591f + smoothstep(0.016000000759959221f, 0.064000003039836884f, (0.064999997615814209f * f_0.world_0.x / (1.0f - rawPart_0) - z_0) / f_0.world_0.x) * (0.041000001132488251f + 0.13199999928474426f * smoothstep(0.31999999284744263f, 0.74000000953674316f, cos((offset_1.x + offset_1.y) * 135.0f))), 0.98000001907348633f, ink_0))));
            }
            else
            {
                if((cover_0 > 0.0f))
                {
                    display_4 = mix(display_4, vec3<f32>(0.2199999988079071f, 0.10499999672174454f, 0.02500000037252903f), vec3<f32>((min(0.73000001907348633f, 1.7999999523162842f * cover_0) * feather_0)));
                }
            }
        }
    }
    var _S40 : pixelOutput_0 = pixelOutput_0( vec4<f32>(display_4 + vec3<f32>(((townNoise_0(p_1.xy) - 0.5f) * 0.008500000461935997f)), 1.0f) );
    return _S40;
}

