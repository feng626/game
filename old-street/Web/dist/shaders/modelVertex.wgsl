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
struct Vertex_0
{
     p_0 : vec3<f32>,
     n_0 : vec3<f32>,
     uv_0 : vec2<f32>,
     color_0 : u32,
     params_0 : u32,
};

fn Vertex_x24init_0( p_1 : vec3<f32>,  n_1 : vec3<f32>,  uv_1 : vec2<f32>,  color_1 : u32,  params_1 : u32) -> Vertex_0
{
    var _S1 : Vertex_0;
    _S1.p_0 = p_1;
    _S1.n_0 = n_1;
    _S1.uv_0 = uv_1;
    _S1.color_0 = color_1;
    _S1.params_0 = params_1;
    return _S1;
}

struct Instance_0
{
     matrix_0 : mat4x4<f32>,
     tint_0 : vec4<f32>,
     mark_0 : vec4<f32>,
};

fn Instance_x24init_0( matrix_1 : mat4x4<f32>,  tint_1 : vec4<f32>,  mark_1 : vec4<f32>) -> Instance_0
{
    var _S2 : Instance_0;
    _S2.matrix_0 = matrix_1;
    _S2.tint_0 = tint_1;
    _S2.mark_0 = mark_1;
    return _S2;
}

fn springSheet_0( xy_0 : vec2<f32>,  slide_0 : f32,  impact_0 : vec4<f32>) -> f32
{
    const _S3 : vec2<f32> = vec2<f32>(0.82400000095367432f, 1.1089999675750732f);
    var uv_2 : vec2<f32> = xy_0 / _S3;
    var _S4 : f32 = uv_2.y;
    var fold_0 : f32 = 0.048000000417232513f * (1.0f - slide_0) * sin(15.708000183105469f * (_S4 + 1.0f)) * sqrt(max(0.0f, 1.0f - _S4 * _S4));
    var _S5 : f32 = impact_0.x;
    var _S6 : bool;
    if((_S5 < 0.0f))
    {
        _S6 = true;
    }
    else
    {
        _S6 = (_S5 > 1.628000020980835f);
    }
    if(_S6)
    {
        return fold_0;
    }
    var radius_0 : f32 = length((uv_2 - impact_0.yz) * _S3);
    var _S7 : f32 = max(0.0f, _S5 - 0.097999997437000275f * radius_0);
    var _S8 : f32 = uv_2.x;
    return fold_0 - impact_0.w * ((1.0f - smoothstep(0.87699997425079346f, 1.0800000429153442f, abs(_S8))) * (1.0f - smoothstep(0.91100001335144043f, 1.0789999961853027f, abs(_S4)))) * (sin(26.927940368652344f * _S7) * exp(-6.2270002365112305f * max(0.0f, _S7 - 0.1166670024394989f)) * (0.2460000067949295f + 0.75400000810623169f * exp(- radius_0 * radius_0 * 2.3459999561309814f)) + 0.15000000596046448f * (sin(31.0f * _S7 + 5.570000171661377f * _S8) * smoothstep(0.071000002324581146f, 0.31000000238418579f, _S7) * exp(-4.309999942779541f * _S7)));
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
            var a_0 : vec2<f32> = heading_0 / vec2<f32>(force_0);
            var b_0 : vec2<f32> = vec2<f32>(a_0.y, - a_0.x);
            var side_0 : f32 = dot(delta_0, b_0);
            var aft_0 : f32 = 0.43299999833106995f - dot(delta_0, a_0);
            var offset_0 : f32 = (abs(side_0) - (0.092000000178813934f + 0.21299999952316284f * aft_0 + 0.090000003576278687f * smoothstep(0.0f, 0.3529999852180481f, aft_0))) / (0.043999999761581421f + 0.065999999642372131f * saturate(aft_0));
            var hold_0 : f32 = smoothstep(-0.076999999582767487f, 0.14599999785423279f, aft_0) * (1.0f - smoothstep(0.54000002145767212f, 2.3580000400543213f, aft_0)) * force_0;
            var _S9 : f32 = max(0.0f, 1.0f - abs(offset_0));
            var _S10 : f32 = offset_0 + 1.2380000352859497f;
            var _S11 : f32 = max(0.0f, 1.0f - abs(_S10) * 1.2619999647140503f);
            var _S12 : vec2<f32> = wake_0.xy + (b_0 * vec2<f32>(f32((i32(sign((side_0)))))) + a_0 * vec2<f32>(0.23000000417232513f)) * vec2<f32>(hold_0) * vec2<f32>((_S9 * offset_0 * 0.86400002241134644f + _S11 * _S10 * 0.33700001239776611f));
            wake_0.x = _S12.x;
            wake_0.y = _S12.y;
            var phase_0 : f32 = 39.0f * aft_0 - 6.9000000953674316f * f_0.rightTime_0.w + side_0 * 1.9700000286102295f;
            var ripple_1 : f32 = sin(phase_0 + 2.3299999237060547f * offset_0) + 0.52999997138977051f * sin(0.47900000214576721f * phase_0 - offset_0 * 3.4900000095367432f);
            var track_0 : f32 = offset_0 - 0.16899999976158142f * ripple_1;
            wake_0[i32(2)] = wake_0[i32(2)] + hold_0 * (max(0.0f, 1.0f - abs(track_0)) * (0.85699999332427979f + 0.22200000286102295f * ripple_1) + 0.42300000786781311f * max(0.0f, 1.0f - abs(track_0 + 1.246999979019165f) * 1.5740000009536743f) + (1.0f - smoothstep(0.0099999997764825821f, 0.10700000077486038f + 0.16500000655651093f * max(0.0f, aft_0 - 0.81699997186660767f), abs(side_0 + 0.023000000044703484f * ripple_1))) * (smoothstep(0.76999998092651367f, 1.0900000333786011f, aft_0) * (0.42599999904632568f + 0.14399999380111694f * ripple_1)));
            wake_0[i32(3)] = wake_0[i32(3)] + hold_0 * range_0 * (0.013399999588727951f * _S9 + 0.0052000000141561031f * _S11);
        }
    }
    if(((f_0.waterRing_0.w) > 0.0f))
    {
        var q_0 : vec2<f32> = at_0 - f_0.waterRing_0.xy;
        var r_0 : f32 = f_0.waterRing_0.z;
        var width_0 : f32 = clamp(0.12099999934434891f * r_0, 0.56999999284744263f, 7.6399998664855957f);
        var _S13 : f32 = r_0 + width_0;
        if(((dot(q_0, q_0)) < (_S13 * _S13)))
        {
            var _S14 : f32 = max(0.0010000000474974513f, length(q_0));
            var delta_1 : f32 = (_S14 - r_0) / width_0;
            var k_0 : f32 = f_0.waterRing_0.w * max(0.0f, 1.0f - abs(delta_1));
            var _S15 : f32 = delta_1 + 1.6519999504089355f;
            var inner_0 : f32 = f_0.waterRing_0.w * max(0.0f, 1.0f - abs(_S15));
            var _S16 : vec2<f32> = wake_0.xy + q_0 / vec2<f32>(_S14) * vec2<f32>((k_0 * delta_1 + inner_0 * _S15 * 0.41800001263618469f));
            wake_0.x = _S16.x;
            wake_0.y = _S16.y;
            wake_0[i32(2)] = wake_0[i32(2)] + (k_0 + inner_0 * 0.43700000643730164f);
            wake_0[i32(3)] = wake_0[i32(3)] + width_0 * (0.24899999797344208f * k_0 + 0.098999999463558197f * inner_0);
        }
    }
    return wake_0;
}

