/*
 * I did not write ts:
 * https://www.shadertoy.com/view/Msl3WH
 */
$input v_uv0

#include <bgfx_shader.sh>

SAMPLER2D(s_tex, 0);
SAMPLER2D(s_mask, 1);
uniform vec4 u_color;

void main()
{
    vec2 iResolution = u_color.xy;
    float iTime = u_color.z;
    vec2 fragCoord = v_uv0 * iResolution;
    gl_FragColor = vec4(1.0, 0.0, 1.0, 1.0);
    //return;

	float time = (iTime+29.) * 60.0;

    float s = 0.0, v = 0.0;
    vec2 uv = (-iResolution.xy + 2.0 * fragCoord ) / iResolution.y;
    float t = time*0.005;
    uv.x += sin(t) * .3;
    float si = sin(t*1.5); // ...Squiffy rotation matrix!
    float co = cos(t);
    uv = mul(mat2(co, si, -si, co), uv);
    vec3 col = vec3_splat(0.0);
    vec3 init = vec3(0.25, 0.25 + sin(time * 0.001) * .1, time * 0.0008);
    for (int r = 0; r < 100; r++)
    {
        vec3 p = init + s * vec3(uv, 0.143);
        p.z = mod(p.z, 2.0);
        for (int i=0; i < 10; i++)	p = abs(p * 2.04) / dot(p, p) - 0.75;
        v += length(p * p) * smoothstep(0.0, 0.5, 0.9 - s) * .002;
        // Get a purple and cyan effect by biasing the RGB in different ways...
        //col +=  vec3(v * 0.8, 1.1 - s * 0.5, .7 + v * 0.5) * v * 0.013;
        col +=  vec3(v, 0.0, 0.0) * v * 0.013;
        s += .01;
    }
    gl_FragColor = vec4(col, 1.0);
}