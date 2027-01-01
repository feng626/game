diagnostic(off, derivative_uniformity);
@binding(9) @group(1) var leaves_0 : texture_2d<f32>;

@binding(2) @group(0) var tri_0 : sampler;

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
@binding(5) @group(1) var farMap_0 : texture_depth_2d;

@binding(5) @group(0) var shadowS_0 : sampler_comparison;

struct Out_0
{
     p_0 : vec4<f32>,
     wp_0 : vec3<f32>,
     normal_0 : vec3<f32>,
     uv_0 : vec2<f32>,
     color_0 : vec4<f32>,
     local_0 : vec4<f32>,
    params_0 : u32,
    cut_0 : f32,
    mark_0 : vec4<f32>,
};

fn cutFraction_0( frag_0 : Out_0) -> f32
{
    if(((frag_0.cut_0) < 0.5f))
    {
        return 0.0f;
    }
    var to_0 : vec3<f32> = f_0.anchor_0.xyz - f_0.eyeTan_0.xyz;
    var rel_0 : vec3<f32> = frag_0.wp_0 - f_0.eyeTan_0.xyz;
    var t_0 : f32 = dot(rel_0, to_0) / max(0.0099999997764825821f, dot(to_0, to_0));
    var r_0 : f32 = length(rel_0 - to_0 * vec3<f32>(t_0)) / max(0.10000000149011612f, f_0.anchor_0.w);
    var _S1 : bool;
    var face_0 : f32;
    if((frag_0.cut_0) == 1.15625f)
    {
        var _S2 : f32 = frag_0.wp_0.x;
        if((_S2 < -2.7880001068115234f))
        {
            _S1 = true;
        }
        else
        {
            _S1 = (_S2 > -2.5360000133514404f);
        }
        if(_S1)
        {
            _S1 = true;
        }
        else
        {
            _S1 = ((frag_0.wp_0.z) < 0.010999999940395355f);
        }
        if(_S1)
        {
            _S1 = true;
        }
        else
        {
            _S1 = ((frag_0.wp_0.y) > -0.21899999678134918f);
        }
        if(_S1)
        {
            return 0.0f;
        }
        var _S3 : f32 = to_0.x;
        var side_0 : f32 = f32((i32(sign((_S3)))));
        if((side_0 < 0.0f))
        {
            face_0 = -2.627500057220459f;
        }
        else
        {
            face_0 = -2.7425000667572021f;
        }
        var progress_0 : f32 = (face_0 - f_0.eyeTan_0.x) * side_0;
        var _S4 : f32 = max(abs(_S3), 0.0010000000474974513f);
        var between_0 : f32 = smoothstep(-0.17599999904632568f, -0.12200000137090683f, progress_0) * (1.0f - smoothstep(_S4, _S4 + 0.037999998778104782f, progress_0));
        if((between_0 <= 0.0f))
        {
            _S1 = true;
        }
        else
        {
            _S1 = (t_0 > 1.0549999475479126f);
        }
        if(_S1)
        {
            return 0.0f;
        }
        var inside_0 : f32 = 1.0f - smoothstep(0.018999999389052391f, 0.093000002205371857f, progress_0);
        var depth_0 : f32 = clamp(progress_0 / _S4, 0.0f, 1.0f);
        var _S5 : vec2<f32> = rel_0.yz;
        var _S6 : f32 = progress_0 * side_0;
        var _S7 : f32 = rel_0.x;
        if((_S7 >= 0.0f))
        {
            face_0 = 1.0f;
        }
        else
        {
            face_0 = -1.0f;
        }
        var w_0 : f32 = 0.16899999976158142f + 0.46500000357627869f * depth_0;
        return between_0 * max(inside_0, max(1.0f - smoothstep(0.8399999737739563f * w_0, 1.1200000047683716f * w_0, length((_S5 * vec2<f32>((_S6 / (face_0 * max(0.008999999612569809f, abs(_S7))))) - to_0.yz * vec2<f32>(depth_0)) / vec2<f32>(max(0.11999999731779099f, f_0.anchor_0.w)) * vec2<f32>(0.95999997854232788f, 1.0609999895095825f))), 1.0f - smoothstep(0.11999999731779099f, 0.40999999642372131f, t_0)));
    }
    var street_0 : f32 = smoothstep(1.190000057220459f, 2.0999999046325684f, f_0.anchor_0.w) * (1.0f - smoothstep(9.0f, 17.0f, f_0.anchor_0.w));
    var _S8 : f32 = saturate(t_0);
    var cone_0 : f32 = mix(0.67400002479553223f, 0.061999998986721039f + 0.59799998998641968f * _S8, street_0);
    var _S9 : f32 = 1.0f - smoothstep(0.19599999487400055f, 0.20999999344348907f, t_0);
    var _S10 : f32 = max((1.0f - smoothstep(cone_0, cone_0 + 0.017000000923871994f, r_0)) * (1.0f - smoothstep(0.84700000286102295f, 0.86400002241134644f, t_0)), _S9);
    if(((frag_0.cut_0) >= 1.0625f))
    {
        _S1 = ((frag_0.cut_0) <= 1.09375f);
    }
    else
    {
        _S1 = false;
    }
    if(_S1)
    {
        face_0 = mix(_S10, _S9, smoothstep(2.809999942779541f, 4.1700000762939453f, f_0.anchor_0.w));
    }
    else
    {
        face_0 = _S10;
    }
    if(((frag_0.cut_0) < 0.89999997615814209f))
    {
        var width_0 : f32 = 0.064999997615814209f + 0.24500000476837158f * _S8;
        face_0 = max(_S9, (1.0f - smoothstep(width_0, width_0 + 0.014000000432133675f, r_0)) * (1.0f - smoothstep(0.71399998664855957f, 0.75f, t_0)));
    }
    if(((frag_0.cut_0) > 1.1200000047683716f))
    {
        var aperture_0 : f32 = 0.73000001907348633f + 0.68000000715255737f * (1.0f - smoothstep(0.2800000011920929f, 0.93000000715255737f, t_0));
        if(((frag_0.cut_0) >= 1.265625f))
        {
            _S1 = ((frag_0.cut_0) <= 1.28125f);
        }
        else
        {
            _S1 = false;
        }
        var aperture_1 : f32;
        var nearCut_0 : f32;
        if(_S1)
        {
            var bank_0 : f32 = (frag_0.cut_0 - 1.265625f) * 64.0f;
            var _S11 : f32 = mix(0.10000000149011612f, 0.33899998664855957f, bank_0);
            aperture_1 = mix(0.49000000953674316f * _S8, aperture_0, bank_0);
            nearCut_0 = _S11;
        }
        else
        {
            aperture_1 = aperture_0;
            nearCut_0 = 0.33899998664855957f;
        }
        if((frag_0.cut_0) == 1.1875f)
        {
            face_0 = 0.024000000208616257f;
        }
        else
        {
            face_0 = 0.079499997198581696f;
        }
        var rim_0 : f32 = mix(face_0, 0.016000000759959221f, street_0);
        var _S12 : f32 = aperture_1 + 0.079499997198581696f;
        var _S13 : f32 = rim_0 * 0.2800000011920929f;
        var _S14 : f32 = rim_0 * 0.5899999737739563f;
        var _S15 : f32 = max((1.0f - smoothstep(_S12 - rim_0, _S12 + rim_0, r_0)) * (1.0f - smoothstep(0.99599999189376831f - _S13, 1.0199999809265137f + _S13, t_0)), 1.0f - smoothstep(nearCut_0 - _S14, nearCut_0 + _S14, t_0));
        if(((frag_0.cut_0) > 1.2899999618530273f))
        {
            var exit_0 : f32 = saturate((frag_0.cut_0 - 1.2999999523162842f) / 0.18999999761581421f);
            var room_0 : f32 = 0.35600000619888306f + 0.34099999070167542f * exit_0;
            var hole_0 : f32 = aperture_1 + 0.082000002264976501f + 0.75f * exit_0;
            face_0 = max(1.0f - smoothstep(room_0, room_0 + 0.012000000104308128f, t_0), (1.0f - smoothstep(hole_0, hole_0 + 0.0060000000521540642f, r_0)) * (1.0f - smoothstep(0.99199998378753662f, 1.0140000581741333f, t_0)));
        }
        else
        {
            face_0 = _S15;
        }
    }
    var leafKind_0 : u32 = ((frag_0.params_0) & (u32(255)));
    if((frag_0.cut_0) == 1.0f)
    {
        if(leafKind_0 == u32(30))
        {
            _S1 = true;
        }
        else
        {
            _S1 = leafKind_0 == u32(17);
        }
    }
    else
    {
        _S1 = false;
    }
    if(_S1)
    {
        face_0 = saturate(face_0 + (face_0 - 0.5f) * (1.6499999761581421f * street_0 * saturate((1.4500000476837158f - 1.8500000238418579f * t_0) * (f_0.size_0.y / 648.0f))));
    }
    if((frag_0.cut_0) == 1.21875f)
    {
        _S1 = ((frag_0.wp_0.z) < (f_0.anchor_0.z - 0.039999999105930328f * f_0.anchor_0.w));
    }
    else
    {
        _S1 = false;
    }
    if(_S1)
    {
        face_0 = 0.0f;
    }
    return face_0;
}