fn vertexPosition_0( v_0 : Vertex_0,  i_0 : Instance_0) -> vec3<f32>
{
    var p_2 : vec3<f32> = (((i_0.matrix_0) * (vec4<f32>(v_0.p_0, 1.0f)))).xyz;
    var _S17 : f32 = i_0.mark_0.z;
    var _S18 : bool;
    if((_S17 < -4.0f))
    {
        _S18 = (i_0.mark_0.w) == 0.0f;
    }
    else
    {
        _S18 = false;
    }
    if(_S18)
    {
        p_2[i32(1)] = p_2[i32(1)] - i_0.mark_0.x * (1.0f - abs(fract(0.5f * ((i_0.mark_0.y - v_0.p_0.z) * - _S17)) * 2.0f - 1.0f));
    }
    var _S19 : u32 = ((v_0.params_0) & (u32(255)));
    if(_S19 == u32(36))
    {
        p_2[i32(2)] = p_2[i32(2)] + springSheet_0(v_0.p_0.xy, i_0.matrix_0[i32(1)].y, i_0.mark_0);
    }
    if(_S19 == u32(17))
    {
        _S18 = true;
    }
    else
    {
        _S18 = _S19 == u32(30);
    }
    if(_S18)
    {
        var _S20 : vec2<f32> = p_2.xz + vec2<f32>(saturate((p_2.z + 0.14499999582767487f * p_2.y - 0.30000001192092896f) * 0.34000000357627869f)) * vec2<f32>(0.017999999225139618f, 0.0080000003799796104f) * vec2<f32>(sin(f_0.rightTime_0.w * 1.4299999475479126f + p_2.y * 2.0999999046325684f + p_2.x * 0.8399999737739563f + p_2.z * 1.440000057220459f));
        p_2.x = _S20.x;
        p_2.z = _S20.y;
    }
    if(_S19 == u32(26))
    {
        var t_0 : f32 = f_0.rightTime_0.w;
        var _S21 : f32 = p_2[i32(2)] + (0.030999999493360519f * sin(p_2.y * 0.4699999988079071f + t_0 * 1.5499999523162842f + p_2.x * 0.55000001192092896f) + 0.043999999761581421f * sin(p_2.y * 0.94099998474121094f + p_2.x * 0.12999999523162842f - t_0 * 0.9100000262260437f));
        p_2[i32(2)] = _S21;
        p_2[i32(2)] = _S21 + boatWater_0(p_2.xy).w;
    }
    return p_2;
}

