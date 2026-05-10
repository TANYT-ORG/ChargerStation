/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
// https://www.youtube.com/watch?v=LDhN-JK3U9g

$input v_uv0

#include <bgfx_shader.sh>

SAMPLER2D(s_tex, 0);
SAMPLER2D(s_mask, 1);
uniform vec4 u_color;

void main() {
    //vec2 texel = u_viewTexel.xy; // u_viewTexel is the "Screen-to-texel space conversion"
    // ^ this is essentially like the size of a pixel in NDC I guess?
    // NDC is Normalized Device Coordinates, that is the screen resolution as (0.0, 0.0) to (1.0, 1.0)

    // Pass in texel size as color.xy
    vec2 texel = u_color.xy;
    // Pass in kernel size as color.z
    int sizeIn = int(u_color.z);
    float r = sqrt(sizeIn);
    float kernel = r * r;
    float halfR = r * 0.5;
    // Pass in spread as w
    float spread = u_color.w;

    vec4 source = texture2D(s_tex, v_uv0);
    /*if (source.a >= 1.0) {
        gl_FragColor = source;
        return;
    }*/
    vec4 sum = vec4_splat(0.0);
    int ct = 0;
    for (float iv = halfR * spread * -1.0; iv < halfR * spread; iv += spread) {
        float y = iv * texel.y;
        for (float iu = halfR * spread * -1.0; iu < halfR * spread; iu += spread) {
            float x = iu * texel.x;

            sum += texture2D(s_tex, v_uv0 + vec2(x, y));
            //sum += texture2D(s_tex, (v_uv0 + vec2(x, y)) + (halfR * texel));
            ct++;
        }
    }

    vec4 result = sum / kernel;
    gl_FragColor = vec4(result.rgb, result.a);
}