fn coverageMask_0( frag_1 : Out_0) -> u32
{
    if(((frag_1.cut_0) < 0.5f))
    {
        return u32(4294967295);
    }
    var amount_0 : f32 = cutFraction_0(frag_1);
    var _S16 : bool;
    if(((frag_1.cut_0) >= 1.0625f))
    {
        _S16 = ((frag_1.cut_0) < 1.09375f);
    }
    else
    {
        _S16 = false;
    }
    var fade_0 : f32;
    if(_S16)
    {
        fade_0 = (1.09375f - frag_1.cut_0) * 32.0f;
    }
    else
    {
        if(((frag_1.cut_0) > 1.0f))
        {
            _S16 = ((frag_1.cut_0) < 1.03125f);
        }
        else
        {
            _S16 = false;
        }
        if(_S16)
        {
            fade_0 = (1.03125f - frag_1.cut_0) * 32.0f;
        }
        else
        {
            fade_0 = 0.0f;
        }
    }
    var _S17 : f32 = min(1.0f - fade_0, 0.5f + (0.5f - amount_0) * (0.5f / clamp(0.8399999737739563f * (fwidth((amount_0))), 0.043000001460313797f, 0.46000000834465027f)));
    var _S18 : u32;
    if((_S17 >= 0.5f))
    {
        _S18 = u32(1);
    }
    else
    {
        _S18 = u32(0);
    }
    var _S19 : u32;
    if((_S17 > 0.125f))
    {
        _S19 = u32(2);
    }
    else
    {
        _S19 = u32(0);
    }
    var _S20 : u32 = (_S18 | (_S19));
    if((_S17 > 0.875f))
    {
        _S18 = u32(4);
    }
    else
    {
        _S18 = u32(0);
    }
    var _S21 : u32 = (_S20 | (_S18));
    if((_S17 > 0.37999999523162842f))
    {
        _S18 = u32(8);
    }
    else
    {
        _S18 = u32(0);
    }
    var mask_0 : u32 = (_S21 | (_S18));
    if((_S17 >= 1.0f))
    {
        _S18 = u32(4294967295);
    }
    else
    {
        _S18 = mask_0;
    }
    return _S18;
}

