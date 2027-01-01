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
@binding(2) @group(0) var tri_0 : sampler;

@binding(6) @group(0) var prints_0 : sampler;

@binding(4) @group(0) var pointS_0 : sampler;

@binding(5) @group(0) var shadowS_0 : sampler_comparison;

@binding(3) @group(0) var lin_0 : sampler;

@binding(0) @group(1) var hi_0 : texture_2d_array<f32>;

@binding(1) @group(1) var hn_0 : texture_2d_array<f32>;

@binding(2) @group(1) var low_0 : texture_2d_array<f32>;

@binding(3) @group(1) var ln_0 : texture_2d_array<f32>;

@binding(4) @group(1) var closeMap_0 : texture_depth_2d;

@binding(5) @group(1) var cityMap_0 : texture_depth_2d;

@binding(6) @group(1) var movers_0 : texture_depth_2d;

@binding(7) @group(1) var streetMap_0 : texture_depth_2d;

@binding(13) @group(1) var skyMap_0 : texture_depth_2d;

@binding(8) @group(1) var letters_0 : texture_2d<f32>;

@binding(10) @group(1) var mirror_0 : texture_2d<f32>;

@binding(11) @group(1) var poster_0 : texture_2d<f32>;

@binding(12) @group(1) var moviePrint_0 : texture_2d<f32>;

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

fn linedPane_0( params_0 : u32) -> bool
{
    return ((params_0 & (u32(16777215)))) == u32(1207574);
}

fn printField_0( uv_0 : vec2<f32>) -> vec3<f32>
{
    var number_0 : f32 = floor(uv_0.x * 0.5f + 9.9999997473787516e-05f);
    return vec3<f32>(saturate(uv_0 - vec2<f32>(number_0 * 2.0f, 0.0f)), number_0);
}

fn revealWeight_0( q_0 : vec2<f32>,  span_0 : f32) -> f32
{
    var _S2 : vec2<f32> = vec2<f32>(0.5f);
    var d_0 : vec2<f32> = _S2 - abs(q_0 - _S2);
    return smoothstep(-0.0060000000521540642f, 0.059000000357627869f + min(0.043999999761581421f, span_0 * 0.31000000238418579f), min(d_0.x, d_0.y));
}

fn distantPane_0( params_1 : u32) -> bool
{
    return params_1 == u32(3540033036);
}

fn sodaGlass_0( params_2 : u32) -> bool
{
    return ((params_2 & (u32(16777215)))) == u32(668944);
}

fn texSize_0( t_0 : texture_2d<f32>) -> vec2<u32>
{
    var w_0 : u32;
    var h_0 : u32;
    {var dim = textureDimensions((t_0));((w_0)) = dim.x;((h_0)) = dim.y;};
    return vec2<u32>(w_0, h_0);
}

fn speakerCloth_0( params_3 : u32) -> bool
{
    return ((params_3 & (u32(16777215)))) == u32(43807);
}

fn townNoise_0( p_0 : vec2<f32>) -> f32
{
    var p3_0 : vec3<f32> = fract(p_0.xyx * vec3<f32>(0.1031000018119812f));
    var p3_1 : vec3<f32> = p3_0 + vec3<f32>(dot(p3_0, p3_0.yzx + vec3<f32>(33.330001831054688f)));
    return fract((p3_1.x + p3_1.y) * p3_1.z);
}

fn riverNoise_0( p_1 : vec2<f32>) -> f32
{
    var cell_0 : vec2<f32> = floor(p_1);
    var x_0 : vec2<f32> = fract(p_1);
    var x_1 : vec2<f32> = x_0 * x_0 * (vec2<f32>(3.0f) - vec2<f32>(2.0f) * x_0);
    var _S3 : f32 = x_1.x;
    return mix(mix(townNoise_0(cell_0), townNoise_0(cell_0 + vec2<f32>(1.0f, 0.0f)), _S3), mix(townNoise_0(cell_0 + vec2<f32>(0.0f, 1.0f)), townNoise_0(cell_0 + vec2<f32>(1.0f, 1.0f)), _S3), x_1.y);
}

fn bump_0( N_0 : vec3<f32>,  dp1_0 : vec3<f32>,  dp2_0 : vec3<f32>,  d1_0 : vec2<f32>,  d2_0 : vec2<f32>,  grad_0 : vec2<f32>,  strength_0 : f32) -> vec3<f32>
{
    var u_0 : vec3<f32> = cross(dp2_0, N_0);
    var v_0 : vec3<f32> = cross(N_0, dp1_0);
    var T_0 : vec3<f32> = u_0 * vec3<f32>(d1_0.x) + v_0 * vec3<f32>(d2_0.x);
    var B_0 : vec3<f32> = u_0 * vec3<f32>(d1_0.y) + v_0 * vec3<f32>(d2_0.y);
    return normalize(N_0 + (T_0 * vec3<f32>(grad_0.x) - B_0 * vec3<f32>(grad_0.y)) * vec3<f32>(inverseSqrt(max(9.99999982451670044e-15f, max(dot(T_0, T_0), dot(B_0, B_0))))) * vec3<f32>(strength_0));
}

fn teaSprig_0( st_0 : vec2<f32>,  blur_0 : f32) -> f32
{
    var seed_0 : f32 = townNoise_0(floor(st_0) + vec2<f32>(3.0f, 17.0f));
    var _S4 : vec2<f32> = vec2<f32>(0.5f);
    var _S5 : vec2<f32> = fract(st_0) - _S4;
    var lip_0 : f32 = saturate(8.0f * (0.5f - max(abs(_S5.x), abs(_S5.y))));
    var bud_0 : f32 = fract(seed_0 * 4.6500000953674316f);
    var q_1 : vec2<f32> = _S5 + vec2<f32>(0.51599997282028198f) * (abs(vec2<f32>(bud_0, seed_0) - _S4) - vec2<f32>(0.25f));
    q_1[i32(1)] = q_1[i32(1)] * 1.1100000143051147f;
    var turn_0 : f32 = (seed_0 - 0.5f) * 2.7179999351501465f;
    var _S6 : f32 = cos(turn_0);
    var _S7 : f32 = sin(turn_0);
    var _S8 : f32 = dot(q_1, vec2<f32>(_S6, _S7));
    var leaf_0 : vec2<f32> = vec2<f32>(_S8, dot(q_1, vec2<f32>(- _S7, _S6)));
    leaf_0[i32(1)] = leaf_0[i32(1)] + (0.27000001072883606f * _S8 * _S8 - 0.023000000044703484f);
    return mix(0.84700000286102295f, 0.56000000238418579f + 0.32199999690055847f * bud_0 + 0.33000001311302185f * smoothstep(-0.10899999737739563f - blur_0, 0.10899999737739563f + blur_0, leaf_0.y) + 0.18999999761581421f * leaf_0.x, (1.0f - smoothstep(0.24300000071525574f - blur_0, 0.24300000071525574f + blur_0, abs(leaf_0.y) + leaf_0.x * leaf_0.x * (1.3999999761581421f - 0.4699999988079071f * seed_0))) * lip_0);
}

fn sodaGaps_0( state_0 : vec2<f32>) -> vec2<f32>
{
    return clamp((state_0 - vec2<f32>(1.0f, 0.0f)) * vec2<f32>(1.3250000476837158f) - vec2<f32>(0.00050000002374872565f), vec2<f32>(0.0f), vec2<f32>(1.2999999523162842f));
}

fn sodaVolume_0( p_2 : vec3<f32>,  gap_0 : vec2<f32>) -> f32
{
    var _S9 : f32 = p_2.y;
    var _S10 : f32 = p_2.x;
    var _S11 : f32 = p_2.z;
    var travel_0 : vec2<f32> = saturate(vec2<f32>(0.5f) - vec2<f32>(9.0f) * max(abs(vec2<f32>(_S9 + 2.3450000286102295f, _S10 - 3.6630001068115234f)) - vec2<f32>(0.70399999618530273f, 0.56800001859664917f), vec2<f32>(_S11) - gap_0)) * saturate(vec2<f32>(17.0f) * gap_0);
    return smoothstep(2.684999942779541f, 2.7425000667572021f + 0.28400000929832458f * travel_0.x, _S10) * smoothstep(0.0f, 0.1809999942779541f + 0.30399999022483826f * travel_0.y, -0.086999997496604919f - _S9) * (1.0f - smoothstep(3.1019999980926514f, 3.1600000858306885f, _S11));
}

fn sodaSun_0( p_3 : vec3<f32>,  L_0 : vec3<f32>,  lift_0 : f32) -> f32
{
    var _S12 : bool;
    if((lift_0 <= 0.0f))
    {
        _S12 = true;
    }
    else
    {
        _S12 = ((L_0.y) <= 0.0099999997764825821f);
    }
    if(_S12)
    {
        return 0.0f;
    }
    var slope_0 : vec2<f32> = L_0.xz / vec2<f32>(L_0.y);
    var _S13 : f32 = p_3.y;
    var q_2 : vec2<f32> = p_3.xz + slope_0 * vec2<f32>((-0.086999997496604919f - _S13));
    var jambX_0 : vec2<f32> = vec2<f32>((q_2.x - 3.6630001068115234f)) + vec2<f32>(max(-0.1809999942779541f, _S13 + 0.086999997496604919f), 0.18899999558925629f) * vec2<f32>(slope_0.x);
    var _S14 : f32 = q_2.y;
    return saturate(55.0f * lift_0) * (1.0f - smoothstep(0.0f, 0.035000000149011612f, max(max(abs(jambX_0.x), abs(jambX_0.y)) - 0.56800001859664917f, max(_S14 - lift_0, _S14 + 0.18899999558925629f * slope_0.y - 1.2999999523162842f))));
}

fn shadowUv_0( mat_0 : mat4x4<f32>,  p_4 : vec3<f32>) -> vec3<f32>
{
    return (((mat_0) * (vec4<f32>(p_4, 1.0f)))).xyz * vec3<f32>(0.5f, -0.5f, 1.0f) + vec3<f32>(0.5f, 0.5f, 0.0f);
}

fn boundary_0( q_3 : vec3<f32>) -> f32
{
    var _S15 : f32 = q_3.x;
    var _S16 : f32 = q_3.y;
    return min(min(_S15, 1.0f - _S15), min(_S16, 1.0f - _S16));
}

fn depthSize_0( t_1 : texture_depth_2d) -> vec2<u32>
{
    var w_1 : u32;
    var h_1 : u32;
    {var dim = textureDimensions((t_1));((w_1)) = dim.x;((h_1)) = dim.y;};
    return vec2<u32>(w_1, h_1);
}

fn lightAccess_0( tex_0 : texture_depth_2d,  q_4 : vec3<f32>,  bias_0 : f32,  radius_0 : f32,  tilt_0 : vec2<f32>) -> f32
{
    var _S17 : vec2<u32> = depthSize_0(tex_0);
    var d_1 : vec2<f32> = vec2<f32>(radius_0) / vec2<f32>(f32(_S17.x), f32(_S17.y));
    var depth_0 : f32 = q_4.z - bias_0;
    const u_1 : vec2<f32> = vec2<f32>(0.27000001072883606f, 0.8399999737739563f);
    const v_1 : vec2<f32> = vec2<f32>(0.8399999737739563f, -0.27000001072883606f);
    var du_0 : f32 = dot(tilt_0, u_1);
    var dv_0 : f32 = dot(tilt_0, v_1);
    var _S18 : vec2<f32> = q_4.xy;
    var _S19 : vec2<f32> = d_1 * u_1;
    var _S20 : vec2<f32> = d_1 * v_1;
    return ((textureSampleCompareLevel((tex_0), (shadowS_0), (_S18 + _S19), (depth_0 + du_0))) + (textureSampleCompareLevel((tex_0), (shadowS_0), (_S18 + _S20), (depth_0 + dv_0))) + (textureSampleCompareLevel((tex_0), (shadowS_0), (_S18 - _S19), (depth_0 - du_0))) + (textureSampleCompareLevel((tex_0), (shadowS_0), (_S18 - _S20), (depth_0 - dv_0))) + (textureSampleCompareLevel((tex_0), (shadowS_0), (_S18), (depth_0))) * 1.4500000476837158f) / 5.4499998092651367f;
}

fn lightAccess_1( tex_1 : texture_depth_2d,  q_5 : vec3<f32>,  bias_1 : f32,  radius_1 : f32) -> f32
{
    return lightAccess_0(tex_1, q_5, bias_1, radius_1, vec2<f32>(0.0f));
}

fn softDay_0( tex_2 : texture_depth_2d,  q_6 : vec3<f32>,  bias_2 : f32,  base_0 : f32,  plane_0 : vec2<f32>,  units_0 : f32,  disk_0 : f32) -> f32
{
    const a_0 : vec2<f32> = vec2<f32>(1.5099999904632568f, 1.0800000429153442f);
    const b_0 : vec2<f32> = vec2<f32>(-1.0800000429153442f, 1.5099999904632568f);
    var slope_1 : vec2<f32> = plane_0 / vec2<f32>(units_0);
    var _S21 : vec2<f32> = q_6.xy;
    var _S22 : vec2<f32> = vec2<f32>((1.0f / f32(depthSize_0(tex_2).x)));
    var _S23 : vec2<f32> = a_0 * _S22;
    var _S24 : vec2<f32> = b_0 * _S22;
    var tilt_1 : vec2<f32> = vec2<f32>(dot(slope_1, a_0), dot(slope_1, b_0));
    var _S25 : f32 = q_6.z - bias_2;
    var gaps_0 : vec4<f32> = vec4<f32>(_S25) - vec4<f32>((textureSampleLevel((tex_2), (pointS_0), (_S21 + _S23), (0i))), (textureSampleLevel((tex_2), (pointS_0), (_S21 + _S24), (0i))), (textureSampleLevel((tex_2), (pointS_0), (_S21 - _S23), (0i))), (textureSampleLevel((tex_2), (pointS_0), (_S21 - _S24), (0i)))) + vec4<f32>(tilt_1, - tilt_1);
    var span_1 : f32 = max(0.0f, max(max(gaps_0.x, gaps_0.y), max(gaps_0.z, gaps_0.w))) * units_0 * disk_0;
    if((span_1 <= 0.86000001430511475f))
    {
        return lightAccess_1(tex_2, q_6, bias_2, base_0);
    }
    var amount_0 : f32 = smoothstep(0.86000001430511475f, 3.3599998950958252f, span_1);
    var _S26 : f32 = mix(base_0, 3.2200000286102295f, amount_0);
    var inner_0 : f32 = mix(base_0, 1.5399999618530273f, amount_0);
    var follow_0 : vec2<f32> = slope_1 * vec2<f32>((0.88999998569488525f * amount_0));
    var core_0 : f32 = lightAccess_0(tex_2, q_6, bias_2, inner_0, follow_0 * vec2<f32>(inner_0));
    var _S27 : array<vec2<f32>, i32(4)> = array<vec2<f32>, i32(4)>( vec2<f32>(0.98900002241134644f, 0.14800000190734863f), vec2<f32>(0.59799998998641968f, 0.80400002002716064f), vec2<f32>(-0.14800000190734863f, 0.98900002241134644f), vec2<f32>(-0.80400002002716064f, 0.59799998998641968f) );
    var i_0 : i32 = i32(0);
    var skirt_0 : f32 = 0.0f;
    loop
    {
        if((i_0 < i32(4)))
        {
        }
        else
        {
            break;
        }
        var offset_1 : vec2<f32> = _S27[i_0] * vec2<f32>(_S26);
        var dz_0 : f32 = dot(follow_0, offset_1);
        var _S28 : vec2<f32> = _S22 * offset_1;
        var skirt_1 : f32 = skirt_0 + (textureSampleCompareLevel((tex_2), (shadowS_0), (_S21 + _S28), (_S25 + dz_0))) + (textureSampleCompareLevel((tex_2), (shadowS_0), (_S21 - _S28), (_S25 - dz_0)));
        i_0 = i_0 + i32(1);
        skirt_0 = skirt_1;
    }
    return mix(core_0, skirt_0 * 0.125f, 0.56199997663497925f * amount_0);
}

fn sunShadow_0( p_5 : vec3<f32>,  n_0 : vec3<f32>,  nl_0 : f32,  nearTex_0 : texture_depth_2d,  farTex_0 : texture_depth_2d,  moveTex_0 : texture_depth_2d,  streetTex_0 : texture_depth_2d,  kind_0 : u32) -> f32
{
    var slope_2 : f32 = 1.0f - nl_0;
    var near_0 : vec3<f32> = shadowUv_0(mat4x4<f32>(f_0.nearLight_0.data_0[i32(0)][i32(0)], f_0.nearLight_0.data_0[i32(0)][i32(1)], f_0.nearLight_0.data_0[i32(0)][i32(2)], f_0.nearLight_0.data_0[i32(0)][i32(3)], f_0.nearLight_0.data_0[i32(1)][i32(0)], f_0.nearLight_0.data_0[i32(1)][i32(1)], f_0.nearLight_0.data_0[i32(1)][i32(2)], f_0.nearLight_0.data_0[i32(1)][i32(3)], f_0.nearLight_0.data_0[i32(2)][i32(0)], f_0.nearLight_0.data_0[i32(2)][i32(1)], f_0.nearLight_0.data_0[i32(2)][i32(2)], f_0.nearLight_0.data_0[i32(2)][i32(3)], f_0.nearLight_0.data_0[i32(3)][i32(0)], f_0.nearLight_0.data_0[i32(3)][i32(1)], f_0.nearLight_0.data_0[i32(3)][i32(2)], f_0.nearLight_0.data_0[i32(3)][i32(3)]), p_5 + n_0 * vec3<f32>((0.001449999981559813f * slope_2 + 0.00047999998787418008f)) * vec3<f32>(f_0.world_0.w));
    var _S29 : f32 = boundary_0(near_0);
    var _S30 : f32 = near_0.z;
    var wide_0 : bool;
    if((_S30 < 0.0f))
    {
        wide_0 = true;
    }
    else
    {
        wide_0 = (_S30 > 1.0f);
    }
    var nearEdge_0 : f32;
    if(wide_0)
    {
        nearEdge_0 = -1.0f;
    }
    else
    {
        nearEdge_0 = _S29;
    }
    if(((f_0.optics_0.w) > 1.5f))
    {
        wide_0 = (nl_0 > 0.18999999761581421f);
    }
    else
    {
        wide_0 = false;
    }
    var _S31 : vec2<f32> = vec2<f32>(0.0f);
    var plane_1 : vec2<f32>;
    if(wide_0)
    {
        var L_1 : vec3<f32> = f_0.sunlight_0.xyz;
        plane_1 = vec2<f32>(L_1.x * n_0.y - L_1.y * n_0.x, L_1.z * nl_0 - n_0.z) * vec2<f32>((f_0.sunDisk_0.z / nl_0));
    }
    else
    {
        plane_1 = _S31;
    }
    var a_1 : f32;
    if((nearEdge_0 > 0.0f))
    {
        var bias_3 : f32 = 7.0000001869630069e-05f + 0.00011999999696854502f * slope_2;
        if(wide_0)
        {
            a_1 = softDay_0(nearTex_0, near_0, bias_3, 1.1200000047683716f, plane_1, f_0.sunDisk_0.x, f_0.sunDisk_0.w);
        }
        else
        {
            a_1 = lightAccess_1(nearTex_0, near_0, bias_3, 1.1200000047683716f);
        }
    }
    else
    {
        a_1 = 1.0f;
    }
    var solidBand_0 : bool;
    var cast_0 : f32;
    if((nearEdge_0 < 0.034000001847743988f))
    {
        var far_0 : vec3<f32> = shadowUv_0(mat4x4<f32>(f_0.farLight_0.data_0[i32(0)][i32(0)], f_0.farLight_0.data_0[i32(0)][i32(1)], f_0.farLight_0.data_0[i32(0)][i32(2)], f_0.farLight_0.data_0[i32(0)][i32(3)], f_0.farLight_0.data_0[i32(1)][i32(0)], f_0.farLight_0.data_0[i32(1)][i32(1)], f_0.farLight_0.data_0[i32(1)][i32(2)], f_0.farLight_0.data_0[i32(1)][i32(3)], f_0.farLight_0.data_0[i32(2)][i32(0)], f_0.farLight_0.data_0[i32(2)][i32(1)], f_0.farLight_0.data_0[i32(2)][i32(2)], f_0.farLight_0.data_0[i32(2)][i32(3)], f_0.farLight_0.data_0[i32(3)][i32(0)], f_0.farLight_0.data_0[i32(3)][i32(1)], f_0.farLight_0.data_0[i32(3)][i32(2)], f_0.farLight_0.data_0[i32(3)][i32(3)]), p_5 + n_0 * vec3<f32>((0.008999999612569809f * slope_2 + 0.0020000000949949026f)) * vec3<f32>(max(1.0f, f_0.world_0.w * 0.64499998092651367f)));
        var bias_4 : f32 = 0.0001900000061141327f + 0.00033000000985339284f * slope_2;
        if(kind_0 == u32(12))
        {
            solidBand_0 = ((f_0.world_0.x) < 22.0f);
        }
        else
        {
            solidBand_0 = false;
        }
        var _S32 : bool;
        if((kind_0 >= u32(1)))
        {
            _S32 = (kind_0 <= u32(4));
        }
        else
        {
            _S32 = false;
        }
        if(_S32)
        {
            _S32 = true;
        }
        else
        {
            _S32 = kind_0 == u32(7);
        }
        if(_S32)
        {
            _S32 = true;
        }
        else
        {
            _S32 = kind_0 == u32(9);
        }
        if(_S32)
        {
            _S32 = true;
        }
        else
        {
            _S32 = kind_0 == u32(11);
        }
        if(_S32)
        {
            solidBand_0 = true;
        }
        var tilt_2 : vec2<f32>;
        if(solidBand_0)
        {
            var L_2 : vec3<f32> = f_0.sunlight_0.xyz;
            tilt_2 = vec2<f32>(L_2.x * n_0.y - L_2.y * n_0.x, L_2.z * nl_0 - n_0.z) * vec2<f32>((bias_4 * saturate((0.54000002145767212f - nl_0) * 2.4000000953674316f)));
        }
        else
        {
            tilt_2 = _S31;
        }
        if(((boundary_0(far_0)) > 0.0f))
        {
            solidBand_0 = ((far_0.z) > 0.0f);
        }
        else
        {
            solidBand_0 = false;
        }
        if(solidBand_0)
        {
            solidBand_0 = ((far_0.z) < 1.0f);
        }
        else
        {
            solidBand_0 = false;
        }
        if(solidBand_0)
        {
            cast_0 = lightAccess_0(farTex_0, far_0, bias_4, 1.1599999666213989f, tilt_2);
        }
        else
        {
            cast_0 = 1.0f;
        }
        a_1 = mix(cast_0, a_1, smoothstep(0.0f, 0.034000001847743988f, nearEdge_0));
    }
    if((a_1 <= 0.0f))
    {
        return 0.0f;
    }
    var moving_0 : vec3<f32> = shadowUv_0(mat4x4<f32>(f_0.moveLight_0.data_0[i32(0)][i32(0)], f_0.moveLight_0.data_0[i32(0)][i32(1)], f_0.moveLight_0.data_0[i32(0)][i32(2)], f_0.moveLight_0.data_0[i32(0)][i32(3)], f_0.moveLight_0.data_0[i32(1)][i32(0)], f_0.moveLight_0.data_0[i32(1)][i32(1)], f_0.moveLight_0.data_0[i32(1)][i32(2)], f_0.moveLight_0.data_0[i32(1)][i32(3)], f_0.moveLight_0.data_0[i32(2)][i32(0)], f_0.moveLight_0.data_0[i32(2)][i32(1)], f_0.moveLight_0.data_0[i32(2)][i32(2)], f_0.moveLight_0.data_0[i32(2)][i32(3)], f_0.moveLight_0.data_0[i32(3)][i32(0)], f_0.moveLight_0.data_0[i32(3)][i32(1)], f_0.moveLight_0.data_0[i32(3)][i32(2)], f_0.moveLight_0.data_0[i32(3)][i32(3)]), p_5 + n_0 * vec3<f32>((0.0010000000474974513f * slope_2 + 0.00044999999227002263f)) * vec3<f32>(max(1.0f, f_0.world_0.x * 0.8399999737739563f)));
    if(((boundary_0(moving_0)) > 0.0f))
    {
        solidBand_0 = ((moving_0.z) > 0.0f);
    }
    else
    {
        solidBand_0 = false;
    }
    if(solidBand_0)
    {
        solidBand_0 = ((moving_0.z) < 1.0f);
    }
    else
    {
        solidBand_0 = false;
    }
    if(solidBand_0)
    {
        var bias_5 : f32 = 9.9999997473787516e-05f + 0.0001500000071246177f * slope_2;
        if(wide_0)
        {
            cast_0 = softDay_0(moveTex_0, moving_0, bias_5, 1.0199999809265137f, plane_1, f_0.sunDisk_0.y, f_0.sunDisk_0.w);
        }
        else
        {
            cast_0 = lightAccess_1(moveTex_0, moving_0, bias_5, 1.0199999809265137f);
        }
        a_1 = min(a_1, cast_0);
    }
    if((a_1 > 0.0f))
    {
        if(((p_5.y) > 0.0f))
        {
            wide_0 = true;
        }
        else
        {
            wide_0 = ((f_0.world_0.x) > 1.0f);
        }
    }
    else
    {
        wide_0 = false;
    }
    if(wide_0)
    {
        var traffic_0 : vec3<f32> = shadowUv_0(mat4x4<f32>(f_0.streetLight_0.data_0[i32(0)][i32(0)], f_0.streetLight_0.data_0[i32(0)][i32(1)], f_0.streetLight_0.data_0[i32(0)][i32(2)], f_0.streetLight_0.data_0[i32(0)][i32(3)], f_0.streetLight_0.data_0[i32(1)][i32(0)], f_0.streetLight_0.data_0[i32(1)][i32(1)], f_0.streetLight_0.data_0[i32(1)][i32(2)], f_0.streetLight_0.data_0[i32(1)][i32(3)], f_0.streetLight_0.data_0[i32(2)][i32(0)], f_0.streetLight_0.data_0[i32(2)][i32(1)], f_0.streetLight_0.data_0[i32(2)][i32(2)], f_0.streetLight_0.data_0[i32(2)][i32(3)], f_0.streetLight_0.data_0[i32(3)][i32(0)], f_0.streetLight_0.data_0[i32(3)][i32(1)], f_0.streetLight_0.data_0[i32(3)][i32(2)], f_0.streetLight_0.data_0[i32(3)][i32(3)]), p_5 + n_0 * vec3<f32>((0.0041000000201165676f * slope_2 + 0.0022499999031424522f)));
        if(((boundary_0(traffic_0)) > 0.0f))
        {
            wide_0 = ((traffic_0.z) > 0.0f);
        }
        else
        {
            wide_0 = false;
        }
        if(wide_0)
        {
            wide_0 = ((traffic_0.z) < 1.0f);
        }
        else
        {
            wide_0 = false;
        }
        if(wide_0)
        {
            a_1 = min(a_1, lightAccess_1(streetTex_0, traffic_0, 0.00019999999494757503f + 0.00031999999191612005f * slope_2, 1.1100000143051147f));
        }
    }
    return a_1;
}

fn coveredBay_0( number_1 : i32) -> bool
{
    var _S33 : bool;
    if((number_1 >= i32(0)))
    {
        _S33 = (number_1 <= i32(2));
    }
    else
    {
        _S33 = false;
    }
    if(_S33)
    {
        _S33 = true;
    }
    else
    {
        _S33 = number_1 == i32(4);
    }
    if(_S33)
    {
        _S33 = true;
    }
    else
    {
        _S33 = number_1 == i32(6);
    }
    if(_S33)
    {
        _S33 = true;
    }
    else
    {
        _S33 = number_1 == i32(8);
    }
    return _S33;
}

fn sodaBounce_0( p_6 : vec3<f32>,  n_1 : vec3<f32>,  gap_1 : vec2<f32>) -> vec3<f32>
{
    var w_2 : vec3<f32> = vec3<f32>(2.684999942779541f, -2.3450000286102295f, 0.5f * gap_1.x) - p_6;
    var s_0 : vec3<f32> = vec3<f32>(3.6630001068115234f, -0.086999997496604919f, 0.5f * gap_1.y) - p_6;
    var _S34 : f32 = - w_2.x;
    var _S35 : f32 = s_0.y;
    var inv_0 : vec2<f32> = vec2<f32>(1.0f) / (vec2<f32>(0.46299999952316284f) + vec2<f32>(dot(w_2, w_2), dot(s_0, s_0)));
    var area_0 : vec2<f32> = gap_1 * vec2<f32>(1.4079999923706055f, 1.1360000371932983f) * vec2<f32>(_S34, _S35) * inv_0;
    var incoming_0 : vec2<f32> = area_0 * (vec2<f32>(0.15999999642372131f) + vec2<f32>(0.8399999737739563f) * max(vec2<f32>(0.0f), vec2<f32>(dot(n_1, w_2), dot(n_1, s_0))) * inv_0);
    var up_0 : f32 = saturate(0.5f + 0.5f * n_1.z);
    return mix(vec3<f32>(0.27300000190734863f, 0.164000004529953f, 0.086000002920627594f), vec3<f32>(0.375f, 0.45100000500679016f, 0.48600000143051147f), vec3<f32>(up_0)) * vec3<f32>((0.72000002861022949f + 0.2800000011920929f * smoothstep(0.0f, 0.47999998927116394f, min(min(p_6.y + 5.440000057220459f, 5.7800002098083496f - p_6.x), min(_S34 + area_0.x, _S35 + area_0.y))))) + vec3<f32>(0.027000000700354576f, 0.081000000238418579f, 0.067000001668930054f) * vec3<f32>(saturate(n_1.x + 0.41999998688697815f)) * vec3<f32>((1.0f - 0.68999999761581421f * up_0)) + vec3<f32>(0.59399998188018799f, 0.42300000786781311f, 0.22400000691413879f) * vec3<f32>(incoming_0.x) + vec3<f32>(0.68400001525878906f, 0.82400000095367432f, 0.95999997854232788f) * vec3<f32>(incoming_0.y);
}

fn bayReflection_0( p_7 : vec3<f32>,  R_0 : vec3<f32>,  rough_0 : f32,  hall_0 : i32) -> vec3<f32>
{
    var pipes_0 : bool = hall_0 == i32(8);
    var _S36 : f32 = R_0.z;
    var roof_0 : vec3<f32> = mix(vec3<f32>(0.27300000190734863f, 0.14399999380111694f, 0.075999997556209564f), vec3<f32>(0.11800000071525574f, 0.17599999904632568f, 0.1940000057220459f), vec3<f32>(smoothstep(-0.5f, 0.50999999046325684f, _S36)));
    var tint_0 : vec3<f32>;
    if(hall_0 == i32(2))
    {
        tint_0 = vec3<f32>(0.12800000607967377f, 0.32899999618530273f, 0.31700000166893005f);
    }
    else
    {
        if(hall_0 == i32(0))
        {
            tint_0 = vec3<f32>(0.36899998784065247f, 0.22599999606609344f, 0.10899999737739563f);
        }
        else
        {
            tint_0 = vec3<f32>(0.2199999988079071f, 0.27700001001358032f, 0.25699999928474426f);
        }
    }
    var roof_1 : vec3<f32> = roof_0 + tint_0 * vec3<f32>((1.0f - smoothstep(0.0099999997764825821f, 0.43000000715255737f + 0.43000000715255737f * rough_0, abs(_S36))));
    var _S37 : bool;
    if((_S36 > 0.072999998927116394f))
    {
        _S37 = !pipes_0;
    }
    else
    {
        _S37 = false;
    }
    var roof_2 : vec3<f32>;
    if(_S37)
    {
        var _S38 : f32 = max(0.0f, 5.5199999809265137f - p_7.z);
        var _S39 : f32 = p_7.x;
        var _S40 : f32 = R_0.x;
        var _S41 : f32 = 0.30939999222755432f * f32((i32(sign((_S39 * _S36 + _S38 * _S40)))));
        var h_2 : f32 = (_S38 - _S41 * _S39) / max(0.037000000476837158f, _S36 + _S41 * _S40);
        var q_7 : vec2<f32> = vec2<f32>(_S39, p_7.y - 9.0f - f32(hall_0) * 12.0f) + R_0.xy * vec2<f32>(h_2);
        var blur_1 : f32 = 0.013000000268220901f + rough_0 * rough_0 * (0.58700001239776611f + 0.14000000059604645f * h_2);
        var _S42 : f32 = abs(abs(q_7.x) - 2.2820000648498535f);
        var _S43 : f32 = q_7.y;
        roof_2 = roof_1 + vec3<f32>(1.6100000143051147f, 1.9839999675750732f, 2.4600000381469727f) * vec3<f32>(((1.0f - smoothstep(0.98600000143051147f - blur_1, 1.1430000066757202f + blur_1, _S42)) * (1.0f - smoothstep(5.630000114440918f - blur_1, 5.9099998474121094f + blur_1, abs(_S43 - 6.0f))) * mix(smoothstep(0.016000000759959221f, 0.14100000262260437f + blur_1, abs(fract((_S43 - 0.31600001454353333f) / 3.7539999485015869f + 0.5f) - 0.5f) * 3.7539999485015869f) * smoothstep(0.017999999225139618f, 0.090999998152256012f + blur_1, _S42), 1.0f, 0.086000002920627594f + 0.67000001668930054f * rough_0))) * vec3<f32>(smoothstep(0.096000000834465027f, 0.41999998688697815f, _S36));
    }
    else
    {
        roof_2 = roof_1;
    }
    return roof_2;
}

fn env_0( r_0 : vec3<f32>,  p_8 : vec3<f32>,  rough_1 : f32,  outer_0 : f32) -> vec3<f32>
{
    var _S44 : f32 = r_0.z;
    var _S45 : vec3<f32> = vec3<f32>(smoothstep(-0.25f - rough_1, 0.25999999046325684f + rough_1, _S44));
    var s_1 : vec3<f32> = mix(vec3<f32>(0.57999998331069946f, 0.31999999284744263f, 0.1550000011920929f), vec3<f32>(0.56000000238418579f, 0.77999997138977051f, 1.059999942779541f), _S45);
    var strip_0 : f32 = pow(saturate(1.0f - abs(_S44 - 0.11999999731779099f)), 10.0f);
    if((outer_0 >= 1.0f))
    {
        return s_1 * vec3<f32>(1.5199999809265137f) + vec3<f32>((0.31999999284744263f * strip_0));
    }
    var _S46 : f32 = r_0.y;
    var wall_0 : vec2<f32> = p_8.xz + r_0.xz * vec2<f32>(max(- p_8.y, 0.05000000074505806f)) / vec2<f32>(max(0.0099999997764825821f, _S46));
    var _S47 : f32 = wall_0.x;
    return mix(mix(vec3<f32>(0.49000000953674316f, 0.27000001072883606f, 0.1289999932050705f), vec3<f32>(0.18999999761581421f, 0.15999999642372131f, 0.125f), _S45) + vec3<f32>(1.1499999761581421f, 1.1200000047683716f, 0.99000000953674316f) * vec3<f32>((1.0f - smoothstep(- rough_1 * 1.3999999761581421f, 0.0099999997764825821f + rough_1 * 1.3999999761581421f, max(abs(_S47) - 2.5499999523162842f, abs(wall_0.y - 1.690000057220459f) - 1.3400000333786011f)))) * vec3<f32>(smoothstep(0.0099999997764825821f, 0.40999999642372131f, _S46)) * vec3<f32>(mix(0.67000001668930054f, 1.0f, smoothstep(0.059999998658895493f, 0.23999999463558197f, abs(sin(_S47 * 6.0999999046325684f))))), s_1 * vec3<f32>(1.5199999809265137f), vec3<f32>(outer_0)) + vec3<f32>((0.31999999284744263f * strip_0));
}

fn sodaPorts_0( p_9 : vec3<f32>,  r_1 : vec3<f32>,  gap_2 : vec2<f32>,  rough_2 : f32) -> vec2<f32>
{
    var axis_0 : vec2<f32> = saturate(vec2<f32>(- r_1.x, r_1.y));
    var _S48 : f32 = p_9.x;
    var _S49 : f32 = p_9.y;
    var depth_1 : vec2<f32> = vec2<f32>(_S48 - 2.684999942779541f, -0.086999997496604919f - _S49);
    var z_0 : vec2<f32> = vec2<f32>(p_9.z) * axis_0 + depth_1 * vec2<f32>(r_1.z);
    var top_0 : vec2<f32> = gap_2 * axis_0;
    var _S50 : vec2<f32> = vec2<f32>(0.5f);
    var inv_1 : vec2<f32> = _S50 / (vec2<f32>(0.0070000002160668373f) + vec2<f32>(0.010999999940395355f) * axis_0 + depth_1 * vec2<f32>((0.017000000923871994f + 0.33899998664855957f * rough_2 * rough_2)));
    var a_2 : vec2<f32> = saturate(_S50 - max(abs(vec2<f32>(_S49 + 2.3450000286102295f, _S48 - 3.6630001068115234f) * axis_0 + r_1.yx * depth_1) - vec2<f32>(0.70399999618530273f, 0.56800001859664917f) * axis_0, max(- z_0, z_0 - top_0)) * inv_1);
    return a_2 * a_2 * (vec2<f32>(3.0f) - vec2<f32>(2.0f) * a_2) * saturate(top_0 * inv_1) * saturate(vec2<f32>(6.0f) * axis_0);
}

fn sodaReturn_0( p_10 : vec3<f32>,  r_2 : vec3<f32>,  gap_3 : vec2<f32>,  rough_3 : f32) -> vec3<f32>
{
    var room_0 : vec3<f32> = mix(vec3<f32>(0.28200000524520874f, 0.16599999368190765f, 0.086000002920627594f), vec3<f32>(0.086000002920627594f, 0.20900000631809235f, 0.18999999761581421f), vec3<f32>(smoothstep(-0.43000000715255737f, 0.18000000715255737f, r_2.z)));
    var room_1 : vec3<f32>;
    if((rough_3 < 0.68999999761581421f))
    {
        var port_0 : vec2<f32> = sodaPorts_0(p_10, r_2, gap_3, rough_3);
        room_1 = room_0 + vec3<f32>((1.0f - smoothstep(0.49000000953674316f, 0.68999999761581421f, rough_3))) * (vec3<f32>(1.2799999713897705f, 0.79199999570846558f, 0.35100001096725464f) * vec3<f32>(port_0.x) + vec3<f32>(1.4900000095367432f, 1.7079999446868896f, 1.9600000381469727f) * vec3<f32>(port_0.y));
    }
    else
    {
        room_1 = room_0;
    }
    return room_1;
}

fn shopDay_0( q_8 : vec2<f32>,  slope_3 : vec2<f32>,  feather_0 : f32,  door_0 : vec4<f32>) -> f32
{
    var _S51 : f32 = q_8.y;
    var lintel_0 : f32 = 1.0f - smoothstep(2.7300000190734863f - feather_0, 2.8599998950958252f + feather_0, _S51);
    var angle_0 : vec2<f32> = mix(vec2<f32>(0.29399999976158142f, 0.23899999260902405f), vec2<f32>(1.4830000400543213f, 1.5750000476837158f), vec2<f32>(door_0.x));
    var _S52 : vec2<f32> = vec2<f32>(0.50800001621246338f);
    var opening_1 : vec2<f32> = vec2<f32>(0.98500001430511475f) - _S52 * cos(angle_0);
    var _S53 : f32 = q_8.x;
    var atTip_0 : vec2<f32> = vec2<f32>(_S53) + vec2<f32>(slope_3.x) * (vec2<f32>(0.050999999046325684f) + _S52 * sin(angle_0));
    var _S54 : f32 = abs(_S53);
    var gap_4 : f32 = 1.0f - smoothstep(- feather_0, feather_0, max(_S54 - 0.98500001430511475f, max(- atTip_0.x - opening_1.x, atTip_0.y - opening_1.y)));
    var board_0 : vec2<f32> = q_8 + vec2<f32>(0.24199999868869781f) * slope_3;
    var _S55 : f32 = abs(board_0.x);
    var lip_1 : f32 = 0.27300000190734863f - 0.052000001072883606f * _S55 + 0.63999998569488525f * smoothstep(0.086999997496604919f, 0.33100000023841858f, _S55);
    var poster_1 : f32 = mix(smoothstep(lip_1 - feather_0, lip_1 + feather_0, board_0.y), 1.0f, door_0.y);
    var _S56 : f32 = door_0.w;
    var inset_0 : f32;
    if((_S56 > 0.0f))
    {
        var screen_0 : vec2<f32> = (q_8 - vec2<f32>(door_0.z, 0.25299999117851257f)) / (vec2<f32>(0.12700000405311584f, 0.096000000834465027f) + vec2<f32>((0.2370000034570694f * _S56)) + vec2<f32>(feather_0));
        inset_0 = _S56 * (1.0f - smoothstep(0.47999998927116394f, 1.1299999952316284f, dot(screen_0, screen_0)));
    }
    else
    {
        inset_0 = 0.0f;
    }
    return saturate(lintel_0 * max(gap_4 * poster_1, max(smoothstep(1.0390000343322754f - feather_0, 1.0789999961853027f + feather_0, _S51) * (1.0f - smoothstep(2.4820001125335693f - feather_0, 2.6110000610351562f + feather_0, _S54)) * 0.56999999284744263f, inset_0)));
}

fn shopDay_1( p_11 : vec3<f32>,  door_1 : vec4<f32>) -> f32
{
    var _S57 : f32 = max(0.0f, - p_11.y);
    const slope_4 : vec2<f32> = vec2<f32>(0.15960000455379486f, 0.43799999356269836f);
    return shopDay_0(p_11.xz + vec2<f32>(_S57) * slope_4, slope_4, 0.045000001788139343f + 0.11900000274181366f * _S57, door_1);
}

fn sashLight_0( window_0 : vec2<f32>,  blur_2 : f32) -> f32
{
    var _S58 : f32 = window_0.x;
    var span_2 : f32 = abs(_S58) - 0.98500001430511475f;
    var side_0 : f32 = smoothstep(0.0f, 0.056000001728534698f, span_2) * (1.0f - smoothstep(1.6089999675750732f, 1.6679999828338623f, span_2));
    var side_1 : f32;
    if((_S58 < 0.0f))
    {
        side_1 = side_0 * smoothstep(1.0740000009536743f, 1.1169999837875366f, span_2);
    }
    else
    {
        side_1 = side_0;
    }
    var _S59 : f32 = window_0.y;
    var frame_0 : f32 = 0.54833334684371948f * abs(fract(span_2 / 0.54833334684371948f + 0.5f) - 0.5f);
    return 1.0f - side_1 * (smoothstep(1.0509999990463257f, 1.1230000257492065f, _S59) * (1.0f - smoothstep(2.7100000381469727f, 2.8169999122619629f, _S59))) * (1.0f - smoothstep(- blur_2, blur_2, min(min(frame_0 - 0.052000001072883606f, 0.27416667342185974f - frame_0 - 0.013500000350177288f), min(abs(_S59 - 1.6230000257492065f), abs(_S59 - 2.1549999713897705f)) - 0.022500000894069672f)));
}

fn lensLight_0( hdr_0 : vec3<f32>,  p_12 : vec3<f32>,  n_2 : vec3<f32>,  V_0 : vec3<f32>,  L_3 : vec3<f32>,  shadow_0 : f32,  doorOpen_0 : f32,  daylight_0 : f32,  ao_0 : f32,  diff_0 : vec3<f32>,  indirect_0 : vec3<f32>,  reflection_0 : vec3<f32>,  direct_0 : vec3<f32>) -> vec3<f32>
{
    var _S60 : bool;
    if((doorOpen_0 < 0.0f))
    {
        _S60 = true;
    }
    else
    {
        _S60 = (daylight_0 <= 0.0f);
    }
    if(_S60)
    {
        _S60 = true;
    }
    else
    {
        _S60 = ((p_12.x) < -5.820000171661377f);
    }
    if(_S60)
    {
        _S60 = true;
    }
    else
    {
        _S60 = ((p_12.x) > -2.7425000667572021f);
    }
    if(_S60)
    {
        _S60 = true;
    }
    else
    {
        _S60 = ((p_12.y) < -5.440000057220459f);
    }
    if(_S60)
    {
        _S60 = true;
    }
    else
    {
        _S60 = ((p_12.y) > -0.27000001072883606f);
    }
    if(_S60)
    {
        _S60 = true;
    }
    else
    {
        _S60 = ((p_12.z) < 0.0f);
    }
    if(_S60)
    {
        _S60 = true;
    }
    else
    {
        _S60 = ((p_12.z) >= 3.059999942779541f);
    }
    if(_S60)
    {
        return hdr_0;
    }
    var _S61 : f32 = p_12.x;
    var east_0 : f32 = -2.7425000667572021f - _S61;
    var _S62 : f32 = p_12.y;
    var north_0 : f32 = -0.27000001072883606f - _S62;
    var _S63 : f32 = saturate(doorOpen_0);
    var _S64 : f32 = p_12.z;
    var street_0 : f32 = _S63 * (1.0f - smoothstep(0.46000000834465027f, 0.82999998331069946f, abs(_S61 + 3.5299999713897705f))) * (1.0f - smoothstep(1.1699999570846558f, 1.4900000095367432f, _S64));
    var room_2 : f32 = smoothstep(0.0f, 0.87000000476837158f, min(min(east_0, _S61 + 5.820000171661377f), min(_S62 + 5.440000057220459f, north_0 + street_0)));
    var court_0 : f32 = smoothstep(-0.69999998807907104f, 0.69999998807907104f, -2.5799999237060547f - _S62);
    var _S65 : vec3<f32> = vec3<f32>(court_0);
    var upright_0 : f32 = 1.0f - saturate(abs(n_2.z));
    var gap_5 : vec3<f32> = vec3<f32>(-3.5299999713897705f, -0.082999996840953827f, 0.58499997854232788f) - p_12;
    var inv_2 : f32 = 1.0f / (0.41999998688697815f + dot(gap_5, gap_5));
    var aperture_0 : f32 = _S63 * gap_5.y * inv_2 * (0.11999999731779099f + 0.97000002861022949f * max(0.0f, dot(n_2, gap_5)) * inv_2);
    var rim_0 : f32 = 1.0f - saturate(dot(n_2, V_0));
    var _S66 : f32 = max(0.0f, max(dot(direct_0, vec3<f32>(0.25999999046325684f, 0.62000000476837158f, 0.11999999731779099f)), 0.86000001430511475f * max(direct_0.x, max(direct_0.y, direct_0.z))) - 0.47999998927116394f);
    var roll_0 : f32 = 1.0f + 0.85000002384185791f * _S66;
    return mix(hdr_0, (diff_0 * (indirect_0 * mix(vec3<f32>(0.69499999284744263f, 0.55099999904632568f, 0.40900000929832458f), vec3<f32>(0.76200002431869507f, 0.79799997806549072f, 0.72500002384185791f), _S65) * vec3<f32>((0.70999997854232788f + 0.28999999165534973f * room_2)) + vec3<f32>(0.096000000834465027f, 0.048999998718500137f, 0.020999999716877937f) * vec3<f32>((upright_0 * (1.0f - smoothstep(0.070000000298023224f, 1.2400000095367432f, _S64)))) * vec3<f32>((1.0f - 0.43000000715255737f * court_0)) + vec3<f32>(0.11900000274181366f, 0.15000000596046448f, 0.17200000584125519f) * vec3<f32>((saturate(- n_2.y) * (1.0f - court_0) * (0.55000001192092896f + 0.44999998807907104f * room_2))) + vec3<f32>(aperture_0) * (vec3<f32>(0.2800000011920929f, 0.31600001454353333f, 0.34000000357627869f) + vec3<f32>(0.31999999284744263f, 0.15700000524520874f, 0.056000001728534698f) * vec3<f32>((saturate(L_3.y) * (0.31000000238418579f + 0.68999999761581421f * saturate(shadow_0)))))) + reflection_0 * mix(vec3<f32>(1.0709999799728394f, 0.94099998474121094f, 0.80299997329711914f), vec3<f32>(0.99500000476837158f, 1.0f, 0.95999997854232788f), _S65) * vec3<f32>(((0.40999999642372131f + 0.15000000596046448f * court_0 + 0.090000003576278687f * rim_0 * rim_0 + 0.11999999731779099f * aperture_0 + 0.41999998688697815f * upright_0) * (0.61000001430511475f + 0.38999998569488525f * room_2)))) * vec3<f32>(ao_0) + direct_0 * vec3<f32>((roll_0 / (roll_0 + 0.43000000715255737f * _S66 * _S66))), vec3<f32>((saturate(daylight_0) * smoothstep(0.0f, 0.46000000834465027f, east_0) * (1.0f - street_0 * (1.0f - smoothstep(0.0f, 0.37999999523162842f, north_0))) * (1.0f - smoothstep(2.7200000286102295f, 3.059999942779541f, _S64)))));
}

struct Out_0
{
     p_13 : vec4<f32>,
     wp_0 : vec3<f32>,
     normal_0 : vec3<f32>,
     uv_1 : vec2<f32>,
     color_0 : vec4<f32>,
     local_0 : vec4<f32>,
    params_4 : u32,
    cut_0 : f32,
    mark_0 : vec4<f32>,
};

fn receiverTube_0( frag_0 : Out_0,  R_1 : vec3<f32>,  nv_0 : f32,  ao_1 : f32,  width_0 : f32,  reflected_0 : vec3<f32>) -> vec3<f32>
{
    var sight_0 : vec2<f32> = frag_0.local_0.xy;
    var invLen_0 : f32 = inverseSqrt(max(9.9999997473787516e-06f, dot(sight_0, sight_0)));
    var rise_0 : f32 = clamp(frag_0.local_0.z * invLen_0, -1.2999999523162842f, 1.2999999523162842f);
    var height_0 : f32 = frag_0.local_0.w;
    var grazing_0 : f32 = 1.0f - nv_0;
    var behind_0 : vec2<f32> = sight_0 * vec2<f32>(invLen_0) * vec2<f32>(0.92299997806549072f) + frag_0.uv_1 * vec2<f32>(0.076999999582767487f);
    var behind_1 : vec2<f32> = behind_0 * vec2<f32>(inverseSqrt(max(0.0010000000474974513f, dot(behind_0, behind_0))));
    var offset_2 : f32 = dot(frag_0.uv_1, vec2<f32>(- behind_1.y, behind_1.x));
    var _S67 : f32 = max(0.0f, dot(frag_0.uv_1, behind_1));
    var footprint_0 : f32 = clamp(width_0, 0.0040000001899898052f, 0.29600000381469727f);
    var lip_2 : f32 = smoothstep(-0.25f, 0.035999998450279236f, height_0) * (1.0f - smoothstep(0.98900002241134644f, 1.2209999561309814f, height_0));
    var clear_0 : f32 = smoothstep(-0.048000000417232513f, 0.064000003039836884f, height_0) * (1.0f - smoothstep(0.95099997520446777f, 1.0479999780654907f, height_0));
    var steps_0 : f32 = 1.0f - smoothstep(0.086999997496604919f, 0.29100000858306885f, footprint_0);
    var _S68 : f32 = offset_2 * offset_2;
    var _S69 : f32 = abs(offset_2);
    var _S70 : f32 = abs(height_0 - rise_0 * _S67 - 0.5f);
    var _S71 : vec3<f32> = vec3<f32>((1.0f - smoothstep(0.67000001668930054f, 0.9100000262260437f, _S69)));
    var chord_0 : f32 = sqrt(max(0.0f, 0.093635998666286469f - _S68));
    var _S72 : f32 = _S67 - chord_0;
    var h_3 : f32 = height_0 - rise_0 * _S72;
    var coil_0 : vec2<f32> = frag_0.uv_1 - behind_1 * vec2<f32>(_S72);
    var returnLeg_0 : vec2<f32> = coil_0 - vec2<f32>((2.0f * chord_0)) * behind_1;
    var core_1 : f32 = smoothstep(0.13300000131130219f, 0.2070000022649765f, h_3) * (1.0f - smoothstep(0.7929999828338623f, 0.85799998044967651f, h_3)) * clear_0 * (1.0f - smoothstep(0.3059999942779541f - footprint_0 * 0.75f, 0.3059999942779541f + footprint_0, _S69));
    var _S73 : f32 = h_3 - 0.5f;
    var halo_0 : f32 = exp2(-6.2100000381469727f * offset_2 * offset_2 - 10.0f * _S73 * _S73) * lip_2;
    var _S74 : vec3<f32> = vec3<f32>(core_1);
    var cap_0 : f32 = smoothstep(1.0119999647140503f, 1.3980000019073486f, height_0) + 0.76999998092651367f * (1.0f - smoothstep(-0.25699999928474426f, -0.017999999225139618f, height_0));
    var _S75 : f32 = R_1.z;
    var slant_0 : f32 = R_1.x + 0.21199999749660492f * _S75;
    var _S76 : f32 = R_1.y;
    var bar_0 : f32 = 1.0f - smoothstep(0.063000001013278961f, 0.14900000393390656f, abs(slant_0 + 0.33000001311302185f));
    var fres_0 : f32 = grazing_0 * grazing_0;
    return vec3<f32>((0.76999998092651367f + 0.23000000417232513f * ao_1)) * (reflected_0 * vec3<f32>((0.098999999463558197f + 0.13199999928474426f * cap_0)) + vec3<f32>(0.0060000000521540642f, 0.010999999940395355f, 0.023000000044703484f) + vec3<f32>((1.0f - 0.76999998092651367f * (0.081000000238418579f + 0.67199999094009399f * fres_0 + 0.34000000357627869f * cap_0))) * mix(mix(vec3<f32>(0.63999998569488525f) * ((vec3<f32>(0.018999999389052391f, 0.0098000001162290573f, 0.014000000432133675f) + vec3<f32>(0.17399999499320984f, 0.032999999821186066f, 0.004999999888241291f) * _S71) * vec3<f32>((0.36000001430511475f + 0.63999998569488525f * saturate(_S70 * 2.0f))) + vec3<f32>(0.046000000089406967f, 0.048999998718500137f, 0.054999999701976776f) * vec3<f32>((1.0f - smoothstep(0.043999999761581421f, 0.068999998271465302f + footprint_0, abs(_S70 - 0.3580000102519989f)))) * _S71) + vec3<f32>(0.57999998331069946f, 0.092000000178813934f, 0.0040000001899898052f) * vec3<f32>((halo_0 * (0.90100002288818359f + 0.098999999463558197f * clear_0))) + (vec3<f32>(0.18199999630451202f, 0.046000000089406967f, 0.0020000000949949026f) * _S74 + vec3<f32>(0.87000000476837158f, 0.19200000166893005f, 0.014999999664723873f) * _S74 * vec3<f32>((1.0f - smoothstep(0.050999999046325684f, 0.17399999499320984f + min(0.12999999523162842f, footprint_0), abs(fract((h_3 - rise_0 * chord_0 * 2.0f) * 7.0f - 0.15915493667125702f * atan2(returnLeg_0.y, returnLeg_0.x + 9.9999997473787516e-06f)) - 0.5f)))) * vec3<f32>(steps_0)) + vec3<f32>(6.320000171661377f, 2.0699999332427979f, 0.33300000429153442f) * vec3<f32>((core_1 * (0.69999998807907104f + 0.30000001192092896f * chord_0 / 0.3059999942779541f))) * vec3<f32>(mix(0.18700000643730164f, 1.0f - smoothstep(0.054999999701976776f, 0.15099999308586121f + min(0.11500000208616257f, footprint_0), abs(fract(h_3 * 7.0f - 0.15915493667125702f * atan2(coil_0.y, coil_0.x + 9.9999997473787516e-06f)) - 0.5f)), 1.0f - smoothstep(0.032000001519918442f, 0.15399999916553497f, footprint_0))), vec3<f32>(0.052000001072883606f, 0.029999999329447746f, 0.014999999664723873f) + vec3<f32>(0.14399999380111694f, 0.10100000351667404f, 0.075999997556209564f) * vec3<f32>(saturate(- offset_2)) + vec3<f32>(0.086000002920627594f, 0.017000000923871994f, 0.0f) * vec3<f32>(halo_0), vec3<f32>((clear_0 * max(1.0f - smoothstep(0.016000000759959221f, 0.046999998390674591f + footprint_0, abs(_S69 - 0.57700002193450928f)), (1.0f - smoothstep(0.012000000104308128f, 0.037999998778104782f + footprint_0, abs(abs(height_0 - rise_0 * (_S67 - sqrt(max(0.0f, 0.51599997282028198f - _S68))) - 0.5f) - 0.375f))) * (1.0f - smoothstep(0.71799999475479126f - footprint_0, 0.71799999475479126f + footprint_0, _S69))) * steps_0 * 0.92100000381469727f))), mix(vec3<f32>(0.014000000432133675f, 0.014000000432133675f, 0.020999999716877937f), vec3<f32>(0.15899999439716339f, 0.22599999606609344f, 0.27000001072883606f), vec3<f32>(saturate(_S75 + 0.14000000059604645f))), vec3<f32>(cap_0)) + (vec3<f32>((0.31600001454353333f + 0.52100002765655518f * fres_0 + 0.35400000214576721f * cap_0)) * (vec3<f32>(0.18299999833106995f, 0.28600001335144043f, 0.40900000929832458f) * vec3<f32>(smoothstep(0.18000000715255737f, 0.89800000190734863f, 0.33000001311302185f * _S75 - _S76)) * vec3<f32>((0.81000000238418579f * bar_0 + 0.85000002384185791f * (1.0f - smoothstep(0.010999999940395355f, 0.032999999821186066f + footprint_0, abs(slant_0 + 0.10899999737739563f))) + 0.67000001668930054f * (1.0f - smoothstep(0.020999999716877937f, 0.14300000667572021f, abs(_S75 - 0.44699999690055847f))))) * vec3<f32>((0.375f + 0.625f * smoothstep(-0.4699999988079071f, 0.35499998927116394f, _S75))) + vec3<f32>(0.4699999988079071f, 0.56000000238418579f, 0.61000001430511475f) * vec3<f32>((smoothstep(0.27599999308586121f, 0.65299999713897705f, _S75) * smoothstep(0.43000000715255737f, 0.97000002861022949f, - _S76)))) + vec3<f32>(0.41100001335144043f, 0.12200000137090683f, 0.032000001519918442f) * vec3<f32>((0.46000000834465027f * (1.0f - smoothstep(0.02199999988079071f, 0.082999996840953827f + footprint_0, abs(_S69 - 0.78700000047683716f))) + 0.81999999284744263f * smoothstep(0.67000001668930054f, 0.99400001764297485f, grazing_0))) * vec3<f32>(lip_2) + vec3<f32>(0.037000000476837158f, 0.045000001788139343f, 0.05299999937415123f) * vec3<f32>((bar_0 + 0.10999999940395355f)) * vec3<f32>((smoothstep(1.0920000076293945f, 1.1579999923706055f, height_0) * (1.0f - smoothstep(1.1799999475479126f, 1.3700000047683716f, height_0))))));
}

fn bottleRoom_0( p_14 : vec3<f32>,  r_3 : vec3<f32>,  span_3 : f32) -> vec3<f32>
{
    var dist_0 : vec3<f32> = abs(mix(vec3<f32>(2.7425000667572021f, -5.440000057220459f, 0.0f), vec3<f32>(5.7800002098083496f, -0.26800000667572021f, 3.0999999046325684f), vec3<f32>((r_3 > vec3<f32>(0.0f)))) - p_14) / max(abs(r_3), vec3<f32>(0.00016999999934341758f));
    var _S77 : f32 = min(dist_0.x, min(dist_0.y, dist_0.z));
    var q_9 : vec3<f32> = p_14 + r_3 * vec3<f32>(_S77);
    var _S78 : f32 = min(0.11900000274181366f, 0.0070000002160668373f + span_3 * (1.0399999618530273f + 2.4600000381469727f * _S77));
    var _S79 : vec2<f32> = vec2<f32>(0.5f);
    var joint_0 : vec2<f32> = abs(fract((q_9.xy - vec2<f32>(2.9205000400543213f, -5.2620000839233398f)) * vec2<f32>(2.2375500202178955f, 2.2840499877929688f) + _S79) - _S79);
    var _S80 : f32 = joint_0.x;
    var _S81 : f32 = joint_0.y;
    var _S82 : f32 = q_9.z;
    return mix(mix(mix(vec3<f32>(0.039000000804662704f, 0.02500000037252903f, 0.017999999225139618f), vec3<f32>(0.030999999493360519f, 0.17299999296665192f, 0.18199999630451202f), vec3<f32>(smoothstep(0.14399999380111694f - _S78, 0.14399999380111694f + _S78, _S82))), mix(vec3<f32>(0.60600000619888306f, 0.4050000011920929f, 0.19300000369548798f), vec3<f32>(0.17800000309944153f, 0.092000000178813934f, 0.041999999433755875f), vec3<f32>(smoothstep(1.1399999856948853f, 3.0799999237060547f, _S82))), vec3<f32>(smoothstep(0.79000002145767212f - _S78, 0.79000002145767212f + _S78, _S82))) + vec3<f32>(0.66100001335144043f, 0.52300000190734863f, 0.32100000977516174f) * vec3<f32>((1.0f - smoothstep(0.010999999940395355f, 0.039000000804662704f + _S78, abs(_S82 - 0.7369999885559082f)))) * vec3<f32>((1.0f - 5.0f * _S78)), mix(vec3<f32>(0.53600001335144043f, 0.3449999988079071f, 0.164000004529953f), vec3<f32>(0.041000001132488251f, 0.11500000208616257f, 0.1080000028014183f), vec3<f32>((0.68000000715255737f * (1.0f - smoothstep(0.079000003635883331f, 0.11900000274181366f + _S78, _S80 + _S81))))) * vec3<f32>((1.0f - 0.41999998688697815f * (1.0f - smoothstep(0.0060000000521540642f, 0.018999999389052391f + _S78, min(_S80, _S81))) * (1.0f - 6.0f * _S78))), vec3<f32>((1.0f - smoothstep(0.0f, 0.043999999761581421f + _S78, _S82))));
}

fn seededCell_0( cell_1 : vec2<f32>) -> f32
{
    var k_0 : vec3<f32> = fract(cell_1.xyx * vec3<f32>(0.1031000018119812f, 0.10989999771118164f, 0.30230000615119934f));
    var k_1 : vec3<f32> = k_0 + vec3<f32>(dot(k_0, k_0.zyx + vec3<f32>(33.331001281738281f)));
    return fract((k_1.x + k_1.y) * k_1.z);
}

fn sodaBeads_0( q_10 : vec3<f32>,  u_2 : f32,  span_4 : f32) -> f32
{
    var _S83 : bool;
    if((span_4 >= 0.0048000002279877663f))
    {
        _S83 = true;
    }
    else
    {
        _S83 = ((q_10.z) < 0.035999998450279236f);
    }
    if(_S83)
    {
        _S83 = true;
    }
    else
    {
        _S83 = ((q_10.z) > 0.42399999499320984f);
    }
    if(_S83)
    {
        return 0.0f;
    }
    var _S84 : vec2<f32> = q_10.xy;
    var _S85 : f32 = q_10.z;
    var st_1 : vec2<f32> = vec2<f32>(u_2 * inverseSqrt(max(0.0024999999441206455f, dot(_S84, _S84))) * 4.4563384056091309f, _S85 * 37.0f);
    var seed_1 : f32 = seededCell_0(floor(st_1));
    var _S86 : vec2<f32> = vec2<f32>(0.5f);
    var d_2 : vec2<f32> = fract(st_1) - _S86 - vec2<f32>(0.50999999046325684f) * (fract(vec2<f32>(17.409999847412109f, 21.190000534057617f) * vec2<f32>(seed_1)) - _S86);
    return saturate(1.0f - dot(d_2, d_2) * (21.0f + 53.0f * fract(31.700000762939453f * seed_1))) * (saturate(7.0f * (seed_1 - 0.67799997329711914f)) * (1.0f - smoothstep(0.0013000000035390258f, 0.0048000002279877663f, span_4))) * (smoothstep(0.035999998450279236f, 0.059000000357627869f, _S85) * (1.0f - smoothstep(0.35699999332427979f, 0.42399999499320984f, _S85))) * clamp(9.6000003814697266f * d_2.y + 0.25f, -0.68000000715255737f, 1.0f);
}

fn pressedGlass_0( frag_1 : Out_0,  n_3 : vec3<f32>,  V_1 : vec3<f32>,  nv_1 : f32,  ref_0 : vec3<f32>,  direct_1 : vec3<f32>,  indirect_1 : vec3<f32>,  dye_0 : vec3<f32>,  ao_2 : f32,  gap_6 : vec2<f32>,  volume_0 : f32,  span_5 : f32,  dz_1 : f32) -> vec3<f32>
{
    var rim_1 : f32 = 1.0f - nv_1;
    var f2_0 : f32 = rim_1 * rim_1;
    var fres_1 : f32 = 0.043999999761581421f + 0.95599997043609619f * f2_0 * f2_0 * rim_1;
    var ct_0 : f32 = sqrt((5.0f + 4.0f * nv_1 * nv_1) * 0.1111111119389534f);
    var through_0 : vec3<f32> = (vec3<f32>(nv_1) * n_3 - V_1) * vec3<f32>(0.66666668653488159f) - vec3<f32>(ct_0) * n_3;
    var _S87 : f32 = frag_1.local_0.w;
    var ball_0 : bool = (_S87 < 0.0f);
    var through_1 : vec3<f32>;
    if(ball_0)
    {
        through_1 = vec3<f32>(1.5f) * through_0 - vec3<f32>((1.5f * ct_0 - nv_1)) * (n_3 + vec3<f32>((2.0f * ct_0)) * through_0);
    }
    else
    {
        through_1 = through_0;
    }
    var rear_0 : vec3<f32> = mix(vec3<f32>(0.2669999897480011f, 0.14100000262260437f, 0.071999996900558472f), vec3<f32>(0.2669999897480011f, 0.53799998760223389f, 0.69700002670288086f), vec3<f32>(smoothstep(-0.41999998688697815f, 0.43999999761581421f, through_1.z)));
    var rear_1 : vec3<f32>;
    var wet_0 : f32;
    if((volume_0 > 0.0f))
    {
        if(ball_0)
        {
            wet_0 = 0.046999998390674591f;
        }
        else
        {
            wet_0 = 0.17299999296665192f;
        }
        var _S88 : vec3<f32> = ref_0 + vec3<f32>((volume_0 * 0.67000001668930054f)) * bottleRoom_0(frag_1.wp_0, reflect(- V_1, n_3), span_5);
        rear_1 = mix(rear_0, vec3<f32>(0.27000001072883606f) * sodaReturn_0(frag_1.wp_0, through_1, gap_6, wet_0) + vec3<f32>(0.86000001430511475f) * bottleRoom_0(frag_1.wp_0, through_1, span_5), vec3<f32>(volume_0));
        through_1 = _S88;
    }
    else
    {
        rear_1 = rear_0;
        through_1 = ref_0;
    }
    if(ball_0)
    {
        wet_0 = 1.0f;
    }
    else
    {
        wet_0 = 0.0f;
    }
    var wall_1 : f32;
    var seam_0 : f32;
    var bead_0 : f32;
    if((_S87 > 0.0f))
    {
        var h_4 : f32 = frag_1.wp_0.z - _S87 - 0.002899999963119626f * f2_0;
        var width_1 : f32 = 0.0017000000225380063f + 0.62000000476837158f * dz_1;
        var _S89 : f32 = saturate(1.0f - abs(h_4) / width_1) * (0.0017000000225380063f / width_1);
        var _S90 : f32 = frag_1.local_0.z;
        var _S91 : f32 = 1.0f - smoothstep(0.008999999612569809f, 0.046000000089406967f, _S90) + smoothstep(0.5220000147819519f, 0.5429999828338623f, _S90);
        var _S92 : f32 = sodaBeads_0(frag_1.local_0.xyz, frag_1.uv_1.x, span_5);
        wet_0 = 1.0f - smoothstep(- width_1, width_1, h_4);
        wall_1 = _S91;
        seam_0 = _S89;
        bead_0 = _S92;
    }
    else
    {
        wall_1 = 0.0f;
        seam_0 = 0.0f;
        bead_0 = 0.0f;
    }
    var sun_0 : vec3<f32> = direct_1 / vec3<f32>((1.0f + 1.1200000047683716f * max(direct_1.x, max(direct_1.y, direct_1.z))));
    var glass_0 : vec3<f32> = mix(vec3<f32>(0.33000001311302185f) + vec3<f32>(0.57999998331069946f) * frag_1.color_0.xyz, vec3<f32>(0.02500000037252903f) + vec3<f32>(0.97500002384185791f) * dye_0, vec3<f32>(wet_0)) * (vec3<f32>(0.82899999618530273f) * rear_1 + vec3<f32>(0.34599998593330383f) * indirect_1) * vec3<f32>((1.0f - 0.33000001311302185f * wall_1 - 0.38999998569488525f * f2_0)) * vec3<f32>((1.0f - 0.8399999737739563f * fres_1)) + through_1 * vec3<f32>((0.1080000028014183f + 0.10999999940395355f * wall_1 + 0.79000002145767212f * fres_1));
    var glass_1 : vec3<f32>;
    if(ball_0)
    {
        glass_1 = glass_0 + vec3<f32>(((1.0f - smoothstep(0.026000000536441803f, 0.18600000441074371f, abs(nv_1 - 0.54400002956390381f))) * saturate(-1.7999999523162842f * n_3.z))) * (vec3<f32>(0.092000000178813934f) + vec3<f32>(0.41699999570846558f) * dye_0) * vec3<f32>(volume_0);
    }
    else
    {
        glass_1 = glass_0;
    }
    return max(vec3<f32>(0.0010000000474974513f), glass_1 + vec3<f32>(0.23000000417232513f, 0.2669999897480011f, 0.25900000333786011f) * vec3<f32>((seam_0 + 0.61000001430511475f * bead_0)) * (vec3<f32>(0.54000002145767212f) + vec3<f32>(0.46000000834465027f) * through_1)) * vec3<f32>(ao_2) + sun_0;
}

fn sashPane_0( params_5 : u32) -> bool
{
    return params_5 == u32(4287179536);
}

fn moonRay_0() -> vec3<f32>
{
    return normalize(vec3<f32>(-0.37099999189376831f, 1.0f, 0.31200000643730164f));
}

fn eveningRoom_0( uv_2 : vec2<f32>,  footprint_1 : f32) -> vec3<f32>
{
    var field_0 : vec3<f32> = printField_0(uv_2);
    var p_15 : vec2<f32> = field_0.xy;
    var seed_2 : f32 = fract(0.6180340051651001f * field_0.z + 0.21299999952316284f);
    var q_11 : vec2<f32> = p_15 - vec2<f32>(0.2630000114440918f + 0.48399999737739563f * seed_2, 0.65799999237060547f);
    var _S93 : f32 = p_15.x;
    var _S94 : f32 = p_15.y;
    var edge_0 : f32 = 0.037000000476837158f + 0.29499998688697815f * seed_2 + 0.027000000700354576f * cos(6.2829999923706055f * _S94);
    return mix(vec3<f32>(0.008999999612569809f, 0.012000000104308128f, 0.023000000044703484f), mix(mix(vec3<f32>(0.64800000190734863f, 0.22100000083446503f, 0.057999998331069946f), vec3<f32>(1.1339999437332153f, 0.64200001955032349f, 0.2370000034570694f), vec3<f32>(smoothstep(0.39100000262260437f, 0.76899999380111694f, seed_2))), vec3<f32>(0.22599999606609344f, 0.41699999570846558f, 0.67799997329711914f), vec3<f32>(smoothstep(0.75400000810623169f, 0.83799999952316284f, seed_2))), vec3<f32>((smoothstep(0.24500000476837158f, 0.45399999618530273f, seed_2) * (1.0f - smoothstep(0.85199999809265137f, 0.91500002145767212f, seed_2))))) * vec3<f32>(((0.12700000405311584f + 0.87300002574920654f * revealWeight_0(p_15, footprint_1)) * (0.36500000953674316f + 0.63499999046325684f * saturate(1.0f - dot(q_11, q_11) * 2.4700000286102295f)) * (1.0f - (1.0f - smoothstep(0.052000001072883606f, 0.32699999213218689f, footprint_1)) * (0.36000001430511475f * (1.0f - smoothstep(edge_0 - 0.024000000208616257f, edge_0 + 0.024000000208616257f + footprint_1, mix(_S93, 1.0f - _S93, step(0.49200001358985901f, seed_2)))) + 0.52399998903274536f * (1.0f - smoothstep(0.017000000923871994f, 0.035999998450279236f + 0.43000000715255737f * footprint_1, min(abs(_S94 - 0.73100000619888306f), abs(_S93 - 0.5f))))))));
}

fn boatWater_0( at_0 : vec2<f32>) -> vec4<f32>
{
    var wake_0 : vec4<f32> = vec4<f32>(0.0f);
    var heading_0 : vec2<f32> = f_0.waterHull_0.zw;
    var energy_0 : f32 = dot(heading_0, heading_0);
    if((energy_0 > 9.9999997473787516e-05f))
    {
        var range_0 : f32 = clamp(f_0.anchor_0.w, 4.0f, 96.0f);
        var delta_0 : vec2<f32> = (at_0 - f_0.waterHull_0.xy) / vec2<f32>(range_0);
        if(((dot(delta_0, delta_0)) < 4.619999885559082f))
        {
            var force_0 : f32 = sqrt(energy_0);
            var a_3 : vec2<f32> = heading_0 / vec2<f32>(force_0);
            var b_1 : vec2<f32> = vec2<f32>(a_3.y, - a_3.x);
            var side_2 : f32 = dot(delta_0, b_1);
            var aft_0 : f32 = 0.43299999833106995f - dot(delta_0, a_3);
            var offset_3 : f32 = (abs(side_2) - (0.092000000178813934f + 0.21299999952316284f * aft_0 + 0.090000003576278687f * smoothstep(0.0f, 0.3529999852180481f, aft_0))) / (0.043999999761581421f + 0.065999999642372131f * saturate(aft_0));
            var hold_0 : f32 = smoothstep(-0.076999999582767487f, 0.14599999785423279f, aft_0) * (1.0f - smoothstep(0.54000002145767212f, 2.3580000400543213f, aft_0)) * force_0;
            var _S95 : f32 = max(0.0f, 1.0f - abs(offset_3));
            var _S96 : f32 = offset_3 + 1.2380000352859497f;
            var _S97 : f32 = max(0.0f, 1.0f - abs(_S96) * 1.2619999647140503f);
            var _S98 : vec2<f32> = wake_0.xy + (b_1 * vec2<f32>(f32((i32(sign((side_2)))))) + a_3 * vec2<f32>(0.23000000417232513f)) * vec2<f32>(hold_0) * vec2<f32>((_S95 * offset_3 * 0.86400002241134644f + _S97 * _S96 * 0.33700001239776611f));
            wake_0.x = _S98.x;
            wake_0.y = _S98.y;
            var phase_0 : f32 = 39.0f * aft_0 - 6.9000000953674316f * f_0.rightTime_0.w + side_2 * 1.9700000286102295f;
            var ripple_1 : f32 = sin(phase_0 + 2.3299999237060547f * offset_3) + 0.52999997138977051f * sin(0.47900000214576721f * phase_0 - offset_3 * 3.4900000095367432f);
            var track_0 : f32 = offset_3 - 0.16899999976158142f * ripple_1;
            wake_0[i32(2)] = wake_0[i32(2)] + hold_0 * (max(0.0f, 1.0f - abs(track_0)) * (0.85699999332427979f + 0.22200000286102295f * ripple_1) + 0.42300000786781311f * max(0.0f, 1.0f - abs(track_0 + 1.246999979019165f) * 1.5740000009536743f) + (1.0f - smoothstep(0.0099999997764825821f, 0.10700000077486038f + 0.16500000655651093f * max(0.0f, aft_0 - 0.81699997186660767f), abs(side_2 + 0.023000000044703484f * ripple_1))) * (smoothstep(0.76999998092651367f, 1.0900000333786011f, aft_0) * (0.42599999904632568f + 0.14399999380111694f * ripple_1)));
            wake_0[i32(3)] = wake_0[i32(3)] + hold_0 * range_0 * (0.013399999588727951f * _S95 + 0.0052000000141561031f * _S97);
        }
    }
    if(((f_0.waterRing_0.w) > 0.0f))
    {
        var q_12 : vec2<f32> = at_0 - f_0.waterRing_0.xy;
        var r_4 : f32 = f_0.waterRing_0.z;
        var width_2 : f32 = clamp(0.12099999934434891f * r_4, 0.56999999284744263f, 7.6399998664855957f);
        var _S99 : f32 = r_4 + width_2;
        if(((dot(q_12, q_12)) < (_S99 * _S99)))
        {
            var _S100 : f32 = max(0.0010000000474974513f, length(q_12));
            var delta_1 : f32 = (_S100 - r_4) / width_2;
            var k_2 : f32 = f_0.waterRing_0.w * max(0.0f, 1.0f - abs(delta_1));
            var _S101 : f32 = delta_1 + 1.6519999504089355f;
            var inner_1 : f32 = f_0.waterRing_0.w * max(0.0f, 1.0f - abs(_S101));
            var _S102 : vec2<f32> = wake_0.xy + q_12 / vec2<f32>(_S100) * vec2<f32>((k_2 * delta_1 + inner_1 * _S101 * 0.41800001263618469f));
            wake_0.x = _S102.x;
            wake_0.y = _S102.y;
            wake_0[i32(2)] = wake_0[i32(2)] + (k_2 + inner_1 * 0.43700000643730164f);
            wake_0[i32(3)] = wake_0[i32(3)] + width_2 * (0.24899999797344208f * k_2 + 0.098999999463558197f * inner_1);
        }
    }
    return wake_0;
}

fn movieUV_0( q_13 : vec2<f32>) -> vec2<f32>
{
    return (q_13 - vec2<f32>(-2.2869999408721924f, 1.5789999961853027f)) / vec2<f32>(3.5109999179840088f, 1.2480000257492065f);
}

fn puppetShadow_0( q_14 : vec2<f32>) -> f32
{
    var slope_5 : f32 = (f_0.anchor_0.y + 4.2600002288818359f) / 1.2239999771118164f;
    var at_1 : vec2<f32> = (mix(vec2<f32>(0.60399997234344482f, 2.1410000324249268f), q_14, vec2<f32>(saturate(slope_5))) - f_0.anchor_0.xz) / vec2<f32>(max(0.10000000149011612f, f_0.anchor_0.w));
    var profile_0 : f32 = sin(f_0.puppet_0.x);
    var _S103 : f32 = at_1.x;
    var x_2 : f32 = abs(_S103) - mix(0.27300000190734863f, 0.46900001168251038f, abs(profile_0));
    var y_0 : f32 = at_1.y + 0.17599999904632568f;
    var width_3 : f32 = 0.10700000077486038f + 0.1379999965429306f * f_0.puppet_0.z;
    return 1.0f - 0.76099997758865356f * (1.0f - smoothstep(-0.035999998450279236f, 0.046999998390674591f, min(max(x_2, abs(y_0 - width_3 - f_0.puppet_0.y * (0.29100000858306885f + _S103 * 0.4869999885559082f * profile_0)) - width_3), max(x_2, abs(y_0 + 0.083999998867511749f) - 0.097000002861022949f)))) * step(0.0f, slope_5) * step(slope_5, 1.0f) * f_0.puppet_0.w;
}

fn cinemaGate_0( p_16 : vec3<f32>) -> vec3<f32>
{
    var offset_4 : vec3<f32> = p_16 - f_0.anchor_0.xyz;
    var _S104 : vec2<f32> = offset_4.xy;
    var along_0 : f32 = dot(_S104, f_0.projection_0.xy);
    var spot_0 : vec2<f32> = vec2<f32>(dot(_S104, vec2<f32>(f_0.projection_0.y, - f_0.projection_0.x)), (offset_4.z - 0.17299999296665192f * f_0.world_0.x) / 0.62999999523162842f) / vec2<f32>(max(0.024000000208616257f, 0.18600000441074371f * f_0.world_0.x + 0.44600000977516174f * max(0.0f, along_0)));
    var box_0 : vec2<f32> = abs(spot_0) - vec2<f32>(0.81400001049041748f);
    return vec3<f32>(spot_0, f_0.projection_0.z * (smoothstep(0.34099999070167542f, 0.59600001573562622f, along_0 / f_0.world_0.x) * (1.0f - smoothstep(0.86699998378753662f, 1.0f, along_0 / min(119.0f, f_0.world_0.x * 6.179999828338623f)))) * (1.0f - smoothstep(0.10499999672174454f, 0.24300000071525574f, length(max(box_0, vec2<f32>(0.0f))) + min(max(box_0.x, box_0.y), 0.0f))));
}

fn subjectDistance_0( d_3 : f32,  lens_0 : f32,  large_0 : f32) -> f32
{
    return max(0.059999998658895493f, d_3 - 0.91100001335144043f * lens_0 * large_0 * (1.0f - 0.41999998688697815f * smoothstep(lens_0 * 0.87000000476837158f, lens_0 * 1.2200000286102295f + 63.0f, d_3)));
}

fn lensDepth_0( z_1 : f32) -> f32
{
    return 1.0f / max(z_1, 0.0010000000474974513f);
}

struct Pixel_0
{
    @location(0) hdr_1 : vec4<f32>,
    @location(1) aux_0 : vec4<f32>,
};

fn paintTown_0( frag_2 : Out_0,  hi_1 : texture_2d_array<f32>,  hn_1 : texture_2d_array<f32>,  low_1 : texture_2d_array<f32>,  ln_1 : texture_2d_array<f32>,  closeMap_1 : texture_depth_2d,  cityMap_1 : texture_depth_2d,  movers_1 : texture_depth_2d,  streetMap_1 : texture_depth_2d,  skyMap_1 : texture_depth_2d,  letters_1 : texture_2d<f32>,  mirror_1 : texture_2d<f32>,  poster_2 : texture_2d<f32>,  moviePrint_1 : texture_2d<f32>) -> Pixel_0
{
    var c_0 : vec3<f32> = frag_2.color_0.xyz;
    var ng_0 : vec3<f32> = normalize(frag_2.normal_0);
    var toEye_0 : vec3<f32> = f_0.eyeTan_0.xyz - frag_2.wp_0;
    var z_2 : f32 = - dot(toEye_0, f_0.directionAspect_0.xyz);
    var V_2 : vec3<f32> = normalize(toEye_0);
    var L_4 : vec3<f32> = f_0.sunlight_0.xyz;
    var kind_1 : u32 = ((frag_2.params_4) & (u32(255)));
    var postal_0 : bool = kind_1 == u32(32);
    var kind_2 : u32;
    if(postal_0)
    {
        kind_2 = u32(2);
    }
    else
    {
        kind_2 = kind_1;
    }
    var rough_4 : f32 = f32(((((frag_2.params_4) >> (u32(8)))) & (u32(255)))) / 255.0f;
    var metal_0 : f32 = f32(((((frag_2.params_4) >> (u32(16)))) & (u32(255)))) / 255.0f;
    var d1_1 : vec2<f32> = dpdx(frag_2.uv_1);
    var d2_1 : vec2<f32> = dpdy(frag_2.uv_1);
    var dp1_1 : vec3<f32> = dpdx(frag_2.wp_0);
    var dp2_1 : vec3<f32> = dpdy(frag_2.wp_0);
    var uvWidth_0 : vec2<f32> = abs(d1_1) + abs(d2_1);
    var _S105 : f32 = uvWidth_0.x;
    var _S106 : f32 = uvWidth_0.y;
    var _S107 : f32 = max(_S105, _S106);
    var ao_3 : f32 = frag_2.color_0.w;
    var _S108 : vec2<f32> = vec2<f32>(vec2<i32>(i32(0)));
    var sail_0 : bool = (frag_2.params_4) == u32(49940);
    var _S109 : bool = kind_2 == u32(17);
    var twoSide_0 : bool;
    if(_S109)
    {
        twoSide_0 = true;
    }
    else
    {
        twoSide_0 = kind_2 == u32(21);
    }
    if(twoSide_0)
    {
        twoSide_0 = true;
    }
    else
    {
        twoSide_0 = kind_2 == u32(33);
    }
    if(twoSide_0)
    {
        twoSide_0 = true;
    }
    else
    {
        twoSide_0 = kind_2 == u32(35);
    }
    if(twoSide_0)
    {
        twoSide_0 = true;
    }
    else
    {
        twoSide_0 = sail_0;
    }
    var mandarin_0 : bool;
    if(twoSide_0)
    {
        mandarin_0 = ((dot(ng_0, V_2)) < 0.0f);
    }
    else
    {
        mandarin_0 = false;
    }
    var ng_1 : vec3<f32>;
    if(mandarin_0)
    {
        ng_1 = - ng_0;
    }
    else
    {
        ng_1 = ng_0;
    }
    var _S110 : f32 = frag_2.wp_0.y;
    var _S111 : f32 = frag_2.wp_0.x;
    var _S112 : f32 = abs(_S111);
    var _S113 : f32 = frag_2.wp_0.z;
    var outer_1 : f32 = 1.0f - (1.0f - smoothstep(-0.30000001192092896f, 1.4500000476837158f, _S110)) * (1.0f - smoothstep(2.630000114440918f, 3.3499999046325684f, _S112)) * smoothstep(-5.7100000381469727f, -5.380000114440918f, _S110) * f_0.world_0.y * (1.0f - smoothstep(3.0999999046325684f, 3.4700000286102295f, _S113));
    var sodaActive_0 : bool = sodaRoomVisible_0();
    var orchardSkin_0 : bool;
    var wetCut_0 : bool;
    var glow_0 : bool;
    var c_1 : vec3<f32>;
    var horizon_0 : vec3<f32>;
    var ao_4 : f32;
    var rough_5 : f32;
    var metal_1 : f32;
    var passage_0 : f32;
    var strength_1 : f32;
    var soda_0 : f32;
    var workshop_0 : f32;
    var shadow_1 : f32;
    var grad_1 : vec2<f32>;
    var t_2 : vec2<f32>;
    if((kind_2 < u32(12)))
    {
        var a_4 : vec4<f32>;
        var n_4 : vec4<f32>;
        if((kind_2 < u32(3)))
        {
            var _S114 : vec3<f32> = vec3<f32>(frag_2.uv_1, f32(kind_2));
            a_4 = (textureSample((hi_1), (tri_0), ((_S114)).xy, i32(((_S114)).z)));
            n_4 = (textureSample((hn_1), (tri_0), ((_S114)).xy, i32(((_S114)).z)));
        }
        else
        {
            var _S115 : vec3<f32> = vec3<f32>(frag_2.uv_1, f32(kind_2 - u32(3)));
            a_4 = (textureSample((low_1), (tri_0), ((_S115)).xy, i32(((_S115)).z)));
            n_4 = (textureSample((ln_1), (tri_0), ((_S115)).xy, i32(((_S115)).z)));
        }
        var l_0 : f32 = dot(a_4.xyz, vec3<f32>(0.30000001192092896f, 0.5899999737739563f, 0.10999999940395355f));
        if(kind_2 == u32(0))
        {
            var strip_1 : bool = (((frag_2.params_4) >> (u32(24)))) == u32(255);
            if(strip_1)
            {
                grad_1 = frag_2.uv_1.yx * vec2<f32>(-0.25f, 0.54000002145767212f);
            }
            else
            {
                grad_1 = frag_2.uv_1 * vec2<f32>(5.0f, 1.2699999809265137f);
            }
            var _S116 : vec3<f32> = vec3<f32>(grad_1, 1.0f);
            var scratches_0 : vec3<f32> = (textureSample((hi_1), (tri_0), ((_S116)).xy, i32(((_S116)).z))).xyz;
            var fibres_0 : vec2<f32> = (textureSample((hn_1), (tri_0), ((_S116)).xy, i32(((_S116)).z))).xy - vec2<f32>(0.5f);
            if(strip_1)
            {
                t_2 = fibres_0.yx * vec2<f32>(-0.54000002145767212f, 0.25f);
            }
            else
            {
                t_2 = fibres_0;
            }
            var stain_0 : f32 = saturate((dot(scratches_0, vec3<f32>(0.2800000011920929f, 0.55000001192092896f, 0.17000000178813934f)) - 0.18999999761581421f) * 7.0f);
            var c_2 : vec3<f32> = c_0 * (a_4.xyz / vec3<f32>(0.69999998807907104f, 0.49000000953674316f, 0.28999999165534973f));
            if(strip_1)
            {
                ao_4 = 0.80000001192092896f;
            }
            else
            {
                ao_4 = 1.0f;
            }
            var grain_0 : f32 = ao_4 - 0.63999998569488525f * smoothstep(0.00075000000651925802f, 0.0060000000521540642f, _S107);
            var c_3 : vec3<f32> = c_2 * vec3<f32>(mix(0.78799998760223389f, 0.68999999761581421f + 0.55000001192092896f * stain_0, grain_0));
            var _S117 : vec2<f32> = n_4.xy + t_2 * vec2<f32>((0.72000002861022949f * grain_0));
            n_4.x = _S117.x;
            n_4.y = _S117.y;
            var _S118 : f32 = frag_2.uv_1.x;
            var blur_3 : f32 = clamp(4.0f * _S105, 0.004999999888241291f, 0.25f);
            var _S119 : f32 = max(0.0080000003799796104f, blur_3);
            var c_4 : vec3<f32> = c_3 * vec3<f32>((1.0f - 0.41999998688697815f * ((1.0f - smoothstep(_S119 - blur_3, _S119 + blur_3, abs(fract(_S118 * 8.0f + 0.5f) - 0.5f))) * (0.0080000003799796104f / _S119))));
            var smoothWood_0 : f32 = (1.0f - smoothstep(0.070000000298023224f, 0.23999999463558197f, abs(_S113))) * (1.0f - smoothstep(-0.33000001311302185f, 0.090000003576278687f, _S110)) * f_0.world_0.y;
            var strength_2 : f32 = 1.2899999618530273f - 0.4699999988079071f * smoothWood_0;
            var _S120 : f32 = 1.309999942779541f - 0.28999999165534973f * smoothWood_0;
            if(strip_1)
            {
                var path_0 : f32 = saturate(7.0f * (0.69599997997283936f - rough_4));
                var lip_3 : f32 = 1.0f - ao_3;
                a_4[i32(3)] = mix(0.5910000205039978f - 0.10300000011920929f * path_0 + 0.23999999463558197f * lip_3, a_4.w, 0.1550000011920929f + 0.20800000429153442f * grain_0);
                var strength_3 : f32 = strength_2 * (1.0f - 0.2199999988079071f * path_0);
                var resolve_0 : f32 = 1.0f - smoothstep(0.12399999797344208f, 0.43299999833106995f, dot(uvWidth_0, vec2<f32>(532.0f, 16.0f)));
                var u_3 : f32 = fract(_S118 * 491.0f + stain_0 * 0.28600001335144043f + l_0 * 0.82400000095367432f + 0.42300000786781311f * sin(17.209999084472656f * frag_2.uv_1.y + 42.159999847412109f * _S118)) - 0.5f;
                var hollow_0 : f32 = saturate(1.3700000047683716f - 7.5799999237060547f * abs(u_3));
                var spring_0 : f32 = resolve_0 * (0.23000000417232513f - hollow_0);
                var burnish_0 : f32 = saturate(0.50999999046325684f + 2.7899999618530273f * (l_0 - 0.34999999403953552f) + 0.41100001335144043f * (stain_0 - 0.23999999463558197f));
                var c_5 : vec3<f32> = c_4 * (vec3<f32>(1.0f) + vec3<f32>(0.14699999988079071f, 0.19200000166893005f, 0.25699999928474426f) * vec3<f32>(spring_0)) + vec3<f32>(0.0070000002160668373f, 0.013000000268220901f, 0.023000000044703484f) * vec3<f32>(burnish_0) * vec3<f32>((1.0f - 0.72000002861022949f * lip_3));
                n_4[i32(0)] = n_4[i32(0)] + u_3 * hollow_0 * resolve_0 * 0.28400000929832458f;
                a_4[i32(3)] = clamp(a_4.w + 0.17000000178813934f * (0.5f - burnish_0) - 0.15999999642372131f * spring_0, 0.32400000095367432f, 0.85900002717971802f);
                c_1 = c_5;
                strength_1 = strength_3;
            }
            else
            {
                c_1 = c_4;
                strength_1 = strength_2;
            }
            if(((f_0.loft_0.z) > 0.0f))
            {
                mandarin_0 = ((f_0.loft_0.w) < 0.28999999165534973f);
            }
            else
            {
                mandarin_0 = false;
            }
            if(mandarin_0)
            {
                mandarin_0 = ((abs(frag_2.local_0.z - 1.5789999961853027f)) < 0.0010000000474974513f);
            }
            else
            {
                mandarin_0 = false;
            }
            if(mandarin_0)
            {
                mandarin_0 = ((abs(frag_2.local_0.x)) < 0.7850000262260437f);
            }
            else
            {
                mandarin_0 = false;
            }
            if(mandarin_0)
            {
                mandarin_0 = ((frag_2.local_0.y) > -2.7869999408721924f);
            }
            else
            {
                mandarin_0 = false;
            }
            if(mandarin_0)
            {
                mandarin_0 = ((frag_2.local_0.y) < -1.406000018119812f);
            }
            else
            {
                mandarin_0 = false;
            }
            if(mandarin_0)
            {
                var d_4 : vec2<f32> = frag_2.local_0.xy - f_0.loft_0.xy;
                var root_0 : f32 = length(d_4);
                var q_15 : vec2<f32> = d_4 * vec2<f32>(1.190000057220459f, 0.8190000057220459f);
                var face_0 : f32 = floor(atan2(q_15.y, q_15.x + 9.99999997475242708e-07f) * 1.4323945045471191f + 0.5f);
                var angle_1 : f32 = face_0 * 0.69813168048858643f;
                var _S121 : f32 = cos(angle_1);
                var _S122 : f32 = sin(angle_1);
                var _S123 : f32 = max(0.0f, dot(q_15, vec2<f32>(_S121, _S122)));
                var seam_1 : f32 = dot(q_15, vec2<f32>(- _S122, _S121)) + (sin(_S123 * 84.360000610351562f + face_0 * 1.7599999904632568f) * 0.0070000002160668373f + (fract(_S123 * 12.729999542236328f + face_0 * 17.687000274658203f) - 0.5f) * 0.012000000104308128f + sin(face_0 * 2.130000114440918f + _S123 * 29.700000762939453f) * 0.018999999389052391f) * smoothstep(0.0030000000260770321f, 0.046999998390674591f, root_0);
                var _S124 : f32 = min(abs(seam_1), abs(seam_1 - (_S123 - 0.1379999965429306f) * (0.64099997282028198f + 0.18000000715255737f * sin(face_0 * 2.3900001049041748f))) * 1.5099999904632568f + 0.023000000044703484f * (1.0f - smoothstep(0.13500000536441803f, 0.18700000643730164f, _S123)));
                var halfWidth_0 : f32 = 0.002199999988079071f + 0.0082000000402331352f * (1.0f - smoothstep(0.0f, 0.4699999988079071f, _S123));
                var aa_0 : f32 = clamp(0.51999998092651367f * (length(dp1_1) + length(dp2_1)), 0.00062000000616535544f, 0.014999999664723873f);
                var edge_1 : f32 = 1.0f - smoothstep(halfWidth_0, halfWidth_0 + aa_0, _S124);
                var active_0 : f32 = (1.0f - smoothstep(0.58099997043609619f * f_0.loft_0.z, 0.74099999666213989f * f_0.loft_0.z + 0.0020000000949949026f, root_0)) * (1.0f - smoothstep(0.0f, 0.28999999165534973f, f_0.loft_0.w));
                var ao_5 : f32 = ao_3 * (1.0f - 0.6600000262260437f * active_0 * edge_1);
                c_1 = mix(mix(c_1, vec3<f32>(0.93000000715255737f, 0.59399998188018799f, 0.29800000786781311f), vec3<f32>((active_0 * 0.72399997711181641f * max(0.0f, 1.0f - smoothstep(halfWidth_0 + 0.00039999998989515007f, halfWidth_0 + 0.0038000000640749931f + aa_0, _S124) - edge_1)))), vec3<f32>(0.13099999725818634f, 0.059000000357627869f, 0.026000000536441803f), vec3<f32>((active_0 * edge_1)));
                ao_4 = ao_5;
            }
            else
            {
                ao_4 = ao_3;
            }
            metal_1 = _S120;
        }
        else
        {
            if(kind_2 == u32(1))
            {
                var _S125 : vec3<f32> = vec3<f32>(0.0f);
                if(((f_0.world_0.x) < 1.3899999856948853f))
                {
                    mandarin_0 = ((f_0.world_0.y) > 0.5f);
                }
                else
                {
                    mandarin_0 = false;
                }
                if(mandarin_0)
                {
                    var _S126 : vec3<f32> = frag_2.local_0.xyz;
                    c_1 = abs(cross(dpdx(_S126), dpdy(_S126)));
                }
                else
                {
                    c_1 = _S125;
                }
                var _S127 : vec3<f32> = vec3<f32>(frag_2.uv_1 * vec2<f32>(0.62999999523162842f, 3.8599998950958252f), 0.0f);
                var fibre_0 : f32 = (textureSample((hi_1), (tri_0), ((_S127)).xy, i32(((_S127)).z))).y;
                var ridge_0 : vec2<f32> = (textureSample((hn_1), (tri_0), ((_S127)).xy, i32(((_S127)).z))).xy - vec2<f32>(0.5f);
                var c_6 : vec3<f32> = c_0 * (a_4.xyz / vec3<f32>(0.41999998688697815f, 0.25999999046325684f, 0.15000000596046448f));
                var fade_0 : f32 = smoothstep(0.0012000000569969416f, 0.014000000432133675f, _S107);
                var fleck_0 : f32 = mix(0.43999999761581421f + 1.4299999475479126f * fibre_0, 0.88599997758865356f, 0.57999998331069946f * fade_0);
                var slope_6 : f32 = 0.47999998927116394f - 0.28999999165534973f * fade_0;
                var strength_4 : f32 = 1.3600000143051147f - 0.49000000953674316f * fade_0;
                var contrast_0 : f32 = 1.2100000381469727f - 0.15999999642372131f * fade_0;
                var growth_0 : f32 = clamp((fibre_0 - 0.31099998950958252f) * 3.4100000858306885f + (l_0 - 0.21600000560283661f) * 2.4300000667572021f, -0.4699999988079071f, 0.38999998569488525f);
                var pores_0 : f32 = (1.0f - smoothstep(0.11900000274181366f, 0.22900000214576721f, l_0)) * (1.0f - fade_0);
                a_4[i32(3)] = clamp(a_4.w - 0.23199999332427979f * growth_0 + 0.14800000190734863f * pores_0, 0.34700000286102295f, 0.91699999570846558f);
                var c_7 : vec3<f32> = c_6 * (vec3<f32>(0.98900002241134644f, 1.0130000114440918f, 1.0470000505447388f) + vec3<f32>(0.034000001847743988f, 0.061000000685453415f, 0.12399999797344208f) * vec3<f32>(growth_0)) + vec3<f32>(0.0f, 0.0040000001899898052f, 0.012000000104308128f) * vec3<f32>((1.0f - pores_0));
                if((outer_1 < 1.0f))
                {
                    mandarin_0 = ((f_0.world_0.x) < 1.3899999856948853f);
                }
                else
                {
                    mandarin_0 = false;
                }
                if(mandarin_0)
                {
                    mandarin_0 = (_S110 < 0.74000000953674316f);
                }
                else
                {
                    mandarin_0 = false;
                }
                if(mandarin_0)
                {
                    var shop_0 : f32 = (1.0f - outer_1) * (1.0f - smoothstep(1.0399999618530273f, 1.3899999856948853f, f_0.world_0.x)) * (1.0f - smoothstep(0.25999999046325684f, 0.74000000953674316f, _S110)) * (1.0f - smoothstep(2.559999942779541f, 2.7300000190734863f, _S112));
                    var uvArea_0 : f32 = abs(d1_1.x * d2_1.y - d1_1.y * d2_1.x);
                    var _S128 : f32 = max(1.00000001954148138e-24f, dot(c_1, c_1));
                    var raw_0 : f32 = smoothstep(25.0f * _S128, 49.0f * _S128, uvArea_0 * uvArea_0);
                    var blur_4 : f32 = smoothstep(0.0013000000035390258f, 0.014000000432133675f, max(0.62999999523162842f * _S105, 3.8599998950958252f * _S106));
                    var line_0 : f32 = clamp(fibre_0 - 0.31200000643730164f, -0.19799999892711639f, 0.18700000643730164f) * (1.0f - 0.81999999284744263f * blur_4);
                    var fleck_1 : f32 = mix(fleck_0, 0.90799999237060547f + (0.9100000262260437f - 0.47999998927116394f * raw_0) * line_0, shop_0);
                    var _S129 : f32 = mix(slope_6, (0.36399999260902405f - 0.18999999761581421f * raw_0) * (1.0f - 0.81000000238418579f * blur_4), shop_0);
                    var c_8 : vec3<f32> = mix(c_7, c_0, vec3<f32>((0.31999999284744263f * raw_0 * shop_0)));
                    var strength_5 : f32 = strength_4 * (1.0f - shop_0 * (0.15999999642372131f + 0.2199999988079071f * raw_0));
                    var _S130 : f32 = mix(contrast_0, 1.1030000448226929f - 0.076999999582767487f * fade_0 - 0.13099999725818634f * raw_0, shop_0);
                    a_4[i32(3)] = mix(a_4.w, 0.54000002145767212f + 0.18000000715255737f * raw_0, shop_0 * (0.23999999463558197f + 0.43999999761581421f * raw_0 + 0.17000000178813934f * blur_4));
                    var _S131 : f32 = max(c_1.x, max(c_1.y, c_1.z));
                    var post_0 : bool = ((abs(_S131 - 0.048840999603271484f * uvArea_0)) < (0.00062000000616535544f * uvArea_0));
                    if(((abs(_S131 - 0.084100000560283661f * uvArea_0)) < (0.00083999999333173037f * uvArea_0)))
                    {
                        mandarin_0 = ((abs(frag_2.local_0.y)) < 0.059000000357627869f);
                    }
                    else
                    {
                        mandarin_0 = false;
                    }
                    if(mandarin_0)
                    {
                        mandarin_0 = (_S112 < 1.7200000286102295f);
                    }
                    else
                    {
                        mandarin_0 = false;
                    }
                    if(mandarin_0)
                    {
                        mandarin_0 = (_S110 > -0.87000000476837158f);
                    }
                    else
                    {
                        mandarin_0 = false;
                    }
                    var peg_0 : bool = ((abs(_S131 - 0.02992900088429451f * uvArea_0)) < (0.0003800000122282654f * uvArea_0));
                    if(post_0)
                    {
                        orchardSkin_0 = true;
                    }
                    else
                    {
                        orchardSkin_0 = mandarin_0;
                    }
                    if(orchardSkin_0)
                    {
                        orchardSkin_0 = true;
                    }
                    else
                    {
                        orchardSkin_0 = peg_0;
                    }
                    if(orchardSkin_0)
                    {
                        if(mandarin_0)
                        {
                            horizon_0 = frag_2.local_0.xyz;
                        }
                        else
                        {
                            horizon_0 = frag_2.local_0.zxy;
                        }
                        if(mandarin_0)
                        {
                            ao_4 = 1.0f;
                        }
                        else
                        {
                            ao_4 = 1.4700000286102295f;
                        }
                        var _S132 : f32 = horizon_0.z;
                        var _S133 : f32 = horizon_0.y;
                        var ring_0 : f32 = (_S132 * (74.0f + 164.0f * _S133) + _S133 * (46.0f - 97.0f * _S133) + horizon_0.x * (1.7200000286102295f + 4.9099998474121094f * _S132)) * ao_4;
                        if(mandarin_0)
                        {
                            rough_5 = 0.28999999165534973f;
                        }
                        else
                        {
                            if(peg_0)
                            {
                                rough_5 = 0.17299999296665192f;
                            }
                            else
                            {
                                rough_5 = 0.22100000083446503f;
                            }
                        }
                        var split_0 : f32 = shop_0 * raw_0;
                        var _S134 : vec3<f32> = mix(c_8, c_0 * vec3<f32>(0.99900001287460327f, 0.94499999284744263f, 0.84899997711181641f) * (vec3<f32>(1.0f) + vec3<f32>(0.10300000011920929f, 0.15600000321865082f, 0.19099999964237213f) * vec3<f32>(((0.21250000596046448f - saturate(1.3500000238418579f - 8.0f * abs(fract(ring_0) - 0.5f))) * (1.0f - smoothstep(0.0010999999940395355f, 0.0048000002279877663f, _S107 * rough_5 * ao_4))))), vec3<f32>((0.93000000715255737f * split_0)));
                        var _S135 : f32 = mix(fleck_1, 0.98400002717971802f + 0.23999999463558197f * line_0, split_0);
                        a_4[i32(3)] = mix(a_4.w, 0.83700001239776611f, split_0);
                        var strength_6 : f32 = strength_5 * (1.0f - 0.57999998331069946f * split_0);
                        ao_4 = _S135;
                        horizon_0 = _S134;
                        strength_1 = strength_6;
                    }
                    else
                    {
                        ao_4 = fleck_1;
                        horizon_0 = c_8;
                        strength_1 = strength_5;
                    }
                    rough_5 = _S129;
                    metal_1 = _S130;
                }
                else
                {
                    ao_4 = fleck_0;
                    rough_5 = slope_6;
                    metal_1 = contrast_0;
                    horizon_0 = c_7;
                    strength_1 = strength_4;
                }
                var c_9 : vec3<f32> = horizon_0 * vec3<f32>(ao_4);
                var _S136 : vec2<f32> = n_4.xy + vec2<f32>(rough_5) * ridge_0;
                n_4.x = _S136.x;
                n_4.y = _S136.y;
                c_1 = c_9;
                ao_4 = ao_3;
            }
            else
            {
                if(kind_2 == u32(2))
                {
                    var chips_0 : f32 = smoothstep(0.47999998927116394f, 0.77999997138977051f, l_0);
                    var _S137 : vec3<f32> = vec3<f32>(chips_0);
                    var _S138 : vec3<f32> = vec3<f32>(frag_2.uv_1 * vec2<f32>(1.3300000429153442f), 7.0f);
                    var wear_0 : vec4<f32> = (textureSample((low_1), (tri_0), ((_S138)).xy, i32(((_S138)).z)));
                    var exposed_0 : f32 = smoothstep(0.054000001400709152f, 0.2199999988079071f, wear_0.x - wear_0.y) * 0.82999998331069946f;
                    var _S139 : vec3<f32> = mix(mix(c_0 * vec3<f32>((0.31000000238418579f + l_0 * 1.4900000095367432f)), vec3<f32>(0.75999999046325684f, 0.54000002145767212f, 0.33000001311302185f), _S137), wear_0.xyz * vec3<f32>(1.2300000190734863f), vec3<f32>(exposed_0));
                    if(((f_0.biteLight_0.z) >= 1.0f))
                    {
                        mandarin_0 = (((frag_2.params_4) & (u32(16777215)))) == u32(33794);
                    }
                    else
                    {
                        mandarin_0 = false;
                    }
                    if(mandarin_0)
                    {
                        mandarin_0 = (_S111 > 2.5280001163482666f);
                    }
                    else
                    {
                        mandarin_0 = false;
                    }
                    if(mandarin_0)
                    {
                        mandarin_0 = (_S111 < 5.7899999618530273f);
                    }
                    else
                    {
                        mandarin_0 = false;
                    }
                    if(mandarin_0)
                    {
                        mandarin_0 = (_S110 > -5.4499998092651367f);
                    }
                    else
                    {
                        mandarin_0 = false;
                    }
                    if(mandarin_0)
                    {
                        mandarin_0 = (_S110 < 0.3190000057220459f);
                    }
                    else
                    {
                        mandarin_0 = false;
                    }
                    if(mandarin_0)
                    {
                        mandarin_0 = (_S113 < 2.9600000381469727f);
                    }
                    else
                    {
                        mandarin_0 = false;
                    }
                    if(mandarin_0)
                    {
                        var _S140 : f32 = c_0.x;
                        if(((c_0.y) > (_S140 + 0.15099999308586121f)))
                        {
                            mandarin_0 = ((c_0.z) > 0.26499998569488525f);
                        }
                        else
                        {
                            mandarin_0 = false;
                        }
                        if((_S140 > 0.67699998617172241f))
                        {
                            orchardSkin_0 = ((c_0.z) < 0.51999998092651367f);
                        }
                        else
                        {
                            orchardSkin_0 = false;
                        }
                        if(mandarin_0)
                        {
                            wetCut_0 = true;
                        }
                        else
                        {
                            wetCut_0 = orchardSkin_0;
                        }
                        if(wetCut_0)
                        {
                            var fine_0 : f32 = 1.0f - smoothstep(0.0030000000260770321f, 0.039000000804662704f, _S107);
                            var pit_0 : f32 = smoothstep(0.38999998569488525f, 0.82999998331069946f, max(chips_0, exposed_0) * (0.40999999642372131f + 0.5899999737739563f * fine_0) + 0.17000000178813934f * frag_2.local_0.w);
                            var iron_0 : vec3<f32> = mix(vec3<f32>(0.35400000214576721f, 0.16699999570846558f, 0.087999999523162842f), vec3<f32>(0.71299999952316284f, 0.41100001335144043f, 0.2070000022649765f), _S137);
                            var coat_0 : vec3<f32> = c_0 * vec3<f32>((0.96899998188018799f + clamp(l_0 - 0.43799999356269836f, -0.22599999606609344f, 0.14699999988079071f) * (0.27000001072883606f + 0.37999999523162842f * fine_0)));
                            if(orchardSkin_0)
                            {
                                c_1 = coat_0 * vec3<f32>(1.0210000276565552f, 0.93400001525878906f, 0.76800000667572021f);
                            }
                            else
                            {
                                c_1 = coat_0;
                            }
                            if(mandarin_0)
                            {
                                ao_4 = 0.70999997854232788f;
                            }
                            else
                            {
                                ao_4 = 0.42599999904632568f;
                            }
                            var _S141 : vec3<f32> = mix(c_1, iron_0, vec3<f32>((pit_0 * ao_4)));
                            var _S142 : f32 = 0.13099999725818634f + 0.22499999403953552f * fine_0 + 0.31799998879432678f * pit_0;
                            a_4[i32(3)] = 0.3580000102519989f + 0.082999996840953827f * (1.0f - fine_0) + 0.39100000262260437f * pit_0;
                            c_1 = _S141;
                            strength_1 = _S142;
                        }
                        else
                        {
                            c_1 = _S139;
                            strength_1 = 1.0f;
                        }
                    }
                    else
                    {
                        c_1 = _S139;
                        strength_1 = 1.0f;
                    }
                    ao_4 = ao_3;
                }
                else
                {
                    if(kind_2 == u32(3))
                    {
                        var _S143 : vec3<f32> = a_4.xyz / vec3<f32>(0.55000001192092896f, 0.49000000953674316f, 0.41999998688697815f);
                        if((frag_2.params_4) == u32(40451))
                        {
                            var mark_1 : f32 = clamp(l_0 - 0.49300000071525574f, -0.17499999701976776f, 0.15299999713897705f);
                            var _S144 : f32 = frag_2.uv_1.y;
                            var keep_0 : f32 = 1.0f - smoothstep(0.0031999999191612005f, 0.013000000268220901f, _S106);
                            var _S145 : vec3<f32> = vec3<f32>(1.0210000276565552f, 0.99400001764297485f, 0.96700000762939453f) + vec3<f32>(0.75999999046325684f, 1.0499999523162842f, 1.2200000286102295f) * vec3<f32>((mark_1 * 0.5899999737739563f + (0.43500000238418579f - saturate(1.3200000524520874f - 3.7699999809265137f * abs(fract(_S144 * (32.0f + 2.5999999046325684f * _S144) + 0.2800000011920929f * mark_1) - 0.5f))) * (0.093999996781349182f * keep_0)));
                            var _S146 : f32 = 0.28999999165534973f + 0.15999999642372131f * keep_0;
                            a_4[i32(3)] = 0.73100000619888306f - 0.20999999344348907f * mark_1;
                            c_1 = _S145;
                            strength_1 = _S146;
                        }
                        else
                        {
                            c_1 = _S143;
                            strength_1 = 1.3500000238418579f;
                        }
                        if((frag_2.params_4) == u32(52227))
                        {
                            mandarin_0 = true;
                        }
                        else
                        {
                            mandarin_0 = (frag_2.params_4) == u32(57859);
                        }
                        if(mandarin_0)
                        {
                            mandarin_0 = ((ng_1.z) > 0.68000000715255737f);
                        }
                        else
                        {
                            mandarin_0 = false;
                        }
                        if(mandarin_0)
                        {
                            mandarin_0 = (_S110 >= -0.023000000044703484f);
                        }
                        else
                        {
                            mandarin_0 = false;
                        }
                        if(mandarin_0)
                        {
                            mandarin_0 = (_S110 <= 24.5f);
                        }
                        else
                        {
                            mandarin_0 = false;
                        }
                        if(mandarin_0)
                        {
                            mandarin_0 = (_S112 < 6.7399997711181641f);
                        }
                        else
                        {
                            mandarin_0 = false;
                        }
                        if(mandarin_0)
                        {
                            mandarin_0 = (all((((abs(frag_2.wp_0 - frag_2.local_0.xyz)) < vec3<f32>(0.00050000002374872565f)))));
                        }
                        else
                        {
                            mandarin_0 = false;
                        }
                        if(mandarin_0)
                        {
                            var path_1 : f32 = (1.0f - smoothstep(0.13600000739097595f, 0.17200000584125519f, abs(_S113 + 0.14499999582767487f * clamp(_S110 - 1.1000000238418579f, 0.0f, 19.0f) + 0.02500000037252903f * saturate(2.0f * _S110)))) * smoothstep(0.68000000715255737f, 0.88999998569488525f, ng_1.z);
                            var fade_1 : f32 = smoothstep(0.0012000000569969416f, 0.0076000001281499863f, _S107);
                            var paint_0 : f32 = smoothstep(0.81000000238418579f, 0.86000001430511475f, frag_2.color_0.x);
                            var _S147 : vec3<f32> = vec3<f32>(1.0f);
                            var _S148 : vec3<f32> = mix(c_1, (_S147 + clamp(c_1 - _S147, vec3<f32>(-0.37999999523162842f), vec3<f32>(0.31000000238418579f)) * vec3<f32>((0.74699997901916504f - 0.23999999463558197f * fade_1 - 0.17399999499320984f * paint_0))) * vec3<f32>((1.0f - paint_0 * (0.05299999937415123f + 0.12600000202655792f * saturate(4.1999998092651367f * (0.46299999952316284f - l_0))))), vec3<f32>(path_1));
                            var strength_7 : f32 = strength_1 * (1.0f - path_1 * (0.2800000011920929f + 0.20999999344348907f * fade_1 + 0.18000000715255737f * paint_0));
                            a_4[i32(3)] = max(a_4.w, 0.33899998664855957f * path_1);
                            c_1 = _S148;
                            strength_1 = strength_7;
                        }
                        c_1 = c_0 * c_1;
                        ao_4 = ao_3;
                    }
                    else
                    {
                        if(kind_2 == u32(4))
                        {
                            var lime_0 : vec3<f32> = a_4.xyz / vec3<f32>(0.72000002861022949f, 0.61000001430511475f, 0.4699999988079071f);
                            if(sodaActive_0)
                            {
                                mandarin_0 = (_S111 > 2.7400000095367432f);
                            }
                            else
                            {
                                mandarin_0 = false;
                            }
                            if(mandarin_0)
                            {
                                mandarin_0 = (_S111 < 5.7800002098083496f);
                            }
                            else
                            {
                                mandarin_0 = false;
                            }
                            if(mandarin_0)
                            {
                                mandarin_0 = (_S110 > -5.440000057220459f);
                            }
                            else
                            {
                                mandarin_0 = false;
                            }
                            if(mandarin_0)
                            {
                                mandarin_0 = (_S110 < -0.26800000667572021f);
                            }
                            else
                            {
                                mandarin_0 = false;
                            }
                            if(mandarin_0)
                            {
                                if((frag_2.params_4) == u32(47620))
                                {
                                    mandarin_0 = true;
                                }
                                else
                                {
                                    mandarin_0 = (frag_2.params_4) == u32(43524);
                                }
                                if(mandarin_0)
                                {
                                    mandarin_0 = ((abs(_S113)) < 0.0020000000949949026f);
                                }
                                else
                                {
                                    mandarin_0 = false;
                                }
                                if(mandarin_0)
                                {
                                    mandarin_0 = ((ng_1.z) > 0.9100000262260437f);
                                }
                                else
                                {
                                    mandarin_0 = false;
                                }
                                if(mandarin_0)
                                {
                                    var edge_2 : f32 = saturate(3.8499999046325684f * (1.0f - ao_3));
                                    var wear_1 : f32 = (1.0f - edge_2) * (1.0f - 0.57999998331069946f * saturate(7.0f * (0.59200000762939453f - l_0)));
                                    var _S149 : vec3<f32> = vec3<f32>(1.0f);
                                    var _S150 : f32 = 0.25999999046325684f * (1.0f - smoothstep(0.0015999999595806003f, 0.014000000432133675f, _S107));
                                    var _S151 : vec3<f32> = _S149 + clamp(lime_0 - _S149, vec3<f32>(-0.31000000238418579f), vec3<f32>(0.25999999046325684f)) * vec3<f32>((0.47999998927116394f + _S150));
                                    var _S152 : f32 = 0.18000000715255737f + _S150 + 0.25f * edge_2;
                                    a_4[i32(3)] = 0.53100001811981201f - 0.27000001072883606f * wear_1 + 0.10899999737739563f * edge_2;
                                    n_4[i32(2)] = mix(n_4.z, 1.0f, 0.31000000238418579f * wear_1);
                                    c_1 = _S151;
                                    strength_1 = _S152;
                                }
                                else
                                {
                                    if((frag_2.params_4) == u32(54788))
                                    {
                                        mandarin_0 = (_S111 > 5.7399997711181641f);
                                    }
                                    else
                                    {
                                        mandarin_0 = false;
                                    }
                                    if(mandarin_0)
                                    {
                                        mandarin_0 = ((ng_1.x) < -0.89999997615814209f);
                                    }
                                    else
                                    {
                                        mandarin_0 = false;
                                    }
                                    if(mandarin_0)
                                    {
                                        var _S153 : vec3<f32> = vec3<f32>(1.0f);
                                        c_1 = _S153 + vec3<f32>(0.56000000238418579f) * clamp(lime_0 - _S153, vec3<f32>(-0.33000001311302185f), vec3<f32>(0.25f));
                                        strength_1 = 0.62999999523162842f;
                                    }
                                    else
                                    {
                                        c_1 = lime_0;
                                        strength_1 = 1.0399999618530273f;
                                    }
                                }
                            }
                            else
                            {
                                c_1 = lime_0;
                                strength_1 = 1.0399999618530273f;
                            }
                            c_1 = c_0 * c_1;
                            ao_4 = ao_3;
                        }
                        else
                        {
                            if(kind_2 == u32(5))
                            {
                                var fade_2 : f32 = smoothstep(0.0020000000949949026f, 0.026000000536441803f, _S107);
                                var c_10 : vec3<f32> = c_0 * vec3<f32>((1.0579999685287476f + clamp(l_0 - 0.22699999809265137f, -0.10300000011920929f, 0.083999998867511749f) * (2.7699999809265137f - 1.3200000524520874f * fade_2)));
                                var strength_8 : f32 = 1.0900000333786011f - 0.50999999046325684f * fade_2;
                                a_4[i32(3)] = mix(a_4.w, 0.46000000834465027f, 0.31999999284744263f + 0.28999999165534973f * fade_2);
                                if((frag_2.params_4) == u32(11101957))
                                {
                                    var burr_0 : f32 = smoothstep(0.78200000524520874f, 0.97600001096725464f, ao_3);
                                    var c_11 : vec3<f32> = c_10 * mix(vec3<f32>(0.83700001239776611f, 0.8059999942779541f, 0.7839999794960022f), vec3<f32>(1.0299999713897705f, 1.0549999475479126f, 1.0900000333786011f), vec3<f32>(burr_0));
                                    a_4[i32(3)] = 0.80800002813339233f - (0.33199998736381531f - 0.12999999523162842f * fade_2) * burr_0;
                                    var strength_9 : f32 = strength_8 * (0.61000001430511475f - 0.31000000238418579f * burr_0);
                                    c_1 = c_11;
                                    strength_1 = strength_9;
                                }
                                else
                                {
                                    c_1 = c_10;
                                    strength_1 = strength_8;
                                }
                                ao_4 = ao_3;
                            }
                            else
                            {
                                if(kind_2 == u32(6))
                                {
                                    var fade_3 : f32 = smoothstep(0.0010999999940395355f, 0.016000000759959221f, _S107);
                                    var grain_1 : vec3<f32> = a_4.xyz / vec3<f32>(0.38999998569488525f, 0.37000000476837158f, 0.31000000238418579f);
                                    var _S154 : f32 = 1.0410000085830688f - 0.37799999117851257f * fade_3;
                                    c_1 = c_0 * mix((grain_1 - max(grain_1 - vec3<f32>(1.1260000467300415f), vec3<f32>(0.0f)) * vec3<f32>((0.47999998927116394f + 0.23000000417232513f * fade_3))) * (vec3<f32>(1.0f) + vec3<f32>(-0.14100000262260437f, 0.11299999803304672f, 0.090999998152256012f) * vec3<f32>(((1.0f - smoothstep(0.46000000834465027f, 0.88999998569488525f, n_4.z)) * (1.0f - 0.64999997615814209f * fade_3)))), vec3<f32>(0.87900000810623169f, 0.80199998617172241f, 0.68699997663497925f), vec3<f32>((0.22400000691413879f * fade_3)));
                                    ao_4 = ao_3;
                                    strength_1 = _S154;
                                }
                                else
                                {
                                    if(kind_2 == u32(7))
                                    {
                                        var fade_4 : f32 = smoothstep(0.0012000000569969416f, 0.02199999988079071f, _S107);
                                        var trough_0 : f32 = saturate(2.7100000381469727f * (0.4779999852180481f - l_0) + 0.93999999761581421f * (1.0f - n_4.z));
                                        var dust_0 : f32 = saturate(7.3400001525878906f * (l_0 - 0.45399999618530273f)) * (1.0f - trough_0);
                                        var c_12 : vec3<f32> = c_0 * mix(a_4.xyz / vec3<f32>(0.54000002145767212f, 0.5350000262260437f, 0.49000000953674316f) * (vec3<f32>(1.0f) + vec3<f32>(-0.082000002264976501f, -0.030999999493360519f, 0.018999999389052391f) * vec3<f32>(trough_0)) + vec3<f32>(0.043000001460313797f, 0.037000000476837158f, 0.030999999493360519f) * vec3<f32>(dust_0), vec3<f32>(0.87199997901916504f, 0.88099998235702515f, 0.9309999942779541f), vec3<f32>((0.17000000178813934f * fade_4)));
                                        a_4[i32(3)] = mix(a_4.w, 0.57899999618530273f + 0.20299999415874481f * trough_0 - 0.15199999511241913f * dust_0, 0.6940000057220459f);
                                        var _S155 : f32 = 0.88999998569488525f - 0.37200000882148743f * fade_4;
                                        c_1 = c_12;
                                        ao_4 = ao_3;
                                        strength_1 = _S155;
                                    }
                                    else
                                    {
                                        if((frag_2.params_4) == u32(4278255368))
                                        {
                                            var detail_0 : f32 = 1.0f - 0.56000000238418579f * smoothstep(0.00139999995008111f, 0.008999999612569809f, _S107);
                                            var _S156 : f32 = 0.20999999344348907f + 0.26499998569488525f * detail_0;
                                            c_1 = c_0 * vec3<f32>((1.0f + clamp((l_0 - 0.25f) * 2.1700000762939453f, -0.23999999463558197f, 0.18000000715255737f) * detail_0));
                                            ao_4 = ao_3;
                                            strength_1 = _S156;
                                        }
                                        else
                                        {
                                            if(kind_2 == u32(8))
                                            {
                                                var _S157 : bool = (frag_2.params_4) == u32(57352);
                                                if(_S157)
                                                {
                                                    mandarin_0 = true;
                                                }
                                                else
                                                {
                                                    mandarin_0 = (frag_2.params_4) == u32(54792);
                                                }
                                                if(mandarin_0)
                                                {
                                                    mandarin_0 = true;
                                                }
                                                else
                                                {
                                                    if((frag_2.params_4) == u32(56584))
                                                    {
                                                        mandarin_0 = ((c_0.y) < (0.67000001668930054f * c_0.x));
                                                    }
                                                    else
                                                    {
                                                        mandarin_0 = false;
                                                    }
                                                }
                                                if(mandarin_0)
                                                {
                                                    var grit_0 : f32 = clamp(2.2400000095367432f * (l_0 - 0.2630000114440918f), -0.25999999046325684f, 0.12700000405311584f);
                                                    if(_S157)
                                                    {
                                                        ao_4 = 1.0f;
                                                    }
                                                    else
                                                    {
                                                        ao_4 = 0.0f;
                                                    }
                                                    var c_13 : vec3<f32> = c_0 * vec3<f32>((1.0f + grit_0 * (0.6600000262260437f - 0.44999998807907104f * smoothstep(0.0020000000949949026f, 0.018999999389052391f, _S107)))) * mix(vec3<f32>(0.93599998950958252f, 0.8970000147819519f, 0.85699999332427979f), vec3<f32>(1.0f, 1.0349999666213989f, 1.0789999961853027f), vec3<f32>(ao_4));
                                                    var _S158 : f32 = 0.46000000834465027f + 0.18000000715255737f * ao_4;
                                                    a_4[i32(3)] = 0.6119999885559082f;
                                                    c_1 = c_13;
                                                    strength_1 = _S158;
                                                }
                                                else
                                                {
                                                    c_1 = c_0 * (a_4.xyz / vec3<f32>(0.34999999403953552f, 0.28999999165534973f, 0.23999999463558197f));
                                                    strength_1 = 1.0f;
                                                }
                                                ao_4 = ao_3;
                                            }
                                            else
                                            {
                                                if(kind_2 == u32(9))
                                                {
                                                    var brick_0 : vec3<f32> = a_4.xyz / vec3<f32>(0.6600000262260437f, 0.61000001430511475f, 0.55000001192092896f);
                                                    var joint_1 : f32 = 1.0f - smoothstep(0.58700001239776611f, 0.96100002527236938f, n_4.z);
                                                    var chalk_0 : f32 = saturate(4.8600001335144043f * (l_0 - 0.53100001811981201f));
                                                    var keep_1 : f32 = 1.0f - smoothstep(0.0017000000225380063f, 0.017999999225139618f, _S107);
                                                    var ao_6 : f32 = ao_3 * (1.0f - 0.14699999988079071f * joint_1 * keep_1);
                                                    var _S159 : f32 = 0.62099999189376831f + 0.33100000023841858f * keep_1;
                                                    c_1 = c_0 * ((brick_0 - vec3<f32>(0.49000000953674316f) * max(brick_0 - vec3<f32>(1.0789999961853027f), vec3<f32>(0.0f))) * (vec3<f32>(1.0f) + vec3<f32>(0.054000001400709152f, -0.014000000432133675f, -0.057000000029802322f) * vec3<f32>((1.0f - joint_1)) * vec3<f32>((1.0f - chalk_0))) + vec3<f32>(0.020999999716877937f, 0.041000001132488251f, 0.057000000029802322f) * vec3<f32>(chalk_0));
                                                    ao_4 = ao_6;
                                                    strength_1 = _S159;
                                                }
                                                else
                                                {
                                                    if(kind_2 == u32(10))
                                                    {
                                                        c_1 = mix(c_0 * vec3<f32>((0.34000000357627869f + l_0 * 1.2400000095367432f)), a_4.xyz * vec3<f32>(1.1200000047683716f), vec3<f32>(smoothstep(0.039999999105930328f, 0.23000000417232513f, a_4.x - a_4.y)));
                                                        strength_1 = 1.0f;
                                                    }
                                                    else
                                                    {
                                                        if(kind_2 == u32(11))
                                                        {
                                                            var fade_5 : f32 = smoothstep(0.00060000002849847078f, 0.0080000003799796104f, _S107);
                                                            var grain_2 : f32 = 0.41699999570846558f - 0.27700001001358032f * smoothstep(0.00054999999701976776f, 0.0043999999761581421f, _S107);
                                                            var seam_2 : f32 = saturate(6.0f * (a_4.w - 0.5f * l_0) - 4.0f);
                                                            const base_1 : vec3<f32> = vec3<f32>(0.35499998927116394f, 0.35199999809265137f, 0.33100000023841858f);
                                                            var gravel_0 : vec3<f32> = a_4.xyz - base_1;
                                                            var c_14 : vec3<f32> = c_0 * ((base_1 + (gravel_0 - vec3<f32>(0.49000000953674316f) * max(gravel_0 - vec3<f32>(0.041000001132488251f), vec3<f32>(0.0f))) * vec3<f32>(mix(grain_2, 0.63999998569488525f - 0.28999999165534973f * fade_5, seam_2))) / vec3<f32>(0.41999998688697815f, 0.41100001335144043f, 0.40000000596046448f));
                                                            var lane_0 : bool = (frag_2.params_4) == u32(50699);
                                                            if(lane_0)
                                                            {
                                                                ao_4 = 1.4420000314712524f;
                                                            }
                                                            else
                                                            {
                                                                ao_4 = 0.72100001573562622f;
                                                            }
                                                            var _S160 : vec3<f32> = vec3<f32>(frag_2.uv_1 * vec2<f32>(0.72100001573562622f) + vec2<f32>(0.13699999451637268f, 0.26100000739097595f), 0.0f);
                                                            var wear_2 : f32 = (textureSampleGrad((low_1), (tri_0), ((_S160)).xy, i32(((_S160)).z), (d1_1 * vec2<f32>(ao_4)), (d2_1 * vec2<f32>(ao_4)))).y;
                                                            if(lane_0)
                                                            {
                                                                mandarin_0 = true;
                                                            }
                                                            else
                                                            {
                                                                mandarin_0 = (frag_2.params_4) == u32(54795);
                                                            }
                                                            if(mandarin_0)
                                                            {
                                                                var fleck_2 : f32 = clamp(wear_2 - 0.33199998736381531f, -0.11900000274181366f, 0.12399999797344208f);
                                                                if(lane_0)
                                                                {
                                                                    ao_4 = 0.90700000524520874f;
                                                                }
                                                                else
                                                                {
                                                                    ao_4 = 0.88099998235702515f;
                                                                }
                                                                var q_16 : vec2<f32> = frag_2.local_0.xy;
                                                                var radial_0 : f32 = abs(q_16.x);
                                                                var _S161 : f32 = q_16.y;
                                                                var lower_0 : f32 = smoothstep(23.100000381469727f, 25.930000305175781f, _S161);
                                                                var width_4 : f32 = 3.1099998950958252f + 0.81199997663497925f * lower_0;
                                                                var stretch_0 : f32 = smoothstep(0.98000001907348633f, 2.7999999523162842f, _S161) * (1.0f - smoothstep(59.0f, 61.0f, _S161)) * ((1.0f - smoothstep(width_4 + 0.020999999716877937f, width_4 + 0.37000000476837158f, radial_0)) * (1.0f - smoothstep(17.909999847412109f, 19.530000686645508f, _S161) + lower_0));
                                                                var gutter_0 : f32 = smoothstep(width_4 - 0.62999999523162842f, width_4, radial_0) * stretch_0;
                                                                var path_2 : f32 = (1.0f - smoothstep(0.026000000536441803f, 0.28299999237060547f, abs(abs(radial_0 - (1.6299999952316284f + 0.37000000476837158f * lower_0) + (0.13199999928474426f * sin(_S161 * 0.40999999642372131f) + 0.61000001430511475f * fleck_2)) - 0.71899998188018799f))) * (1.0f - seam_2) * stretch_0;
                                                                var tar_0 : f32 = saturate(0.31700000166893005f + 4.4899997711181641f * fleck_2 + 0.28999999165534973f * seam_2);
                                                                var c_15 : vec3<f32> = c_14 * (vec3<f32>((ao_4 + fleck_2 * (0.68999999761581421f - 0.31000000238418579f * fade_5))) * mix(vec3<f32>(0.95300000905990601f, 0.99900001287460327f, 1.0670000314712524f), vec3<f32>(0.82400000095367432f, 0.875f, 0.92400002479553223f), vec3<f32>(gutter_0))) * vec3<f32>((1.0f - 0.093999996781349182f * path_2 * (0.41699999570846558f + 0.58300000429153442f * tar_0) - 0.074000000953674316f * seam_2));
                                                                a_4[i32(3)] = mix(a_4.w, 0.25600001215934753f + 0.13099999725818634f * fade_5, saturate(0.72100001573562622f * path_2 + 0.98000001907348633f * gutter_0 * tar_0));
                                                                a_4[i32(3)] = max(a_4.w, 0.32400000095367432f + 0.071000002324581146f * fade_5);
                                                                c_1 = c_15;
                                                            }
                                                            else
                                                            {
                                                                c_1 = c_14 * vec3<f32>((0.6600000262260437f + 0.63999998569488525f * wear_2));
                                                            }
                                                            strength_1 = 1.1000000238418579f * grain_2;
                                                        }
                                                        else
                                                        {
                                                            c_1 = c_0;
                                                            strength_1 = 1.0f;
                                                        }
                                                    }
                                                    ao_4 = ao_3;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                metal_1 = 1.0f;
            }
        }
        var profile_1 : u32 = ((frag_2.params_4) >> (u32(24)));
        var _S162 : bool = kind_2 == u32(4);
        if(_S162)
        {
            mandarin_0 = true;
        }
        else
        {
            mandarin_0 = kind_2 == u32(9);
        }
        if(mandarin_0)
        {
            mandarin_0 = (profile_1 > u32(0));
        }
        else
        {
            mandarin_0 = false;
        }
        if(mandarin_0)
        {
            mandarin_0 = (profile_1 <= u32(22));
        }
        else
        {
            mandarin_0 = false;
        }
        if(mandarin_0)
        {
            if((profile_1 >= u32(14)))
            {
                mandarin_0 = (profile_1 <= u32(18));
            }
            else
            {
                mandarin_0 = false;
            }
            var base_2 : bool = (profile_1 >= u32(21));
            var style_0 : u32;
            if(mandarin_0)
            {
                style_0 = profile_1 - u32(13);
            }
            else
            {
                style_0 = profile_1 - u32(1);
            }
            if(mandarin_0)
            {
                rough_5 = 3.2999999523162842f;
            }
            else
            {
                if(profile_1 == u32(19))
                {
                    rough_5 = 2.5399999618530273f;
                }
                else
                {
                    if(bool(style_0 % u32(2)))
                    {
                        rough_5 = 2.9500000476837158f;
                    }
                    else
                    {
                        rough_5 = 3.4800000190734863f;
                    }
                }
            }
            if((style_0 < u32(6)))
            {
                passage_0 = 2.0f;
            }
            else
            {
                if((style_0 < u32(9)))
                {
                    passage_0 = 3.0f;
                }
                else
                {
                    passage_0 = f32(style_0 - u32(4));
                }
            }
            if(profile_1 == u32(19))
            {
                passage_0 = 17.813999176025391f;
            }
            else
            {
                passage_0 = passage_0 * 2.9340000152587891f + 0.20999999344348907f;
            }
            if(mandarin_0)
            {
                if((style_0 % u32(3)) == u32(1))
                {
                    passage_0 = 5.9200000762939453f;
                }
                else
                {
                    if(style_0 == u32(2))
                    {
                        passage_0 = 3.1099998950958252f;
                    }
                    else
                    {
                        passage_0 = 8.7299995422363281f;
                    }
                }
                soda_0 = passage_0;
            }
            else
            {
                soda_0 = passage_0;
            }
            if(base_2)
            {
                var _S163 : bool = profile_1 == u32(21);
                if(_S163)
                {
                    rough_5 = 2.7899999618530273f;
                }
                else
                {
                    rough_5 = 1.9500000476837158f;
                }
                if(_S163)
                {
                    passage_0 = 0.71850001811981201f;
                }
                else
                {
                    passage_0 = 0.59500002861022949f;
                }
                soda_0 = passage_0;
            }
            var _S164 : f32 = frag_2.uv_1.y;
            var z0_0 : f32 = - _S164 * rough_5;
            if(_S162)
            {
                workshop_0 = 0.50900000333786011f;
            }
            else
            {
                workshop_0 = 0.49099999666213989f;
            }
            var grit_1 : f32 = clamp((l_0 - workshop_0) * 2.5899999141693115f, -0.43599998950958252f, 0.37400001287460327f);
            var detail_1 : f32 = 1.0f - smoothstep(0.020999999716877937f, 0.094999998807907104f, _S107);
            var rain_0 : f32 = saturate(1.2100000381469727f - 4.7800002098083496f * abs(fract(abs(frag_2.uv_1.x) * 5.8899998664855957f + 0.086999997496604919f * _S164 + 0.2070000022649765f * grit_1) - 0.5f)) * detail_1;
            var drip_0 : f32 = 0.15700000524520874f + 0.28700000047683716f * rain_0 - 0.21699999272823334f * grit_1;
            var eave_0 : f32 = 1.0f - smoothstep(0.018999999389052391f, 0.35199999809265137f + drip_0, soda_0 - z0_0);
            if(base_2)
            {
                shadow_1 = 0.10300000011920929f;
            }
            else
            {
                shadow_1 = 0.81000000238418579f;
            }
            var c_16 : vec3<f32> = c_1 * (vec3<f32>(1.0f) - vec3<f32>(0.210999995470047f, 0.13899999856948853f, 0.075999997556209564f) * vec3<f32>(saturate((1.0f - smoothstep(shadow_1 - 0.11999999731779099f, shadow_1 + 0.056000001728534698f + drip_0, z0_0)) * (0.56000000238418579f + 0.37000000476837158f * rain_0 - 0.49000000953674316f * grit_1)))) * vec3<f32>((1.0f - (0.052000001072883606f + 0.074000000953674316f * rain_0) * eave_0));
            if(base_2)
            {
                rough_5 = 0.20399999618530273f;
            }
            else
            {
                rough_5 = 0.28099998831748962f;
            }
            var ao_7 : f32 = ao_4 * (1.0f - eave_0 * rough_5);
            var strength_10 : f32 = strength_1 * (0.87000000476837158f + 0.090000003576278687f * detail_1);
            c_1 = c_16;
            ao_4 = ao_7;
            strength_1 = strength_10;
        }
        if((frag_2.params_4) == u32(4278226433))
        {
            mandarin_0 = true;
        }
        else
        {
            mandarin_0 = (frag_2.params_4) == u32(4278247939);
        }
        if(mandarin_0)
        {
            mandarin_0 = true;
        }
        else
        {
            mandarin_0 = (frag_2.params_4) == u32(4283534853);
        }
        if(mandarin_0)
        {
            mandarin_0 = true;
        }
        else
        {
            mandarin_0 = (frag_2.params_4) == u32(4282879493);
        }
        if(mandarin_0)
        {
            if(kind_2 == u32(1))
            {
                rough_5 = 0.21600000560283661f;
            }
            else
            {
                if(kind_2 == u32(3))
                {
                    rough_5 = 0.33899998664855957f;
                }
                else
                {
                    rough_5 = 0.22599999606609344f;
                }
            }
            var stain_1 : f32 = rough_5 - l_0;
            var level_0 : f32 = _S113 + 16.840000152587891f - clamp(1.940000057220459f * stain_1, -0.16200000047683716f, 0.19699999690055847f);
            var damp_0 : f32 = 1.0f - smoothstep(0.082999996840953827f, 0.56199997663497925f, level_0);
            var c_17 : vec3<f32> = mix(c_1 * (vec3<f32>(1.0f) - vec3<f32>(damp_0) * vec3<f32>(0.33100000023841858f, 0.22900000214576721f, 0.15899999439716339f)), vec3<f32>(0.7160000205039978f, 0.71100002527236938f, 0.57899999618530273f), vec3<f32>(((1.0f - smoothstep(0.037000000476837158f, 0.164000004529953f, abs(level_0 - 0.42100000381469727f))) * saturate(1.0f - 1.6710000038146973f * abs(ng_1.z)) * 0.30700001120567322f)));
            if(kind_2 == u32(5))
            {
                var oxide_0 : f32 = smoothstep(0.024000000208616257f, 0.086999997496604919f, stain_1) * (1.0f - smoothstep(0.017000000923871994f, 0.085000000894069672f, _S107));
                var _S165 : vec3<f32> = mix(c_17, vec3<f32>(0.47699999809265137f, 0.23100000619888306f, 0.11900000274181366f), vec3<f32>((oxide_0 * 0.67699998617172241f)));
                var metal_2 : f32 = metal_0 * (1.0f - 0.50900000333786011f * oxide_0);
                a_4[i32(3)] = a_4[i32(3)] + 0.37000000476837158f * oxide_0;
                c_1 = _S165;
                rough_5 = metal_2;
            }
            else
            {
                c_1 = c_17;
                rough_5 = metal_0;
            }
            a_4[i32(3)] = mix(a_4.w, 0.13899999856948853f + 0.079999998211860657f * stain_1, 0.81699997186660767f * damp_0);
        }
        else
        {
            rough_5 = metal_0;
        }
        var _S166 : vec3<f32> = c_0 * vec3<f32>(0.56000000238418579f);
        var _S167 : vec3<f32> = (c_1 - _S166) * vec3<f32>(metal_1) + _S166;
        var ao_8 : f32 = ao_4 * mix(0.52999997138977051f, 1.0f, n_4.z);
        var _S168 : f32 = clamp(rough_4 + (a_4.w - 0.54000002145767212f) * 0.63999998569488525f, 0.15999999642372131f, 0.98000001907348633f);
        var _S169 : vec2<f32> = n_4.xy * vec2<f32>(2.0f) - vec2<f32>(1.0f);
        var _S170 : f32 = rough_5;
        mandarin_0 = false;
        orchardSkin_0 = false;
        wetCut_0 = false;
        c_1 = _S167;
        ao_4 = ao_8;
        rough_5 = _S168;
        grad_1 = _S169;
        metal_1 = _S170;
    }
    else
    {
        var _S171 : bool = kind_2 == u32(13);
        if(_S171)
        {
            mandarin_0 = true;
        }
        else
        {
            mandarin_0 = kind_2 == u32(14);
        }
        if(mandarin_0)
        {
            mandarin_0 = true;
        }
        else
        {
            mandarin_0 = kind_2 == u32(15);
        }
        if(mandarin_0)
        {
            mandarin_0 = true;
        }
        else
        {
            mandarin_0 = kind_2 == u32(19);
        }
        if(mandarin_0)
        {
            mandarin_0 = true;
        }
        else
        {
            mandarin_0 = kind_2 == u32(23);
        }
        if(mandarin_0)
        {
            var _S172 : bool = kind_2 == u32(19);
            if(_S172)
            {
                var _S173 : f32 = frag_2.uv_1.y;
                var arc_0 : f32 = 0.31999999284744263f * _S173;
                if((frag_2.params_4) == u32(40467))
                {
                    mandarin_0 = ((c_0.z) < 0.087999999523162842f);
                }
                else
                {
                    mandarin_0 = false;
                }
                if(mandarin_0)
                {
                    var _S174 : vec2<f32> = frag_2.local_0.xy;
                    mandarin_0 = ((dot(_S174, _S174) + arc_0 * arc_0) > (frag_2.local_0.z + 0.17599999904632568f * _S173 - 0.25999999046325684f));
                }
                else
                {
                    mandarin_0 = false;
                }
                if((frag_2.params_4) == u32(35091))
                {
                    orchardSkin_0 = true;
                }
                else
                {
                    orchardSkin_0 = (frag_2.params_4) == u32(35603);
                }
                if(orchardSkin_0)
                {
                    orchardSkin_0 = true;
                }
                else
                {
                    orchardSkin_0 = (frag_2.params_4) == u32(36371);
                }
                if(orchardSkin_0)
                {
                    orchardSkin_0 = true;
                }
                else
                {
                    orchardSkin_0 = (frag_2.params_4) == u32(33811);
                }
                if(orchardSkin_0)
                {
                    orchardSkin_0 = true;
                }
                else
                {
                    orchardSkin_0 = (frag_2.params_4) == u32(28179);
                }
                if(orchardSkin_0)
                {
                    orchardSkin_0 = true;
                }
                else
                {
                    orchardSkin_0 = (frag_2.params_4) == u32(30483);
                }
                if(orchardSkin_0)
                {
                    orchardSkin_0 = true;
                }
                else
                {
                    orchardSkin_0 = (frag_2.params_4) == u32(33299);
                }
                if(orchardSkin_0)
                {
                    orchardSkin_0 = true;
                }
                else
                {
                    orchardSkin_0 = (frag_2.params_4) == u32(27155);
                }
                if(orchardSkin_0)
                {
                    orchardSkin_0 = true;
                }
                else
                {
                    if((frag_2.params_4) == u32(28435))
                    {
                        orchardSkin_0 = ((frag_2.color_0.y) < 0.67799997329711914f);
                    }
                    else
                    {
                        orchardSkin_0 = false;
                    }
                }
                if((frag_2.params_4) == u32(44307))
                {
                    wetCut_0 = true;
                }
                else
                {
                    wetCut_0 = (frag_2.params_4) == u32(24595);
                }
            }
            else
            {
                mandarin_0 = false;
                orchardSkin_0 = false;
                wetCut_0 = false;
            }
            if(mandarin_0)
            {
                var q_17 : vec3<f32> = frag_2.local_0.xyz;
                var _S175 : f32 = q_17.x;
                var _S176 : f32 = q_17.y;
                grad_1 = vec2<f32>(0.47999998927116394f) * vec2<f32>(_S175 + 0.62000000476837158f * _S176, q_17.z - 0.41999998688697815f * _S176 + 0.2800000011920929f * _S175 * _S176);
            }
            else
            {
                grad_1 = frag_2.uv_1;
            }
            var _S177 : vec3<f32> = vec3<f32>(grad_1, 5.0f);
            var marks_0 : vec4<f32> = (textureSample((low_1), (tri_0), ((_S177)).xy, i32(((_S177)).z)));
            if(kind_2 != u32(15))
            {
                glow_0 = kind_2 != u32(19);
            }
            else
            {
                glow_0 = false;
            }
            if(glow_0)
            {
                var _S178 : vec3<f32> = vec3<f32>(frag_2.uv_1 * vec2<f32>(0.70999997854232788f), 2.0f);
                ao_4 = dot((textureSample((low_1), (tri_0), ((_S178)).xy, i32(((_S178)).z))).xyz, vec3<f32>(0.33329999446868896f));
            }
            else
            {
                ao_4 = 0.0f;
            }
            var wear_3 : f32 = dot(marks_0.xyz, vec3<f32>(0.30000001192092896f, 0.57999998331069946f, 0.11999999731779099f));
            if(_S172)
            {
                rough_5 = 0.5f;
            }
            else
            {
                rough_5 = 0.18000000715255737f;
            }
            if(_S171)
            {
                var q_18 : vec3<f32> = frag_2.local_0.xyz;
                var _S179 : f32 = q_18.x;
                var _S180 : f32 = q_18.y;
                var _S181 : f32 = q_18.z;
                var pat_0 : vec2<f32> = vec2<f32>(_S179 + 0.77300000190734863f * _S180 - 0.15999999642372131f * _S181, _S181 + 0.40999999642372131f * _S180 - 0.33000001311302185f * _S179);
                var _S182 : vec3<f32> = vec3<f32>(pat_0 * vec2<f32>(3.6099998950958252f) + vec2<f32>(0.34200000762939453f, 0.76099997758865356f), 5.0f);
                var grains_0 : vec4<f32> = (textureSample((low_1), (tri_0), ((_S182)).xy, i32(((_S182)).z)));
                var _S183 : vec3<f32> = vec3<f32>(pat_0 * vec2<f32>(1.3700000047683716f) + vec2<f32>(0.3190000057220459f, 0.12600000202655792f), 5.0f);
                const _S184 : vec3<f32> = vec3<f32>(0.33000001311302185f, 0.57999998331069946f, 0.090000003576278687f);
                var fleck_3 : f32 = dot(grains_0.xyz, _S184);
                var stain_2 : f32 = dot((textureSample((low_1), (tri_0), ((_S183)).xy, i32(((_S183)).z))).xyz, _S184);
                var loss_0 : f32 = 0.49000000953674316f * fleck_3 + 0.36000001430511475f * wear_3 + 0.15000000596046448f * stain_2 + 0.12999999523162842f * frag_2.local_0.w;
                var chip_0 : f32 = smoothstep(0.32199999690055847f, 0.36100000143051147f, loss_0);
                var damage_0 : f32 = saturate(chip_0 + smoothstep(0.27900001406669617f, 0.33500000834465027f, ao_4) * 0.63999998569488525f);
                var _S185 : f32 = mix(metal_0, 0.63999998569488525f, damage_0);
                var _S186 : f32 = clamp(rough_4 + 0.75f * (stain_2 - 0.20999999344348907f) + 0.49000000953674316f * (wear_3 - 0.18000000715255737f) - damage_0 * 0.15700000524520874f, 0.2199999988079071f, 0.82999998331069946f);
                var _S187 : f32 = rough_5;
                c_1 = mix(mix(c_0 * vec3<f32>((0.28099998831748962f + 1.0299999713897705f * ao_4 + 1.0099999904632568f * wear_3 + 0.9100000262260437f * stain_2)) * vec3<f32>((0.86599999666213989f + 0.13400000333786011f * saturate(3.5499999523162842f * grains_0.x))), vec3<f32>(0.31799998879432678f, 0.17200000584125519f, 0.085000000894069672f), vec3<f32>(((smoothstep(0.29600000381469727f, 0.34900000691413879f, loss_0) - chip_0) * 0.86000001430511475f))), vec3<f32>(0.76499998569488525f, 0.67699998617172241f, 0.53299999237060547f) * vec3<f32>((0.68000000715255737f + 1.3899999856948853f * fleck_3)), vec3<f32>(damage_0));
                rough_5 = _S186;
                metal_1 = _S185;
                passage_0 = ao_3;
                strength_1 = _S187;
            }
            else
            {
                if(kind_2 == u32(23))
                {
                    var metal_3 : f32 = metal_0 * 0.5f;
                    var _S188 : f32 = max(rough_4, 0.61000001430511475f);
                    c_1 = c_0 * vec3<f32>(clamp(0.97299998998641968f + 0.37999999523162842f * (wear_3 - 0.23399999737739563f) + 0.30000001192092896f * (ao_4 - 0.23600000143051147f), 0.89399999380111694f, 1.0260000228881836f));
                    rough_5 = _S188;
                    metal_1 = metal_3;
                    passage_0 = ao_3;
                    strength_1 = 0.089000001549720764f;
                }
                else
                {
                    if(kind_2 == u32(14))
                    {
                        var fade_6 : f32 = smoothstep(0.0020000000949949026f, 0.024000000208616257f, _S107);
                        var scuff_1 : f32 = clamp(0.87000000476837158f * (ao_4 - 0.23600000143051147f) + 0.20999999344348907f * (wear_3 - 0.23399999737739563f), -0.090000003576278687f, 0.093999996781349182f);
                        var patina_0 : f32 = saturate(0.18000000715255737f - 5.119999885559082f * scuff_1 + 0.68000000715255737f * (1.0f - ao_3)) * saturate(5.4699997901916504f * (c_0.x - c_0.y) - 0.37000000476837158f);
                        var line_1 : f32 = saturate(1.4700000286102295f - 3.6700000762939453f * (_S106 * 139.0f + _S105 * 2.130000114440918f)) * (0.25400000810623169f - saturate(1.309999942779541f - 6.380000114440918f * abs(fract(frag_2.uv_1.y * 139.0f + 2.130000114440918f * frag_2.uv_1.x) - 0.5f)));
                        var _S189 : f32 = clamp(max(rough_4, 0.26399999856948853f + 0.086000002920627594f * fade_6) + 0.12399999797344208f * patina_0 - 0.082999996840953827f * line_1, 0.24199999868869781f, 0.92199999094009399f);
                        var _S190 : f32 = 0.15099999308586121f - 0.082000002264976501f * fade_6;
                        c_1 = c_0 * vec3<f32>((1.0789999961853027f + scuff_1 * (1.0f - 0.43000000715255737f * fade_6) + 0.089000001549720764f * line_1)) * (vec3<f32>(1.0f) + vec3<f32>(-0.17000000178813934f, -0.057000000029802322f, 0.068000003695487976f) * vec3<f32>(patina_0));
                        rough_5 = _S189;
                        metal_1 = ao_3;
                        passage_0 = _S190;
                    }
                    else
                    {
                        if(kind_2 == u32(15))
                        {
                            var dust_1 : f32 = smoothstep(0.17200000584125519f, 0.34599998593330383f, wear_3);
                            var scale_0 : f32 = 1.0f - 0.63999998569488525f * smoothstep(0.0030000000260770321f, 0.057000000029802322f, _S107);
                            var _S191 : f32 = clamp(rough_4 + 0.15700000524520874f * (0.40999999642372131f - dust_1) * scale_0, 0.4869999885559082f, 0.93599998950958252f);
                            var _S192 : f32 = 0.098999999463558197f + 0.068000003695487976f * scale_0;
                            c_1 = c_0 * vec3<f32>((1.0140000581741333f + clamp(wear_3 - 0.23299999535083771f, -0.086000002920627594f, 0.098999999463558197f) * scale_0)) + vec3<f32>(0.026000000536441803f, 0.02199999988079071f, 0.017000000923871994f) * vec3<f32>(dust_1) * vec3<f32>(saturate(1.0f - frag_2.color_0.x * 1.3700000047683716f));
                            rough_5 = _S191;
                            metal_1 = ao_3;
                            passage_0 = _S192;
                        }
                        else
                        {
                            if(mandarin_0)
                            {
                                var pore_0 : f32 = clamp((wear_3 - 0.23399999737739563f) * max(0.27000001072883606f, 0.86000001430511475f - 2.6400001049041748f * _S107), -0.037999998778104782f, 0.043000001460313797f);
                                var _S193 : f32 = 0.57499998807907104f + 0.40999999642372131f * pore_0;
                                var ao_9 : f32 = ao_3 * saturate(0.89399999380111694f + 0.16699999570846558f * ng_1.z);
                                var _S194 : f32 = rough_5;
                                c_1 = mix(c_0, vec3<f32>(1.0f, 0.5220000147819519f, 0.082000002264976501f), vec3<f32>(0.75999999046325684f)) * vec3<f32>(0.98500001430511475f + 0.79000002145767212f * pore_0, 1.0f + dot(frag_2.local_0.xyz - vec3<f32>(0.0f, 0.0f, 0.43299999833106995f), vec3<f32>(0.082999996840953827f, -0.093000002205371857f, 0.19799999892711639f)) + 1.1200000047683716f * pore_0, 1.0f + pore_0);
                                rough_5 = _S193;
                                metal_1 = ao_9;
                                passage_0 = _S194;
                            }
                            else
                            {
                                if(orchardSkin_0)
                                {
                                    glow_0 = true;
                                }
                                else
                                {
                                    glow_0 = wetCut_0;
                                }
                                if(glow_0)
                                {
                                    var fine_1 : f32 = 1.0f - smoothstep(0.012000000104308128f, 0.093000002205371857f, _S107);
                                    var valley_0 : f32 = 1.0f - smoothstep(0.67000001668930054f, 0.99699997901916504f, ao_3);
                                    var _S195 : f32 = fine_1 * clamp(wear_3 - 0.23100000619888306f, -0.1120000034570694f, 0.13699999451637268f);
                                    var c_18 : vec3<f32> = c_0 * vec3<f32>((1.0f + _S195 * 0.43000000715255737f - valley_0 * 0.071999996900558472f));
                                    if(wetCut_0)
                                    {
                                        rough_5 = 0.39300000667572021f;
                                    }
                                    else
                                    {
                                        rough_5 = 0.52100002765655518f;
                                    }
                                    var _S196 : f32 = rough_5 + 0.061000000685453415f * valley_0 + _S195 * 0.68999999761581421f;
                                    var _S197 : f32 = 0.090999998152256012f + 0.27099999785423279f * fine_1;
                                    c_1 = c_18;
                                    rough_5 = _S196;
                                    metal_1 = _S197;
                                }
                                else
                                {
                                    var _S198 : f32 = rough_5;
                                    c_1 = c_0 * vec3<f32>((0.8399999737739563f + wear_3 * 0.68999999761581421f));
                                    rough_5 = rough_4;
                                    metal_1 = _S198;
                                }
                                var _S199 : f32 = metal_1;
                                metal_1 = ao_3;
                                passage_0 = _S199;
                            }
                        }
                    }
                    var _S200 : f32 = metal_1;
                    var _S201 : f32 = passage_0;
                    metal_1 = metal_0;
                    passage_0 = _S200;
                    strength_1 = _S201;
                }
            }
            var _S202 : vec3<f32> = vec3<f32>(frag_2.uv_1, 5.0f);
            var _S203 : vec2<f32> = vec2<f32>(2.0f);
            var _S204 : vec2<f32> = vec2<f32>(1.0f);
            var grad_2 : vec2<f32> = (textureSample((ln_1), (tri_0), ((_S202)).xy, i32(((_S202)).z))).xy * _S203 - _S204;
            var _S205 : bool = (frag_2.params_4) == u32(36371);
            if(_S205)
            {
                glow_0 = true;
            }
            else
            {
                glow_0 = (frag_2.params_4) == u32(35091);
            }
            if(glow_0)
            {
                var detail_2 : f32 = 1.0f - smoothstep(0.004999999888241291f, 0.026000000536441803f, _S107);
                var cell_2 : vec2<f32> = fract(frag_2.uv_1 * vec2<f32>(17.0f, 21.0f) + vec2<f32>(wear_3 * 1.6100000143051147f, marks_0.x * 2.309999942779541f)) - vec2<f32>(0.5f);
                var dimple_0 : f32 = saturate(1.0f - 8.616999626159668f * dot(cell_2, cell_2));
                var oil_0 : f32 = (dimple_0 - 0.18199999630451202f) * detail_2;
                if(_S205)
                {
                    soda_0 = 1.0f;
                }
                else
                {
                    soda_0 = 0.67000001668930054f;
                }
                var c_19 : vec3<f32> = c_1 * (vec3<f32>(1.0f) - vec3<f32>(0.061999998986721039f, 0.13899999856948853f, 0.10100000351667404f) * vec3<f32>((oil_0 * soda_0)));
                var _S206 : f32 = clamp(rough_5 + 0.13099999725818634f * oil_0 * soda_0, 0.3880000114440918f, 0.6940000057220459f);
                t_2 = grad_2 * vec2<f32>(0.43999999761581421f) + cell_2 * vec2<f32>(dimple_0) * vec2<f32>((1.309999942779541f * soda_0 * detail_2));
                c_1 = c_19;
                rough_5 = _S206;
            }
            else
            {
                if((frag_2.params_4) == u32(35603))
                {
                    var flute_0 : f32 = (0.22100000083446503f - saturate(1.2799999713897705f - 7.190000057220459f * abs(fract(frag_2.uv_1.x * 2.5f + 0.057000000029802322f * sin(13.199999809265137f * frag_2.uv_1.y) + 0.28799998760223389f * (wear_3 - 0.23299999535083771f)) - 0.5f))) * (1.0f - smoothstep(0.02199999988079071f, 0.12200000137090683f, _S107));
                    var c_20 : vec3<f32> = c_1 * (vec3<f32>(1.0f) + vec3<f32>(0.28999999165534973f, 0.17800000309944153f, 0.2370000034570694f) * vec3<f32>(flute_0));
                    var _S207 : f32 = clamp(rough_5 - 0.067000001668930054f - 0.07980000227689743f * flute_0, 0.34900000691413879f, 0.64099997282028198f);
                    t_2 = grad_2 * vec2<f32>(0.38999998569488525f);
                    c_1 = c_20;
                    rough_5 = _S207;
                }
                else
                {
                    t_2 = grad_2;
                }
            }
            if(_S171)
            {
                var _S208 : vec3<f32> = vec3<f32>(frag_2.uv_1 * vec2<f32>(3.440000057220459f), 5.0f);
                var grad_3 : vec2<f32> = t_2 + vec2<f32>(0.33000001311302185f) * ((textureSample((ln_1), (tri_0), ((_S208)).xy, i32(((_S208)).z))).xy * _S203 - _S204);
                var _S209 : f32 = frag_2.local_0.w;
                var fill_0 : f32 = (1.0f - smoothstep(0.23000000417232513f, 0.75f, _S209)) * (0.37999999523162842f + 0.36000001430511475f * smoothstep(0.0015999999595806003f, 0.028999999165534973f, _S107));
                var c_21 : vec3<f32> = mix(c_1, c_0 * vec3<f32>(0.96200001239776611f), vec3<f32>(fill_0));
                var metal_4 : f32 = mix(metal_1, metal_0, fill_0);
                var rough_6 : f32 = mix(rough_5, clamp(rough_4 + 0.064000003039836884f, 0.34000000357627869f, 0.82999998331069946f), fill_0);
                var strength_11 : f32 = 0.38999998569488525f * (1.0f - 0.82999998331069946f * fill_0);
                if((((frag_2.params_4) & (u32(16777215)))) == u32(2198285))
                {
                    var q_19 : vec3<f32> = frag_2.local_0.xyz;
                    var px_0 : vec3<f32> = abs(dpdx(q_19)) + abs(dpdy(q_19));
                    var nearPaint_0 : f32 = 1.0f - smoothstep(0.00039000000106170774f, 0.0026000000070780516f, max(px_0.x, max(px_0.y, px_0.z)));
                    var nick_0 : f32 = smoothstep(0.11900000274181366f, 0.31099998950958252f, _S209) * (0.18999999761581421f + 2.5099999904632568f * wear_3 + 0.87000000476837158f * (ao_4 - 0.22800000011920929f) + 0.30799999833106995f * (saturate(1.2400000095367432f - 12.100000381469727f * abs(fract(dot(q_19, vec3<f32>(37.0f, -21.0f, 84.0f)) + 0.10700000077486038f * ao_4 + 0.17000000178813934f * wear_3) - 0.5f)) * nearPaint_0));
                    var ridge_1 : f32 = smoothstep(0.69499999284744263f, 0.91399997472763062f, nick_0);
                    var bare_0 : f32 = smoothstep(0.87400001287460327f, 1.0729999542236328f, nick_0);
                    var patina_1 : f32 = 0.36000001430511475f + 0.63999998569488525f * nearPaint_0;
                    var _S210 : f32 = mix(metal_4, 0.64499998092651367f, patina_1 * bare_0);
                    var _S211 : f32 = mix(rough_6, 0.42800000309944153f + 0.10300000011920929f * (1.0f - nearPaint_0), ridge_1);
                    var strength_12 : f32 = strength_11 * (0.68999999761581421f + 0.18999999761581421f * nearPaint_0);
                    c_1 = mix(mix(c_21, vec3<f32>(0.95499998331069946f, 0.62699997425079346f, 0.3970000147819519f), vec3<f32>((patina_1 * 0.61799997091293335f * (ridge_1 - bare_0)))), vec3<f32>(0.97200000286102295f, 0.79799997806549072f, 0.55099999904632568f), vec3<f32>((patina_1 * 0.90700000524520874f * bare_0)));
                    rough_5 = _S211;
                    strength_1 = strength_12;
                    metal_1 = _S210;
                }
                else
                {
                    c_1 = c_21;
                    rough_5 = rough_6;
                    strength_1 = strength_11;
                    metal_1 = metal_4;
                }
                t_2 = grad_3;
            }
            ao_4 = passage_0;
            grad_1 = t_2;
        }
        else
        {
            if(kind_2 == u32(22))
            {
                var _S212 : bool = (frag_2.params_4) == u32(23318);
                if(_S212)
                {
                    mandarin_0 = true;
                }
                else
                {
                    mandarin_0 = (frag_2.params_4) == u32(17174);
                }
                var _S213 : u32 = ((frag_2.params_4) >> (u32(24)));
                if(_S213 == u32(221))
                {
                    var _S214 : vec2<f32> = vec2<f32>(0.5f);
                    var cell_3 : vec2<f32> = fract(frag_2.local_0.xy * vec2<f32>(1.1904761791229248f, 1.1666666269302368f)) - _S214;
                    var corner_0 : vec2<f32> = _S214 - abs(cell_3);
                    var radius_2 : f32 = length(corner_0);
                    var _S215 : f32 = min(corner_0.x, corner_0.y);
                    var aa_1 : f32 = clamp(_S107 * 0.50999999046325684f, 0.0017000000225380063f, 0.046000000089406967f);
                    var relief_0 : f32 = 1.0f - smoothstep(0.0080000003799796104f, 0.046999998390674591f, _S107);
                    var heart_0 : f32 = 1.0f - smoothstep(0.043999999761581421f - aa_1, 0.048999998718500137f + aa_1, radius_2);
                    var leaf_1 : f32 = (1.0f - smoothstep(0.041999999433755875f - aa_1, 0.046000000089406967f + aa_1, length(corner_0 - vec2<f32>(0.071999996900558472f, 0.071999996900558472f)))) * (1.0f - heart_0);
                    var pool_0 : f32 = 1.0f - smoothstep(0.008999999612569809f, 0.028000000864267349f + aa_1, _S215);
                    var _S216 : vec3<f32> = vec3<f32>(frag_2.uv_1 * vec2<f32>(0.62000000476837158f), 1.0f);
                    var pits_0 : f32 = (textureSample((low_1), (tri_0), ((_S216)).xy, i32(((_S216)).z))).xyz.y - 0.50999999046325684f;
                    var rub_0 : f32 = relief_0 * saturate(0.87999999523162842f + pits_0 * 0.62999999523162842f);
                    var _S217 : f32 = rough_4 + 0.21699999272823334f * pits_0 + 0.067000001668930054f * pool_0 - 0.048000000417232513f * leaf_1;
                    var _S218 : vec2<f32> = ((textureSample((ln_1), (tri_0), ((_S216)).xy, i32(((_S216)).z))).xy - _S214) * vec2<f32>(0.2800000011920929f) + step(corner_0, corner_0.yx) * vec2<f32>((vec2<i32>(sign((cell_3))))) * vec2<f32>(0.071000002324581146f, -0.071000002324581146f) * vec2<f32>(pool_0) * vec2<f32>(relief_0);
                    c_1 = mix(mix(mix(c_0 * vec3<f32>((1.0f + 0.21199999749660492f * pits_0 - 0.164000004529953f * pool_0)), vec3<f32>(0.20399999618530273f, 0.38100001215934753f, 0.3190000057220459f), vec3<f32>((rub_0 * max(0.52999997138977051f * (1.0f - smoothstep(0.002099999925121665f, 0.0060000000521540642f + aa_1, abs(_S215 - 0.037000000476837158f))), 0.81000000238418579f * (1.0f - smoothstep(0.0030000000260770321f, 0.008999999612569809f + aa_1, abs(radius_2 - 0.16200000047683716f))))))), vec3<f32>(0.77399998903274536f, 0.31600001454353333f, 0.17800000309944153f), vec3<f32>((rub_0 * leaf_1))), vec3<f32>(0.97699999809265137f, 0.75099998712539673f, 0.38499999046325684f), vec3<f32>((rub_0 * heart_0)));
                    ao_4 = ao_3;
                    rough_5 = _S217;
                    grad_1 = _S218;
                }
                else
                {
                    if(_S212)
                    {
                        var q_20 : vec3<f32> = frag_2.local_0.xyz;
                        var r2_0 : f32 = dot(q_20, q_20);
                        var inv_3 : f32 = inverseSqrt(max(0.018999999389052391f, r2_0));
                        var radius_3 : f32 = inv_3 * r2_0;
                        var _S219 : f32 = q_20.z;
                        var lat_0 : f32 = _S219 * inv_3;
                        var arc_1 : f32 = lat_0 * (6.7600002288818359f + 2.5799999237060547f * lat_0 * lat_0);
                        var keep_2 : f32 = saturate(1.5800000429153442f - 18.0f * _S107 * inv_3) * smoothstep(0.020999999716877937f, 0.10400000214576721f, r2_0);
                        var cell_4 : vec2<f32> = fract(vec2<f32>(arc_1 + 0.38999998569488525f * radius_3, radius_3 * 2.7300000190734863f - 0.34599998593330383f * arc_1)) - vec2<f32>(0.5f);
                        var bead_1 : f32 = saturate(1.0f - 4.0f * dot(cell_4, cell_4));
                        var pulp_0 : f32 = (bead_1 - 0.39300000667572021f) * keep_2;
                        var _S220 : f32 = 0.39399999380111694f - 0.14599999785423279f * pulp_0;
                        var _S221 : vec2<f32> = vec2<f32>(_S219, q_20.y) * vec2<f32>(inv_3) * vec2<f32>((0.38999998569488525f * cell_4.x * bead_1 * keep_2));
                        c_1 = c_0 * (vec3<f32>(1.0f) + vec3<f32>(0.065999999642372131f, 0.19599999487400055f, 0.15299999713897705f) * vec3<f32>(pulp_0));
                        ao_4 = ao_3;
                        rough_5 = _S220;
                        grad_1 = _S221;
                    }
                    else
                    {
                        if((frag_2.params_4) == u32(17174))
                        {
                            var _S222 : f32 = 0.29800000786781311f + 0.11900000274181366f * smoothstep(0.013000000268220901f, 0.11900000274181366f, _S107);
                            c_1 = c_0;
                            ao_4 = ao_3;
                            rough_5 = _S222;
                        }
                        else
                        {
                            if((frag_2.params_4) == u32(30486))
                            {
                                var _S223 : f32 = c_0.x;
                                if((_S223 > 0.68000000715255737f))
                                {
                                    c_1 = c_0 * vec3<f32>(0.9779999852180481f, 0.97200000286102295f, 0.95099997520446777f);
                                    rough_5 = 0.70499998331069946f;
                                }
                                else
                                {
                                    if(sodaActive_0)
                                    {
                                        orchardSkin_0 = (_S111 > 2.7400000095367432f);
                                    }
                                    else
                                    {
                                        orchardSkin_0 = false;
                                    }
                                    if(orchardSkin_0)
                                    {
                                        orchardSkin_0 = (_S111 < 5.7800002098083496f);
                                    }
                                    else
                                    {
                                        orchardSkin_0 = false;
                                    }
                                    if(orchardSkin_0)
                                    {
                                        orchardSkin_0 = (_S110 > -5.440000057220459f);
                                    }
                                    else
                                    {
                                        orchardSkin_0 = false;
                                    }
                                    if(orchardSkin_0)
                                    {
                                        orchardSkin_0 = (_S110 < -0.26800000667572021f);
                                    }
                                    else
                                    {
                                        orchardSkin_0 = false;
                                    }
                                    if(orchardSkin_0)
                                    {
                                        orchardSkin_0 = (_S113 > 0.14000000059604645f);
                                    }
                                    else
                                    {
                                        orchardSkin_0 = false;
                                    }
                                    if(orchardSkin_0)
                                    {
                                        orchardSkin_0 = (_S113 < 0.72299998998641968f);
                                    }
                                    else
                                    {
                                        orchardSkin_0 = false;
                                    }
                                    if(orchardSkin_0)
                                    {
                                        orchardSkin_0 = ((c_0.y) > (_S223 + 0.15999999642372131f));
                                    }
                                    else
                                    {
                                        orchardSkin_0 = false;
                                    }
                                    if(orchardSkin_0)
                                    {
                                        orchardSkin_0 = ((c_0.z) > 0.36000001430511475f);
                                    }
                                    else
                                    {
                                        orchardSkin_0 = false;
                                    }
                                    if(orchardSkin_0)
                                    {
                                        var lip_4 : f32 = saturate((1.0f - ao_3) * 4.5500001907348633f);
                                        var _S224 : f32 = 0.43599998950958252f - 0.12800000607967377f * lip_4 + 0.11299999803304672f * smoothstep(0.0030000000260770321f, 0.035999998450279236f, _S107);
                                        c_1 = c_0 * (vec3<f32>(1.0f) - vec3<f32>(lip_4) * vec3<f32>(0.14000000059604645f, 0.083999998867511749f, 0.030999999493360519f));
                                        rough_5 = _S224;
                                    }
                                    else
                                    {
                                        c_1 = c_0;
                                        rough_5 = rough_4;
                                    }
                                }
                                ao_4 = ao_3;
                            }
                            else
                            {
                                if((frag_2.params_4) == u32(1987606))
                                {
                                    var _S225 : vec2<f32> = frag_2.local_0.xy;
                                    var lip_5 : f32 = smoothstep(0.0001720000000204891f, 0.00028199999360367656f, dot(_S225, _S225)) * smoothstep(0.0037000000011175871f, 0.0065000001341104507f, frag_2.local_0.z);
                                    var _S226 : f32 = frag_2.local_0.x;
                                    var _S227 : f32 = frag_2.local_0.y;
                                    var wear_4 : f32 = lip_5 * saturate(0.52999997138977051f + 21.0f * _S226 - 16.0f * _S227);
                                    var pitch_0 : vec2<f32> = abs(dpdx(_S225)) + abs(dpdy(_S225));
                                    var scar_0 : vec2<f32> = abs(fract(vec2<f32>(_S226 + 0.44100001454353333f * _S227, _S227 - 0.32400000095367432f * _S226) * vec2<f32>(118.0f, 163.0f) + vec2<f32>(0.12999999523162842f)) - vec2<f32>(0.5f));
                                    var rub_1 : f32 = saturate(0.4699999988079071f * wear_4 + (1.0f - smoothstep(0.00039000000106170774f, 0.0019199999514967203f, max(pitch_0.x, pitch_0.y))) * lip_5 * saturate(1.4309999942779541f - 5.1599998474121094f * scar_0.x - 2.7699999809265137f * scar_0.y) * (0.37000000476837158f + 0.51999998092651367f * wear_4));
                                    var _S228 : f32 = 0.41899999976158142f - 0.11800000071525574f * lip_5 + 0.11500000208616257f * rub_1;
                                    c_1 = mix(mix(c_0, vec3<f32>(1.0f, 0.57099997997283936f, 0.36700001358985901f), vec3<f32>(rub_1)), vec3<f32>(1.0f, 0.83600002527236938f, 0.58700001239776611f), vec3<f32>(smoothstep(0.49599999189376831f, 0.90399998426437378f, rub_1)));
                                    ao_4 = ao_3;
                                    rough_5 = _S228;
                                }
                                else
                                {
                                    if((frag_2.params_4) == u32(1860374))
                                    {
                                        orchardSkin_0 = ((frag_2.color_0.x) > 0.81999999284744263f);
                                    }
                                    else
                                    {
                                        orchardSkin_0 = false;
                                    }
                                    if(orchardSkin_0)
                                    {
                                        orchardSkin_0 = ((frag_2.color_0.z) < 0.2800000011920929f);
                                    }
                                    else
                                    {
                                        orchardSkin_0 = false;
                                    }
                                    if(orchardSkin_0)
                                    {
                                        var crossSection_0 : vec2<f32> = frag_2.local_0.yz - vec2<f32>(0.0f, 0.0076999999582767487f);
                                        var ridge_2 : f32 = smoothstep(4.1999999666586518e-05f, 5.5000000429572538e-05f, dot(crossSection_0, crossSection_0));
                                        var drag_0 : f32 = dot(frag_2.local_0.xyz, vec3<f32>(11.0f, 419.0f, -374.0f));
                                        var streak_0 : f32 = saturate(1.0f - 5.9099998474121094f * abs(fract(drag_0) - 0.5f)) * (1.0f - smoothstep(0.18999999761581421f, 0.56000000238418579f, (fwidth((drag_0)))));
                                        var _S229 : f32 = 0.35199999809265137f + 0.13099999725818634f * ridge_2 + 0.086000002920627594f * streak_0;
                                        c_1 = mix(c_0, vec3<f32>(0.98299998044967651f, 0.83799999952316284f, 0.5559999942779541f), vec3<f32>((ridge_2 * (0.37999999523162842f + 0.40000000596046448f * streak_0))));
                                        ao_4 = ao_3;
                                        rough_5 = _S229;
                                    }
                                    else
                                    {
                                        if((frag_2.params_4) == u32(552982))
                                        {
                                            orchardSkin_0 = true;
                                        }
                                        else
                                        {
                                            orchardSkin_0 = (frag_2.params_4) == u32(677910);
                                        }
                                        if(orchardSkin_0)
                                        {
                                            var root_1 : f32 = saturate((0.98000001907348633f - ao_3) * 2.190000057220459f);
                                            var _S230 : f32 = max(rough_4, 0.40099999308586121f + 0.12399999797344208f * root_1 + 0.089000001549720764f * smoothstep(0.0040000001899898052f, 0.039999999105930328f, _S107));
                                            c_1 = c_0 * (vec3<f32>(1.0f) - vec3<f32>(0.15899999439716339f, 0.20999999344348907f, 0.23999999463558197f) * vec3<f32>(root_1));
                                            ao_4 = ao_3;
                                            rough_5 = _S230;
                                        }
                                        else
                                        {
                                            if(linedPane_0(frag_2.params_4))
                                            {
                                                var page_0 : vec3<f32> = printField_0(frag_2.uv_1);
                                                var clear_1 : f32 = revealWeight_0(page_0.xy, _S107);
                                                var ao_10 : f32 = ao_3 * (0.53200000524520874f + 0.46799999475479126f * clear_1);
                                                var _S231 : f32 = 0.30300000309944153f + 0.1289999932050705f * (1.0f - clear_1) + 0.081000000238418579f * smoothstep(0.023000000044703484f, 0.11599999666213989f, _S107);
                                                c_1 = c_0 * vec3<f32>((0.75499999523162842f + 0.12999999523162842f * page_0.y + 0.090000003576278687f * clear_1));
                                                ao_4 = ao_10;
                                                rough_5 = _S231;
                                            }
                                            else
                                            {
                                                if((((frag_2.params_4) & (u32(16777215)))) == u32(20246))
                                                {
                                                    orchardSkin_0 = (_S213 >= u32(64));
                                                }
                                                else
                                                {
                                                    orchardSkin_0 = false;
                                                }
                                                if(orchardSkin_0)
                                                {
                                                    orchardSkin_0 = (_S213 < u32(128));
                                                }
                                                else
                                                {
                                                    orchardSkin_0 = false;
                                                }
                                                if(orchardSkin_0)
                                                {
                                                    var h_5 : f32 = -0.50999999046325684f * frag_2.uv_1.y;
                                                    var ink_0 : f32 = (1.0f - smoothstep(0.0040000001899898052f, 0.008999999612569809f + min(0.027000000700354576f, _S106 * 0.33000001311302185f), min(abs(h_5 - 0.17700000107288361f), abs(h_5 - 0.41699999570846558f)))) * (1.0f - smoothstep(0.028999999165534973f, 0.15899999439716339f, _S106));
                                                    var _S232 : f32 = 0.33899998664855957f + 0.071000002324581146f * ink_0;
                                                    c_1 = mix(c_0, vec3<f32>(0.18000000715255737f, 0.3190000057220459f, 0.43599998950958252f), vec3<f32>((ink_0 * 0.82999998331069946f)));
                                                    ao_4 = _S232;
                                                }
                                                else
                                                {
                                                    c_1 = c_0;
                                                    ao_4 = rough_4;
                                                }
                                                var _S233 : f32 = ao_4;
                                                ao_4 = ao_3;
                                                rough_5 = _S233;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        grad_1 = _S108;
                    }
                }
            }
            else
            {
                if(distantPane_0(frag_2.params_4))
                {
                    var q_21 : vec2<f32> = printField_0(frag_2.uv_1).xy;
                    var _S234 : f32 = q_21.y;
                    var open_0 : f32 = revealWeight_0(q_21, _S107) * (1.0f - 0.49000000953674316f * ((1.0f - smoothstep(0.017999999225139618f, 0.029999999329447746f + 0.31000000238418579f * _S107, min(abs(q_21.x - 0.5f), abs(_S234 - 0.73100000619888306f)))) * (1.0f - smoothstep(0.057999998331069946f, 0.22699999809265137f, _S107))));
                    c_1 = c_0 * vec3<f32>((0.67699998617172241f + 0.29399999976158142f * open_0)) + vec3<f32>(0.050999999046325684f, 0.086999997496604919f, 0.10899999737739563f) * vec3<f32>(open_0) * vec3<f32>(smoothstep(0.25200000405311584f, 0.81099998950958252f, _S234));
                    ao_4 = 0.45800000429153442f;
                }
                else
                {
                    if(kind_2 == u32(16))
                    {
                        if(sodaGlass_0(frag_2.params_4))
                        {
                            mandarin_0 = ((dot(ng_1, V_2)) < 0.0f);
                        }
                        else
                        {
                            mandarin_0 = false;
                        }
                        if(mandarin_0)
                        {
                            ng_1 = - ng_1;
                        }
                        var _S235 : f32 = max(rough_4, 0.15999999642372131f + 0.090000003576278687f * smoothstep(0.0030000000260770321f, 0.030999999493360519f, _S107));
                        if((frag_2.params_4) == u32(2139695888))
                        {
                            var panes_0 : vec2<f32> = saturate(vec2<f32>(0.5f) + vec2<f32>(64.0f) * vec2<f32>(abs(frag_2.uv_1.x) - 0.25099998712539673f, - frag_2.uv_1.y));
                            var _S236 : vec3<f32> = vec3<f32>(panes_0.y);
                            c_1 = c_0 + vec3<f32>(saturate(1.3400000333786011f - 14.0f * _S107)) * (vec3<f32>(panes_0.x) * mix(vec3<f32>(0.019999999552965164f, 0.10999999940395355f, 0.043999999761581421f), vec3<f32>(0.24199999868869781f, 0.096000000834465027f, -0.039999999105930328f), _S236) + _S236 * vec3<f32>(0.039999999105930328f, 0.032000001519918442f, 0.0060000000521540642f));
                        }
                        else
                        {
                            c_1 = c_0;
                        }
                        ao_4 = _S235;
                    }
                    else
                    {
                        c_1 = c_0;
                        ao_4 = rough_4;
                    }
                }
                var _S237 : f32 = ao_4;
                mandarin_0 = false;
                ao_4 = ao_3;
                rough_5 = _S237;
                grad_1 = _S108;
            }
            var _S238 : bool = mandarin_0;
            mandarin_0 = false;
            orchardSkin_0 = false;
            wetCut_0 = _S238;
            strength_1 = 1.0f;
            metal_1 = metal_0;
        }
    }
    var _S239 : bool = kind_2 == u32(25);
    if(_S239)
    {
        var glyph_0 : f32 = (textureSample((letters_1), (tri_0), (frag_2.uv_1))).x;
        var _S240 : vec3<f32> = vec3<f32>(frag_2.uv_1 * vec2<f32>(4.0f, f32(texSize_0(letters_1).y) / 256.0f) * vec2<f32>(1.2100000381469727f, 0.41999998688697815f), 5.0f);
        var grit_2 : f32 = (textureSample((low_1), (tri_0), ((_S240)).xy, i32(((_S240)).z))).y;
        if(((c_1.y) > 0.68000000715255737f))
        {
            horizon_0 = vec3<f32>(0.5429999828338623f, 0.18299999833106995f, 0.086999997496604919f);
        }
        else
        {
            horizon_0 = vec3<f32>(0.98199999332427979f, 0.85900002717971802f, 0.57899999618530273f);
        }
        c_1 = mix(c_1, horizon_0, vec3<f32>((glyph_0 * (1.0f - smoothstep(0.36000001430511475f, 0.4699999988079071f, grit_2))))) * vec3<f32>((0.73600000143051147f + 1.1100000143051147f * grit_2));
    }
    var haze_0 : vec3<f32>;
    var offset_5 : vec2<f32>;
    var hall_1 : i32;
    if(postal_0)
    {
        var _S241 : f32 = frag_2.local_0.x;
        var paired_0 : bool = ((abs(_S241)) < 0.89999997615814209f);
        if(paired_0)
        {
            glow_0 = (_S241 < 0.0f);
        }
        else
        {
            glow_0 = false;
        }
        if(paired_0)
        {
            if(glow_0)
            {
                passage_0 = 0.5350000262260437f;
            }
            else
            {
                passage_0 = -0.5350000262260437f;
            }
            t_2 = vec2<f32>(_S241 + passage_0, frag_2.local_0.z - 0.46799999475479126f);
        }
        else
        {
            t_2 = frag_2.local_0.xz - vec2<f32>(1.531999945640564f, 0.40200001001358032f);
        }
        var aa_2 : f32 = clamp(0.63999998569488525f * max(length(d1_1), length(d2_1)), 0.0013000000035390258f, 0.017000000923871994f);
        if(glow_0)
        {
            passage_0 = 1.0740000009536743f;
        }
        else
        {
            passage_0 = 1.0f;
        }
        var uv_3 : vec2<f32> = t_2 * vec2<f32>(0.9649999737739563f, passage_0);
        var a_5 : f32 = atan2(uv_3.y + 9.9999997473787516e-06f, uv_3.x) + 0.18999999761581421f;
        var rr_0 : f32 = length(uv_3) + 0.002099999925121665f * sin(13.0f * a_5 + 0.20999999344348907f) + 0.0015999999595806003f * sin(21.0f * a_5);
        if(paired_0)
        {
            horizon_0 = vec3<f32>(1.0f, 0.90700000524520874f, 0.66699999570846558f);
        }
        else
        {
            horizon_0 = vec3<f32>(0.98600000143051147f, 0.77399998903274536f, 0.43999999761581421f);
        }
        const gold_0 : vec3<f32> = vec3<f32>(1.0f, 0.63400000333786011f, 0.12600000202655792f);
        const orange_0 : vec3<f32> = vec3<f32>(0.99000000953674316f, 0.34900000691413879f, 0.043999999761581421f);
        const brick_1 : vec3<f32> = vec3<f32>(0.71899998188018799f, 0.1289999932050705f, 0.035999998450279236f);
        var rind_0 : f32 = 1.0f - smoothstep(0.24699999392032623f - aa_2, 0.24699999392032623f + aa_2, rr_0);
        var art_0 : vec3<f32> = mix(horizon_0, brick_1, vec3<f32>(smoothstep(0.23399999737739563f - aa_2, 0.23399999737739563f + aa_2, rr_0)));
        if(glow_0)
        {
            var glint_0 : vec2<f32> = uv_3 - vec2<f32>(-0.13199999928474426f, 0.11900000274181366f);
            var _S242 : f32 = glint_0.x;
            var _S243 : f32 = glint_0.y;
            haze_0 = mix(art_0, mix(mix(mix(brick_1, orange_0, vec3<f32>((1.0f - smoothstep(0.24199999868869781f - aa_2, 0.24400000274181366f + aa_2, length(uv_3 - vec2<f32>(-0.041000001132488251f, 0.050999999046325684f)))))), gold_0, vec3<f32>((0.87999999523162842f * (1.0f - smoothstep(0.15899999439716339f - aa_2, 0.16300000250339508f + aa_2, length(uv_3 - vec2<f32>(-0.057999998331069946f, 0.079000003635883331f))))))), horizon_0, vec3<f32>(max(1.0f - smoothstep(0.016000000759959221f - aa_2, 0.017000000923871994f + aa_2, length(vec2<f32>(0.81099998950958252f * _S242 + 0.58499997854232788f * _S243, 0.81099998950958252f * _S243 - 0.58499997854232788f * _S242) * vec2<f32>(0.34299999475479126f, 1.0f))), 1.0f - smoothstep(0.0099999997764825821f - aa_2, 0.012000000104308128f + aa_2, length(uv_3 - vec2<f32>(-0.071000002324581146f, 0.1550000011920929f)))))), vec3<f32>((1.0f - smoothstep(0.22499999403953552f - aa_2, 0.22499999403953552f + aa_2, rr_0))));
        }
        else
        {
            var _S244 : f32 = sin(4.0f * (a_5 + 0.037999998778104782f * sin(3.0f * a_5) + 0.014000000432133675f * sin(7.0f * a_5)));
            var _S245 : vec3<f32> = mix(orange_0, gold_0, vec3<f32>((0.46000000834465027f + 0.2800000011920929f * _S244)));
            if(!paired_0)
            {
                haze_0 = mix(brick_1, orange_0, vec3<f32>((0.5899999737739563f + 0.34000000357627869f * _S244)));
            }
            else
            {
                haze_0 = _S245;
            }
            var edge_3 : f32 = abs(_S244) * 0.25f * rr_0;
            haze_0 = mix(art_0, mix(haze_0, horizon_0, vec3<f32>(max(max(1.0f - smoothstep(0.0052000000141561031f - aa_2, 0.006399999838322401f + aa_2, edge_3), 1.0f - smoothstep(0.02199999988079071f - aa_2, 0.02199999988079071f + aa_2, rr_0)), (1.0f - smoothstep(0.0037000000011175871f - aa_2, 0.0043000001460313797f + aa_2, abs(rr_0 - 0.18400000035762787f))) * (smoothstep(0.012000000104308128f, 0.037000000476837158f, edge_3) * (1.0f - smoothstep(0.057999998331069946f, 0.12300000339746475f, t_2.x - t_2.y))) * 0.86000001430511475f))), vec3<f32>((1.0f - smoothstep(0.2070000022649765f - aa_2, 0.2070000022649765f + aa_2, rr_0))));
        }
        var root_2 : vec2<f32>;
        if(glow_0)
        {
            passage_0 = -0.018999999389052391f;
        }
        else
        {
            passage_0 = 0.012000000104308128f;
        }
        if(glow_0)
        {
            soda_0 = 0.20800000429153442f;
        }
        else
        {
            soda_0 = 0.22100000083446503f;
        }
        root_2 = t_2 - vec2<f32>(passage_0, soda_0);
        if(glow_0)
        {
            passage_0 = -1.0f;
        }
        else
        {
            passage_0 = 1.0f;
        }
        root_2[i32(0)] = root_2[i32(0)] * passage_0;
        passage_0 = rind_0;
        hall_1 = i32(-1);
        loop
        {
            if((hall_1 <= i32(1)))
            {
            }
            else
            {
                break;
            }
            var _S246 : bool = (hall_1 > i32(0));
            if(_S246)
            {
                offset_5 = vec2<f32>(0.18799999356269836f, 0.10899999737739563f);
            }
            else
            {
                offset_5 = vec2<f32>(-0.14499999582767487f, 0.085000000894069672f);
            }
            var u_4 : f32 = dot(root_2, offset_5) / dot(offset_5, offset_5);
            var bow_0 : f32 = 4.0f * u_4 * (1.0f - u_4);
            var v_2 : f32 = dot(root_2, normalize(vec2<f32>(- offset_5.y, offset_5.x))) * f32(hall_1) - 0.008999999612569809f * bow_0;
            var _S247 : f32 = abs(v_2);
            if(_S246)
            {
                soda_0 = 0.052000001072883606f;
            }
            else
            {
                soda_0 = 0.039000000804662704f;
            }
            var edge_4 : f32 = _S247 - bow_0 * soda_0;
            var _S248 : f32 = - aa_2;
            var leaf_2 : f32 = 1.0f - smoothstep(_S248, aa_2, edge_4);
            var _S249 : vec3<f32> = mix(haze_0, mix(mix(vec3<f32>(0.23499999940395355f, 0.38899999856948853f, 0.12399999797344208f), vec3<f32>(0.59799998998641968f, 0.71200001239776611f, 0.21699999272823334f), vec3<f32>(smoothstep(_S248, aa_2, v_2))), horizon_0, vec3<f32>(max(0.8399999737739563f * (1.0f - smoothstep(0.0013000000035390258f - aa_2, 0.0027000000700354576f + aa_2, _S247)), 0.68000000715255737f * smoothstep(-0.0060000000521540642f - aa_2, -0.004999999888241291f + aa_2, edge_4)))), vec3<f32>(leaf_2));
            var _S250 : f32 = max(passage_0, leaf_2);
            var side_3 : i32 = hall_1 + i32(2);
            haze_0 = _S249;
            passage_0 = _S250;
            hall_1 = side_3;
        }
        var dash_0 : f32 = (1.0f - smoothstep(0.003599999938160181f - aa_2, 0.0044999998062849045f + aa_2, abs(length(t_2) - 0.29100000858306885f))) * (smoothstep(0.20999999344348907f, 0.51999998092651367f, cos(a_5 * 24.0f)) * (1.0f - smoothstep(0.1550000011920929f, 0.21799999475479126f, t_2.y)));
        var _S251 : f32 = c_1.y;
        c_1 = mix(c_1, mix(haze_0, horizon_0, vec3<f32>(dash_0)) * vec3<f32>((0.81000000238418579f + 0.42399999499320984f * _S251)), vec3<f32>((max(passage_0, dash_0) * (0.42300000786781311f + 0.54600000381469727f * smoothstep(0.070000000298023224f, 0.25299999117851257f, _S251 + 0.12999999523162842f * ao_4)))));
    }
    if(sail_0)
    {
        var _S252 : f32 = frag_2.uv_1.y;
        var x_3 : f32 = frag_2.uv_1.x + 0.052000001072883606f * _S252;
        var fold_0 : f32 = sin(3.809999942779541f * x_3 + 0.37999999523162842f * sin(_S252 * 2.7100000381469727f));
        var detail_3 : f32 = 1.0f - smoothstep(0.071000002324581146f, 0.2070000022649765f, _S107);
        var seam_3 : f32 = abs(fract(1.6460000276565552f * x_3 + 0.1289999932050705f * fold_0) - 0.5f);
        var hem_0 : f32 = saturate(1.3799999952316284f - 17.639999389648438f * seam_3) * detail_3;
        var _S253 : f32 = 0.78700000047683716f - 0.10300000011920929f * hem_0;
        var _S254 : vec2<f32> = vec2<f32>(fold_0 * 0.27099999785423279f, 0.10700000077486038f * hem_0);
        c_1 = c_1 * vec3<f32>((0.92599999904632568f + 0.093999996781349182f * fold_0 + 0.15299999713897705f * hem_0 - 0.12399999797344208f * (saturate(1.2400000095367432f - 9.619999885559082f * seam_3) * detail_3))) * vec3<f32>(1.0f, 0.94099998474121094f, 0.86799997091293335f);
        rough_5 = _S253;
        grad_1 = _S254;
        strength_1 = 0.41299998760223389f;
    }
    else
    {
        if((frag_2.params_4) == u32(4278246677))
        {
            glow_0 = true;
        }
        else
        {
            glow_0 = (frag_2.params_4) == u32(4278234900);
        }
        if(glow_0)
        {
            glow_0 = true;
        }
        else
        {
            glow_0 = (frag_2.params_4) == u32(4278230548);
        }
        if(glow_0)
        {
            var page_1 : vec3<f32> = printField_0(frag_2.uv_1);
            var x_4 : f32 = page_1.x - 0.5f;
            var ridge_3 : f32 = (1.0f - smoothstep(0.013000000268220901f, 0.020999999716877937f + min(0.093000002205371857f, _S105 * 0.62000000476837158f), abs(abs(x_4) - 0.41299998760223389f))) * (1.0f - smoothstep(0.075999997556209564f, 0.27300000190734863f, _S105));
            var dye_1 : f32 = 0.87199997901916504f + 0.12800000607967377f * (1.0f - 4.0f * x_4 * x_4) - 0.097000002861022949f * ridge_3;
            if(kind_2 == u32(21))
            {
                passage_0 = dye_1 + 0.1289999932050705f * (1.0f - smoothstep(0.0030000000260770321f, 0.008999999612569809f + min(0.016000000759959221f, _S106), abs(page_1.y - 0.94099998474121094f))) * (1.0f - smoothstep(0.018999999389052391f, 0.096000000834465027f, _S106));
            }
            else
            {
                passage_0 = dye_1;
            }
            var _S255 : vec2<f32> = vec2<f32>(0.24400000274181366f * x_4, 0.11699999868869781f * ridge_3);
            c_1 = c_1 * vec3<f32>(passage_0);
            rough_5 = 0.82599997520446777f;
            grad_1 = _S255;
            strength_1 = 0.51599997282028198f;
        }
        else
        {
            if((frag_2.params_4) == u32(4278242836))
            {
                var _S256 : f32 = frag_2.uv_1.x;
                var _S257 : f32 = frag_2.uv_1.y;
                var _S258 : f32 = _S256 + _S257;
                var _S259 : f32 = d1_1.x;
                var _S260 : f32 = d1_1.y;
                var _S261 : f32 = d2_1.x;
                var _S262 : f32 = d2_1.y;
                var spread_0 : vec2<f32> = abs(vec2<f32>(_S259 + _S260, _S259 - _S260)) + abs(vec2<f32>(_S261 + _S262, _S261 - _S262));
                var keep_3 : vec2<f32> = saturate(vec2<f32>(1.4900000095367432f) - vec2<f32>(3.1700000762939453f) * spread_0);
                var delta_2 : vec2<f32> = fract(vec2<f32>(_S258, _S256 - _S257)) - vec2<f32>(0.5f);
                var yarn_0 : vec2<f32> = (vec2<f32>(0.33333298563957214f) - vec2<f32>(4.0f) * delta_2 * delta_2) * keep_3;
                var _S263 : f32 = yarn_0.x;
                var _S264 : f32 = yarn_0.y;
                var twist_0 : vec2<f32> = delta_2 * keep_3;
                var _S265 : f32 = twist_0.x;
                var _S266 : f32 = twist_0.y;
                var _S267 : vec2<f32> = vec2<f32>(_S265 + _S266, _S266 - _S265);
                var _S268 : f32 = 0.85100001096725464f - 0.11400000005960464f * (_S263 + _S264);
                c_1 = mix(c_1 * vec3<f32>((0.93599998950958252f + 0.2800000011920929f * _S263 + 0.23399999737739563f * _S264)), vec3<f32>(0.8970000147819519f, 0.67400002479553223f, 0.41200000047683716f), vec3<f32>((0.43000000715255737f * (saturate(1.7400000095367432f - 22.0f * abs(fract((_S258 + 1.0f) * 0.20000000298023224f) - 0.5f)) * saturate(1.3400000333786011f - 1.3799999952316284f * spread_0.x)))));
                rough_5 = _S268;
                grad_1 = _S267;
                strength_1 = 0.34099999070167542f;
            }
        }
    }
    var _S269 : bool = kind_2 == u32(31);
    if(_S269)
    {
        glow_0 = !speakerCloth_0(frag_2.params_4);
    }
    else
    {
        glow_0 = false;
    }
    if(glow_0)
    {
        var finish_0 : u32 = ((frag_2.params_4) & (u32(16777215)));
        var rug_0 : bool = finish_0 == u32(53023);
        var cushion_0 : bool = finish_0 == u32(48927);
        var reed_0 : bool = finish_0 == u32(54303);
        if(reed_0)
        {
            grad_1 = vec2<f32>(3.4000000953674316f, 2.9000000953674316f);
        }
        else
        {
            grad_1 = vec2<f32>(31.0f, 26.0f);
        }
        if(rug_0)
        {
            glow_0 = true;
        }
        else
        {
            glow_0 = cushion_0;
        }
        if(glow_0)
        {
            var _S270 : vec2<f32> = printField_0(frag_2.uv_1).xy;
            var _S271 : vec2<f32> = vec2<f32>(0.5f);
            var panel_0 : vec2<f32> = abs(_S270 - _S271);
            if(rug_0)
            {
                t_2 = vec2<f32>(1.8899999856948853f, 1.0f);
            }
            else
            {
                t_2 = vec2<f32>(1.0f);
            }
            var inset_1 : vec2<f32> = (_S271 - panel_0) * t_2;
            var _S272 : f32 = min(inset_1.x, inset_1.y);
            var aa_3 : f32 = clamp(dot(t_2, uvWidth_0) * 0.50999999046325684f, 0.0020000000949949026f, 0.071000002324581146f);
            var seam_4 : f32 = 1.0f - smoothstep(0.008999999612569809f, 0.017000000923871994f + aa_3, abs(_S272 - 0.050999999046325684f));
            if(cushion_0)
            {
                horizon_0 = vec3<f32>(0.83899998664855957f, 0.27099999785423279f, 0.14800000190734863f);
            }
            else
            {
                horizon_0 = vec3<f32>(0.9869999885559082f, 0.82300001382827759f, 0.58700001239776611f);
            }
            if(rug_0)
            {
                var diamonds_0 : vec2<f32> = abs(fract(_S270 * vec2<f32>(6.0f, 3.0f)) - _S271);
                var hem_1 : f32 = 1.0f - smoothstep(0.078000001609325409f - aa_3, 0.10400000214576721f + aa_3, _S272);
                var _S273 : vec3<f32> = mix(c_1 * vec3<f32>((1.0f - hem_1 * 0.17200000584125519f)), horizon_0, vec3<f32>((0.56499999761581421f * (1.0f - smoothstep(0.05299999937415123f, 0.079000003635883331f + 2.1099998950958252f * aa_3, abs(diamonds_0.x + diamonds_0.y - 0.33300000429153442f))) * (1.0f - hem_1) * (1.0f - smoothstep(0.017999999225139618f, 0.065999999642372131f, aa_3)))));
                offset_5 = vec2<f32>(104.0f, 51.0f);
                c_1 = _S273;
            }
            else
            {
                offset_5 = grad_1;
            }
            var ao_11 : f32 = ao_4 * (0.77999997138977051f + 0.2199999988079071f * smoothstep(0.0f, 0.064000003039836884f, _S272));
            c_1 = mix(c_1, horizon_0, vec3<f32>((seam_4 * 0.68000000715255737f * (1.0f - smoothstep(0.018999999389052391f, 0.071000002324581146f, aa_3)))));
            ao_4 = ao_11;
        }
        else
        {
            offset_5 = grad_1;
        }
        var threads_0 : vec2<f32> = frag_2.uv_1 * offset_5;
        var wave_0 : vec2<f32> = fract(threads_0) - vec2<f32>(0.5f);
        var resolved_0 : vec2<f32> = saturate(vec2<f32>(1.3700000047683716f) - vec2<f32>(3.130000114440918f) * offset_5 * uvWidth_0);
        var strand_0 : vec2<f32> = (vec2<f32>(0.33333298563957214f) - vec2<f32>(4.0f) * wave_0 * wave_0) * resolved_0;
        var twill_0 : f32 = mix(0.5f, saturate(3.0f * abs(fract((threads_0.x - threads_0.y) * 0.33333000540733337f) - 0.5f)), min(resolved_0.x, resolved_0.y));
        var nap_0 : f32 = mix(strand_0.y, strand_0.x, twill_0);
        if(reed_0)
        {
            passage_0 = 0.36100000143051147f;
        }
        else
        {
            passage_0 = 0.25f;
        }
        var _S274 : f32 = clamp(rough_5 - 0.10599999874830246f * nap_0, 0.54799997806549072f, 0.9309999942779541f);
        var _S275 : vec2<f32> = wave_0 * resolved_0 * vec2<f32>(twill_0, 1.0f - twill_0);
        c_1 = c_1 * vec3<f32>((0.94099998474121094f + passage_0 * nap_0));
        rough_5 = _S274;
        grad_1 = _S275;
        strength_1 = 0.34700000286102295f;
    }
    var _S276 : u32 = ((frag_2.params_4) & (u32(16777215)));
    if(_S276 == u32(47125))
    {
        var page_2 : vec3<f32> = printField_0(frag_2.uv_1);
        var _S277 : f32 = page_2.x;
        var spine_0 : f32 = 1.0f - smoothstep(0.33899998664855957f, 0.49599999189376831f, abs(fract(_S277 * 3.0f) - 0.5f));
        var _S278 : f32 = page_2.y;
        var show_0 : f32 = 1.0f - smoothstep(0.061000000685453415f, 0.2630000114440918f, _S107);
        c_1 = mix(c_1 * vec3<f32>((1.0f - show_0 * (0.46000000834465027f * (1.0f - spine_0) + 0.079000003635883331f * floor(_S277 * 2.9900000095367432f)))), vec3<f32>(0.97899997234344482f, 0.80900001525878906f, 0.52899998426437378f), vec3<f32>((show_0 * spine_0 * max(0.81699997186660767f * (1.0f - smoothstep(0.023000000044703484f, 0.050999999046325684f + _S106, abs(abs(_S278 - 0.5f) - 0.36100000143051147f))), 0.56400001049041748f * (1.0f - smoothstep(0.068999998271465302f, 0.096000000834465027f + _S106, abs(_S278 - 0.65399998426437378f)))))));
    }
    var _S279 : bool = speakerCloth_0(frag_2.params_4);
    if(_S279)
    {
        glow_0 = true;
    }
    else
    {
        glow_0 = kind_2 == u32(37);
    }
    if(glow_0)
    {
        var bow_1 : vec2<f32> = sin(frag_2.uv_1.yx * vec2<f32>(0.52999997138977051f, 0.68999999761581421f) + frag_2.uv_1 * vec2<f32>(0.14300000667572021f, -0.11699999868869781f));
        var t_3 : vec2<f32> = frag_2.uv_1 + bow_1 * vec2<f32>(0.14599999785423279f, 0.10599999874830246f);
        var center_0 : vec2<f32> = fract(t_3) - vec2<f32>(0.5f);
        var _S280 : vec2<f32> = vec2<f32>(1.0f);
        var yarn_1 : vec2<f32> = _S280 - vec2<f32>(4.0f) * center_0 * center_0;
        var resolved_1 : vec2<f32> = saturate(vec2<f32>(1.3600000143051147f) - vec2<f32>(3.6600000858306885f) * uvWidth_0);
        var _S281 : f32 = min(resolved_1.x, resolved_1.y);
        var crest_0 : vec2<f32> = yarn_1 * yarn_1 * resolved_1;
        var yarn_2 : vec2<f32> = crest_0 + vec2<f32>(0.53333330154418945f) * (_S280 - resolved_1);
        var crossing_0 : f32 = abs(fract((t_3.x - t_3.y) / 3.0f) - 0.5f);
        var over_0 : f32 = mix(0.34999999403953552f, smoothstep(0.14300000667572021f, 0.36899998784065247f, crossing_0), _S281);
        var exposed_1 : vec2<f32> = _S280 - yarn_2.yx * vec2<f32>(1.0f - over_0, over_0);
        var strands_0 : vec2<f32> = yarn_2 * exposed_1;
        var cover_0 : f32 = strands_0.x + strands_0.y;
        var _S282 : vec2<f32> = bow_1.yx;
        var nap_1 : f32 = dot(strands_0, vec2<f32>(0.093000002205371857f) * saturate(vec2<f32>(1.6799999475479126f) - vec2<f32>(3.5f) * (uvWidth_0 * vec2<f32>(3.2300000190734863f, 4.179999828338623f) + uvWidth_0.yx * vec2<f32>(0.25999999046325684f, 0.33000001311302185f))) * cos(t_3 * vec2<f32>(18.849559783935547f, 25.132740020751953f) + vec2<f32>(1.4700000286102295f) * _S282) + vec2<f32>(0.035999998450279236f) * resolved_1 * _S282);
        var visible_0 : f32 = 1.0f - smoothstep(0.21299999952316284f, 0.72000002861022949f, max(length(d1_1), length(d2_1)));
        var _S283 : f32 = 1.0f - cover_0;
        var breathing_0 : f32 = mix(0.1315000057220459f, _S283 * _S283, _S281);
        if(_S269)
        {
            var marks_1 : f32 = length((frag_2.local_0.xz - vec2<f32>(0.0f, 0.23100000619888306f)) * vec2<f32>(0.6600000262260437f, 1.0f));
            var rib_0 : f32 = _S281 * (0.23100000619888306f - saturate(1.2899999618530273f - 6.820000171661377f * crossing_0));
            var _S284 : f32 = clamp(rough_5 - 0.10899999737739563f * rib_0, 0.5910000205039978f, 0.79100000858306885f);
            c_1 = mix(mix(c_1, vec3<f32>(0.28999999165534973f, 0.15199999511241913f, 0.068000003695487976f), vec3<f32>((0.75f * (1.0f - smoothstep(0.0024000001139938831f, 0.0043000001460313797f, abs(marks_1 - 0.21299999952316284f)))))), vec3<f32>(0.95999997854232788f, 0.79500001668930054f, 0.460999995470047f), vec3<f32>((0.68000000715255737f * (1.0f - smoothstep(0.00419999985024333f, 0.0063000000081956387f, abs(marks_1 - 0.1940000057220459f)))))) * (vec3<f32>(1.0f) + vec3<f32>(0.14100000262260437f, 0.19699999690055847f, 0.2460000067949295f) * vec3<f32>(rib_0));
            rough_5 = _S284;
        }
        else
        {
            var _S285 : vec3<f32> = vec3<f32>(frag_2.local_0.xz * vec2<f32>(3.7999999523162842f, 2.7599999904632568f) + vec2<f32>(0.73100000619888306f), 5.0f);
            c_1 = mix(c_1, c_1 * vec3<f32>(1.6200000047683716f, 1.3700000047683716f, 1.1799999475479126f) + vec3<f32>(0.013000000268220901f), vec3<f32>((0.6600000262260437f * smoothstep(0.12600000202655792f, 0.4830000102519989f, (textureSample((low_1), (tri_0), ((_S285)).xy, i32(((_S285)).z))).y)))) * vec3<f32>((0.94599997997283936f + 0.12099999934434891f * over_0 * visible_0));
        }
        var c_22 : vec3<f32> = c_1 * vec3<f32>(mix(0.93199998140335083f, 0.8619999885559082f + 0.30899998545646667f * (cover_0 - 0.78222000598907471f) - 0.013000000268220901f * _S281 + nap_1, visible_0));
        var _S286 : vec2<f32> = vec2<f32>(1.809999942779541f) * center_0 * crest_0 * exposed_1;
        var ao_12 : f32 = ao_4 * (1.0f - 0.4699999988079071f * breathing_0 * visible_0);
        t_2 = t_3;
        c_1 = c_22;
        grad_1 = _S286;
        strength_1 = 0.42300000786781311f;
        ao_4 = ao_12;
    }
    else
    {
        t_2 = frag_2.uv_1;
    }
    if((kind_2 >= u32(38)))
    {
        glow_0 = (kind_2 <= u32(41));
    }
    else
    {
        glow_0 = false;
    }
    if(glow_0)
    {
        var coarse_0 : f32 = 1.0f - smoothstep(0.041000001132488251f, 0.18999999761581421f, _S107);
        var fine_2 : f32 = 1.0f - smoothstep(0.008999999612569809f, 0.041000001132488251f, _S107);
        if(kind_2 == u32(38))
        {
            var q_22 : vec2<f32> = t_2 * vec2<f32>(10.800000190734863f, 14.699999809265137f);
            var id_0 : vec2<f32> = floor(q_22);
            var pock_0 : f32 = townNoise_0(id_0);
            var shade_0 : f32 = townNoise_0(id_0 + vec2<f32>(19.0f, -53.0f));
            var delta_3 : vec2<f32> = fract(q_22) - vec2<f32>(0.5f) - vec2<f32>(pock_0 - 0.5f, shade_0 - 0.5f) * vec2<f32>(0.46000000834465027f);
            var bevel_0 : f32 = saturate((0.13899999856948853f + 0.20299999415874481f * shade_0 - length(delta_3)) * (10.0f - 6.0f * (1.0f - fine_2)));
            var grain_3 : f32 = riverNoise_0(t_2 * vec2<f32>(37.189998626708984f)) - 0.5f;
            var c_23 : vec3<f32> = c_1 * vec3<f32>((1.0f + coarse_0 * (bevel_0 * (pock_0 - 0.61699998378753662f) * 0.64999997615814209f + 0.34099999070167542f * (riverNoise_0(t_2 * vec2<f32>(4.1599998474121094f)) - 0.5f)) + fine_2 * (grain_3 * 0.25999999046325684f))) + vec3<f32>(0.072999998927116394f, 0.050999999046325684f, 0.032999999821186066f) * vec3<f32>(bevel_0) * vec3<f32>(fine_2);
            var _S287 : f32 = 0.82300001382827759f + 0.12700000405311584f * shade_0 * coarse_0;
            grad_1 = delta_3 * vec2<f32>(bevel_0) * vec2<f32>(coarse_0) * vec2<f32>((0.87000000476837158f + pock_0 * 0.52999997138977051f)) + vec2<f32>((fine_2 * grain_3)) * vec2<f32>(0.15399999916553497f, 0.24199999868869781f);
            strength_1 = 0.86000001430511475f;
            c_1 = c_23;
            rough_5 = _S287;
        }
        else
        {
            if(kind_2 == u32(39))
            {
                var _S288 : f32 = t_2.y;
                var _S289 : f32 = t_2.x;
                var bend_0 : f32 = _S288 + sin(_S289 * 8.869999885559082f + _S288 * 2.7000000476837158f) * 0.018400000408291817f + sin(_S289 * 3.690000057220459f) * 0.032999999821186066f;
                var hull_0 : f32 = riverNoise_0(vec2<f32>(_S289 * 2.0899999141693115f, bend_0 * 19.290000915527344f));
                var crack_0 : f32 = smoothstep(0.61100000143051147f, 0.81400001049041748f, hull_0);
                var line_2 : f32 = sin(bend_0 * 156.10000610351562f + hull_0 * 4.9099998474121094f);
                var c_24 : vec3<f32> = c_1 * vec3<f32>((1.0269999504089355f + coarse_0 * (0.10300000011920929f * hull_0 - 0.42699998617172241f * crack_0) + fine_2 * ((riverNoise_0(vec2<f32>(_S289 * 6.5199999809265137f, bend_0 * 56.119998931884766f)) - 0.5f) * 0.2720000147819519f + line_2 * 0.065999999642372131f)));
                var _S290 : vec2<f32> = vec2<f32>(0.039999999105930328f * (hull_0 - 0.5f) * coarse_0, crack_0 * coarse_0 * 0.31499999761581421f + line_2 * 0.14599999785423279f * fine_2);
                if((((frag_2.params_4) >> (u32(24)))) == u32(255))
                {
                    c_1 = mix(c_24, vec3<f32>(0.18199999630451202f, 0.15099999308586121f, 0.14900000393390656f), vec3<f32>((1.0f - smoothstep(0.20800000429153442f, 0.24899999797344208f + min(0.17000000178813934f, _S107), length(t_2)))));
                }
                else
                {
                    c_1 = c_24;
                }
                grad_1 = _S290;
                strength_1 = 0.92000001668930054f;
            }
            else
            {
                if(kind_2 == u32(40))
                {
                    var cell_5 : vec2<f32> = floor(t_2 * vec2<f32>(8.1490001678466797f));
                    var frost_0 : f32 = townNoise_0(cell_5) - 0.5f;
                    var _S291 : vec3<f32> = mix(c_1, vec3<f32>(0.96200001239776611f, 1.0f, 0.94800001382827759f), vec3<f32>((saturate(0.91600000858306885f - abs(dot(ng_1, V_2))) * 0.73000001907348633f)));
                    var _S292 : f32 = 0.22400000691413879f + 0.10400000214576721f * frost_0 * coarse_0;
                    grad_1 = vec2<f32>(frost_0, townNoise_0(cell_5.yx + vec2<f32>(4.0f)) - 0.5f) * vec2<f32>(0.23999999463558197f) * vec2<f32>(coarse_0);
                    strength_1 = 0.65700000524520874f;
                    c_1 = _S291;
                    rough_5 = _S292;
                }
                else
                {
                    c_1 = (textureSample((poster_2), (prints_0), (saturate(t_2)))).xyz;
                }
            }
        }
    }
    var _S293 : bool = kind_2 == u32(35);
    if(_S293)
    {
        c_1 = (textureSample((poster_2), (prints_0), ((frag_2.local_0.xz - vec2<f32>(-1.5329999923706055f, 2.125f)) / vec2<f32>(0.96200001239776611f, 1.1480000019073486f) + vec2<f32>(0.5f)))).xyz;
    }
    var N_1 : vec3<f32> = bump_0(ng_1, dp1_1, dp2_1, d1_1, d2_1, grad_1, strength_1);
    var _S294 : f32 = frag_2.mark_0.w;
    if(_S294 != 0.0f)
    {
        var rel_0 : vec3<f32> = (frag_2.wp_0 - frag_2.mark_0.xyz) / vec3<f32>(max(9.9999997473787516e-05f, abs(_S294)));
        if(((dot(rel_0, rel_0)) < 1.309999942779541f))
        {
            if(((abs(ng_1.z)) > 0.93000000715255737f))
            {
                horizon_0 = vec3<f32>(0.0f, 1.0f, 0.0f);
            }
            else
            {
                horizon_0 = vec3<f32>(0.0f, 0.0f, 1.0f);
            }
            var u_5 : vec3<f32> = normalize(cross(ng_1, horizon_0));
            var _S295 : f32 = dot(rel_0, u_5);
            var _S296 : f32 = dot(rel_0, cross(u_5, ng_1));
            var tooth_0 : f32 = length(vec2<f32>((fract(_S295 * 3.5099999904632568f + 0.18000000715255737f * f32((i32(sign((_S296)))))) - 0.5f) * 0.29499998688697815f, (abs(_S296) - 0.2669999897480011f + 0.24300000071525574f * _S295 * _S295) * 0.68599998950958252f));
            var ink_1 : f32 = (1.0f - smoothstep(0.7070000171661377f, 0.79199999570846558f, abs(_S295))) * (1.0f - smoothstep(0.2460000067949295f, 0.5690000057220459f, abs(dot(rel_0, ng_1))));
            var bruise_0 : f32 = 1.0f - smoothstep(0.05299999937415123f, 0.10300000011920929f, tooth_0);
            var glint_1 : f32 = 1.0f - smoothstep(0.008999999612569809f, 0.032999999821186066f, abs(tooth_0 - 0.093000002205371857f));
            var _S297 : bool = (_S294 < 0.0f);
            if(_S297)
            {
                horizon_0 = vec3<f32>(0.95099997520446777f, 0.69300001859664917f, 0.22300000488758087f);
            }
            else
            {
                horizon_0 = vec3<f32>(0.96700000762939453f, 0.82700002193450928f, 0.60500001907348633f);
            }
            var c_25 : vec3<f32> = mix(mix(c_1, c_1 * vec3<f32>(0.2669999897480011f), vec3<f32>((bruise_0 * ink_1 * 0.75999999046325684f))), horizon_0, vec3<f32>((glint_1 * ink_1 * 0.72399997711181641f)));
            var _S298 : f32 = mix(rough_5, 0.83899998664855957f, ink_1 * bruise_0);
            if(_S297)
            {
                c_1 = c_25 + vec3<f32>(0.24099999666213989f, 0.16899999976158142f, 0.039000000804662704f) * vec3<f32>(ink_1) * vec3<f32>((0.75999999046325684f + 0.23999999463558197f * cos(6.8000001907348633f * f_0.rightTime_0.w)));
            }
            else
            {
                c_1 = c_25;
            }
            rough_5 = _S298;
        }
    }
    if(_S109)
    {
        glow_0 = ((frag_2.local_0.w) > 0.0010000000474974513f);
    }
    else
    {
        glow_0 = false;
    }
    if(glow_0)
    {
        var texel_0 : f32 = 8.25f * sqrt(max(dot(dp1_1, dp1_1), dot(dp2_1, dp2_1)));
        var _S299 : f32 = frag_2.local_0.w;
        var cover_1 : f32 = _S299 * (1.0f - smoothstep(0.05299999937415123f, 0.25f, texel_0));
        if((cover_1 > 0.0010000000474974513f))
        {
            var local_1 : vec3<f32> = vec3<f32>(8.119999885559082f) * frag_2.local_0.xyz;
            var _S300 : f32 = local_1.x;
            var _S301 : f32 = local_1.y;
            var _S302 : f32 = local_1.z;
            var narrow_0 : f32 = 1.7799999713897705f * abs(d1_1.x * d2_1.y - d1_1.y * d2_1.x) * inverseSqrt(max(1.00000001335143196e-10f, dot(d1_1, d1_1) + dot(d2_1, d2_1)));
            var blur_5 : f32 = 0.030999999493360519f + min(0.16099999845027924f, max(texel_0, narrow_0));
            var leaves_0 : f32 = (0.56000000238418579f * teaSprig_0(vec2<f32>(_S300 - _S301 + 0.22300000488758087f * _S302, 0.62999999523162842f * (_S300 + _S301) - _S302), blur_5) + 0.43999999761581421f * teaSprig_0(vec2<f32>(_S300 + 0.8399999737739563f * _S301 - 0.2669999897480011f * _S302, 0.79000002145767212f * (_S301 - _S300) + 1.1100000143051147f * _S302) * vec2<f32>(1.2200000286102295f) + vec2<f32>(0.51700001955032349f), blur_5 * 1.1499999761581421f) - 0.85699999332427979f) * (1.0f - smoothstep(0.05299999937415123f, 0.25f, narrow_0));
            var shoot_0 : f32 = (237.0f - 255.0f * _S299) * 0.018518518656492233f;
            var _S303 : f32 = mix(rough_5, 0.89200001955032349f - 0.026000000536441803f * shoot_0 - 0.25f * leaves_0, cover_1);
            c_1 = c_1 * mix(vec3<f32>(1.0f), vec3<f32>(0.8619999885559082f, 0.93199998140335083f, 1.0f) + vec3<f32>(0.20399999618530273f, 0.18899999558925629f, -0.067000001668930054f) * vec3<f32>(((frag_2.local_0.z - 0.46900001168251038f) * (1.0f - 1.5299999713897705f * shoot_0))) - vec3<f32>(0.065999999642372131f, -0.013000000268220901f, 0.05000000074505806f) * vec3<f32>(shoot_0) + vec3<f32>(1.2100000381469727f, 1.0750000476837158f, 0.62000000476837158f) * vec3<f32>(leaves_0), vec3<f32>(cover_1));
            rough_5 = _S303;
        }
    }
    var albedo_0 : vec3<f32> = pow(clamp(c_1, vec3<f32>(0.012000000104308128f), vec3<f32>(1.2200000286102295f)), vec3<f32>(2.2000000476837158f));
    var sunN_0 : f32 = dot(ng_1, L_4);
    var slope_7 : f32 = abs(sunN_0);
    var workshop_1 : f32 = 1.0f - outer_1;
    if(sodaActive_0)
    {
        if((_S111 > 2.684999942779541f))
        {
            glow_0 = (_S111 < 5.7909998893737793f);
        }
        else
        {
            glow_0 = false;
        }
        if(glow_0)
        {
            glow_0 = (_S110 > -5.4510002136230469f);
        }
        else
        {
            glow_0 = false;
        }
        if(glow_0)
        {
            glow_0 = (_S110 < -0.086999997496604919f);
        }
        else
        {
            glow_0 = false;
        }
        if(glow_0)
        {
            glow_0 = (_S113 >= -0.016000000759959221f);
        }
        else
        {
            glow_0 = false;
        }
        if(glow_0)
        {
            glow_0 = (_S113 < 3.1600000858306885f);
        }
        else
        {
            glow_0 = false;
        }
        if(glow_0)
        {
            var gap_7 : vec2<f32> = sodaGaps_0(f_0.biteLight_0.zw);
            var soda_1 : f32 = sodaVolume_0(frag_2.wp_0, gap_7);
            var workshop_2 : f32 = workshop_1 * (1.0f - soda_1);
            passage_0 = mix(1.0f, sodaSun_0(frag_2.wp_0, L_4, gap_7.y), soda_1);
            soda_0 = soda_1;
            workshop_0 = workshop_2;
        }
        else
        {
            passage_0 = 1.0f;
            soda_0 = 0.0f;
            workshop_0 = workshop_1;
        }
    }
    else
    {
        passage_0 = 1.0f;
        soda_0 = 0.0f;
        workshop_0 = workshop_1;
    }
    var bankCloud_0 : bool = (frag_2.params_4) == u32(4278242077);
    var limestone_0 : bool = (frag_2.params_4) == u32(4278242333);
    var hilltop_0 : bool = (frag_2.params_4) == u32(4278242589);
    if((passage_0 > 0.0f))
    {
        if((sunN_0 > -0.25999999046325684f))
        {
            twoSide_0 = true;
        }
    }
    else
    {
        twoSide_0 = false;
    }
    if(twoSide_0)
    {
        twoSide_0 = kind_2 != u32(27);
    }
    else
    {
        twoSide_0 = false;
    }
    if(twoSide_0)
    {
        twoSide_0 = kind_2 != u32(28);
    }
    else
    {
        twoSide_0 = false;
    }
    if(twoSide_0)
    {
        twoSide_0 = !bankCloud_0;
    }
    else
    {
        twoSide_0 = false;
    }
    if(twoSide_0)
    {
        if((sunN_0 > 0.0f))
        {
            horizon_0 = ng_1;
        }
        else
        {
            horizon_0 = - ng_1;
        }
        shadow_1 = passage_0 * sunShadow_0(frag_2.wp_0, horizon_0, slope_7, closeMap_1, cityMap_1, movers_1, streetMap_1, kind_2);
    }
    else
    {
        shadow_1 = 0.0f;
    }
    var dark_0 : f32 = f_0.sunlight_0.w;
    var bay_0 : f32 = smoothstep(148.0f, 364.0f, f_0.anchor_0.y);
    var diff_1 : vec3<f32> = albedo_0 * vec3<f32>((1.0f - metal_1 * 0.88999998569488525f));
    var H_0 : vec3<f32> = normalize(L_4 + V_2);
    var _S304 : vec3<f32> = vec3<f32>(0.0f);
    var _S305 : bool = (kind_2 < u32(26));
    if(_S305)
    {
        twoSide_0 = true;
    }
    else
    {
        twoSide_0 = (kind_2 > u32(28));
    }
    if(twoSide_0)
    {
        twoSide_0 = !bankCloud_0;
    }
    else
    {
        twoSide_0 = false;
    }
    if(twoSide_0)
    {
        twoSide_0 = !limestone_0;
    }
    else
    {
        twoSide_0 = false;
    }
    if(twoSide_0)
    {
        twoSide_0 = !hilltop_0;
    }
    else
    {
        twoSide_0 = false;
    }
    var hdr_2 : vec3<f32>;
    var fog_0 : f32;
    var radius_4 : f32;
    var transmission_0 : f32;
    var i_1 : i32;
    if(twoSide_0)
    {
        var nl_1 : f32 = saturate(dot(N_1, L_4));
        var _S306 : f32 = dot(N_1, V_2);
        var nv_2 : f32 = saturate(_S306);
        var _S307 : vec3<f32> = - V_2;
        var R_2 : vec3<f32> = reflect(_S307, N_1);
        var floorHeight_0 : f32 = _S113 + 0.14499999582767487f * clamp(_S110 - 1.1000000238418579f, 0.0f, 19.0f) + 0.02500000037252903f * saturate(_S110 * 2.0f) + 0.25f * clamp(_S110 - 24.5f, 0.0f, 52.5f) + 0.23375000059604645f * clamp(_S110 - 86.0f, 0.0f, 4.0f);
        var _S308 : f32 = ng_1.z;
        var vertical_0 : f32 = 1.0f - abs(_S308);
        var bench_0 : f32 = (1.0f - smoothstep(0.49000000953674316f, 0.9100000262260437f, abs(_S111 + 0.046000000089406967f))) * (1.0f - smoothstep(0.44999998807907104f, 0.81000000238418579f, abs(_S110 + 3.2999999523162842f))) * (1.0f - smoothstep(0.68999999761581421f, 0.89999997615814209f, _S113));
        var _S309 : f32 = N_1.z;
        var ao_13 : f32 = ao_4 * (1.0f - 0.31999999284744263f * (1.0f - smoothstep(0.0f, 0.40000000596046448f, min(2.630000114440918f - _S112, _S110 + 5.4800000190734863f))) * workshop_0 * saturate(_S309)) * (mix(0.61000001430511475f, 1.0f, smoothstep(0.0f, 0.10499999672174454f, max(floorHeight_0, 0.0f))) * vertical_0 + 1.0f - vertical_0);
        var hemi_0 : f32 = saturate(0.5f + 0.5f * _S309);
        var skyAmb_0 : vec3<f32> = mix(vec3<f32>(0.49000000953674316f, 0.29899999499320984f, 0.18000000715255737f), vec3<f32>(0.52499997615814209f, 0.63899999856948853f, 0.81800001859664917f), vec3<f32>(hemi_0));
        var _S310 : f32 = N_1.y;
        var indirect_2 : vec3<f32> = mix(skyAmb_0 * vec3<f32>(((0.31999999284744263f + 0.2800000011920929f * saturate(1.0f + _S110 * 0.2199999988079071f) + 0.23000000417232513f * saturate(_S310)) * (1.0f - bench_0 * 0.33000001311302185f))), skyAmb_0 * vec3<f32>(0.88300001621246338f), vec3<f32>(outer_1)) + vec3<f32>(0.093000002205371857f, 0.048999998718500137f, 0.026000000536441803f) * vec3<f32>((1.0f - 0.56999999284744263f * hemi_0));
        if(((f_0.atmosphere_0.x) > 0.5f))
        {
            var hall_2 : i32 = i32(floor((_S110 - 9.0f) / 12.0f));
            var covered_0 : bool = coveredBay_0(hall_2);
            if(covered_0)
            {
                var ao_14 : f32 = ao_13 * (1.0f - 0.39599999785423279f * vertical_0 * (1.0f - smoothstep(-0.035999998450279236f, 0.2370000034570694f, _S113)));
                var indirect_3 : vec3<f32> = indirect_2 * mix(vec3<f32>(0.56400001049041748f, 0.48199999332427979f, 0.43900001049041748f), vec3<f32>(0.68400001525878906f, 0.80400002002716064f, 0.85900002717971802f), vec3<f32>(saturate(0.47999998927116394f + 0.49000000953674316f * _S309 - 0.20000000298023224f * N_1.x))) * vec3<f32>((1.0f - 0.24799999594688416f * smoothstep(2.9200000762939453f, 4.9699997901916504f, _S112) - 0.15600000321865082f * smoothstep(2.6400001049041748f, 4.9099998474121094f, _S113))) + vec3<f32>(0.14399999380111694f, 0.076999999582767487f, 0.026000000536441803f) * vec3<f32>(saturate(0.72000002861022949f - 0.67000001668930054f * _S309 - 0.20999999344348907f * _S113));
                var _S311 : f32 = 9.0f + f32(hall_2) * 12.0f;
                var l_1 : vec2<f32> = vec2<f32>(2.869999885559082f * f32((i32(sign((_S111))))), _S311);
                if(((_S110 - _S311) < 5.9470000267028809f))
                {
                    ao_4 = 4.070000171661377f;
                }
                else
                {
                    ao_4 = 7.8239998817443848f;
                }
                l_1[i32(1)] = l_1[i32(1)] + ao_4;
                var lamp_0 : vec3<f32> = vec3<f32>(l_1 - frag_2.wp_0.xy, 3.0250000953674316f - _S113);
                horizon_0 = indirect_3 + vec3<f32>(0.29300001263618469f, 0.17900000512599945f, 0.072999998927116394f) * vec3<f32>(saturate(dot(lamp_0, N_1) * inverseSqrt(0.0030000000260770321f + dot(lamp_0, lamp_0)))) * vec3<f32>(((1.0f - smoothstep(0.82999998331069946f, 1.8600000143051147f, abs(lamp_0.y))) * (1.0f - smoothstep(1.2699999809265137f, 2.7460000514984131f, abs(lamp_0.x))) * saturate(0.63099998235702515f * lamp_0.z)));
                ao_4 = ao_14;
            }
            else
            {
                horizon_0 = indirect_2;
                ao_4 = ao_13;
            }
            glow_0 = covered_0;
            hall_1 = hall_2;
        }
        else
        {
            glow_0 = false;
            hall_1 = i32(-1);
            horizon_0 = indirect_2;
            ao_4 = ao_13;
        }
        var _S312 : bool = (soda_0 > 0.0f);
        if(_S312)
        {
            horizon_0 = mix(horizon_0, sodaBounce_0(frag_2.wp_0, N_1, sodaGaps_0(f_0.biteLight_0.zw)), vec3<f32>(soda_0));
        }
        var key_0 : vec3<f32> = mix(vec3<f32>(3.6800000667572021f, 3.0399999618530273f, 2.190000057220459f), vec3<f32>(4.0900001525878906f, 2.9800000190734863f, 1.940000057220459f), vec3<f32>(f_0.effects_0.w)) * vec3<f32>(f_0.upSun_0.w);
        var _S313 : vec3<f32> = vec3<f32>(vec3<i32>(i32(1)));
        var indirect_4 : vec3<f32> = horizon_0 * mix(_S313, vec3<f32>(0.99000000953674316f, 1.0199999809265137f, 1.2300000190734863f), vec3<f32>(f_0.effects_0.w));
        var nh_0 : f32 = saturate(dot(N_1, H_0));
        var _S314 : f32 = max(0.039999999105930328f, rough_5 * rough_5);
        var a2_0 : f32 = _S314 * _S314;
        var b_2 : f32 = nh_0 * nh_0 * (a2_0 - 1.0f) + 1.0f;
        var D_0 : f32 = a2_0 / (3.1415901184082031f * b_2 * b_2);
        var _S315 : f32 = 1.0f - _S314;
        var vis_0 : f32 = 0.5f / max(0.016000000759959221f, nl_1 * (nv_2 * _S315 + _S314) + nv_2 * (nl_1 * _S315 + _S314));
        var F0_0 : vec3<f32> = mix(vec3<f32>(0.041999999433755875f), albedo_0, vec3<f32>(metal_1));
        var F_0 : vec3<f32> = mix(F0_0, _S313, vec3<f32>(pow(1.0f - saturate(dot(H_0, V_2)), 5.0f)));
        if(((f_0.gust_0.w) > 0.0099999997764825821f))
        {
            twoSide_0 = ((L_4.y) > 0.40000000596046448f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S110 > -5.5100002288818359f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S110 < 5.4099998474121094f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S113 < 2.8599998950958252f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S111 < 1.7899999618530273f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S111 > -3.1600000858306885f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (shadow_1 > 0.0010000000474974513f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            var q_23 : vec2<f32> = frag_2.wp_0.xz + vec2<f32>((1.5700000524520874f - _S110)) * (L_4.xz / vec2<f32>(L_4.y));
            var crown_0 : vec2<f32> = (q_23 - vec2<f32>(-2.2190001010894775f, 3.5699999332427979f)) * vec2<f32>(0.57599997520446777f, 0.43500000238418579f);
            var dense_0 : f32 = 1.0f - smoothstep(0.37000000476837158f, 1.190000057220459f, dot(crown_0, crown_0));
            var road_0 : f32 = smoothstep(0.18999999761581421f, 1.440000057220459f, _S110) * (1.0f - smoothstep(3.4600000381469727f, 5.4099998474121094f, _S110)) * (1.0f - smoothstep(0.28999999165534973f, 1.7899999618530273f, _S111)) * (1.0f - smoothstep(0.75999999046325684f, 1.0299999713897705f, _S113));
            var edge_5 : f32 = smoothstep(-3.1600000858306885f, -2.5299999713897705f, _S111) * smoothstep(-5.5100002288818359f, -4.9800000190734863f, _S110) * (1.0f - smoothstep(2.2100000381469727f, 2.8599998950958252f, _S113));
            if(((dense_0 + road_0) > 0.0060000000521540642f))
            {
                var wind_0 : f32 = 0.18999999761581421f * sin(f_0.rightTime_0.w * 1.4299999475479126f + dot(q_23, vec2<f32>(0.8399999737739563f, 2.1099998950958252f)));
                var _S316 : f32 = dot(q_23, vec2<f32>(9.9099998474121094f, 12.75f));
                var _S317 : f32 = dot(q_23, vec2<f32>(-7.6399998664855957f, 24.409999847412109f));
                shadow_1 = shadow_1 * (1.0f - edge_5 * smoothstep(0.075999997556209564f, 0.68699997663497925f, dot(sin(vec2<f32>(_S316, _S317) + vec2<f32>(wind_0, - wind_0)), vec2<f32>(0.5f, 0.40900000929832458f)) + 0.17800000309944153f * sin(_S317 * 2.3299999237060547f - _S316 + 2.1700000762939453f * wind_0)) * max(0.28600001335144043f * road_0, 0.41699999570846558f * dense_0) * (1.0f - smoothstep(4.5300002098083496f, 5.9600000381469727f, f_0.anchor_0.y)));
            }
        }
        var _S318 : vec3<f32> = vec3<f32>(nl_1);
        var direct_2 : vec3<f32> = (diff_1 + min(F_0 * vec3<f32>(D_0) * vec3<f32>(vis_0) * vec3<f32>(2.4300000667572021f), vec3<f32>(14.0f))) * key_0 * _S318 * vec3<f32>(shadow_1);
        var _S319 : bool = kind_2 == u32(13);
        if(_S319)
        {
            twoSide_0 = true;
        }
        else
        {
            twoSide_0 = kind_2 == u32(23);
        }
        var paint_1 : bool;
        if(twoSide_0)
        {
            var pigment_0 : vec3<f32> = diff_1 * key_0 * _S318 * vec3<f32>(shadow_1);
            var _S320 : vec3<f32> = max(direct_2 - pigment_0, _S304);
            var inlay_0 : bool = (frag_2.params_4) == u32(2191383);
            if(_S276 == u32(4681741))
            {
                paint_1 = ((frag_2.color_0.y) > 0.70999997854232788f);
            }
            else
            {
                paint_1 = false;
            }
            if(inlay_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = paint_1;
            }
            if(twoSide_0)
            {
                twoSide_0 = ((f_0.world_0.x) < 1.5399999618530273f);
            }
            else
            {
                twoSide_0 = false;
            }
            if(twoSide_0)
            {
                var _S321 : f32 = frag_2.local_0.z;
                var layer_0 : f32 = smoothstep(0.14699999988079071f, 0.16500000655651093f, _S321) * (1.0f - smoothstep(0.17399999499320984f, 0.21400000154972076f, _S321)) * (1.0f - smoothstep(1.0700000524520874f, 1.5399999618530273f, f_0.world_0.x)) * (1.0f - f_0.sunlight_0.w);
                var pigment_1 : vec3<f32> = pigment_0 * vec3<f32>((1.0f - 0.23399999737739563f * layer_0 * smoothstep(0.52999997138977051f, 1.4600000381469727f, dot(pigment_0, vec3<f32>(0.25999999046325684f, 0.62000000476837158f, 0.11999999731779099f)))));
                if(inlay_0)
                {
                    passage_0 = 2.309999942779541f;
                }
                else
                {
                    passage_0 = 0.57999998331069946f;
                }
                var scatter_0 : f32 = 1.5700000524520874f + layer_0 * passage_0;
                if(inlay_0)
                {
                    rough_5 = rough_5 + 0.097000002861022949f * layer_0;
                }
                haze_0 = pigment_1;
                fog_0 = scatter_0;
            }
            else
            {
                haze_0 = pigment_0;
                fog_0 = 1.5700000524520874f;
            }
            haze_0 = haze_0 + _S320 / (vec3<f32>(1.0f) + _S320 * vec3<f32>(fog_0));
        }
        else
        {
            haze_0 = direct_2;
        }
        if(mandarin_0)
        {
            var beam_0 : f32 = nl_1 * shadow_1;
            haze_0 = haze_0 - diff_1 * key_0 * vec3<f32>((beam_0 * beam_0 / (0.41999998688697815f + beam_0))) * vec3<f32>(1.0f, 0.49000000953674316f, 0.17000000178813934f);
        }
        if(orchardSkin_0)
        {
            twoSide_0 = true;
        }
        else
        {
            twoSide_0 = wetCut_0;
        }
        if(twoSide_0)
        {
            var beam_1 : f32 = nl_1 * shadow_1;
            var _S322 : vec3<f32> = diff_1 * key_0;
            var pigment_2 : vec3<f32> = _S322 * vec3<f32>(beam_1);
            var _S323 : vec3<f32> = max(haze_0 - pigment_2, _S304);
            var _S324 : f32 = max(_S323.x, max(_S323.y, _S323.z));
            if(wetCut_0)
            {
                fog_0 = 0.27399998903274536f;
            }
            else
            {
                fog_0 = 0.41100001335144043f;
            }
            var _S325 : vec3<f32> = pigment_2 * vec3<f32>((1.0f - beam_1 * fog_0 * saturate(max(albedo_0.x, albedo_0.y))));
            if(wetCut_0)
            {
                passage_0 = 0.93999999761581421f;
            }
            else
            {
                passage_0 = 1.4600000381469727f;
            }
            var direct_3 : vec3<f32> = _S325 + _S323 / vec3<f32>((1.0f + _S324 * passage_0));
            if(wetCut_0)
            {
                var direct_4 : vec3<f32> = direct_3 + _S322 * vec3<f32>((max(0.0f, saturate(sunN_0 + 0.23800000548362732f) - nl_1) * shadow_1)) * vec3<f32>(0.72000002861022949f, 0.40999999642372131f, 0.15999999642372131f);
                horizon_0 = indirect_4 + vec3<f32>(0.14699999988079071f, 0.086000002920627594f, 0.057000000029802322f) * vec3<f32>((1.0f - nl_1));
                haze_0 = direct_4;
            }
            else
            {
                var direct_5 : vec3<f32> = direct_3 + _S322 * vec3<f32>((saturate(0.22100000083446503f + sunN_0) - saturate(sunN_0))) * vec3<f32>(shadow_1) * vec3<f32>(ao_4) * vec3<f32>(0.5220000147819519f, 0.36800000071525574f, 0.1120000034570694f);
                horizon_0 = indirect_4;
                haze_0 = direct_5;
            }
        }
        else
        {
            horizon_0 = indirect_4;
        }
        var ref_1 : vec3<f32>;
        if(glow_0)
        {
            ref_1 = bayReflection_0(frag_2.wp_0, R_2, rough_5, hall_1);
        }
        else
        {
            if((soda_0 < 1.0f))
            {
                ref_1 = env_0(R_2, frag_2.wp_0, rough_5, outer_1);
            }
            else
            {
                ref_1 = _S304;
            }
        }
        if(_S312)
        {
            ref_1 = mix(ref_1, sodaReturn_0(frag_2.wp_0, R_2, sodaGaps_0(f_0.biteLight_0.zw), rough_5), vec3<f32>(soda_0));
        }
        var _S326 : f32 = 1.0f - rough_5;
        var _S327 : vec3<f32> = vec3<f32>(_S326);
        var _S328 : f32 = 1.0f - nv_2;
        var glossWeight_0 : vec3<f32> = mix(F0_0, max(_S327, F0_0), vec3<f32>(pow(_S328, 5.0f)));
        var _S329 : vec3<f32> = vec3<f32>((1.0f - rough_5 * 0.76999998092651367f));
        var reflection_1 : vec3<f32> = glossWeight_0 * ref_1 * _S329;
        var hdr_3 : vec3<f32> = (diff_1 * horizon_0 + reflection_1) * vec3<f32>(ao_4) + haze_0;
        if((workshop_0 > 0.0f))
        {
            twoSide_0 = ((f_0.world_0.x) < 1.3899999856948853f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S110 < 1.0f);
        }
        else
        {
            twoSide_0 = false;
        }
        var glaze_0 : bool;
        var blue_0 : vec3<f32>;
        if(twoSide_0)
        {
            var room_3 : f32 = workshop_0 * (1.0f - smoothstep(0.039999999105930328f, 1.0f, _S110)) * (1.0f - smoothstep(1.0399999618530273f, 1.3899999856948853f, f_0.world_0.x));
            var day_0 : f32 = room_3 * (1.0f - f_0.sunlight_0.w);
            var delta_4 : f32 = shopDay_1(frag_2.wp_0, f_0.doorway_0);
            var facing_0 : f32 = saturate(0.15999999642372131f + 0.8399999737739563f * sunN_0);
            var fall_0 : f32 = room_3 * (0.40000000596046448f + 0.60000002384185791f * saturate(1.0f + _S110 * 0.25999999046325684f)) * (1.0f - 0.68999999761581421f * bench_0);
            if(kind_2 == u32(0))
            {
                twoSide_0 = (_S308 > 0.86000001430511475f);
            }
            else
            {
                twoSide_0 = false;
            }
            if(twoSide_0)
            {
                paint_1 = ((abs(_S113)) < 0.070000000298023224f);
            }
            else
            {
                paint_1 = false;
            }
            if(paint_1)
            {
                passage_0 = 1.0f;
            }
            else
            {
                passage_0 = 0.0f;
            }
            var _S330 : bool = kind_2 == u32(1);
            if(_S330)
            {
                fog_0 = smoothstep(0.37000000476837158f, 0.88999998569488525f, _S308) * (1.0f - smoothstep(0.37000000476837158f, 0.61000001430511475f, _S113));
            }
            else
            {
                fog_0 = passage_0;
            }
            var keyTint_0 : vec3<f32> = haze_0 * vec3<f32>(0.048000000417232513f, -0.026000000536441803f, -0.10599999874830246f);
            if((fog_0 > 0.0f))
            {
                const _S331 : vec3<f32> = vec3<f32>(0.25999999046325684f, 0.62000000476837158f, 0.11999999731779099f);
                var energy_1 : f32 = dot(haze_0, _S331);
                var _S332 : vec3<f32> = mix(keyTint_0, (haze_0 * vec3<f32>(0.78600001335144043f, 0.76200002431869507f, 0.69300001859664917f) + vec3<f32>(energy_1) * vec3<f32>(0.15099999308586121f, 0.1379999965429306f, 0.12399999797344208f)) * vec3<f32>((1.0f - 0.17800000309944153f * smoothstep(0.41999998688697815f, 1.5199999809265137f, energy_1))) - haze_0, vec3<f32>(fog_0));
                var reach_0 : f32 = smoothstep(-3.4200000762939453f, -0.25f, _S110);
                var hdr_4 : vec3<f32> = hdr_3 + vec3<f32>((ao_4 * day_0 * fog_0 * ((0.47999998927116394f + 0.51999998092651367f * reach_0) * (0.73000001907348633f + 0.27000001072883606f * delta_4) * (1.0f - 0.6600000262260437f * bench_0)) * ((0.012000000104308128f + 0.31000000238418579f * dot(diff_1, _S331)) * (1.0f - 0.85000002384185791f * shadow_1)))) * mix(vec3<f32>(1.0709999799728394f, 0.84299999475479126f, 0.71200001239776611f), vec3<f32>(0.79400002956390381f, 0.98299998044967651f, 1.0859999656677246f), vec3<f32>(reach_0));
                if(paint_1)
                {
                    twoSide_0 = (_S110 < 0.0f);
                }
                else
                {
                    twoSide_0 = false;
                }
                if(twoSide_0)
                {
                    var _S333 : f32 = L_4.y;
                    var pane_0 : f32 = sashLight_0(frag_2.wp_0.xz - L_4.xz * vec2<f32>((_S110 / max(0.28600001335144043f, _S333))), clamp(0.008999999612569809f - 0.0052000000141561031f * _S110 + max(length(dp1_1), length(dp2_1)), 0.013000000268220901f, 0.065999999642372131f));
                    var _S334 : f32 = day_0 * (smoothstep(-5.130000114440918f, -4.679999828338623f, _S110) * (1.0f - smoothstep(-0.12999999523162842f, 0.0f, _S110)) * smoothstep(0.34999999403953552f, 0.85000002384185791f, _S333));
                    blue_0 = (hdr_4 + vec3<f32>(0.41800001263618469f, 0.24899999797344208f, 0.13899999856948853f) * vec3<f32>((_S334 * shadow_1 * ao_4)) * vec3<f32>((_S328 * _S328 * (0.2800000011920929f + 0.70999997854232788f * saturate(1.4900000095367432f - 1.4900000095367432f * rough_5)) + 0.090999998152256012f)) * vec3<f32>((0.2800000011920929f + 0.72000002861022949f * pane_0)) - vec3<f32>(_S334) * haze_0 * vec3<f32>((0.2070000022649765f * (1.0f - pane_0)))) * vec3<f32>((1.0f - _S334 * (1.0f - shadow_1) * 0.17900000512599945f * (1.0f - 0.49300000071525574f * delta_4)));
                }
                else
                {
                    blue_0 = hdr_4;
                }
                var _S335 : vec3<f32> = blue_0;
                blue_0 = _S332;
                hdr_2 = _S335;
            }
            else
            {
                if(kind_2 == u32(15))
                {
                    twoSide_0 = (_S113 < 0.15999999642372131f);
                }
                else
                {
                    twoSide_0 = false;
                }
                if(twoSide_0)
                {
                    blue_0 = hdr_3 + vec3<f32>(0.013000000268220901f, 0.017000000923871994f, 0.020999999716877937f) * vec3<f32>(ao_4) * vec3<f32>(day_0) * vec3<f32>((smoothstep(0.0f, 0.017999999225139618f, _S113) * (1.0f - smoothstep(0.075999997556209564f, 0.15999999642372131f, _S113)))) * vec3<f32>(((0.18999999761581421f + 0.81000000238418579f * hemi_0) * (1.0f - 0.79000002145767212f * shadow_1) * (1.0f - 0.68000000715255737f * bench_0)));
                }
                else
                {
                    blue_0 = hdr_3;
                }
                var _S336 : vec3<f32> = blue_0;
                blue_0 = keyTint_0;
                hdr_2 = _S336;
            }
            var _S337 : vec3<f32> = vec3<f32>(ao_4) * diff_1;
            var _S338 : vec3<f32> = vec3<f32>(day_0);
            var _S339 : vec3<f32> = vec3<f32>(delta_4);
            var hdr_5 : vec3<f32> = hdr_2 + _S338 * (_S337 * horizon_0 * vec3<f32>(-0.2460000067949295f, -0.11599999666213989f, 0.097000002861022949f) * vec3<f32>((1.0f - delta_4 * facing_0)) + blue_0) + _S337 * (vec3<f32>(0.14200000464916229f, 0.18299999833106995f, 0.25299999117851257f) * _S339 * vec3<f32>((0.23999999463558197f + 0.75999999046325684f * hemi_0)) + vec3<f32>(0.30399999022483826f, 0.17800000309944153f, 0.071000002324581146f) * _S339 * vec3<f32>(facing_0) * vec3<f32>((0.2800000011920929f + 0.72000002861022949f * shadow_1)) + vec3<f32>(0.19200000166893005f, 0.093000002205371857f, 0.039000000804662704f) * vec3<f32>(saturate(0.86000001430511475f - _S309)) * vec3<f32>((0.2199999988079071f + 0.77999997138977051f * delta_4)) + vec3<f32>(0.013000000268220901f, 0.061000000685453415f, 0.057999998331069946f) * vec3<f32>((1.0f - delta_4)) * vec3<f32>((1.0f - hemi_0 * 0.43000000715255737f))) * vec3<f32>(fall_0);
            if(_S330)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(2);
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(5);
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = _S319;
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(14);
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(22);
            }
            if(twoSide_0)
            {
                hdr_2 = hdr_5 + vec3<f32>((day_0 * ao_4)) * (diff_1 + vec3<f32>(0.15099999308586121f) * F0_0) * (vec3<f32>(0.164000004529953f, 0.071000002324581146f, 0.028999999165534973f) * vec3<f32>((saturate(0.69999998807907104f - 0.86000001430511475f * _S309) * (1.0f - smoothstep(0.071000002324581146f, 0.84700000286102295f, _S113)))) + vec3<f32>(0.065999999642372131f, 0.13099999725818634f, 0.19599999487400055f) * vec3<f32>((saturate(0.27000001072883606f + 0.73000001907348633f * _S310) * (1.0f - shadow_1 * nl_1)))) * vec3<f32>((delta_4 * (0.38999998569488525f + 0.61000001430511475f * delta_4))) * vec3<f32>((1.0f - 0.56999999284744263f * bench_0));
            }
            else
            {
                hdr_2 = hdr_5;
            }
            var _S340 : bool = kind_2 == u32(14);
            if(_S340)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(22);
            }
            if(twoSide_0)
            {
                var _S341 : vec3<f32> = vec3<f32>(saturate(0.95999997854232788f - nv_2));
                hdr_2 = hdr_2 + vec3<f32>(ao_4) * albedo_0 * (vec3<f32>(0.11400000005960464f, 0.14900000393390656f, 0.19799999892711639f) * vec3<f32>(saturate(0.28999999165534973f + 0.63999998569488525f * _S310 + 0.82999998331069946f * _S309)) + vec3<f32>(0.17900000512599945f, 0.10300000011920929f, 0.057999998331069946f) * _S341 * _S341) * vec3<f32>(((1.0f - smoothstep(0.10999999940395355f, 0.2800000011920929f, _S113)) * (0.47999998927116394f + 0.51999998092651367f * bench_0))) * _S338;
            }
            if(_S319)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = _S340;
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(16);
            }
            if(twoSide_0)
            {
                glaze_0 = true;
            }
            else
            {
                glaze_0 = kind_2 == u32(23);
            }
            if(kind_2 == u32(5))
            {
                twoSide_0 = (metal_1 > 0.37999999523162842f);
            }
            else
            {
                twoSide_0 = false;
            }
            var brushed_0 : bool;
            if(twoSide_0)
            {
                brushed_0 = (_S112 < 2.7300000190734863f);
            }
            else
            {
                brushed_0 = false;
            }
            if(paint_1)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = glaze_0;
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = brushed_0;
            }
            if(twoSide_0)
            {
                twoSide_0 = (_S110 < 0.20000000298023224f);
            }
            else
            {
                twoSide_0 = false;
            }
            if(twoSide_0)
            {
                if(paint_1)
                {
                    twoSide_0 = true;
                }
                else
                {
                    twoSide_0 = brushed_0;
                }
                var ray_0 : vec3<f32>;
                if(twoSide_0)
                {
                    var _S342 : vec3<f32> = reflect(_S307, ng_1);
                    if(paint_1)
                    {
                        passage_0 = 0.17000000178813934f;
                    }
                    else
                    {
                        passage_0 = 0.31999999284744263f;
                    }
                    ray_0 = mix(_S342, R_2, vec3<f32>(passage_0));
                }
                else
                {
                    ray_0 = R_2;
                }
                var _S343 : f32 = ray_0.y;
                var raySlope_0 : vec2<f32> = ray_0.xz / vec2<f32>(max(0.090000003576278687f, _S343));
                var _S344 : f32 = max(0.0f, - _S110);
                var forward_0 : f32 = smoothstep(0.059999998658895493f, 0.36000001430511475f, _S343);
                var _S345 : vec2<f32> = frag_2.wp_0.xz;
                var pane_1 : f32 = shopDay_0(_S345 + vec2<f32>(_S344) * raySlope_0, raySlope_0, 0.043000001460313797f + rough_5 * (0.20999999344348907f + 0.15299999713897705f * _S344), f_0.doorway_0) * forward_0;
                var roomRef_0 : vec3<f32> = mix(vec3<f32>(0.50999999046325684f, 0.28299999237060547f, 0.13699999451637268f), vec3<f32>(0.19200000166893005f, 0.21799999475479126f, 0.26899999380111694f), vec3<f32>(smoothstep(-0.41999998688697815f, 0.47999998927116394f, ray_0.z)));
                var daylight_1 : vec3<f32>;
                if(paint_1)
                {
                    daylight_1 = vec3<f32>(1.1369999647140503f, 1.1139999628067017f, 1.0529999732971191f);
                }
                else
                {
                    daylight_1 = vec3<f32>(1.2799999713897705f, 1.0690000057220459f, 0.82200002670288086f);
                }
                var _S346 : vec3<f32> = vec3<f32>(pane_1);
                var roomRef_1 : vec3<f32> = roomRef_0 + daylight_1 * _S346 * vec3<f32>((1.0f - 0.72000002861022949f * bench_0));
                if(((f_0.opening_0.w) > 0.0f))
                {
                    twoSide_0 = (_S110 < (f_0.opening_0.y));
                }
                else
                {
                    twoSide_0 = false;
                }
                var roomRef_2 : vec3<f32>;
                if(twoSide_0)
                {
                    var gap_8 : f32 = f_0.opening_0.y - _S110;
                    var offset_6 : vec2<f32> = _S345 + vec2<f32>(gap_8) * raySlope_0 - f_0.opening_0.xz;
                    var spread_1 : f32 = 0.1080000028014183f + 0.15999999642372131f * rough_5;
                    roomRef_2 = roomRef_1 + vec3<f32>(1.2100000381469727f, 0.74299997091293335f, 0.31600001454353333f) * vec3<f32>((forward_0 * smoothstep(0.0f, 0.072999998927116394f, gap_8) * bench_0 * saturate(3.7000000476837158f * f_0.opening_0.w))) / vec3<f32>((1.0f + dot(offset_6, offset_6) / (spread_1 * spread_1)));
                }
                else
                {
                    roomRef_2 = roomRef_1;
                }
                var weight_0 : f32 = ao_4 * day_0 * (1.0f - smoothstep(-0.27000001072883606f, 0.20000000298023224f, _S110));
                if(brushed_0)
                {
                    var roomRef_3 : vec3<f32> = roomRef_2 + vec3<f32>(0.085000000894069672f, 0.15700000524520874f, 0.25600001215934753f) * vec3<f32>(saturate(0.41999998688697815f + 0.67000001668930054f * ng_1.y + 0.52999997138977051f * _S308));
                    radius_4 = weight_0 * (1.0f - smoothstep(2.559999942779541f, 2.7300000190734863f, _S112));
                    roomRef_2 = roomRef_3;
                }
                else
                {
                    radius_4 = weight_0;
                }
                var hdr_6 : vec3<f32> = hdr_2 + vec3<f32>(radius_4) * (glossWeight_0 * roomRef_2 * _S329 - reflection_1);
                if(paint_1)
                {
                    var graze_0 : f32 = 1.0f - saturate(dot(ng_1, V_2));
                    hdr_2 = hdr_6 + vec3<f32>(radius_4) * vec3<f32>(0.20100000500679016f, 0.1809999942779541f, 0.15299999713897705f) * _S346 * vec3<f32>((graze_0 * graze_0 * (1.0f - 0.75999999046325684f * rough_5) * (0.34999999403953552f + 0.64999997615814209f * shadow_1))) * vec3<f32>((1.0f - 0.77999997138977051f * bench_0));
                }
                else
                {
                    hdr_2 = hdr_6 + vec3<f32>(radius_4) * vec3<f32>(0.93800002336502075f, 0.77300000190734863f, 0.53600001335144043f) * _S346 * vec3<f32>((_S326 * _S326)) * vec3<f32>((0.071000002324581146f + 0.38999998569488525f * metal_1 + 0.11999999731779099f * delta_4));
                }
            }
            if(glaze_0)
            {
                var _S347 : f32 = max(0.0f, dot(hdr_2, vec3<f32>(0.25999999046325684f, 0.62000000476837158f, 0.11999999731779099f)) - 0.56000000238418579f);
                if(_S340)
                {
                    radius_4 = 0.34000000357627869f + 0.21600000560283661f * smoothstep(0.00139999995008111f, 0.012000000104308128f, _S107) * (1.0f - smoothstep(2.559999942779541f, 2.7300000190734863f, _S112));
                }
                else
                {
                    radius_4 = 0.34000000357627869f;
                }
                hdr_2 = hdr_2 / vec3<f32>((1.0f + radius_4 * day_0 * _S347));
            }
        }
        else
        {
            hdr_2 = hdr_3;
        }
        if(((f_0.studio_0.w) >= 0.0f))
        {
            twoSide_0 = ((f_0.world_0.y) > 0.5f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S111 < -2.7425000667572021f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S111 > -5.820000171661377f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S110 > -5.440000057220459f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S110 < -0.27000001072883606f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S113 >= -0.0080000003799796104f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S113 < 3.059999942779541f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            if((kind_2 < u32(16)))
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(22);
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(23);
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = _S239;
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(29);
            }
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            var daylight_2 : f32 = f_0.studioDaylight_0;
            var hdr_7 : vec3<f32> = lensLight_0(hdr_2, frag_2.wp_0, ng_1, V_2, L_4, shadow_1, f_0.studio_0.w, f_0.studioDaylight_0, ao_4, diff_1, horizon_0, reflection_1, haze_0);
            var sky_0 : vec3<f32> = f_0.studio_0.xyz;
            var skyN_0 : f32 = dot(ng_1, sky_0);
            if((skyN_0 > 0.032000001519918442f))
            {
                var slope_8 : f32 = 1.0f - saturate(skyN_0);
                var uv_4 : vec3<f32> = shadowUv_0(mat4x4<f32>(f_0.studioLight_0.data_0[i32(0)][i32(0)], f_0.studioLight_0.data_0[i32(0)][i32(1)], f_0.studioLight_0.data_0[i32(0)][i32(2)], f_0.studioLight_0.data_0[i32(0)][i32(3)], f_0.studioLight_0.data_0[i32(1)][i32(0)], f_0.studioLight_0.data_0[i32(1)][i32(1)], f_0.studioLight_0.data_0[i32(1)][i32(2)], f_0.studioLight_0.data_0[i32(1)][i32(3)], f_0.studioLight_0.data_0[i32(2)][i32(0)], f_0.studioLight_0.data_0[i32(2)][i32(1)], f_0.studioLight_0.data_0[i32(2)][i32(2)], f_0.studioLight_0.data_0[i32(2)][i32(3)], f_0.studioLight_0.data_0[i32(3)][i32(0)], f_0.studioLight_0.data_0[i32(3)][i32(1)], f_0.studioLight_0.data_0[i32(3)][i32(2)], f_0.studioLight_0.data_0[i32(3)][i32(3)]), frag_2.wp_0 + ng_1 * vec3<f32>((0.0020000000949949026f + 0.0027000000700354576f * slope_8)));
                hdr_2 = hdr_7 + (diff_1 * mix(vec3<f32>(1.0199999809265137f, 0.7929999828338623f, 0.46799999475479126f), vec3<f32>(1.4700000286102295f, 1.1959999799728394f, 0.81300002336502075f), vec3<f32>(smoothstep(-2.9300000667572021f, -2.2899999618530273f, _S110))) * vec3<f32>(saturate(dot(N_1, sky_0))) + (F0_0 + vec3<f32>(0.037999998778104782f)) * vec3<f32>(pow(saturate(dot(reflect(- sky_0, N_1), V_2)), mix(79.0f, 11.0f, rough_5))) * _S327 * vec3<f32>(0.76999998092651367f)) * vec3<f32>((smoothstep(0.0f, 0.25f, min(min(_S111 + 5.820000171661377f, -2.7425000667572021f - _S111), min(_S110 + 5.440000057220459f, -0.27000001072883606f - _S110))) * daylight_2)) * vec3<f32>((0.57999998331069946f * lightAccess_1(skyMap_1, uv_4, 0.00034100000630132854f + 0.00023000000510364771f * slope_8, 1.0399999618530273f) + 0.41999998688697815f * lightAccess_1(skyMap_1, uv_4, 0.00052900001173838973f + 0.00046000001020729542f * slope_8, 2.369999885559082f))) * vec3<f32>(ao_4);
            }
            else
            {
                hdr_2 = hdr_7;
            }
        }
        if(((f_0.opening_0.y) < -3.0f))
        {
            twoSide_0 = (_S110 <= (f_0.opening_0.y + 0.017999999225139618f));
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S110 > (f_0.opening_0.y - 0.98900002241134644f));
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S113 < 0.66399997472763062f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = ((abs(_S111 + 0.037000000476837158f)) < 0.58399999141693115f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = !_S279;
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            var gap_9 : f32 = f_0.opening_0.y - _S110;
            var _S348 : f32 = abs(_S111 + 0.037000000476837158f);
            var day_1 : f32 = (1.0f - f_0.sunlight_0.w) * (smoothstep(-0.017999999225139618f, 0.059999998658895493f, gap_9) * (1.0f - smoothstep(0.79000002145767212f, 0.98900002241134644f, gap_9)) * ((1.0f - smoothstep(0.46700000762939453f, 0.57400000095367432f, _S348)) * (1.0f - smoothstep(0.56599998474121094f, 0.66399997472763062f, _S113))));
            var aperture_1 : vec2<f32> = frag_2.wp_0.xz + vec2<f32>(0.52399998903274536f, 0.64600002765655518f) * vec2<f32>(gap_9) - vec2<f32>(0.071000002324581146f, 0.26100000739097595f);
            var elliptical_0 : vec2<f32> = aperture_1 * vec2<f32>(4.2699999809265137f, 5.5199999809265137f);
            var u_6 : f32 = aperture_1.x + 0.48100000619888306f * aperture_1.y;
            var spread_2 : f32 = 0.008999999612569809f + 0.037000000476837158f * gap_9;
            var stripe_0 : f32 = (1.0f - smoothstep(0.47999998927116394f, 1.2000000476837158f, dot(elliptical_0, elliptical_0))) * (0.046999998390674591f + 0.91900002956390381f * (1.0f - smoothstep(0.041000001132488251f, 0.057000000029802322f + spread_2, abs(u_6 - 0.020999999716877937f))) + 0.71200001239776611f * (1.0f - smoothstep(0.0040000001899898052f, 0.008999999612569809f + spread_2, abs(u_6 + 0.10199999809265137f))));
            var dim_0 : f32 = 1.0f - smoothstep(0.10000000149011612f, 0.67000001668930054f, f_0.opening_0.w);
            var shaftDir_0 : vec3<f32> = normalize(vec3<f32>(0.52399998903274536f, 1.0f, 0.64600002765655518f));
            var light_0 : f32 = saturate(dot(N_1, shaftDir_0) * 1.2699999809265137f + 0.039999999105930328f);
            var sheen_0 : f32 = pow(saturate(dot(R_2, shaftDir_0)), 9.0f) * (1.0f - 0.64999997615814209f * rough_5);
            var pool_1 : f32 = 1.0f - smoothstep(0.064000003039836884f, 0.33899998664855957f, abs(_S111 + 0.061999998986721039f));
            var hdr_8 : vec3<f32> = hdr_2 * vec3<f32>((1.0f - day_1 * ((0.20100000500679016f + 0.32400000095367432f * smoothstep(0.10499999672174454f, 0.48100000619888306f, _S348) + 0.15700000524520874f * smoothstep(0.25600001215934753f, 0.55800002813339233f, _S113)) * dim_0)));
            if((_S113 < 0.010999999940395355f))
            {
                twoSide_0 = (_S308 > 0.8399999737739563f);
            }
            else
            {
                twoSide_0 = false;
            }
            if(twoSide_0)
            {
                twoSide_0 = ((f_0.anchor_0.w) > 0.10000000149011612f);
            }
            else
            {
                twoSide_0 = false;
            }
            if(twoSide_0)
            {
                var size_1 : f32 = f_0.anchor_0.w;
                var air_0 : f32 = max(0.0f, f_0.anchor_0.z - 0.34099999070167542f * size_1 - _S113) / size_1;
                var along_1 : vec2<f32> = f_0.projection_0.xy;
                var _S349 : vec2<f32> = vec2<f32>(along_1.y, - along_1.x);
                var _S350 : vec2<f32> = (frag_2.wp_0.xy - f_0.anchor_0.xy) / vec2<f32>(size_1);
                const _S351 : vec2<f32> = vec2<f32>(0.18999999761581421f, 0.45699998736381531f);
                var spread_3 : f32 = 0.034000001847743988f + 0.078000001609325409f * air_0;
                var _S352 : f32 = 0.2199999988079071f + 0.098999999463558197f * f_0.puppet_0.y;
                fog_0 = 2.0f;
                i_1 = i32(0);
                loop
                {
                    if((i_1 < i32(3)))
                    {
                    }
                    else
                    {
                        break;
                    }
                    var test_0 : vec2<f32> = _S350 + vec2<f32>(0.81099998950958252f, 1.5479999780654907f) * vec2<f32>((air_0 + 0.028999999165534973f + _S352 * (0.5f * f32(i_1))));
                    var d_5 : vec2<f32> = abs(vec2<f32>(dot(test_0, _S349), dot(test_0, along_1))) - _S351;
                    var _S353 : f32 = d_5.x;
                    var _S354 : f32 = d_5.y;
                    var _S355 : f32 = min(fog_0, max(_S353, _S354) + 0.20999999344348907f * max(-0.054999999701976776f, min(_S353, _S354)));
                    var _S356 : i32 = i_1 + i32(1);
                    fog_0 = _S355;
                    i_1 = _S356;
                }
                fog_0 = (1.0f - smoothstep(- spread_3, spread_3, fog_0)) * (1.0f - smoothstep(0.62000000476837158f, 1.1799999475479126f, air_0));
            }
            else
            {
                fog_0 = 0.0f;
            }
            var hdr_9 : vec3<f32> = hdr_8 * vec3<f32>((1.0f - 0.43999999761581421f * day_1 * fog_0 * dim_0));
            var _S357 : f32 = day_1 * ao_4;
            var _S358 : vec3<f32> = vec3<f32>(_S357);
            var shaft_0 : vec3<f32> = _S358 * vec3<f32>(1.6299999952316284f, 1.0729999542236328f, 0.60199999809265137f) * (diff_1 * vec3<f32>(light_0) * vec3<f32>(2.5699999332427979f) + vec3<f32>(((0.028000000864267349f + 0.46000000834465027f * metal_1) * light_0)) + F0_0 * vec3<f32>(sheen_0) * vec3<f32>(3.440000057220459f)) * vec3<f32>((stripe_0 * (0.21699999272823334f + 0.78299999237060547f * dim_0) + 0.086999997496604919f * pool_1 * dim_0)) * vec3<f32>((1.0f - 0.97699999809265137f * fog_0));
            if(_S319)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(14);
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(22);
            }
            if(twoSide_0)
            {
                var _S359 : f32 = max(0.0f, dot(shaft_0, vec3<f32>(0.25999999046325684f, 0.62000000476837158f, 0.11999999731779099f)) - 0.38999998569488525f);
                blue_0 = shaft_0 * vec3<f32>((1.0f / (1.0f + 0.33000001311302185f * _S359 * _S359 / (0.53700000047683716f + _S359))));
            }
            else
            {
                blue_0 = shaft_0;
            }
            var hdr_10 : vec3<f32> = hdr_9 + blue_0 + vec3<f32>((_S357 * (1.0f - 0.81699997186660767f * stripe_0) * (1.0f - 0.61000001430511475f * fog_0))) * (vec3<f32>(0.041999999433755875f) + vec3<f32>(0.7929999828338623f) * diff_1 + vec3<f32>(0.18999999761581421f) * F0_0) * (vec3<f32>(0.067000001668930054f, 0.12099999934434891f, 0.18400000035762787f) * vec3<f32>(saturate(0.23999999463558197f + 0.75999999046325684f * _S310 + 0.2800000011920929f * _S309)) + vec3<f32>(0.17599999904632568f, 0.093999996781349182f, 0.037000000476837158f) * vec3<f32>(saturate(0.49000000953674316f - 0.5899999737739563f * _S309)) * vec3<f32>(pool_1)) * vec3<f32>((0.52999997138977051f + 0.4699999988079071f * smoothstep(0.16899999976158142f, 0.93999999761581421f, f_0.opening_0.w)));
            if((frag_2.params_4) == u32(8878604))
            {
                var band_0 : f32 = saturate(2.559999942779541f * (abs(R_2.y) - 0.57899999618530273f));
                hdr_2 = hdr_10 + _S358 * F0_0 * vec3<f32>(1.0f, 0.73100000619888306f, 0.45600000023841858f) * vec3<f32>((0.11900000274181366f + 0.61299997568130493f * mix(0.28400000929832458f, band_0 * band_0, 1.0f - smoothstep(3.00000010611256585e-06f, 3.1999999919207767e-05f, max(dot(dp1_1, dp1_1), dot(dp2_1, dp2_1))))));
            }
            else
            {
                hdr_2 = hdr_10;
            }
        }
        if(((f_0.heaters_0[i32(0)].w + f_0.heaters_0[i32(2)].w) > 0.016000000759959221f))
        {
            twoSide_0 = (_S110 < -2.5299999713897705f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S110 > -4.380000114440918f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S113 < 0.79799997806549072f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = ((abs(_S111 + 0.037000000476837158f)) < 0.88899999856948853f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = kind_2 != u32(16);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = kind_2 != u32(18);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            i_1 = i32(0);
            fog_0 = 0.0f;
            radius_4 = 0.0f;
            loop
            {
                if((i_1 < i32(4)))
                {
                }
                else
                {
                    break;
                }
                var bulb_0 : vec4<f32> = f_0.heaters_0[i_1];
                var to_0 : vec3<f32> = f_0.heaters_0[i_1].xyz - frag_2.wp_0;
                var squared_0 : f32 = dot(to_0, to_0);
                if((squared_0 > 0.20250000059604645f))
                {
                    twoSide_0 = true;
                }
                else
                {
                    twoSide_0 = ((bulb_0.w) < 0.0080000003799796104f);
                }
                if(twoSide_0)
                {
                    i_1 = i_1 + i32(1);
                    continue;
                }
                var dir_0 : vec3<f32> = to_0 * vec3<f32>(inverseSqrt(squared_0 + 4.1999999666586518e-05f));
                var edge_6 : f32 = saturate(1.0f - 4.940000057220459f * squared_0);
                var _S360 : f32 = bulb_0.w;
                var power_0 : f32 = 0.011900000274181366f * (_S360 * _S360) * edge_6 * edge_6 / (squared_0 + 0.0048000002279877663f);
                var bounce_0 : f32 = fog_0 + saturate(dot(N_1, dir_0) + 0.10999999940395355f) * power_0;
                var axis_1 : vec3<f32> = to_0 - R_2 * vec3<f32>(dot(to_0, R_2));
                axis_1[i32(2)] = axis_1[i32(2)] * 0.62999999523162842f;
                var lobe_0 : f32 = saturate(1.0f - dot(axis_1, axis_1) / (0.0027000000700354576f + rough_5 * rough_5 * squared_0));
                var shine_0 : f32 = radius_4 + saturate(dot(R_2, dir_0)) * lobe_0 * lobe_0 * power_0;
                fog_0 = bounce_0;
                radius_4 = shine_0;
                i_1 = i_1 + i32(1);
            }
            hdr_2 = hdr_2 + vec3<f32>(ao_4) * vec3<f32>(1.5099999904632568f, 0.44800001382827759f, 0.092000000178813934f) * ((diff_1 + vec3<f32>(0.027000000700354576f) + vec3<f32>(0.083999998867511749f) * F0_0) * vec3<f32>(fog_0) + vec3<f32>((radius_4 * (0.31000000238418579f + 1.8400000333786011f * _S326))) * F0_0);
        }
        if(_S279)
        {
            var aperture_2 : vec2<f32> = frag_2.wp_0.xz - f_0.opening_0.xz;
            var core_2 : f32 = exp(- dot(aperture_2, aperture_2) * 36.569999694824219f);
            var _S361 : vec2<f32> = vec2<f32>(0.5f);
            var gap_10 : vec2<f32> = _S361 - abs(fract(t_2) - _S361);
            var pinholes_0 : f32 = mix(1.0f - smoothstep(0.0010000000474974513f, 0.059000000357627869f, dot(gap_10, gap_10)), 0.094250001013278961f, smoothstep(0.043999999761581421f, 0.24300000071525574f, _S107));
            const glow_1 : vec3<f32> = vec3<f32>(1.1599999666213989f, 0.58300000429153442f, 0.17900000512599945f);
            var local_2 : vec2<f32> = frag_2.local_0.xz - vec2<f32>(0.0f, 0.21899999678134918f);
            var backlight_0 : f32 = 0.039000000804662704f + exp(- dot(local_2, local_2) * 7.7899999618530273f) * (0.085000000894069672f + 0.19799999892711639f * pinholes_0) + core_2 * (0.22100000083446503f + pinholes_0 * 0.72299998998641968f);
            if(((f_0.opening_0.w) > 0.0f))
            {
                var face_1 : vec2<f32> = local_2 * vec2<f32>(0.67900002002716064f, 1.0f);
                var _S362 : f32 = local_2.x;
                var angle_2 : f32 = _S362 + 0.48100000619888306f * (local_2.y - 0.041999999433755875f) - 0.1080000028014183f;
                var shaft_1 : f32 = (1.0f - smoothstep(0.027000000700354576f, 0.048000000417232513f, dot(face_1, face_1))) * (0.17000000178813934f + 0.81000000238418579f * (1.0f - smoothstep(0.037000000476837158f, 0.083999998867511749f, abs(angle_2 - 0.020999999716877937f))) + 0.51899999380111694f * (1.0f - smoothstep(0.0040000001899898052f, 0.032000001519918442f, abs(angle_2 + 0.10199999809265137f))));
                var sun_1 : f32 = smoothstep(0.0f, 0.11400000005960464f, f_0.opening_0.w);
                var hdr_11 : vec3<f32> = hdr_2 * vec3<f32>(mix(1.0f, 0.13199999928474426f + 0.32199999690055847f * shaft_1 + 0.15899999439716339f * saturate(1.0f - 3.0999999046325684f * abs(_S362 - 0.057000000029802322f)), sun_1));
                fog_0 = mix(backlight_0, 0.012000000104308128f + (0.62000000476837158f * shaft_1 + 0.28099998831748962f * core_2) * (0.45100000500679016f + mix(0.063000001013278961f, pinholes_0, 1.0f - smoothstep(0.14100000262260437f, 0.57099997997283936f, max(length(d1_1), length(d2_1)))) * 1.5399999618530273f), sun_1);
                hdr_2 = hdr_11;
            }
            else
            {
                fog_0 = backlight_0;
            }
            hdr_2 = hdr_2 + glow_1 * vec3<f32>(fog_0) * vec3<f32>((1.0f - 0.5820000171661377f * f_0.sunlight_0.w));
        }
        if(((f_0.opening_0.w) > 0.0f))
        {
            twoSide_0 = (_S110 < (f_0.opening_0.y));
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S110 > (f_0.opening_0.y - 0.87999999523162842f));
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            var d_6 : f32 = f_0.opening_0.y - _S110;
            var _S363 : vec2<f32> = frag_2.wp_0.xz - (f_0.opening_0.xz - L_4.xz * vec2<f32>((d_6 / max(0.20000000298023224f, L_4.y))));
            var edge_7 : vec2<f32> = _S363 / (vec2<f32>(0.098999999463558197f, 0.10899999737739563f) + vec2<f32>(0.1379999965429306f, 0.22100000083446503f) * vec2<f32>(d_6));
            var _S364 : vec3<f32> = vec3<f32>(saturate(0.25f + 0.75f * sunN_0));
            var lift_1 : f32 = smoothstep(0.19699999690055847f, 0.94099998474121094f, f_0.opening_0.w);
            var q_24 : vec2<f32> = _S363 / (vec2<f32>(0.030999999493360519f, 0.018999999389052391f) + vec2<f32>(0.081000000238418579f, 0.11400000005960464f) * vec2<f32>(lift_1) + vec2<f32>((0.10300000011920929f * d_6)));
            var core_3 : f32 = saturate(1.0f - dot(q_24, q_24));
            hdr_2 = hdr_2 + vec3<f32>(ao_4) * (vec3<f32>(0.70999997854232788f) * diff_1 + vec3<f32>(0.079000003635883331f)) * vec3<f32>(1.440000057220459f, 0.9309999942779541f, 0.38600000739097595f) * vec3<f32>((exp(- dot(edge_7, edge_7) * 1.2400000095367432f) * (1.0f - smoothstep(0.4699999988079071f, 0.86000001430511475f, d_6)))) * _S364 * vec3<f32>(min(f_0.opening_0.w * 1.8600000143051147f, 0.18999999761581421f + 0.75999999046325684f * f_0.opening_0.w)) * vec3<f32>((1.0f - f_0.sunlight_0.w)) + vec3<f32>(1.1139999628067017f, 0.82899999618530273f, 0.47200000286102295f) * (vec3<f32>(0.4830000102519989f) * diff_1 + vec3<f32>(0.11699999868869781f) + vec3<f32>(0.15600000321865082f) * F0_0) * vec3<f32>(ao_4) * _S364 * vec3<f32>((core_3 * core_3 * lift_1 * (1.0f - smoothstep(0.31700000166893005f, 0.68699997663497925f, d_6)))) * vec3<f32>((1.0f - f_0.sunlight_0.w));
        }
        var _S365 : bool = kind_2 == u32(16);
        if(_S365)
        {
            if((frag_2.params_4) == u32(4282208528))
            {
                hdr_2 = receiverTube_0(frag_2, R_2, nv_2, ao_4, max(length(dp1_1), length(dp2_1)) * 19.230768203735352f, hdr_2);
            }
            else
            {
                if(sodaGlass_0(frag_2.params_4))
                {
                    hdr_2 = pressedGlass_0(frag_2, N_1, V_2, nv_2, ref_1, haze_0, horizon_0, albedo_0, ao_4, sodaGaps_0(f_0.biteLight_0.zw), soda_0, sqrt(max(dot(dp1_1, dp1_1), dot(dp2_1, dp2_1))), abs(dp1_1.z) + abs(dp2_1.z));
                }
                else
                {
                    if((frag_2.params_4) == u32(40464))
                    {
                        var edge_8 : f32 = 1.0f - smoothstep(0.82400000095367432f, 0.9440000057220459f, ao_3);
                        if(_S312)
                        {
                            twoSide_0 = ((abs(frag_2.local_0.y + 5.3689999580383301f)) < 0.052000001072883606f);
                        }
                        else
                        {
                            twoSide_0 = false;
                        }
                        if(twoSide_0)
                        {
                            twoSide_0 = (_S113 > 1.0199999809265137f);
                        }
                        else
                        {
                            twoSide_0 = false;
                        }
                        if(twoSide_0)
                        {
                            twoSide_0 = (_S113 < 1.7899999618530273f);
                        }
                        else
                        {
                            twoSide_0 = false;
                        }
                        if(twoSide_0)
                        {
                            hdr_2 = hdr_2 * vec3<f32>((0.92299997806549072f - 0.11400000005960464f * edge_8)) + vec3<f32>(ao_4) * (vec3<f32>((0.15199999511241913f * (nv_2 * (1.0f - edge_8)))) * c_0 * horizon_0 + vec3<f32>((0.046999998390674591f + 0.164000004529953f * _S328 * _S328)) * ref_1);
                        }
                        else
                        {
                            hdr_2 = hdr_2 * vec3<f32>((0.83399999141693115f - 0.12700000405311584f * edge_8)) + vec3<f32>((ao_4 * ((0.20999999344348907f + 0.79000002145767212f * edge_8) * (0.2800000011920929f + 0.72000002861022949f * _S328 * _S328)) * (0.56000000238418579f + 0.43999999761581421f * shadow_1))) * vec3<f32>(0.18199999630451202f, 0.44600000977516174f, 0.41499999165534973f);
                        }
                    }
                    else
                    {
                        var _S366 : vec2<f32> = frag_2.local_0.zx + vec2<f32>(frag_2.local_0.y) * vec2<f32>(0.335999995470047f, 0.92500001192092896f);
                        var sash_0 : bool = sashPane_0(frag_2.params_4);
                        if(sash_0)
                        {
                            offset_5 = t_2 * vec2<f32>(0.77100002765655518f, 1.190000057220459f);
                        }
                        else
                        {
                            offset_5 = _S366;
                        }
                        var _S367 : vec3<f32> = vec3<f32>(offset_5 * vec2<f32>(0.63999998569488525f), 5.0f);
                        var glassDust_0 : f32 = mix(0.27099999785423279f, (textureSample((low_1), (tri_0), ((_S367)).xy, i32(((_S367)).z))).x, 0.37400001287460327f);
                        var hit_0 : vec2<f32>;
                        var _S368 : f32 = ng_1.x;
                        if(((abs(_S368)) > 0.69999998807907104f))
                        {
                            grad_1 = frag_2.wp_0.yz + R_2.yz * vec2<f32>(6.6999998092651367f) / vec2<f32>(max(0.34000000357627869f, abs(R_2.x)));
                        }
                        else
                        {
                            grad_1 = frag_2.wp_0.xz + R_2.xz * vec2<f32>(3.4000000953674316f) / vec2<f32>(max(0.34000000357627869f, abs(R_2.y)));
                        }
                        hit_0 = grad_1 + vec2<f32>(0.035999998450279236f) * vec2<f32>(sin(_S113 * 6.6999998092651367f + _S111 * 3.2000000476837158f), sin(_S110 * 6.5999999046325684f + _S113 * 2.9700000286102295f));
                        if(sash_0)
                        {
                            hit_0[i32(1)] = hit_0[i32(1)] + (floorHeight_0 - _S113);
                        }
                        var _S369 : f32 = R_2.z;
                        var canopy_0 : f32 = 4.5999999046325684f + sin(hit_0.x * 0.68000000715255737f) * 1.7000000476837158f + 0.43000000715255737f * cos(hit_0.x * 2.3599998950958252f);
                        var panes_1 : vec2<f32> = abs(fract(hit_0 * vec2<f32>(0.59200000762939453f, 0.35699999332427979f)) - vec2<f32>(0.5f));
                        var fresnel_0 : f32 = pow(saturate(_S328), 3.0f);
                        var _S370 : vec3<f32> = vec3<f32>(smoothstep(-0.18999999761581421f, 0.2800000011920929f, hit_0.y - canopy_0));
                        var hdr_12 : vec3<f32> = (hdr_2 * vec3<f32>(0.64999997615814209f) + mix(mix(vec3<f32>(0.13500000536441803f, 0.14100000262260437f, 0.12399999797344208f), vec3<f32>(0.02199999988079071f, 0.052000001072883606f, 0.065999999642372131f), vec3<f32>(((1.0f - smoothstep(0.34000000357627869f, 0.41100001335144043f, panes_1.x)) * (1.0f - smoothstep(0.25999999046325684f, 0.3449999988079071f, panes_1.y))))), mix(vec3<f32>(0.164000004529953f, 0.22900000214576721f, 0.26399999856948853f), vec3<f32>(0.31999999284744263f, 0.51999998092651367f, 0.74000000953674316f), vec3<f32>(smoothstep(-0.5f, 0.97000002861022949f, _S369))), _S370) * vec3<f32>((0.23999999463558197f + 0.57999998331069946f * fresnel_0)) + vec3<f32>(0.028000000864267349f, 0.054000001400709152f, 0.082999996840953827f) * vec3<f32>(smoothstep(-0.079999998211860657f, 0.46000000834465027f, _S369))) * vec3<f32>((0.83700001239776611f + 1.2400000095367432f * glassDust_0)) + vec3<f32>(0.020999999716877937f, 0.018999999389052391f, 0.0099999997764825821f) * vec3<f32>(smoothstep(0.23600000143051147f, 0.36599999666213989f, glassDust_0));
                        if(sash_0)
                        {
                            var page_3 : vec3<f32> = printField_0(t_2);
                            var seed_3 : f32 = fract(page_3.z * 0.6180340051651001f + 0.21299999952316284f);
                            var _S371 : vec2<f32> = page_3.xy;
                            var clear_2 : f32 = revealWeight_0(_S371, _S107);
                            var detail_4 : f32 = 1.0f - smoothstep(0.068000003695487976f, 0.23100000619888306f, _S107);
                            var behind_2 : vec2<f32> = _S371 + vec2<f32>(0.096000000834465027f) * vec2<f32>(dot(V_2.xy, vec2<f32>(ng_1.y, - _S368)), - V_2.z) / vec2<f32>((0.41999998688697815f + nv_2));
                            if((seed_3 > 0.67400002479553223f))
                            {
                                fog_0 = 1.0f - behind_2.x;
                            }
                            else
                            {
                                fog_0 = behind_2.x;
                            }
                            var hem_2 : f32 = 0.27000001072883606f + 0.2460000067949295f * seed_3 - 0.098999999463558197f * behind_2.y;
                            var enamel_0 : vec3<f32> = hdr_12 * vec3<f32>((0.6940000057220459f + 0.11500000208616257f * page_3.y)) + (vec3<f32>(0.056000001728534698f, 0.10300000011920929f, 0.15800000727176666f) * vec3<f32>((0.12999999523162842f + 0.87000000476837158f * smoothstep(-0.32699999213218689f, 0.42599999904632568f, _S369))) * _S370 + vec3<f32>(0.072999998927116394f, 0.061000000685453415f, 0.041000001132488251f) * vec3<f32>((1.0f - smoothstep(0.086999997496604919f, 0.41600000858306885f + min(_S107, 0.41999998688697815f), abs(hit_0.y - canopy_0))))) * vec3<f32>((0.54000002145767212f + fresnel_0)) + mix(vec3<f32>(0.21600000560283661f, 0.12300000339746475f, 0.061999998986721039f), vec3<f32>(0.096000000834465027f, 0.15600000321865082f, 0.164000004529953f), vec3<f32>(step(0.74299997091293335f, seed_3))) * vec3<f32>(((1.0f - smoothstep(hem_2 - 0.0099999997764825821f, hem_2 + 0.030999999493360519f + _S107, fog_0)) * smoothstep(0.40799999237060547f, 0.59600001573562622f, seed_3) * (0.72000002861022949f + 0.2800000011920929f * saturate(1.0f - 3.4600000381469727f * abs(fract(fog_0 * 8.2700004577636719f) - 0.5f)) * detail_4))) * vec3<f32>((0.36000001430511475f + 0.63999998569488525f * nv_2));
                            hdr_2 = vec3<f32>((0.63999998569488525f + 0.36000001430511475f * clear_2)) * enamel_0 / vec3<f32>((1.0f + 0.75999999046325684f * max(0.0f, dot(enamel_0, vec3<f32>(0.27000001072883606f, 0.61000001430511475f, 0.11999999731779099f)) - 0.43599998950958252f)));
                        }
                        else
                        {
                            hdr_2 = hdr_12;
                        }
                    }
                }
            }
        }
        else
        {
            if(linedPane_0(frag_2.params_4))
            {
                var clear_3 : f32 = revealWeight_0(printField_0(t_2).xy, _S107);
                hdr_2 = hdr_2 * vec3<f32>((0.76200002431869507f + 0.1080000028014183f * clear_3)) + mix(vec3<f32>(0.035999998450279236f, 0.030999999493360519f, 0.026000000536441803f), vec3<f32>(0.15600000321865082f, 0.25299999117851257f, 0.33100000023841858f), vec3<f32>(smoothstep(-0.31000000238418579f, 0.41999998688697815f, R_2.z))) * vec3<f32>((0.18299999833106995f + 0.37999999523162842f * _S328 * _S328 + 0.28999999165534973f * (1.0f - clear_3))) * vec3<f32>((0.54000002145767212f + 0.46000000834465027f * shadow_1));
            }
        }
        if(sail_0)
        {
            var hdr_13 : vec3<f32> = hdr_2 + (vec3<f32>((saturate(- sunN_0) * shadow_1)) * (albedo_0 * key_0 * vec3<f32>(0.39399999380111694f, 0.21699999272823334f, 0.13099999725818634f)) * vec3<f32>(ao_4) + albedo_0 * vec3<f32>(0.071999996900558472f, 0.035999998450279236f, 0.018999999389052391f) * vec3<f32>(saturate(_S328)));
            hdr_2 = hdr_13 * vec3<f32>((1.0f / (1.0f + 0.54000002145767212f * max(0.0f, dot(hdr_13, vec3<f32>(0.31000000238418579f, 0.56999999284744263f, 0.11999999731779099f)) - 0.54699999094009399f) + 0.42100000381469727f * bay_0 * max(0.0f, hdr_13.x - 1.190000057220459f))));
        }
        if(_S109)
        {
            var _S372 : f32 = frag_2.local_0.w;
            var transmission_1 : f32 = (saturate(dot(- L_4, N_1)) * 0.77999997138977051f + 0.11999999731779099f) * (1.0f - 0.63999998569488525f * _S372 * _S372);
            if((_S372 > 0.0010000000474974513f))
            {
                var hdr_14 : vec3<f32> = hdr_2 * vec3<f32>(0.86000001430511475f);
                transmission_0 = transmission_1;
                hdr_2 = hdr_14;
            }
            else
            {
                var _S373 : f32 = abs(frag_2.uv_1.x - 0.5f);
                var mid_0 : f32 = 1.0f - smoothstep(0.0010000000474974513f, 0.035000000149011612f, _S373);
                var _S374 : f32 = frag_2.uv_1.y;
                var vein_0 : f32 = 1.0f - smoothstep(0.018999999389052391f, 0.061999998986721039f, abs(fract((_S374 - 0.38999998569488525f * _S373) * 6.0f) - 0.5f));
                var tip_0 : f32 = saturate(_S374);
                if((frag_2.params_4) == u32(54033))
                {
                    twoSide_0 = ((frag_2.local_0.z) > 0.75f);
                }
                else
                {
                    twoSide_0 = false;
                }
                if(twoSide_0)
                {
                    var day_2 : f32 = 1.0f - f_0.sunlight_0.w;
                    var mid_1 : f32 = mix(mid_0, 0.035999998450279236f, day_2 * smoothstep(0.027000000700354576f, 0.15199999511241913f, _S105));
                    var transmission_2 : f32 = transmission_1 * mix((0.52999997138977051f + 0.44299998879432678f * tip_0) * (1.0f - 0.28999999165534973f * mid_1) * ao_3, 1.0f, f_0.sunlight_0.w);
                    fog_0 = mix(vein_0, 0.081000000238418579f, day_2 * smoothstep(0.018999999389052391f, 0.081000000238418579f, _S106 + 0.38999998569488525f * _S105));
                    radius_4 = mid_1;
                    transmission_0 = transmission_2;
                }
                else
                {
                    if((frag_2.params_4) == u32(57873))
                    {
                        twoSide_0 = ((frag_2.local_0.z) > 0.75f);
                    }
                    else
                    {
                        twoSide_0 = false;
                    }
                    if(twoSide_0)
                    {
                        var mid_2 : f32 = mid_0 * f_0.sunlight_0.w;
                        var transmission_3 : f32 = transmission_1 * mix(0.28299999237060547f, 1.0f, f_0.sunlight_0.w);
                        fog_0 = mix(0.081000000238418579f, vein_0, f_0.sunlight_0.w);
                        radius_4 = mid_2;
                        transmission_0 = transmission_3;
                    }
                    else
                    {
                        var mid_3 : f32 = mix(mid_0, 0.035999998450279236f, smoothstep(0.027000000700354576f, 0.19599999487400055f, _S105));
                        var transmission_4 : f32 = transmission_1 * (0.68900001049041748f + 0.22800000011920929f * tip_0 - 0.15700000524520874f * mid_3);
                        fog_0 = mix(vein_0, 0.081000000238418579f, smoothstep(0.020999999716877937f, 0.094999998807907104f, _S106 + 0.38999998569488525f * _S105));
                        radius_4 = mid_3;
                        transmission_0 = transmission_4;
                    }
                }
                hdr_2 = hdr_2 * vec3<f32>((0.64999997615814209f + 0.41999998688697815f * tip_0 + 0.2199999988079071f * radius_4 + 0.059000000357627869f * fog_0));
            }
            var hdr_15 : vec3<f32> = hdr_2 + albedo_0 * vec3<f32>(shadow_1) * key_0 * vec3<f32>(1.1399999856948853f, 1.0f, 0.41999998688697815f) * vec3<f32>(transmission_0);
            if((_S372 <= 0.0010000000474974513f))
            {
                hdr_2 = hdr_15 * vec3<f32>((1.0f / (1.0f + 0.43999999761581421f * max(0.0f, hdr_15.y - 0.43700000643730164f)))) + vec3<f32>(0.0030000000260770321f, 0.016000000759959221f, 0.02199999988079071f) * vec3<f32>(saturate(1.0f - nl_1 * shadow_1)) * vec3<f32>(ao_4);
            }
            else
            {
                hdr_2 = hdr_15;
            }
        }
        var _S375 : bool = kind_2 == u32(18);
        if(_S375)
        {
            hdr_2 = hdr_2 + albedo_0 * vec3<f32>(2.4200000762939453f);
        }
        var _S376 : bool = kind_2 == u32(24);
        if(_S376)
        {
            hdr_2 = hdr_2 + vec3<f32>(2.2999999523162842f, 1.8200000524520874f, 1.0800000429153442f) * vec3<f32>((0.15000000596046448f + shadow_1));
        }
        if((bay_0 > 0.0f))
        {
            twoSide_0 = (dark_0 < 1.0f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S110 > 302.0f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S110 < 913.0f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            if(_S276 == u32(4679693))
            {
                paint_1 = true;
            }
            else
            {
                paint_1 = _S276 == u32(4673805);
            }
            if(_S276 == u32(35862))
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = _S276 == u32(33302);
            }
            if(twoSide_0)
            {
                glaze_0 = true;
            }
            else
            {
                glaze_0 = _S276 == u32(25366);
            }
            var brass_0 : bool = _S276 == u32(14504974);
            if(paint_1)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = glaze_0;
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = brass_0;
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = _S375;
            }
            if(twoSide_0)
            {
                var coat_1 : f32 = bay_0 * (1.0f - dark_0) * (smoothstep(302.0f, 427.0f, _S110) * (1.0f - smoothstep(748.0f, 913.0f, _S110))) * smoothstep(-16.459999084472656f, -14.789999961853027f, _S113);
                if(_S375)
                {
                    var hub_0 : vec2<f32> = frag_2.wp_0.xy - vec2<f32>(0.0f, 535.0f);
                    fog_0 = coat_1 * (1.0f - smoothstep(729.0f, 1444.0f, dot(hub_0, hub_0)));
                }
                else
                {
                    fog_0 = coat_1;
                }
                const y_1 : vec3<f32> = vec3<f32>(0.25999999046325684f, 0.62000000476837158f, 0.11999999731779099f);
                if(paint_1)
                {
                    twoSide_0 = true;
                }
                else
                {
                    twoSide_0 = glaze_0;
                }
                if(twoSide_0)
                {
                    twoSide_0 = _S294 == 0.0f;
                }
                else
                {
                    twoSide_0 = false;
                }
                if(twoSide_0)
                {
                    var dye_2 : vec3<f32> = saturate(c_0);
                    var dye_3 : vec3<f32> = dye_2 * dye_2;
                    hdr_2 = hdr_2 + (dye_3 - vec3<f32>(dot(dye_3, y_1))) * vec3<f32>((0.4699999988079071f * fog_0 * clamp(min(hdr_2.x, min(hdr_2.y, hdr_2.z)) - 0.12700000405311584f, 0.0f, 0.61000001430511475f)));
                }
                var _S377 : f32 = max(0.0f, mix(dot(hdr_2, y_1), max(hdr_2.x, max(hdr_2.y, hdr_2.z)), 0.28999999165534973f) - 0.47999998927116394f);
                var bend_1 : f32 = 1.0f + 0.9100000262260437f * _S377;
                hdr_2 = hdr_2 * vec3<f32>(mix(1.0f, bend_1 / (bend_1 + 0.54799997806549072f * _S377 * _S377), fog_0));
            }
        }
        if((dark_0 > 0.0010000000474974513f))
        {
            var blue_1 : vec3<f32> = hdr_2 * vec3<f32>(0.054000001400709152f, 0.087999999523162842f, 0.19699999690055847f) + albedo_0 * vec3<f32>(0.020999999716877937f, 0.037000000476837158f, 0.079000003635883331f);
            var inside_0 : f32 = 1.0f - smoothstep(0.56000000238418579f, 1.2680000066757202f, length(frag_2.wp_0 - f_0.anchor_0.xyz) / max(0.11900000274181366f, f_0.world_0.x));
            const warm_0 : vec3<f32> = vec3<f32>(1.0f, 0.47699999809265137f, 0.15299999713897705f);
            i_1 = i32(0);
            fog_0 = 0.0f;
            loop
            {
                if((i_1 < i32(5)))
                {
                }
                else
                {
                    break;
                }
                var lamp_1 : vec4<f32> = f_0.lights_0[i_1];
                var _S378 : f32 = f_0.lights_0[i_1].w;
                if((_S378 < 0.05000000074505806f))
                {
                    i_1 = i_1 + i32(1);
                    continue;
                }
                var dir_1 : vec3<f32> = lamp_1.xyz - frag_2.wp_0;
                var dd_0 : f32 = dot(dir_1, dir_1);
                var falloff_0 : f32 = saturate(1.0f - dd_0 / (_S378 * _S378));
                fog_0 = fog_0 + falloff_0 * falloff_0 * (0.098999999463558197f + 0.81099998950958252f * saturate(dot(N_1, dir_1) * inverseSqrt(0.013000000268220901f + dd_0))) * 2.5899999141693115f;
                i_1 = i_1 + i32(1);
            }
            var _S379 : vec3<f32> = vec3<f32>(inside_0);
            var _S380 : f32 = saturate(_S328);
            var blue_2 : vec3<f32> = blue_1 + albedo_0 * warm_0 * vec3<f32>(min(fog_0, 2.1119999885559082f)) * vec3<f32>((0.50999999046325684f + 0.49000000953674316f * ao_4)) + albedo_0 * vec3<f32>(0.68000000715255737f, 0.57700002193450928f, 0.48199999332427979f) * _S379 * vec3<f32>((0.6119999885559082f + 0.31999999284744263f * nl_1)) + _S379 * vec3<f32>(0.074000000953674316f, 0.10899999737739563f, 0.15700000524520874f) * vec3<f32>(pow(_S380, 3.0f));
            if((_S110 > 74.0f))
            {
                twoSide_0 = (outer_1 > 0.89999997615814209f);
            }
            else
            {
                twoSide_0 = false;
            }
            if(twoSide_0)
            {
                var shore_0 : f32 = smoothstep(74.0f, 99.0f, _S110);
                var moon_0 : f32 = saturate(dot(N_1, moonRay_0()));
                if((frag_2.params_4) == u32(4283534853))
                {
                    radius_4 = 1.0f;
                }
                else
                {
                    radius_4 = 0.0f;
                }
                var _S381 : vec3<f32> = vec3<f32>(_S328);
                var blue_3 : vec3<f32> = blue_2 + ((albedo_0 * vec3<f32>(0.11699999868869781f, 0.15099999308586121f, 0.20399999618530273f) + F0_0 * vec3<f32>(0.10999999940395355f) + vec3<f32>(0.016000000759959221f, 0.032000001519918442f, 0.068000003695487976f) * _S381 * _S381) * vec3<f32>((0.31000000238418579f + 0.68999999761581421f * moon_0)) * vec3<f32>((0.45699998736381531f + 0.5429999828338623f * hemi_0)) + vec3<f32>(radius_4) * albedo_0 * vec3<f32>(0.16300000250339508f, 0.052000001072883606f, 0.027000000700354576f) * vec3<f32>((0.52999997138977051f + 0.4699999988079071f * moon_0))) * vec3<f32>(shore_0) * vec3<f32>(ao_4) * vec3<f32>((1.0f - 0.85699999332427979f * inside_0));
                if((frag_2.params_4) == u32(4278230532))
                {
                    blue_0 = blue_3 + vec3<f32>(1.0f, 0.58700001239776611f, 0.18199999630451202f) * vec3<f32>((0.67199999094009399f + 0.92699998617172241f * saturate(- _S308)));
                }
                else
                {
                    blue_0 = blue_3;
                }
            }
            else
            {
                blue_0 = blue_2;
            }
            if(distantPane_0(frag_2.params_4))
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = sashPane_0(frag_2.params_4);
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = linedPane_0(frag_2.params_4);
            }
            if(twoSide_0)
            {
                blue_0 = blue_0 + eveningRoom_0(t_2, _S107) * vec3<f32>((0.93999999761581421f - 0.41200000047683716f * inside_0));
            }
            else
            {
                if(_S365)
                {
                    twoSide_0 = !sodaGlass_0(frag_2.params_4);
                }
                else
                {
                    twoSide_0 = false;
                }
                if(twoSide_0)
                {
                    var amber_0 : f32 = seededCell_0(floor(vec2<f32>((_S111 + 0.37000000476837158f * _S110) * 0.92100000381469727f, _S113 * 0.49399998784065247f)));
                    blue_0 = blue_0 + vec3<f32>(0.92699998617172241f, 0.39800000190734863f, 0.079000003635883331f) * vec3<f32>(((1.0f - inside_0) * smoothstep(0.36000001430511475f, 0.76999998092651367f, 1.0f - abs(_S309)) * smoothstep(0.87000000476837158f, 1.9980000257492065f, floorHeight_0))) * vec3<f32>(mix(0.49000000953674316f, 0.97699999809265137f, smoothstep(0.21799999475479126f, 0.24899999797344208f, amber_0))) * vec3<f32>((0.49000000953674316f + 0.37999999523162842f * amber_0));
                }
            }
            if((frag_2.params_4) == u32(3976240662))
            {
                var dial_0 : vec2<f32> = vec2<f32>(min(abs(frag_2.local_0.x), abs(frag_2.local_0.y)), frag_2.local_0.z - 15.928999900817871f) / vec2<f32>(1.9759999513626099f);
                var r2_1 : f32 = dot(dial_0, dial_0);
                blue_0 = blue_0 + vec3<f32>(0.87300002574920654f, 0.51999998092651367f, 0.16099999845027924f) * vec3<f32>((0.28700000047683716f + 0.68000000715255737f * saturate(1.0f - r2_1) + 0.17000000178813934f * (1.0f - smoothstep(0.0070000002160668373f, 0.075000002980232239f, abs(r2_1 - 0.68699997663497925f)))));
            }
            if(_S239)
            {
                blue_0 = blue_0 + albedo_0 * vec3<f32>(0.78200000524520874f, 0.52399998903274536f, 0.28700000047683716f);
            }
            if(_S109)
            {
                blue_0 = blue_0 + albedo_0 * vec3<f32>(0.037000000476837158f, 0.059000000357627869f, 0.087999999523162842f);
            }
            if(_S375)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = _S376;
            }
            if(twoSide_0)
            {
                if(_S375)
                {
                    rough_5 = 4.1599998474121094f;
                }
                else
                {
                    rough_5 = 2.8399999141693115f;
                }
                blue_0 = blue_0 + albedo_0 * vec3<f32>(rough_5);
            }
            if(kind_2 == u32(20))
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(21);
            }
            if(twoSide_0)
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(23);
            }
            if(twoSide_0)
            {
                blue_0 = blue_0 + albedo_0 * vec3<f32>(0.046000000089406967f);
            }
            if((frag_2.params_4) == u32(4278233877))
            {
                blue_0 = blue_0 + vec3<f32>(5.820000171661377f, 2.7699999809265137f, 0.69800001382827759f) * vec3<f32>((0.64999997615814209f + 0.34999999403953552f * saturate(0.23999999463558197f + 0.75999999046325684f * abs(_S306))));
            }
            else
            {
                if((frag_2.params_4) == u32(4278234133))
                {
                    blue_0 = blue_0 + vec3<f32>(0.96799999475479126f, 0.24099999666213989f, 0.072999998927116394f);
                }
            }
            if(kind_2 == u32(11))
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(3);
            }
            if(twoSide_0)
            {
                var fresnel_1 : f32 = pow(_S380, 2.4100000858306885f);
                blue_0 = blue_0 + warm_0 * vec3<f32>(min(1.0f, fog_0)) * vec3<f32>((0.086999997496604919f + 0.20999999344348907f * fresnel_1)) * vec3<f32>((0.40000000596046448f + 0.5899999737739563f * ao_4)) + vec3<f32>(0.018999999389052391f, 0.041999999433755875f, 0.079000003635883331f) * vec3<f32>(fresnel_1);
            }
            var _S382 : vec3<f32> = vec3<f32>(1.0f);
            hdr_2 = mix(hdr_2 * (_S382 + vec3<f32>((4.0f * dark_0 * (1.0f - dark_0) * outer_1)) * (mix(vec3<f32>(0.89200001955032349f, 0.54799997806549072f, 0.37099999189376831f), vec3<f32>(0.54799997806549072f, 0.63400000333786011f, 0.87099999189376831f), vec3<f32>((1.0f - nl_1 * shadow_1))) - _S382) * vec3<f32>(0.56000000238418579f)), blue_0, vec3<f32>(dark_0));
        }
    }
    else
    {
        hdr_2 = _S304;
    }
    var _S383 : bool = kind_2 == u32(26);
    if(_S383)
    {
        var time_0 : f32 = f_0.rightTime_0.w;
        var st_2 : vec2<f32> = frag_2.wp_0.xy;
        var _S384 : vec2<f32> = vec2<f32>(time_0);
        var _S385 : vec3<f32> = vec3<f32>(st_2 * vec2<f32>(0.026000000536441803f, 0.086000002920627594f) + vec2<f32>(0.0070000002160668373f, 0.017999999225139618f) * _S384, 0.0f);
        var _S386 : vec2<f32> = vec2<f32>(0.5f);
        var _S387 : vec3<f32> = vec3<f32>(st_2.yx * vec2<f32>(0.12399999797344208f, 0.082000002264976501f) + vec2<f32>(0.041000001132488251f, -0.016000000759959221f) * _S384, 5.0f);
        var swell_0 : f32 = riverNoise_0(st_2 * vec2<f32>(0.18400000035762787f, 0.47299998998641968f) + vec2<f32>(time_0 * 0.31999999284744263f, time_0 * 0.041999999433755875f));
        var rip_0 : vec2<f32> = vec2<f32>(riverNoise_0(st_2 * vec2<f32>(0.43799999356269836f, 1.8899999856948853f) - vec2<f32>(0.18000000715255737f, 0.27399998903274536f) * _S384 + vec2<f32>((swell_0 * 1.434999942779541f))), riverNoise_0(st_2 * vec2<f32>(0.97299998998641968f, 0.28099998831748962f) + vec2<f32>(0.37000000476837158f, 0.28400000929832458f) * _S384 + vec2<f32>((swell_0 * 1.4709999561309814f)))) - _S386;
        var cells_0 : vec2<f32> = (abs(dp1_1.xy) + abs(dp2_1.xy)) * vec2<f32>(0.97299998998641968f, 1.8899999856948853f);
        var _S388 : f32 = max(cells_0.x, cells_0.y);
        var unresolved_0 : f32 = smoothstep(0.15999999642372131f, 0.68000000715255737f, _S388);
        var distant_0 : f32 = smoothstep(1.2000000476837158f, 5.0999999046325684f, _S388);
        var _S389 : f32 = 1.0f - dark_0;
        var seaDay_0 : f32 = bay_0 * _S389;
        var facet_0 : f32 = 1.0f - max(seaDay_0, dark_0) * unresolved_0 * (0.31000000238418579f + 0.40999999642372131f * distant_0);
        var _S390 : f32 = swell_0 - 0.5f;
        var bow_2 : vec4<f32> = boatWater_0(st_2);
        var waves_0 : vec2<f32> = ((textureSample((ln_1), (tri_0), ((_S385)).xy, i32(((_S385)).z))).xy - _S386) * vec2<f32>(0.34000000357627869f) + ((textureSample((ln_1), (tri_0), ((_S387)).xy, i32(((_S387)).z))).xy - _S386) * vec2<f32>(0.46000000834465027f) + rip_0 * (vec2<f32>(0.17599999904632568f, 0.38699999451637268f) * vec2<f32>(facet_0)) + vec2<f32>(-0.041000001132488251f, 0.075999997556209564f) * vec2<f32>(_S390) + bow_2.xy;
        var Nw_0 : vec3<f32> = normalize(vec3<f32>(waves_0, 1.0f));
        var fres_2 : f32 = pow(1.0f - saturate(dot(Nw_0, V_2)), 3.2999999523162842f);
        var re_0 : vec3<f32> = reflect(- V_2, Nw_0);
        var hum_0 : f32 = 0.20999999344348907f * swell_0 + 0.72000002861022949f * riverNoise_0(st_2 * vec2<f32>(0.054999999701976776f, 0.059000000357627869f) + vec2<f32>(0.4699999988079071f, -0.12999999523162842f) + vec2<f32>((swell_0 * 0.27000001072883606f)));
        var _S391 : vec3<f32> = vec3<f32>(hum_0);
        var river_0 : vec3<f32> = mix(vec3<f32>(0.035999998450279236f, 0.13699999451637268f, 0.13300000131130219f), vec3<f32>(0.041000001132488251f, 0.26499998569488525f, 0.28200000524520874f), _S391);
        var _S392 : f32 = st_2.y;
        var shoreWeight_0 : f32 = smoothstep(83.0f, 90.0f, _S392) * (1.0f - smoothstep(210.0f, 258.0f, _S392)) * (1.0f - f_0.effects_0.w);
        var riverDay_0 : f32 = shoreWeight_0 * _S389;
        if((shoreWeight_0 > 0.0010000000474974513f))
        {
            var _S393 : f32 = st_2.x;
            if((_S393 > 0.0f))
            {
                fog_0 = 1.0f;
            }
            else
            {
                fog_0 = -1.0f;
            }
            var _S394 : f32 = rip_0.x;
            var delta_5 : f32 = min(min(_S392 - 89.900001525878906f, 191.0f + 6.8000001907348633f * sin(0.086999997496604919f * _S392 + fog_0) + 3.4000000953674316f * cos(0.16699999570846558f * _S392 - 0.79000002145767212f * fog_0) - abs(_S393)), max(218.0f + 4.0999999046325684f * sin(0.064999997615814209f * _S393) + 1.059999942779541f * sin(0.50999999046325684f * _S393) - _S392, 89.0f - abs(_S393 - 30.0f))) + 0.93000000715255737f * _S394 + _S390 * 1.0700000524520874f;
            var shelf_0 : f32 = 1.0f - smoothstep(1.6000000238418579f, 17.0f, delta_5 + 4.0f * (hum_0 - 0.47999998927116394f));
            var _S395 : f32 = shelf_0 * shoreWeight_0;
            var line_3 : f32 = delta_5 - 0.68999999761581421f - 0.31000000238418579f * sin(time_0 * 2.6600000858306885f + 1.7899999618530273f * hum_0);
            var _S396 : f32 = (1.0f - smoothstep(0.059999998658895493f, 0.72000002861022949f, abs(line_3)) + 0.47999998927116394f * (1.0f - smoothstep(0.024000000208616257f, 0.49000000953674316f, abs(line_3 - 1.7389999628067017f - 0.81000000238418579f * rip_0.y))) * saturate(0.31000000238418579f + 1.4600000381469727f * _S394)) * (0.15399999916553497f + 0.50999999046325684f * swell_0) * shoreWeight_0 * (1.0f - 0.68999999761581421f * distant_0);
            horizon_0 = mix(river_0, mix(mix(vec3<f32>(0.012000000104308128f, 0.090999998152256012f, 0.15099999308586121f), vec3<f32>(0.017000000923871994f, 0.23499999940395355f, 0.30899998545646667f), _S391), mix(vec3<f32>(0.063000001013278961f, 0.34099999070167542f, 0.32100000977516174f), vec3<f32>(0.17700000107288361f, 0.56099998950958252f, 0.48100000619888306f), _S391), vec3<f32>(shelf_0)), vec3<f32>(riverDay_0));
            fog_0 = _S396;
            radius_4 = _S395;
        }
        else
        {
            horizon_0 = river_0;
            fog_0 = 0.0f;
            radius_4 = 0.0f;
        }
        var mirrorUV_0 : vec2<f32> = frag_2.p_13.xy * f_0.size_0.zw + waves_0 * vec2<f32>(0.043000001460313797f, 0.10899999737739563f) * vec2<f32>(clamp(46.0f / max(z_2, 1.0f), 0.37400001287460327f, 1.2280000448226929f)) * vec2<f32>((1.0f - 0.28999999165534973f * distant_0));
        var _S397 : vec2<f32> = min(mirrorUV_0, vec2<f32>(1.0f) - mirrorUV_0);
        var objects_0 : vec4<f32> = (textureSampleLevel((mirror_1), (lin_0), (clamp(mirrorUV_0, vec2<f32>(0.004999999888241291f), vec2<f32>(0.99500000476837158f))), (0.0f))) * vec4<f32>(smoothstep(-0.0080000003799796104f, 0.008999999612569809f, min(_S397.x, _S397.y)));
        var focus_0 : f32 = 1.0f - unresolved_0 * (0.60000002384185791f + 0.31000000238418579f * distant_0);
        var peak_0 : f32 = 1.0f - unresolved_0 * (0.85000002384185791f + 0.10999999940395355f * distant_0);
        if((dark_0 < 1.0f))
        {
            var _S398 : f32 = re_0.z;
            var _S399 : f32 = objects_0.w;
            var ndl_0 : f32 = saturate(dot(re_0, L_4));
            var lit_0 : f32 = 1.0f - 0.79000002145767212f * seaDay_0 * (1.0f - shadow_1);
            var _S400 : f32 = rip_0.y;
            var hdr_16 : vec3<f32> = mix((mix(mix(horizon_0, vec3<f32>(0.018999999389052391f, 0.093000002205371857f, 0.16500000655651093f) + vec3<f32>(0.008999999612569809f, 0.19599999487400055f, 0.17200000584125519f) * _S391, vec3<f32>(f_0.effects_0.w)) * vec3<f32>((0.414000004529953f + 0.58600002527236938f * shadow_1)), objects_0.xyz + vec3<f32>((1.0f - _S399)) * mix(mix(vec3<f32>(0.73900002241134644f, 0.79199999570846558f, 0.83899998664855957f), vec3<f32>(0.20600000023841858f, 0.47900000214576721f, 0.78200000524520874f), vec3<f32>(smoothstep(0.0f, 0.79000002145767212f, _S398))), vec3<f32>(1.0399999618530273f, 0.63400000333786011f, 0.43399998545646667f), vec3<f32>(((1.0f - smoothstep(0.079999998211860657f, 0.99099999666213989f, _S398)) * f_0.effects_0.w * 0.61699998378753662f))), vec3<f32>((0.19699999690055847f + 0.61599999666213989f * fres_2 + 0.12399999797344208f * _S399))) + vec3<f32>(1.0f, 0.83799999952316284f, 0.5910000205039978f) * vec3<f32>((pow(ndl_0, 874.0f * focus_0) * (4.7300000190734863f * peak_0) + pow(ndl_0, 68.0f) * 0.75f + pow(ndl_0, 13.0f) * 0.15000000596046448f)) * vec3<f32>(shadow_1) + vec3<f32>((0.19300000369548798f * lit_0 * pow(saturate(dot(Nw_0, H_0)), 93.0f))) + vec3<f32>((0.057999998331069946f * max(0.0f, _S400 * facet_0 + 0.61599999666213989f * waves_0.y)))) * mix(vec3<f32>(1.0f), vec3<f32>(0.62699997425079346f, 0.88400000333786011f, 0.9869999885559082f), vec3<f32>((riverDay_0 * (1.0f - 0.85000002384185791f * _S399)))), vec3<f32>(0.71200001239776611f, 0.93599998950958252f, 0.93599998950958252f) * vec3<f32>((0.55000001192092896f + 0.54000002145767212f * shadow_1)), vec3<f32>(fog_0));
            if((seaDay_0 > 0.0010000000474974513f))
            {
                var blue_4 : f32 = smoothstep(0.17000000178813934f, 0.87400001287460327f, 0.81000000238418579f * riverNoise_0(st_2 * vec2<f32>(0.0081000002101063728f, 0.012900000438094139f) + vec2<f32>(-0.012000000104308128f, 0.0070000002160668373f) * _S384 + vec2<f32>((hum_0 * 0.076999999582767487f))) + 0.18999999761581421f * swell_0);
                hdr_2 = mix(hdr_16, hdr_16 * mix(vec3<f32>(0.37400001287460327f, 0.63499999046325684f, 0.82899999618530273f), vec3<f32>(0.51599997282028198f, 1.0269999504089355f, 0.89399999380111694f), vec3<f32>(blue_4)) + vec3<f32>(0.0030000000260770321f, 0.037000000476837158f, 0.032999999821186066f) * vec3<f32>(saturate(blue_4 + 0.31000000238418579f * _S400)), vec3<f32>((seaDay_0 * (1.0f - 0.77999997138977051f * fres_2) * (1.0f - 0.97000002861022949f * _S399))));
            }
            else
            {
                hdr_2 = hdr_16;
            }
            if(((f_0.effects_0.w) > 0.0f))
            {
                var glitter_0 : f32 = saturate(dot(re_0, normalize(vec3<f32>(0.15999999642372131f, 1.0f, 0.23399999737739563f))));
                var streak_1 : f32 = 0.46200001239776611f * pow(glitter_0, 49.0f) + 4.2600002288818359f * peak_0 * pow(glitter_0, 857.0f * focus_0);
                hdr_2 = hdr_2 + vec3<f32>(1.309999942779541f, 0.64899998903274536f, 0.22900000214576721f) * vec3<f32>((f_0.effects_0.w * lit_0)) * vec3<f32>(streak_1) / vec3<f32>((1.0f + 0.22699999809265137f * streak_1));
            }
        }
        if((dark_0 > 0.0010000000474974513f))
        {
            var _S401 : f32 = objects_0.w;
            var spot_1 : f32 = saturate(dot(re_0, moonRay_0()));
            var moon_1 : f32 = 0.15399999916553497f * pow(spot_1, 62.0f) + 2.4600000381469727f * peak_0 * pow(spot_1, 478.0f * focus_0);
            var _S402 : vec3<f32> = mix(mix(vec3<f32>(0.0030000000260770321f, 0.020999999716877937f, 0.048000000417232513f) + vec3<f32>(0.012000000104308128f, 0.028999999165534973f, 0.043999999761581421f) * _S391, objects_0.xyz + vec3<f32>((1.0f - _S401)) * (vec3<f32>(0.037000000476837158f, 0.043999999761581421f, 0.12600000202655792f) + vec3<f32>(0.041000001132488251f, 0.074000000953674316f, 0.089000001549720764f) * vec3<f32>((1.0f - saturate(re_0.z)))), vec3<f32>((0.2460000067949295f + 0.53200000524520874f * fres_2 + 0.10999999940395355f * _S401))) + vec3<f32>(0.69700002670288086f, 0.74400001764297485f, 0.69700002670288086f) * vec3<f32>((moon_1 / (1.0f + 0.43399998545646667f * moon_1))) * vec3<f32>(((1.0f - 0.58099997043609619f * _S401) * (0.73000001907348633f + 0.27000001072883606f * shadow_1))) + vec3<f32>(0.0040000001899898052f, 0.034000001847743988f, 0.030999999493360519f) * vec3<f32>(radius_4) * vec3<f32>((1.0f - 0.40999999642372131f * _S401)), vec3<f32>(0.097999997437000275f, 0.24199999868869781f, 0.2630000114440918f), vec3<f32>((fog_0 * 0.6380000114440918f)));
            i_1 = i32(0);
            haze_0 = _S402;
            loop
            {
                if((i_1 < i32(5)))
                {
                }
                else
                {
                    break;
                }
                var light_1 : vec4<f32> = f_0.lights_0[i_1];
                var _S403 : f32 = f_0.lights_0[i_1].w;
                if((_S403 < 0.05000000074505806f))
                {
                    i_1 = i_1 + i32(1);
                    continue;
                }
                var toward_0 : vec3<f32> = light_1.xyz - frag_2.wp_0;
                var dist2_0 : f32 = dot(toward_0, toward_0);
                var range_1 : f32 = 1.809999942779541f * _S403;
                if((dist2_0 >= (range_1 * range_1)))
                {
                    i_1 = i_1 + i32(1);
                    continue;
                }
                var inv_4 : f32 = inverseSqrt(max(9.9999997473787516e-05f, dist2_0));
                var _S404 : vec3<f32> = vec3<f32>(saturate(1.0f - dist2_0 * inv_4 / max(0.10000000149011612f, range_1)));
                haze_0 = haze_0 + vec3<f32>(1.0f, 0.35199999809265137f, 0.082999996840953827f) * _S404 * _S404 * vec3<f32>((0.2460000067949295f + 1.5399999618530273f * pow(saturate(dot(toward_0 * vec3<f32>(inv_4), re_0)), 22.0f)));
                i_1 = i_1 + i32(1);
            }
            hdr_2 = mix(hdr_2, haze_0, vec3<f32>(dark_0));
        }
        if(((f_0.pulse_0.y) < 0.0f))
        {
            var gap_11 : vec2<f32> = st_2 - f_0.pulse_0.zw;
            var span_6 : f32 = clamp(0.27300000190734863f * f_0.anchor_0.w, 4.2100000381469727f, 10.800000190734863f);
            var dist2_1 : f32 = dot(gap_11, gap_11);
            var span2_0 : f32 = span_6 * span_6;
            if((dist2_1 < (2.0f * span2_0)))
            {
                var band_1 : f32 = dist2_1 / span2_0 - 1.1670000553131104f + 0.26499998569488525f * - f_0.pulse_0.y + 0.37000000476837158f * _S390;
                var rim_2 : f32 = saturate(1.0f - 3.7000000476837158f * band_1 * band_1);
                transmission_0 = - f_0.pulse_0.y * rim_2 * rim_2 * (0.11400000005960464f + 0.6029999852180481f * swell_0);
            }
            else
            {
                transmission_0 = 0.0f;
            }
        }
        else
        {
            transmission_0 = 0.0f;
        }
        var _S405 : f32 = bow_2.z;
        if((_S405 > 0.012000000104308128f))
        {
            twoSide_0 = true;
        }
        else
        {
            twoSide_0 = (transmission_0 > 0.0f);
        }
        if(twoSide_0)
        {
            var _S406 : f32 = rip_0.y;
            var _S407 : f32 = rip_0.x;
            var lace_0 : f32 = smoothstep(0.12399999797344208f, 0.74699997901916504f, swell_0 + 0.81000000238418579f * _S406 + 0.37999999523162842f * _S407);
            if(((f_0.optics_0.w) > 0.5f))
            {
                twoSide_0 = (_S388 < 0.6809999942779541f);
            }
            else
            {
                twoSide_0 = false;
            }
            var fine_3 : f32;
            if(twoSide_0)
            {
                var _S408 : f32 = st_2.x;
                fine_3 = mix(riverNoise_0(vec2<f32>(_S408 * 1.9199999570846558f - _S392 * 0.71700000762939453f, _S392 * 2.7599999904632568f + _S408 * 1.4700000286102295f) + vec2<f32>(-0.31999999284744263f, 0.64999997615814209f) * _S384 + vec2<f32>(1.5670000314712524f) * rip_0), 0.5f, smoothstep(0.14200000464916229f, 0.6809999942779541f, _S388));
            }
            else
            {
                fine_3 = 0.5f;
            }
            var density_0 : f32 = _S405 * (0.67000001668930054f + 0.55000001192092896f * swell_0 + 0.71399998664855957f * _S407 + 0.27700001001358032f * lace_0);
            var crest_1 : f32 = smoothstep(0.19599999487400055f, 0.62199997901916504f, density_0 + fine_3 * 0.56000000238418579f - 0.27700001001358032f);
            var froth_0 : f32 = (smoothstep(0.027000000700354576f, 0.4830000102519989f, density_0) * (0.34999999403953552f + 0.25799998641014099f * lace_0) + crest_1 * 0.39100000262260437f) * (0.70999997854232788f + 0.28999999165534973f * smoothstep(0.164000004529953f, 0.44100001454353333f, fine_3 + 0.125f * _S406));
            var _S409 : vec3<f32> = vec3<f32>(dark_0);
            var milk_0 : vec3<f32> = mix(vec3<f32>(0.72699999809265137f, 0.94599997997283936f, 0.99699997901916504f), vec3<f32>(0.081000000238418579f, 0.21400000154972076f, 0.27300000190734863f), _S409) + vec3<f32>((crest_1 * smoothstep(0.36000001430511475f, 0.7369999885559082f, fine_3 + 0.11999999731779099f * _S406))) * mix(vec3<f32>(0.35600000619888306f, 0.34700000286102295f, 0.28099998831748962f), vec3<f32>(0.31099998950958252f, 0.35699999332427979f, 0.34599998593330383f), _S409);
            var light_2 : f32 = 0.63700002431869507f + 0.37700000405311584f * shadow_1;
            hdr_2 = mix(hdr_2, milk_0 * vec3<f32>((light_2 + 0.25600001215934753f * _S406)), vec3<f32>((froth_0 * 0.8970000147819519f))) + (milk_0 * vec3<f32>(light_2) - hdr_2) * vec3<f32>((0.8970000147819519f * max(0.0f, transmission_0 - froth_0)));
        }
        ng_1 = Nw_0;
    }
    if(kind_2 == u32(27))
    {
        var along_2 : f32 = smoothstep(78.0f, 306.0f, z_2);
        var _S410 : vec3<f32> = vec3<f32>(mix(smoothstep(0.24300000071525574f, 0.76099997758865356f, riverNoise_0(frag_2.wp_0.xy * vec2<f32>(2.4830000400543213f, 3.6689999103546143f) + vec2<f32>(0.18000000715255737f, 1.0329999923706055f) * vec2<f32>(f_0.rightTime_0.w))), 0.49099999666213989f, along_2 * 0.93699997663497925f));
        hdr_2 = mix(mix(vec3<f32>(0.089000001549720764f, 0.34000000357627869f, 0.36000001430511475f), vec3<f32>(0.95399999618530273f, 1.0700000524520874f, 1.1599999666213989f), _S410), mix(vec3<f32>(0.030999999493360519f, 0.072999998927116394f, 0.10300000011920929f), vec3<f32>(0.14100000262260437f, 0.32100000977516174f, 0.40099999308586121f), _S410) * vec3<f32>((1.0f - 0.36599999666213989f * along_2)), vec3<f32>((dark_0 * (2.0f - dark_0))));
    }
    var _S411 : bool = kind_2 == u32(28);
    if(_S411)
    {
        hdr_2 = albedo_0 * vec3<f32>(4.940000057220459f) + vec3<f32>(0.25f);
    }
    if(bankCloud_0)
    {
        var q_25 : vec3<f32> = frag_2.local_0.xyz;
        var _S412 : f32 = q_25.z;
        var wisps_0 : vec2<f32> = vec2<f32>(q_25.x - 0.34000000357627869f * _S412, _S412 + 0.72000002861022949f * q_25.y);
        var _S413 : vec3<f32> = vec3<f32>(wisps_0 * vec2<f32>(0.82700002193450928f), 1.0f);
        var cloud_0 : vec2<f32> = (textureSample((low_1), (tri_0), ((_S413)).xy, i32(((_S413)).z))).xy;
        var _S414 : vec3<f32> = vec3<f32>(wisps_0 * vec2<f32>(2.4800000190734863f) + vec2<f32>(0.37000000476837158f) * cloud_0, 5.0f);
        var rim_3 : f32 = 1.0f - saturate(dot(ng_1, V_2));
        var silver_0 : f32 = rim_3 * rim_3 * (0.12999999523162842f + 0.73000001907348633f * ao_4) * (0.28099998831748962f + 0.71899998188018799f * saturate(dot(- V_2, L_4)));
        var moon_2 : f32 = saturate(dot(ng_1, moonRay_0()));
        hdr_2 = mix(mix(mix(vec3<f32>(0.32800000905990601f, 0.43399998545646667f, 0.58899998664855957f), vec3<f32>(0.33500000834465027f, 0.24199999868869781f, 0.33700001239776611f), vec3<f32>(f_0.effects_0.w)), mix(vec3<f32>(1.6299999952316284f, 1.5900000333786011f, 1.4279999732971191f), vec3<f32>(1.6339999437332153f, 0.87900000810623169f, 0.48600000143051147f), vec3<f32>(f_0.effects_0.w)), vec3<f32>((saturate(0.43999999761581421f + 0.52999997138977051f * dot(ng_1, L_4) + 0.37000000476837158f * ng_1.z + 0.5899999737739563f * (cloud_0.x - 0.37000000476837158f) + 0.41999998688697815f * ((textureSample((low_1), (tri_0), ((_S414)).xy, i32(((_S414)).z))).y - 0.20999999344348907f)) * (0.79000002145767212f + 0.20999999344348907f * ao_4)))) + vec3<f32>(silver_0) * vec3<f32>(1.9500000476837158f, 1.6000000238418579f, 1.2400000095367432f), vec3<f32>(0.016000000759959221f, 0.024000000208616257f, 0.061000000685453415f) + vec3<f32>(0.05299999937415123f, 0.092000000178813934f, 0.15000000596046448f) * vec3<f32>((moon_2 * moon_2 + 0.63999998569488525f * silver_0)), vec3<f32>(dark_0));
    }
    else
    {
        if(limestone_0)
        {
            twoSide_0 = true;
        }
        else
        {
            twoSide_0 = hilltop_0;
        }
        if(twoSide_0)
        {
            var rock_0 : vec3<f32> = frag_2.local_0.xyz;
            var _S415 : f32 = rock_0.x;
            var _S416 : f32 = rock_0.y;
            var _S417 : f32 = _S415 + 0.68999999761581421f * _S416;
            var _S418 : f32 = rock_0.z;
            var _S419 : f32 = _S418 + 0.086999997496604919f * _S415 - 0.032999999821186066f * _S416;
            var _S420 : vec3<f32> = vec3<f32>(vec2<f32>(_S417, _S419) * vec2<f32>(1.6200000047683716f), 2.0f);
            var mottling_0 : vec2<f32> = (textureSample((low_1), (tri_0), ((_S420)).xy, i32(((_S420)).z))).xy;
            var _S421 : f32 = mottling_0.x;
            var _S422 : vec3<f32> = vec3<f32>(vec2<f32>(_S417 * 4.4600000381469727f + 0.41999998688697815f * _S421, _S419 * 0.81999999284744263f), 0.0f);
            var fissure_0 : vec2<f32> = (textureSample((low_1), (tri_0), ((_S422)).xy, i32(((_S422)).z))).xy;
            var _S423 : vec3<f32> = vec3<f32>(t_2 * vec2<f32>(1.3240000009536743f) + vec2<f32>(0.40999999642372131f) * mottling_0, 5.0f);
            var scatter_1 : f32 = clamp(((textureSample((low_1), (tri_0), ((_S423)).xy, i32(((_S423)).z))).x - 0.23000000417232513f) * 1.8500000238418579f + (mottling_0.y - 0.34000000357627869f) * 0.8399999737739563f, -0.41999998688697815f, 0.52999997138977051f);
            var _S424 : f32 = max(length(dp1_1), length(dp2_1));
            var terrace_0 : vec2<f32> = frag_2.wp_0.xy * vec2<f32>(0.083999998867511749f, 0.10899999737739563f) + vec2<f32>(_S113) * vec2<f32>(0.028000000864267349f, -0.063000001013278961f);
            var grove_0 : f32 = riverNoise_0(terrace_0 + vec2<f32>(0.79000002145767212f) * mottling_0);
            var runnel_0 : vec2<f32> = vec2<f32>(0.28099998831748962f * _S111 - 0.19799999892711639f * _S110, _S113 * 0.048999998718500137f) + vec2<f32>((0.58099997043609619f * grove_0));
            var streak_2 : f32 = riverNoise_0(runnel_0 + vec2<f32>(0.24400000274181366f) * fissure_0);
            if((_S424 < 2.4800000190734863f))
            {
                twoSide_0 = ((f_0.optics_0.w) > 0.5f);
            }
            else
            {
                twoSide_0 = false;
            }
            if(twoSide_0)
            {
                fog_0 = mix(riverNoise_0(terrace_0 * vec2<f32>(5.4699997901916504f) + vec2<f32>(0.68000000715255737f) * runnel_0.yx + vec2<f32>((1.1200000047683716f * streak_2))), 0.5f, smoothstep(0.43700000643730164f, 2.4800000190734863f, _S424));
            }
            else
            {
                fog_0 = 0.5f;
            }
            var clusters_0 : f32 = grove_0 - 0.5f + 0.9100000262260437f * (fog_0 - 0.5f);
            var _S425 : f32 = fissure_0.y;
            var bed_0 : f32 = _S419 * 19.799999237060547f + 0.93000000715255737f * _S421 + 0.49000000953674316f * _S425 + 0.45199999213218689f * grove_0;
            var band_2 : f32 = (1.0f - smoothstep(0.017000000923871994f, 0.11699999868869781f, abs(fract(bed_0) - 0.5f))) * (1.0f - smoothstep(0.15999999642372131f, 0.68000000715255737f, (fwidth((bed_0)))));
            var _S426 : f32 = ng_1.z;
            var face_2 : f32 = 1.0f - smoothstep(0.039999999105930328f, 0.67000001668930054f, _S426);
            if(hilltop_0)
            {
                radius_4 = 1.0f;
            }
            else
            {
                radius_4 = smoothstep(0.23399999737739563f, 0.82999998331069946f, _S426 + 0.43000000715255737f * scatter_1 + 0.22699999809265137f * (_S418 - 0.5f) + 0.51999998092651367f * clusters_0);
            }
            var groove_0 : f32 = smoothstep(0.23000000417232513f, 0.43000000715255737f, _S425);
            var skin_0 : vec3<f32> = (vec3<f32>(0.41100001335144043f) * albedo_0 + vec3<f32>(0.58899998664855957f) * mix(mix(vec3<f32>(0.078000001609325409f, 0.094999998807907104f, 0.11599999666213989f), vec3<f32>(0.41600000858306885f, 0.33799999952316284f, 0.23299999535083771f), vec3<f32>(saturate(0.78100001811981201f - 0.61000001430511475f * groove_0 + 0.68000000715255737f * scatter_1))) * vec3<f32>((1.0f - face_2 * (0.17299999296665192f * band_2 + 0.14000000059604645f * groove_0 + 0.28600001335144043f * streak_2))), mix(vec3<f32>(0.0070000002160668373f, 0.046999998390674591f, 0.037000000476837158f), vec3<f32>(0.16300000250339508f, 0.29300001263618469f, 0.054000001400709152f), vec3<f32>(saturate(0.47999998927116394f + 0.73000001907348633f * scatter_1 - 0.23999999463558197f * face_2 + 0.70099997520446777f * clusters_0))), vec3<f32>(radius_4))) * vec3<f32>(max(0.5f, 1.0f + 0.56000000238418579f * clusters_0 + 0.46000000834465027f * face_2 * (0.5f - streak_2)));
            var nl_2 : f32 = saturate(dot(L_4, ng_1) + 0.081000000238418579f * (groove_0 - 0.40000000596046448f));
            hdr_2 = mix(skin_0 * vec3<f32>((1.0f + 0.30700001120567322f * scatter_1)) * (vec3<f32>(0.33399999141693115f, 0.4830000102519989f, 0.58399999141693115f) * vec3<f32>((0.64999997615814209f + 0.34999999403953552f * _S426)) + mix(vec3<f32>(1.6299999952316284f, 1.4409999847412109f, 1.1799999475479126f), vec3<f32>(1.4559999704360962f, 0.94199997186660767f, 0.5899999737739563f), vec3<f32>(f_0.effects_0.w)) * vec3<f32>((0.25999999046325684f + 0.74000000953674316f * shadow_1)) * vec3<f32>(nl_2)), skin_0 * vec3<f32>(0.052000001072883606f, 0.1120000034570694f, 0.24300000071525574f) * vec3<f32>((0.54000002145767212f + 0.46000000834465027f * nl_2)), vec3<f32>(dark_0));
        }
        else
        {
            if(kind_2 == u32(29))
            {
                var _S427 : vec3<f32> = vec3<f32>(t_2 * vec2<f32>(0.14900000393390656f), 5.0f);
                var lum_0 : f32 = (textureSample((low_1), (tri_0), ((_S427)).xy, i32(((_S427)).z))).x;
                var _S428 : vec3<f32> = vec3<f32>(t_2 * vec2<f32>(0.62000000476837158f), 0.0f);
                var leaf_3 : f32 = (textureSample((low_1), (tri_0), ((_S428)).xy, i32(((_S428)).z))).y;
                var coast_0 : f32 = smoothstep(77.0f, 96.0f, _S110);
                var high_0 : f32 = _S113 + 16.840000152587891f + 2.1099998950958252f * (leaf_3 - 0.33199998736381531f) + (lum_0 - 0.27399998903274536f);
                hdr_2 = mix(hdr_2 * vec3<f32>((0.47900000214576721f + lum_0 * 1.8400000333786011f + leaf_3 * 0.63300001621246338f)), vec3<f32>(0.057000000029802322f, 0.15099999308586121f, 0.17900000512599945f), vec3<f32>(0.40999999642372131f)) * vec3<f32>((0.54000002145767212f + 0.46000000834465027f * saturate(dot(N_1, L_4)))) * (vec3<f32>(1.0f) - vec3<f32>((coast_0 * (1.0f - smoothstep(0.17000000178813934f, 2.9600000381469727f, high_0)))) * vec3<f32>(0.47200000286102295f, 0.3580000102519989f, 0.20100000500679016f)) + vec3<f32>((coast_0 * (1.0f - smoothstep(0.20999999344348907f, 1.4299999475479126f, abs(high_0 - 2.1600000858306885f))))) * mix(vec3<f32>(0.075999997556209564f, 0.068999998271465302f, 0.057999998331069946f), vec3<f32>(0.0070000002160668373f, 0.013000000268220901f, 0.017999999225139618f), vec3<f32>(dark_0));
            }
        }
    }
    if(_S293)
    {
        if(((ng_1.y) < 0.0f))
        {
            rough_5 = 0.6600000262260437f;
        }
        else
        {
            rough_5 = 0.28700000047683716f;
        }
        hdr_2 = hdr_2 + albedo_0 * vec3<f32>(rough_5) * vec3<f32>((1.0f - 0.7070000171661377f * f_0.sunlight_0.w));
    }
    if(kind_2 == u32(34))
    {
        var rear_2 : bool = ((frag_2.local_0.y) < 0.0f);
        if(rear_2)
        {
            offset_5 = vec2<f32>(0.0f, 0.54900002479553223f);
        }
        else
        {
            offset_5 = vec2<f32>(-0.085000000894069672f, 0.54900002479553223f);
        }
        var extent_0 : vec2<f32>;
        if(rear_2)
        {
            extent_0 = vec2<f32>(0.24799999594688416f, 0.12099999934434891f);
        }
        else
        {
            extent_0 = vec2<f32>(0.31600001454353333f, 0.17700000107288361f);
        }
        var uv_5 : vec2<f32> = (frag_2.local_0.xz - offset_5) / extent_0;
        if(!rear_2)
        {
            uv_5[i32(0)] = - uv_5.x;
        }
        uv_5 = uv_5 * vec2<f32>((1.0f + 0.030999999493360519f * dot(uv_5, uv_5)));
        if(((frag_2.mark_0.z) > 0.89999997615814209f))
        {
            twoSide_0 = _S294 == 0.0f;
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            var _S429 : f32 = 0.013000000268220901f + 0.9869999885559082f * frag_2.mark_0.x;
            var _S430 : f32 = frag_2.mark_0.y;
            if((_S430 >= 0.0f))
            {
                var sweep_0 : f32 = (1.0f - smoothstep(0.0f, 0.31000000238418579f, abs(uv_5.y - (2.309999942779541f * _S430 - 1.1299999952316284f)))) * (1.0f - _S430);
                uv_5[i32(0)] = uv_5[i32(0)] + sweep_0 * (0.037999998778104782f + 0.072999998927116394f * sin(4.2199997901916504f + uv_5.y * 47.0f));
                fog_0 = sweep_0;
            }
            else
            {
                fog_0 = 0.0f;
            }
            var _S431 : f32 = fog_0;
            fog_0 = _S429;
            radius_4 = _S431;
        }
        else
        {
            fog_0 = 1.0f;
            radius_4 = 0.0f;
        }
        var scan_0 : f32 = uv_5.y * 72.0f;
        var mask_0 : f32 = 1.0f - smoothstep(fog_0, fog_0 + 0.057000000029802322f, abs(uv_5.y));
        hdr_2 = vec3<f32>(0.76800000667572021f, 0.90299999713897705f, 0.89200001955032349f) * vec3<f32>((0.018999999389052391f + dot((textureSample((moviePrint_1), (prints_0), (movieUV_0(uv_5 * vec2<f32>(1.6319999694824219f, 0.56300002336502075f) + vec2<f32>(-0.53149998188018799f, 2.2030000686645508f))))).xyz, vec3<f32>(0.29899999499320984f, 0.58700001239776611f, 0.11400000005960464f)) * 1.2400000095367432f)) * vec3<f32>((1.0f - (0.098999999463558197f + 0.072999998927116394f * cos(6.2831854820251465f * scan_0)) * (1.0f - smoothstep(0.15999999642372131f, 0.57999998331069946f, (fwidth((scan_0))))))) * vec3<f32>((1.0f - 0.36100000143051147f * smoothstep(0.67000001668930054f, 1.2899999618530273f, dot(uv_5, uv_5)))) * vec3<f32>(mask_0) * vec3<f32>((1.0f - 0.39399999380111694f * radius_4)) + vec3<f32>(0.38999998569488525f, 0.62000000476837158f, 0.56099998950958252f) * vec3<f32>(((1.0f - fog_0) * mask_0 + 0.16699999570846558f * radius_4)) + hdr_2 * vec3<f32>(0.097000002861022949f) + vec3<f32>(0.063000001013278961f, 0.1120000034570694f, 0.12300000339746475f) * vec3<f32>(pow(saturate(1.0f - dot(V_2, ng_1)), 2.5999999046325684f)) + vec3<f32>((0.13199999928474426f * pow(saturate(dot(reflect(- V_2, ng_1), normalize(vec3<f32>(-0.43000000715255737f, 0.31000000238418579f, 0.75f)))), 19.0f)));
    }
    else
    {
        if(kind_2 == u32(33))
        {
            if(((ng_1.y) < 0.0f))
            {
                transmission_0 = 1.0f;
            }
            else
            {
                transmission_0 = 0.62699997425079346f;
            }
            var _S432 : vec2<f32> = frag_2.local_0.xz;
            hdr_2 = hdr_2 * vec3<f32>(0.18700000643730164f) + (textureSample((moviePrint_1), (prints_0), (movieUV_0(_S432)))).xyz * vec3<f32>(transmission_0) * vec3<f32>(puppetShadow_0(_S432));
        }
        else
        {
            if(((f_0.projection_0.w) > 0.5f))
            {
                twoSide_0 = (_S110 < -0.92000001668930054f);
            }
            else
            {
                twoSide_0 = false;
            }
            if(twoSide_0)
            {
                twoSide_0 = (_S112 < 2.6110000610351562f);
            }
            else
            {
                twoSide_0 = false;
            }
            if(twoSide_0)
            {
                var nearLamp_0 : f32 = saturate(1.0f - length(vec3<f32>(-1.4910000562667847f, -3.9249999523162842f, 0.41999998688697815f) - frag_2.wp_0) / 0.9440000057220459f);
                var cabinet_0 : f32 = saturate(1.0f - length(frag_2.wp_0 - vec3<f32>(-0.52999997138977051f, -3.0360000133514404f, 2.1459999084472656f)) / 1.8309999704360962f);
                hdr_2 = hdr_2 + vec3<f32>(1.1599999666213989f, 0.61299997568130493f, 0.22100000083446503f) * vec3<f32>((nearLamp_0 * nearLamp_0 * 1.8799999952316284f + cabinet_0 * cabinet_0 * 1.0399999618530273f)) * (diff_1 + vec3<f32>(0.041000001132488251f)) + vec3<f32>(0.12399999797344208f, 0.082999996840953827f, 0.041999999433755875f) * diff_1 * vec3<f32>((saturate(1.0f - abs(_S110 + 2.5799999237060547f) / 1.6100000143051147f) * (1.0f - smoothstep(0.40000000596046448f, 1.5f, _S113)))) * vec3<f32>((1.0f - 0.70300000905990601f * dark_0));
            }
        }
    }
    if(((f_0.projection_0.z) > 0.0f))
    {
        var gate_0 : vec3<f32> = cinemaGate_0(frag_2.wp_0);
        var uv_6 : vec2<f32> = vec2<f32>(0.5f) + gate_0.xy * vec2<f32>(0.28209999203681946f, 0.5f);
        var gx_0 : vec2<f32> = dpdx(uv_6);
        var gy_0 : vec2<f32> = dpdy(uv_6);
        var _S433 : f32 = gate_0.z;
        if((_S433 > 0.0010000000474974513f))
        {
            var sepia_0 : f32 = dot(hdr_2, vec3<f32>(0.25999999046325684f, 0.63700002431869507f, 0.10300000011920929f));
            hdr_2 = mix(hdr_2, (textureSampleGrad((moviePrint_1), (prints_0), (uv_6), (gx_0), (gy_0))).xyz * vec3<f32>((0.34900000691413879f + 0.76899999380111694f * min(sepia_0, 1.559999942779541f))) * vec3<f32>((0.28600001335144043f + 0.71399998664855957f * saturate(- dot(ng_1.xy, f_0.projection_0.xy) + 0.46000000834465027f * ng_1.z))) + vec3<f32>(1.281999945640564f, 0.89200001955032349f, 0.53200000524520874f) * vec3<f32>((0.082000002264976501f + sepia_0 * 0.72600001096725464f)), vec3<f32>((_S433 * 0.8970000147819519f))) + vec3<f32>(0.34900000691413879f, 0.22100000083446503f, 0.10300000011920929f) * vec3<f32>(_S433) * vec3<f32>((1.0f - abs(dot(V_2, ng_1))));
        }
    }
    var _S434 : f32 = max(z_2 - 0.75f, 0.0f);
    var _S435 : bool = kind_2 == u32(4);
    if(_S435)
    {
        twoSide_0 = true;
    }
    else
    {
        twoSide_0 = kind_2 == u32(7);
    }
    if(twoSide_0)
    {
        var wall_2 : f32 = smoothstep(0.36000001430511475f, 2.7000000476837158f, _S110) * (1.0f - smoothstep(67.0f, 118.0f, _S110)) * (1.0f - f_0.sunlight_0.w) * smoothstep(0.56999999284744263f, 1.8700000047683716f, dot(hdr_2, vec3<f32>(0.23999999463558197f, 0.63999998569488525f, 0.11999999731779099f)));
        if(_S435)
        {
            rough_5 = 0.33000001311302185f;
        }
        else
        {
            rough_5 = 0.18999999761581421f;
        }
        hdr_2 = hdr_2 * (vec3<f32>(1.0f) - vec3<f32>((wall_2 * rough_5)) * vec3<f32>(0.97000002861022949f, 0.99000000953674316f, 1.0900000333786011f));
    }
    var _S436 : vec3<f32> = vec3<f32>(vec3<i32>(i32(1)));
    var hdr_17 : vec3<f32> = hdr_2 * mix(_S436, vec3<f32>(0.87999999523162842f, 0.56000000238418579f, 0.56000000238418579f), vec3<f32>(f_0.world_0.z));
    var anchorDepth_0 : f32 = length(f_0.eyeTan_0.xyz - f_0.anchor_0.xyz);
    var prominent_0 : f32 = smoothstep(12.0f, 51.0f, f_0.world_0.x);
    var dist_1 : f32 = subjectDistance_0(_S434, anchorDepth_0, prominent_0);
    if(_S383)
    {
        hdr_2 = hdr_17 * mix(_S436, vec3<f32>(0.67199999094009399f, 0.875f, 1.0219999551773071f), vec3<f32>(bay_0));
    }
    else
    {
        hdr_2 = hdr_17;
    }
    if(_S411)
    {
        hdr_2 = mix(hdr_2, min(hdr_2, vec3<f32>(3.0999999046325684f, 1.7300000190734863f, 0.75999999046325684f)), vec3<f32>((bay_0 * 0.75999999046325684f)));
    }
    var dist_2 : f32 = dist_1 * (1.0f - 0.61500000953674316f * f_0.effects_0.w);
    var density_1 : f32 = 0.0031099999323487282f - 0.00177800003439188f * smoothstep(1.0f, 18.0f, f_0.world_0.x);
    var fog_1 : f32 = 1.0f - exp(- dist_2 * density_1);
    var fog_2 : f32 = fog_1 + (0.22200000286102295f - 0.15600000321865082f * bay_0) * smoothstep(169.0f, 371.0f, dist_2) * (1.0f - fog_1);
    if(_S383)
    {
        fog_0 = max(fog_2 * (1.0f - bay_0 * (1.0f - dark_0) * (0.31799998879432678f + 0.18400000035762787f * (1.0f - smoothstep(107.0f, 292.0f, dist_2)))), 0.92000001668930054f * smoothstep(237.0f, 497.0f, dist_2));
    }
    else
    {
        fog_0 = fog_2;
    }
    if(bankCloud_0)
    {
        fog_0 = fog_0 * 0.44800001382827759f;
    }
    if(limestone_0)
    {
        twoSide_0 = true;
    }
    else
    {
        twoSide_0 = hilltop_0;
    }
    if(twoSide_0)
    {
        var lowBank_0 : f32 = 1.0f - smoothstep(0.079999998211860657f, 0.61000001430511475f, frag_2.local_0.z);
        var fog_3 : f32 = fog_0 * (0.51700001955032349f + 0.28400000929832458f * lowBank_0 + 0.21699999272823334f * smoothstep(322.0f, 922.0f, dist_2));
        fog_0 = fog_3 + 0.098999999463558197f * lowBank_0 * (1.0f - fog_3);
    }
    var _S437 : f32 = 1.0f - dark_0;
    var valley_1 : f32 = _S437 * (1.0f - bay_0) * smoothstep(-0.20000000298023224f, 5.0f, _S110);
    var fog_4 : f32 = fog_0 * (1.0f - 0.18999999761581421f * valley_1 * (1.0f - smoothstep(94.0f, 218.0f, dist_2)));
    var behind_3 : f32 = z_2 - anchorDepth_0;
    if((behind_3 > 136.0f))
    {
        twoSide_0 = _S305;
    }
    else
    {
        twoSide_0 = false;
    }
    if(twoSide_0)
    {
        twoSide_0 = kind_2 != u32(17);
    }
    else
    {
        twoSide_0 = false;
    }
    if(twoSide_0)
    {
        twoSide_0 = kind_2 != u32(18);
    }
    else
    {
        twoSide_0 = false;
    }
    if(twoSide_0)
    {
        twoSide_0 = kind_2 != u32(24);
    }
    else
    {
        twoSide_0 = false;
    }
    if(twoSide_0)
    {
        var street_1 : f32 = smoothstep(0.0f, 1.5f, min(f_0.eyeTan_0.y, f_0.anchor_0.y - 1.3500000238418579f)) * (1.0f - smoothstep(90.0f, 179.0f, f_0.anchor_0.y)) * (1.0f - prominent_0);
        var bank_0 : f32 = smoothstep(136.0f, 410.0f, behind_3) * (1.0f - smoothstep(545.0f, 670.0f, behind_3));
        var fog_5 : f32 = fog_4 - 170.0f * density_1 * street_1 * _S437 * bank_0 * fog_4 * (1.0f - fog_4);
        if((street_1 > 0.0f))
        {
            twoSide_0 = (dark_0 < 1.0f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            twoSide_0 = (_S110 > 295.0f);
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            if(kind_2 == u32(5))
            {
                twoSide_0 = true;
            }
            else
            {
                twoSide_0 = kind_2 == u32(13);
            }
        }
        else
        {
            twoSide_0 = false;
        }
        if(twoSide_0)
        {
            var tower_0 : bool = kind_2 == u32(5);
            if(tower_0)
            {
                offset_5 = vec2<f32>(abs(_S111 - 30.0f) - 77.5f, _S110 - 311.20001220703125f);
            }
            else
            {
                offset_5 = frag_2.wp_0.xy - vec2<f32>(0.0f, 535.0f);
            }
            if(tower_0)
            {
                radius_4 = 9.5f;
            }
            else
            {
                radius_4 = 27.0f;
            }
            var coat_2 : vec3<f32> = saturate(c_0);
            var coat_3 : vec3<f32> = coat_2 * coat_2;
            var grey_0 : f32 = dot(coat_3, vec3<f32>(0.25999999046325684f, 0.62000000476837158f, 0.11999999731779099f));
            hdr_2 = hdr_2 + (coat_3 - vec3<f32>(grey_0)) * vec3<f32>((0.68000000715255737f * (street_1 * bank_0 * (1.0f - smoothstep(radius_4 * radius_4, 1.8799999952316284f * radius_4 * radius_4, dot(offset_5, offset_5))) * smoothstep(-16.399999618530273f, -13.600000381469727f, _S113) * _S437 * smoothstep(0.11500000208616257f, 0.54000002145767212f, 2.0f * z_2 * f_0.eyeTan_0.w * f_0.size_0.w)) * clamp(min(hdr_2.x, min(hdr_2.y, hdr_2.z)), 0.0f, 0.24500000476837158f) / max(0.15399999916553497f, grey_0)));
        }
        fog_0 = fog_5;
    }
    else
    {
        fog_0 = fog_4;
    }
    if(_S383)
    {
        horizon_0 = vec3<f32>(0.17900000512599945f, 0.34900000691413879f, 0.42899999022483826f);
    }
    else
    {
        horizon_0 = mix(vec3<f32>(0.40099999308586121f, 0.61799997091293335f, 0.85900002717971802f), vec3<f32>(0.30199998617172241f, 0.5350000262260437f, 0.78200000524520874f), vec3<f32>(valley_1));
    }
    if(_S383)
    {
        haze_0 = vec3<f32>(0.26600000262260437f, 0.41100001335144043f, 0.45300000905990601f);
    }
    else
    {
        haze_0 = vec3<f32>(0.37900000810623169f, 0.45600000023841858f, 0.54500001668930054f);
    }
    var horizon_1 : vec3<f32> = mix(horizon_0, haze_0, vec3<f32>(f_0.effects_0.w));
    if(_S411)
    {
        fog_0 = fog_0 * (1.0f - 0.44999998807907104f * f_0.effects_0.w);
    }
    if(limestone_0)
    {
        twoSide_0 = true;
    }
    else
    {
        twoSide_0 = hilltop_0;
    }
    if(twoSide_0)
    {
        horizon_0 = mix(horizon_1, vec3<f32>(0.13899999856948853f, 0.31499999761581421f, 0.37900000810623169f), vec3<f32>(0.63999998569488525f));
    }
    else
    {
        horizon_0 = horizon_1;
    }
    var _S438 : vec3<f32> = vec3<f32>(outer_1);
    var _S439 : vec3<f32> = mix(mix(vec3<f32>(0.98000001907348633f, 0.73000001907348633f, 0.51999998092651367f), horizon_0, _S438), mix(vec3<f32>(0.059999998658895493f, 0.02199999988079071f, 0.008999999612569809f), vec3<f32>(0.018999999389052391f, 0.032999999821186066f, 0.079000003635883331f), _S438), vec3<f32>(dark_0));
    if((frag_2.mark_0.z) == -2.0f)
    {
        twoSide_0 = _S294 == 0.0f;
    }
    else
    {
        twoSide_0 = false;
    }
    if(twoSide_0)
    {
        var emulsion_0 : vec3<f32> = c_0 * c_0;
        hdr_2 = mix(vec3<f32>(0.061999998986721039f) * hdr_2 + vec3<f32>(0.21799999475479126f) * vec3<f32>(0.77999997138977051f, 0.8529999852180481f, 0.72000002861022949f), vec3<f32>(0.12700000405311584f) * hdr_2 + vec3<f32>(0.41100001335144043f) * mix(vec3<f32>(dot(emulsion_0, vec3<f32>(0.27000001072883606f, 0.61000001430511475f, 0.11999999731779099f))) * vec3<f32>(0.95999997854232788f, 0.85000002384185791f, 0.63999998569488525f), emulsion_0, vec3<f32>(0.75f)), vec3<f32>(frag_2.mark_0.x)) + vec3<f32>((0.1080000028014183f * frag_2.mark_0.y)) * vec3<f32>(1.0f, 0.88200002908706665f, 0.54000002145767212f);
    }
    if(kind_2 == u32(22))
    {
        twoSide_0 = (((frag_2.params_4) >> (u32(24)))) == u32(220);
    }
    else
    {
        twoSide_0 = false;
    }
    if(twoSide_0)
    {
        var rim_4 : f32 = 1.0f - saturate(abs(dot(ng_1, V_2)));
        hdr_2 = hdr_2 + vec3<f32>((0.085000000894069672f + 0.12300000339746475f * rim_4 * rim_4)) * vec3<f32>(1.0f, 0.90200001001358032f, 0.75199997425079346f) * vec3<f32>(ao_4) * vec3<f32>(ao_4) * vec3<f32>((1.0f - 0.50999999046325684f * f_0.sunlight_0.w));
    }
    if(((f_0.atmosphere_0.x) > 0.5f))
    {
        var stage_0 : vec3<f32> = f_0.atmosphere_0.yzw;
        var room_4 : f32 = floor((f_0.anchor_0.y - 9.0f) / 12.0f);
        var local_3 : f32 = 1.0f - smoothstep(5.429999828338623f, 7.0300002098083496f, abs(_S110 - 15.0f - 12.0f * room_4));
        var shade_1 : f32 = stage_0.x;
        var depth_2 : f32 = stage_0.y;
        var lightsOut_0 : f32 = stage_0.z * local_3;
        var hero_0 : f32 = 1.0f - smoothstep(0.56999999284744263f, 1.5210000276565552f, length(frag_2.wp_0 - f_0.anchor_0.xyz) / max(0.23100000619888306f, f_0.anchor_0.w));
        if(kind_2 == u32(18))
        {
            twoSide_0 = true;
        }
        else
        {
            twoSide_0 = kind_2 == u32(24);
        }
        if(twoSide_0)
        {
            glow_0 = true;
        }
        else
        {
            glow_0 = _S411;
        }
        if(!glow_0)
        {
            var _S440 : f32 = ng_1.z;
            var _S441 : vec3<f32> = vec3<f32>(1.0f);
            var glassEdge_0 : f32 = 1.0f - saturate(abs(dot(ng_1, V_2)));
            var _S442 : vec3<f32> = vec3<f32>((glassEdge_0 * glassEdge_0 * saturate(0.28999999165534973f + _S440 + 0.28999999165534973f * abs(ng_1.x))));
            var _S443 : f32 = 1.0f - depth_2;
            var hdr_18 : vec3<f32> = (hdr_2 * mix(_S436, vec3<f32>(0.20600000023841858f, 0.33799999952316284f, 0.46399998664855957f), vec3<f32>((lightsOut_0 * (1.0f - 0.56000000238418579f * hero_0)))) + vec3<f32>((shade_1 * saturate(0.82999998331069946f - 0.11699999868869781f * _S113 - 0.28400000929832458f * _S440))) * c_1 * c_1 * vec3<f32>(0.16699999570846558f, 0.1080000028014183f, 0.064999997615814209f) * vec3<f32>((1.0f - lightsOut_0 * 0.75999999046325684f))) * (_S441 - vec3<f32>(shade_1) * vec3<f32>(0.086000002920627594f, 0.057999998331069946f, 0.012000000104308128f)) * (_S441 - vec3<f32>(((0.34400001168251038f * ((1.0f - smoothstep(0.016000000759959221f, 1.2799999713897705f, _S113)) * max(1.0f - smoothstep(0.017999999225139618f, 0.92299997806549072f, 4.9279999732971191f - _S112), smoothstep(1.6100000143051147f, 2.1099998950958252f, _S112) * (1.0f - saturate(1.0f - smoothstep(5.0999999046325684f, 5.9099998474121094f, abs(fract((_S110 - 9.0f) / 12.0f) - 0.5f) * 12.0f) + 0.0010000000474974513f)))) + 0.15700000524520874f * smoothstep(2.1099998950958252f, 4.7699999809265137f, _S113)) * (1.0f - 0.68000000715255737f * hero_0) * (1.0f - smoothstep(4.9699997901916504f, 5.619999885559082f, _S112)))) * vec3<f32>(0.86000001430511475f, 0.99000000953674316f, 1.0900000333786011f)) + _S442 * vec3<f32>(0.092000000178813934f, 0.075999997556209564f, 0.048999998718500137f) * vec3<f32>(ao_4) * vec3<f32>((0.30000001192092896f + hero_0 * 0.76999998092651367f)) * vec3<f32>((1.0f - lightsOut_0)) * vec3<f32>(local_3) * vec3<f32>(_S443);
            if((_S440 > 0.95999997854232788f))
            {
                twoSide_0 = (_S113 < 0.013000000268220901f);
            }
            else
            {
                twoSide_0 = false;
            }
            if(twoSide_0)
            {
                hdr_2 = hdr_18 * vec3<f32>((1.0f - 0.17900000512599945f * ((1.0f - smoothstep(0.028000000864267349f, 0.11100000143051147f, abs(_S112 - 1.281999945640564f))) * _S443)));
            }
            else
            {
                hdr_2 = hdr_18;
            }
            if((depth_2 > 0.0010000000474974513f))
            {
                var now_0 : f32 = f_0.rightTime_0.w;
                var card_0 : vec2<f32> = frag_2.wp_0.xy + vec2<f32>(0.39399999380111694f, -0.28499999642372131f) * vec2<f32>(_S113);
                var bend_2 : vec2<f32> = sin(card_0.yx * vec2<f32>(1.9700000286102295f, 1.4099999666213989f) + vec2<f32>(now_0 * 0.74000000953674316f, - now_0 * 0.61699998378753662f));
                var pos_0 : vec2<f32> = card_0 + vec2<f32>(0.17299999296665192f) * bend_2;
                var waves_1 : vec4<f32> = cos(vec4<f32>(pos_0.x) * vec4<f32>(6.6100001335144043f, -2.0769999027252197f, 3.6949999332427979f, 10.409999847412109f) + vec4<f32>(pos_0.y) * vec4<f32>(1.8739999532699585f, 5.6770000457763672f, -6.9099998474121094f, 8.0249996185302734f) + vec4<f32>(now_0) * vec4<f32>(0.87999999523162842f, 0.58700001239776611f, 0.65700000524520874f, -1.1419999599456787f)) * vec4<f32>(0.83600002527236938f, 0.67400002479553223f, 0.61900001764297485f, 0.34999999403953552f);
                var xx_0 : f32 = dot(waves_1, vec4<f32>(0.92599999904632568f, 0.11800000071525574f, 0.22200000286102295f, 0.62699997425079346f));
                var xy_0 : f32 = dot(waves_1, vec4<f32>(0.26199999451637268f, -0.32300001382827759f, -0.41600000858306885f, 0.48399999737739563f));
                var fold_1 : f32 = abs((1.0f + xx_0) * (1.0f + (dot(waves_1, vec4<f32>(1.0f)) - xx_0)) - xy_0 * xy_0);
                var _S444 : f32 = min(0.33899998664855957f, 7.820000171661377f * max(length(dp1_1), length(dp2_1)));
                var width_5 : f32 = 0.14200000464916229f + _S444;
                var _S445 : f32 = width_5 * width_5;
                var _S446 : f32 = bend_2.x;
                var _S447 : f32 = bend_2.y;
                var pulse_1 : f32 = smoothstep(-0.23000000417232513f, 0.92000001668930054f, _S446 * 0.68999999761581421f + _S447 * 0.40999999642372131f);
                var _S448 : f32 = card_0.x;
                var _S449 : f32 = card_0.y;
                var shaft_2 : f32 = smoothstep(0.31000000238418579f, 0.95999997854232788f, sin(_S448 * 2.1700000762939453f + _S449 * 0.66699999570846558f + _S446 * 0.32699999213218689f + now_0 * 0.2800000011920929f) * 0.73400002717971802f + 0.37900000810623169f * _S447);
                var _S450 : vec3<f32> = vec3<f32>((_S445 / (_S445 + fold_1 * fold_1) * (0.17399999499320984f / (0.13500000536441803f + _S444)) * saturate(0.3580000102519989f + 0.55400002002716064f * _S440) * (1.0f - smoothstep(5.3299999237060547f, 16.0f, dist_2))));
                hdr_2 = hdr_2 * mix(_S436, vec3<f32>(0.75900000333786011f, 0.94700002670288086f, 1.0349999666213989f) * vec3<f32>(((0.75999999046325684f + 0.28999999165534973f * pulse_1 + 0.17000000178813934f * shaft_2) * (1.0f + 0.067000001668930054f * sin(_S449 * 19.799999237060547f + _S446 * 2.1400001049041748f + _S448 * 5.370999813079834f) * ((1.0f - smoothstep(0.008999999612569809f, 0.046000000089406967f, _S113)) * saturate(_S440)) * (0.31000000238418579f + 0.68999999761581421f * pulse_1)) * (1.0f - 0.25f * smoothstep(0.97000002861022949f, 3.8399999141693115f, _S112)))) + _S450 * vec3<f32>(0.56999999284744263f, 0.93199998140335083f, 0.78899997472763062f) * vec3<f32>((0.55000001192092896f + 0.57099997997283936f * shaft_2 + 0.14699999988079071f * pulse_1)), vec3<f32>((depth_2 * (1.0f - 0.57999998331069946f * hero_0)))) + vec3<f32>(depth_2) * (vec3<f32>(0.075999997556209564f, 0.34299999475479126f, 0.4699999988079071f) * _S442 * vec3<f32>(0.37000000476837158f) + vec3<f32>(0.052000001072883606f, 0.1120000034570694f, 0.092000000178813934f) * _S450);
            }
        }
        var _S451 : vec3<f32> = vec3<f32>(depth_2);
        var haze_1 : vec3<f32> = mix(mix(mix(vec3<f32>(0.69199997186660767f, 0.74299997091293335f, 0.71700000762939453f), vec3<f32>(0.24099999666213989f, 0.35400000214576721f, 0.41699999570846558f), vec3<f32>(shade_1)), vec3<f32>(0.076999999582767487f, 0.14300000667572021f, 0.21299999952316284f), vec3<f32>((lightsOut_0 * (1.0f - 0.34700000286102295f * (1.0f - smoothstep(0.0f, 2.4300000667572021f, abs(_S110 - 20.829999923706055f - room_4 * 12.0f))))))), mix(vec3<f32>(0.014999999664723873f, 0.11599999666213989f, 0.20600000023841858f), vec3<f32>(0.057000000029802322f, 0.35199999809265137f, 0.36700001358985901f), vec3<f32>(smoothstep(-0.15299999713897705f, 3.4600000381469727f, _S113))), _S451);
        var air_1 : f32 = smoothstep(0.18999999761581421f, 17.600000381469727f, max(z_2 - 0.34999999403953552f, 0.0f)) * (0.11500000208616257f + shade_1 * 0.19799999892711639f + lightsOut_0 * 0.20200000703334808f);
        var wash_0 : f32 = 1.0f - exp(- max(0.0f, z_2 - 1.1599999666213989f) * 0.11400000005960464f);
        if((depth_2 > 0.0099999997764825821f))
        {
            haze_0 = haze_1 + vec3<f32>(0.061000000685453415f, 0.14300000667572021f, 0.1379999965429306f) * vec3<f32>((smoothstep(0.43000000715255737f, 0.93999999761581421f, sin((_S111 + 0.38199999928474426f * _S113) * 2.4700000286102295f + 0.78700000047683716f * _S110 + 0.22699999809265137f * f_0.rightTime_0.w)) * smoothstep(0.21299999952316284f, 2.309999942779541f, _S113))) * _S451;
        }
        else
        {
            haze_0 = haze_1;
        }
        var fog_6 : f32 = saturate(mix(air_1, wash_0, depth_2)) * (1.0f - 0.79000002145767212f * hero_0);
        if(glow_0)
        {
            fog_0 = fog_6 * 0.61400002241134644f;
        }
        else
        {
            fog_0 = fog_6;
        }
    }
    else
    {
        haze_0 = _S439;
    }
    var o_0 : Pixel_0;
    o_0.hdr_1 = vec4<f32>(max(mix(hdr_2, haze_0, vec3<f32>(fog_0)), vec3<f32>(9.9999997473787516e-05f)), lensDepth_0(z_2));
    o_0.aux_0 = vec4<f32>(ng_1, z_2);
    return o_0;
}

struct pixelInput_0
{
    @location(0) wp_1 : vec3<f32>,
    @location(1) normal_1 : vec3<f32>,
    @location(2) uv_7 : vec2<f32>,
    @location(3) color_1 : vec4<f32>,
    @location(4) local_4 : vec4<f32>,
    @interpolate(flat) @location(5) params_6 : u32,
    @interpolate(flat) @location(6) cut_1 : f32,
    @interpolate(flat) @location(7) mark_2 : vec4<f32>,
};

@fragment
fn shadePlain( _S452 : pixelInput_0, @builtin(position) p_17 : vec4<f32>) -> Pixel_0
{
    var _S453 : Out_0 = Out_0( p_17, _S452.wp_1, _S452.normal_1, _S452.uv_7, _S452.color_1, _S452.local_4, _S452.params_6, _S452.cut_1, _S452.mark_2 );
    return paintTown_0(_S453, hi_0, hn_0, low_0, ln_0, closeMap_0, cityMap_0, movers_0, streetMap_0, skyMap_0, letters_0, mirror_0, poster_0, moviePrint_0);
}

