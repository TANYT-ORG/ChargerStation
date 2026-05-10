/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
$input v_uv0

#include <bgfx_shader.sh>

SAMPLER2D(s_tex, 0);
SAMPLER2D(s_mask, 1);
uniform vec4 u_color;

void main() {
    float mask_alpha = texture2D(s_mask, v_uv0).r;
    vec4 color = texture2D(s_tex, v_uv0);
    color *= u_color;
    color.a *= mask_alpha;
    gl_FragColor = color;
}