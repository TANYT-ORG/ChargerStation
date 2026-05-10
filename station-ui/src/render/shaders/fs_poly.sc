/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
$input v_color0

#include <bgfx_shader.sh>

uniform vec4 u_color;

void main()
{
	gl_FragColor = v_color0 * u_color;
}