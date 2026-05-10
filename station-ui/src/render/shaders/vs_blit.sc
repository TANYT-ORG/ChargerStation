/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

$input a_position, a_texcoord0
$output v_uv0

#include <bgfx_shader.sh>

void main()
{
	gl_Position = mul(u_modelViewProj, vec4(a_position, 1.0) );
	v_uv0 = a_texcoord0;
}