fn shadowUv_0( mat_0 : mat4x4<f32>,  p_1 : vec3<f32>) -> vec3<f32>
{
    return (((mat_0) * (vec4<f32>(p_1, 1.0f)))).xyz * vec3<f32>(0.5f, -0.5f, 1.0f) + vec3<f32>(0.5f, 0.5f, 0.0f);
}

fn boundary_0( q_0 : vec3<f32>) -> f32
{
    var _S22 : f32 = q_0.x;
    var _S23 : f32 = q_0.y;
    return min(min(_S22, 1.0f - _S22), min(_S23, 1.0f - _S23));
}

fn subjectDistance_0( d_0 : f32,  lens_0 : f32,  large_0 : f32) -> f32
{
    return max(0.059999998658895493f, d_0 - 0.91100001335144043f * lens_0 * large_0 * (1.0f - 0.41999998688697815f * smoothstep(lens_0 * 0.87000000476837158f, lens_0 * 1.2200000286102295f + 63.0f, d_0)));
}

fn lensDepth_0( z_0 : f32) -> f32
{
    return 1.0f / max(z_0, 0.0010000000474974513f);
}

struct CutPixel_0
{
    @location(0) hdr_0 : vec4<f32>,
    @location(1) aux_0 : vec4<f32>,
    @builtin(sample_mask) visible_0 : u32,
};