fn sodaGlass_0( params_2 : u32) -> bool
{
    return ((params_2 & (u32(16777215)))) == u32(668944);
}

struct Out_0
{
    @builtin(position) p_3 : vec4<f32>,
    @location(0) wp_0 : vec3<f32>,
    @location(1) normal_0 : vec3<f32>,
    @location(2) uv_3 : vec2<f32>,
    @location(3) color_2 : vec4<f32>,
    @location(4) local_0 : vec4<f32>,
    @interpolate(flat) @location(5) params_3 : u32,
    @interpolate(flat) @location(6) cut_0 : f32,
    @interpolate(flat) @location(7) mark_2 : vec4<f32>,
};

struct vertexInput_0
{
    @location(9) p_4 : vec3<f32>,
    @location(10) n_2 : vec3<f32>,
    @location(0) uv_4 : vec2<f32>,
    @interpolate(flat) @location(1) color_3 : u32,
    @interpolate(flat) @location(2) params_4 : u32,
    @location(3) c0_0 : vec4<f32>,
    @location(4) c1_0 : vec4<f32>,
    @location(5) c2_0 : vec4<f32>,
    @location(6) c3_0 : vec4<f32>,
    @location(7) tint_2 : vec4<f32>,
    @location(8) mark_3 : vec4<f32>,
};

