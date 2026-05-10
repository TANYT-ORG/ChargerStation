/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
$input v_color0, v_uv0

#include <bgfx_shader.sh>

uniform vec4 u_color;

void main()
{
    vec2 center = vec2(0.5, 0.5);
    float dist = distance(v_uv0, center);
    if (dist > 0.5) {
        discard;
    }
	gl_FragColor = v_color0 * u_color;
}