fn CutPixel_x24init_0( hdr_1 : vec4<f32>,  aux_1 : vec4<f32>,  visible_1 : u32) -> CutPixel_0
{
    var _S24 : CutPixel_0;
    _S24.hdr_0 = hdr_1;
    _S24.aux_0 = aux_1;
    _S24.visible_0 = visible_1;
    return _S24;
}

struct pixelInput_0
{
    @location(0) wp_1 : vec3<f32>,
    @location(1) normal_1 : vec3<f32>,
    @location(2) uv_1 : vec2<f32>,
    @location(3) color_1 : vec4<f32>,
    @location(4) local_1 : vec4<f32>,
    @interpolate(flat) @location(5) params_1 : u32,
    @interpolate(flat) @location(6) cut_1 : f32,
    @interpolate(flat) @location(7) mark_1 : vec4<f32>,
};

@fragment
fn leafCluster( _S25 : pixelInput_0, @builtin(position) p_2 : vec4<f32>) -> CutPixel_0
{
    var _S26 : Out_0 = Out_0( p_2, _S25.wp_1, _S25.normal_1, _S25.uv_1, _S25.color_1, _S25.local_1, _S25.params_1, _S25.cut_1, _S25.mark_1 );
    var dx_0 : vec2<f32> = dpdx(_S25.uv_1);
    var dy_0 : vec2<f32> = dpdy(_S25.uv_1);
    var samp_0 : vec4<f32> = (textureSample((leaves_0), (tri_0), (_S25.uv_1)));
    var mask_1 : u32 = coverageMask_0(_S26);
    var _S27 : f32 = samp_0.w;
    var _S28 : bool;
    if((_S27 < 0.32300001382827759f))
    {
        _S28 = true;
    }
    else
    {
        _S28 = bool(select(u32(0), u32(1), !bool(mask_1)));
    }
    if(_S28)
    {
        discard;
    }
    var rgb_0 : vec3<f32> = mix(samp_0.xyz / vec3<f32>(max(0.12999999523162842f, _S27)), vec3<f32>(0.30899998545646667f, 0.40099999308586121f, 0.093999996781349182f), vec3<f32>((smoothstep(5.999999848427251e-05f, 0.00057999999262392521f, abs(dx_0.x * dy_0.y - dx_0.y * dy_0.x)) * (0.23000000417232513f + 0.15000000596046448f * (1.0f - _S27)))));
    var n_0 : vec3<f32> = normalize(_S25.normal_1);
    var incident_0 : f32 = dot(n_0, f_0.sunlight_0.xyz);
    var sun_0 : f32 = smoothstep(-0.11999999731779099f, 0.9100000262260437f, incident_0);
    var sight_0 : vec3<f32> = _S25.wp_1 - f_0.eyeTan_0.xyz;
    var z_1 : f32 = dot(sight_0, f_0.directionAspect_0.xyz);
    var sh_0 : vec3<f32> = shadowUv_0(mat4x4<f32>(f_0.farLight_0.data_0[i32(0)][i32(0)], f_0.farLight_0.data_0[i32(0)][i32(1)], f_0.farLight_0.data_0[i32(0)][i32(2)], f_0.farLight_0.data_0[i32(0)][i32(3)], f_0.farLight_0.data_0[i32(1)][i32(0)], f_0.farLight_0.data_0[i32(1)][i32(1)], f_0.farLight_0.data_0[i32(1)][i32(2)], f_0.farLight_0.data_0[i32(1)][i32(3)], f_0.farLight_0.data_0[i32(2)][i32(0)], f_0.farLight_0.data_0[i32(2)][i32(1)], f_0.farLight_0.data_0[i32(2)][i32(2)], f_0.farLight_0.data_0[i32(2)][i32(3)], f_0.farLight_0.data_0[i32(3)][i32(0)], f_0.farLight_0.data_0[i32(3)][i32(1)], f_0.farLight_0.data_0[i32(3)][i32(2)], f_0.farLight_0.data_0[i32(3)][i32(3)]), _S25.wp_1);
    var _S29 : f32 = sh_0.z;
    var _S30 : f32 = min(boundary_0(sh_0), min(_S29, 1.0f - _S29));
    var shade_0 : f32;
    var sun_1 : f32;
    if((_S30 > 0.0f))
    {
        var shade_1 : f32 = (1.0f - (textureSampleCompareLevel((farMap_0), (shadowS_0), (sh_0.xy), (_S29 - 0.0010000000474974513f)))) * smoothstep(0.0f, 0.037999998778104782f, _S30);
        var sun_2 : f32 = sun_0 * (1.0f - 0.47999998927116394f * shade_1);
        shade_0 = shade_1;
        sun_1 = sun_2;
    }
    else
    {
        shade_0 = 0.0f;
        sun_1 = sun_0;
    }
    var _S31 : vec3<f32> = vec3<f32>(1.0f);
    var color_2 : vec3<f32> = pow(clamp(rgb_0 * _S25.color_1.xyz * vec3<f32>(1.1200000047683716f, 1.0099999904632568f, 1.6100000143051147f), vec3<f32>(0.0010000000474974513f), _S31), vec3<f32>(2.2000000476837158f));
    var sky_0 : f32 = saturate(0.5f + 0.5f * n_0.z);
    var _S32 : f32 = max(0.0f, dot(sight_0, f_0.sunlight_0.xyz));
    var _S33 : vec3<f32> = vec3<f32>(_S25.color_1.w);
    var hdr_2 : vec3<f32> = (color_2 * mix(vec3<f32>(0.5899999737739563f, 0.68000000715255737f, 0.82999998331069946f) + vec3<f32>(sky_0) * vec3<f32>(0.18000000715255737f, 0.17000000178813934f, 0.15999999642372131f), vec3<f32>(1.6299999952316284f, 1.4600000381469727f, 1.1599999666213989f), vec3<f32>(sun_1)) + color_2 * vec3<f32>(0.8619999885559082f, 0.69499999284744263f, 0.15399999916553497f) * vec3<f32>((saturate(1.5700000524520874f * _S32 * _S32 / max(0.0010000000474974513f, dot(sight_0, sight_0)) - 0.52999997138977051f) * ((1.0f - 0.63999998569488525f * _S27) * saturate(0.18000000715255737f - incident_0)) * (1.0f - shade_0) * (1.0f - f_0.sunlight_0.w))) + vec3<f32>(0.15000000596046448f, 0.31000000238418579f, 0.40000000596046448f) * vec3<f32>((min(color_2.y, 0.016000000759959221f) * (1.0f - sun_1)))) * _S33;
    var tip_0 : f32 = saturate(0.27000001072883606f + 0.62999999523162842f * sky_0 - 0.54000002145767212f * shade_0);
    var hdr_3 : vec3<f32> = hdr_2 * (vec3<f32>(0.94700002670288086f, 0.96299999952316284f, 1.090999960899353f) + vec3<f32>(0.061999998986721039f, 0.028999999165534973f, -0.054000001400709152f) * vec3<f32>(tip_0)) * vec3<f32>((1.0f / (1.0f + 0.52999997138977051f * max(0.0f, hdr_2.y - 0.3190000057220459f)))) + vec3<f32>(0.0080000003799796104f, 0.017999999225139618f, 0.023000000044703484f) * vec3<f32>((1.0f - tip_0)) * _S33;
    var _S34 : f32 = max(z_1 - 0.75f, 0.0f);
    var path_0 : f32 = _S34 * (1.0f - 0.51999998092651367f * f_0.effects_0.w);
    var ridge_0 : f32 = smoothstep(116.0f, 354.0f, z_1);
    var extra_0 : f32 = 0.28200000524520874f * ridge_0;
    const air_0 : vec3<f32> = vec3<f32>(0.42100000381469727f, 0.69700002670288086f, 0.87000000476837158f);
    var bay_0 : f32 = smoothstep(148.0f, 364.0f, f_0.anchor_0.y);
    var large_1 : f32 = smoothstep(12.0f, 51.0f, f_0.world_0.x);
    var coast_0 : f32 = bay_0 * large_1 * (1.0f - f_0.sunlight_0.w);
    var path_1 : f32;
    var extra_1 : f32;
    var air_1 : vec3<f32>;
    if((coast_0 > 0.0f))
    {
        var land_0 : f32 = subjectDistance_0(_S34, length(f_0.eyeTan_0.xyz - f_0.anchor_0.xyz), large_1) * (1.0f - 0.61500000953674316f * f_0.effects_0.w);
        var _S35 : f32 = mix(extra_0, (0.22200000286102295f - 0.15600000321865082f * bay_0) * smoothstep(169.0f, 371.0f, land_0), 0.88999998569488525f * coast_0);
        var _S36 : vec3<f32> = mix(air_0, mix(vec3<f32>(0.40099999308586121f, 0.61799997091293335f, 0.85900002717971802f), vec3<f32>(0.37900000810623169f, 0.45600000023841858f, 0.54500001668930054f), vec3<f32>(f_0.effects_0.w)), vec3<f32>((0.9100000262260437f * coast_0)));
        path_1 = mix(path_0, land_0, coast_0);
        extra_1 = _S35;
        air_1 = _S36;
    }
    else
    {
        path_1 = path_0;
        extra_1 = extra_0;
        air_1 = air_0;
    }
    var mist_0 : f32 = 1.0f - exp(- path_1 * (0.0031099999323487282f - 0.00177800003439188f * smoothstep(1.0f, 18.0f, f_0.world_0.x)));
    var mist_1 : f32 = mist_0 + extra_1 * (1.0f - mist_0);
    return CutPixel_x24init_0(vec4<f32>(mix(hdr_3 * mix(_S31, vec3<f32>(0.068999998271465302f, 0.11100000143051147f, 0.22800000011920929f), vec3<f32>(f_0.sunlight_0.w)), mix(air_1, vec3<f32>(0.018999999389052391f, 0.030999999493360519f, 0.078000001609325409f), vec3<f32>(f_0.sunlight_0.w)), vec3<f32>((mist_1 - 0.30000001192092896f * (smoothstep(64.0f, 92.0f, min(f_0.anchor_0.y, _S25.wp_1.y)) * (1.0f - smoothstep(216.0f, 330.0f, f_0.anchor_0.y))) * (1.0f - f_0.sunlight_0.w) * (smoothstep(46.0f, 139.0f, z_1) * (1.0f - ridge_0 * ridge_0)) * mist_1 * (1.0f - mist_1)))), lensDepth_0(z_1)), vec4<f32>(n_0, z_1), mask_1);
}