@vertex
fn modelVertex( _S22 : vertexInput_0) -> Out_0
{
    var v_1 : Vertex_0 = Vertex_x24init_0(_S22.p_4, _S22.n_2, _S22.uv_4, _S22.color_3, _S22.params_4);
    var m_0 : Instance_0 = Instance_x24init_0(mat4x4<f32>(_S22.c0_0, _S22.c1_0, _S22.c2_0, _S22.c3_0), _S22.tint_2, _S22.mark_3);
    var o_0 : Out_0;
    var _S23 : vec3<f32> = vertexPosition_0(v_1, m_0);
    o_0.wp_0 = _S23;
    o_0.p_3 = (((mat4x4<f32>(f_0.camera_0.data_0[i32(0)][i32(0)], f_0.camera_0.data_0[i32(0)][i32(1)], f_0.camera_0.data_0[i32(0)][i32(2)], f_0.camera_0.data_0[i32(0)][i32(3)], f_0.camera_0.data_0[i32(1)][i32(0)], f_0.camera_0.data_0[i32(1)][i32(1)], f_0.camera_0.data_0[i32(1)][i32(2)], f_0.camera_0.data_0[i32(1)][i32(3)], f_0.camera_0.data_0[i32(2)][i32(0)], f_0.camera_0.data_0[i32(2)][i32(1)], f_0.camera_0.data_0[i32(2)][i32(2)], f_0.camera_0.data_0[i32(2)][i32(3)], f_0.camera_0.data_0[i32(3)][i32(0)], f_0.camera_0.data_0[i32(3)][i32(1)], f_0.camera_0.data_0[i32(3)][i32(2)], f_0.camera_0.data_0[i32(3)][i32(3)])) * (vec4<f32>(_S23, 1.0f))));
    var u_0 : vec3<f32> = m_0.matrix_0[i32(0)].xyz;
    var w_0 : vec3<f32> = m_0.matrix_0[i32(1)].xyz;
    var h_0 : vec3<f32> = m_0.matrix_0[i32(2)].xyz;
    var _S24 : f32 = m_0.mark_0.z;
    var bottle_0 : bool;
    if((_S24 < -4.0f))
    {
        bottle_0 = (m_0.mark_0.w) == 0.0f;
    }
    else
    {
        bottle_0 = false;
    }
    var _S25 : f32;
    if(bottle_0)
    {
        var _S26 : f32 = m_0.mark_0.x * _S24;
        if(((fract(0.5f * ((m_0.mark_0.y - v_1.p_0.z) * - _S24))) > 0.5f))
        {
            _S25 = 1.0f;
        }
        else
        {
            _S25 = -1.0f;
        }
        h_0[i32(1)] = h_0[i32(1)] + _S26 * _S25;
    }
    var c_0 : vec3<f32> = cross(w_0, h_0);
    var n_3 : vec3<f32> = c_0 * vec3<f32>(v_1.n_0.x) + cross(h_0, u_0) * vec3<f32>(v_1.n_0.y) + cross(u_0, w_0) * vec3<f32>(v_1.n_0.z);
    var _S27 : vec3<f32> = n_3 * vec3<f32>(inverseSqrt(max(9.99999988726602268e-27f, dot(n_3, n_3))));
    if(((dot(u_0, c_0)) < 0.0f))
    {
        _S25 = -1.0f;
    }
    else
    {
        _S25 = 1.0f;
    }
    o_0.normal_0 = _S27 * vec3<f32>(_S25);
    o_0.color_2 = m_0.tint_0 * vec4<f32>(f32(((((v_1.color_0) >> (u32(16)))) & (u32(255)))), f32(((((v_1.color_0) >> (u32(8)))) & (u32(255)))), f32(((v_1.color_0) & (u32(255)))), f32(((((v_1.color_0) >> (u32(24)))) & (u32(255))))) / vec4<f32>(255.0f);
    var _S28 : f32 = m_0.tint_0.w;
    o_0.cut_0 = max(0.0f, _S28 - 1.0f);
    o_0.mark_2 = m_0.mark_0;
    o_0.color_2[i32(3)] = o_0.color_2[i32(3)] * (1.0f / max(1.0f, _S28));
    o_0.params_3 = v_1.params_0;
    o_0.uv_3 = v_1.uv_0;
    if((v_1.params_0) == u32(40470))
    {
        bottle_0 = (((v_1.color_0) & (u32(16777215)))) == u32(16046768);
    }
    else
    {
        bottle_0 = false;
    }
    if(bottle_0)
    {
        o_0.params_3 = u32(3976240662);
    }
    if((((v_1.params_0) & (u32(255)))) == u32(36))
    {
        var q_1 : vec2<f32> = v_1.p_0.xy;
        const d_0 : vec2<f32> = vec2<f32>(0.0040000001899898052f, 0.0f);
        var _S29 : f32 = w_0.y;
        const _S30 : vec2<f32> = vec2<f32>(0.0f, 0.0040000001899898052f);
        var _S31 : vec2<f32> = o_0.normal_0.xy - vec2<f32>(o_0.normal_0.z) * vec2<f32>(springSheet_0(q_1 + d_0, _S29, m_0.mark_0) - springSheet_0(q_1 - d_0, _S29, m_0.mark_0), (springSheet_0(q_1 + _S30, _S29, m_0.mark_0) - springSheet_0(q_1 - _S30, _S29, m_0.mark_0)) / max(0.070000000298023224f, _S29)) / vec2<f32>(0.0080000003799796104f);
        o_0.normal_0.x = _S31.x;
        o_0.normal_0.y = _S31.y;
        o_0.normal_0 = normalize(o_0.normal_0);
        o_0.params_3 = ((((v_1.params_0) & (u32(4294967040)))) | (u32(20)));
        o_0.mark_2 = vec4<f32>(0.0f);
    }
    o_0.local_0 = vec4<f32>(v_1.p_0, f32(((v_1.params_0) >> (u32(24)))) / 255.0f);
    if((v_1.params_0) == u32(4282208528))
    {
        var d_1 : vec3<f32> = f_0.eyeTan_0.xyz - o_0.wp_0;
        var localEye_0 : vec3<f32> = vec3<f32>(dot(d_1, u_0), dot(d_1, w_0), dot(d_1, h_0)) / max(vec3<f32>(dot(u_0, u_0), dot(w_0, w_0), dot(h_0, h_0)), vec3<f32>(9.99999997475242708e-07f));
        o_0.local_0 = vec4<f32>(localEye_0.xy, localEye_0.z * v_1.uv_0.x, v_1.uv_0.y);
        o_0.uv_3 = v_1.n_0.xy;
    }
    else
    {
        if(sodaGlass_0(v_1.params_0))
        {
            var dye_0 : u32 = ((v_1.color_0) & (u32(16777215)));
            if(dye_0 == u32(7525817))
            {
                bottle_0 = true;
            }
            else
            {
                bottle_0 = dye_0 == u32(16756310);
            }
            if(bottle_0)
            {
                bottle_0 = true;
            }
            else
            {
                bottle_0 = dye_0 == u32(14059656);
            }
            var marble_0 : bool;
            if(dye_0 == u32(6606796))
            {
                marble_0 = true;
            }
            else
            {
                marble_0 = dye_0 == u32(16760897);
            }
            if(bottle_0)
            {
                _S25 = m_0.matrix_0[i32(3)].z + 0.35100001096725464f * h_0.z;
            }
            else
            {
                if(marble_0)
                {
                    _S25 = -1.0f;
                }
                else
                {
                    _S25 = 0.0f;
                }
            }
            o_0.local_0[i32(3)] = _S25;
        }
    }
    return o_0;
}

