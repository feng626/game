struct Screen_0
{
    @builtin(position) p_0 : vec4<f32>,
    @location(0) uv_0 : vec2<f32>,
};

fn Screen_x24init_0( p_1 : vec4<f32>,  uv_1 : vec2<f32>) -> Screen_0
{
    var _S1 : Screen_0;
    _S1.p_0 = p_1;
    _S1.uv_0 = uv_1;
    return _S1;
}

@vertex
fn fullscreen(@builtin(vertex_index) id_0 : u32) -> Screen_0
{
    var t_0 : vec2<f32> = vec2<f32>(f32((((id_0 << (u32(1)))) & (u32(2)))), f32((id_0 & (u32(2)))));
    return Screen_x24init_0(vec4<f32>(t_0 * vec2<f32>(2.0f, -2.0f) + vec2<f32>(-1.0f, 1.0f), 1.0f, 1.0f), t_0);
}

