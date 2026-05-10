/*
 * I did not write ts:
 * https://www.shadertoy.com/view/WlcXR4
 */
$input v_uv0

#include <bgfx_shader.sh>

SAMPLER2D(s_tex, 0);
SAMPLER2D(s_mask, 1);
uniform vec4 u_color;

vec2 f(vec2 x, vec2 c) {
    mat2 m = mat2(x.x, -x.y, x.y,  x.x);
    return mul(m, x) + c;
}

vec3 palette(float t, vec3 a, vec3 b, vec3 c, vec3 d) {
    return a + b*cos( 6.28318*(c*t+d) );
}

void main()
{
    vec2 iResolution = u_color.xy;
    float iTime = u_color.z;
    vec2 fragCoord = v_uv0 * iResolution;
    gl_FragColor = vec4(1.0, 0.0, 1.0, 1.0);
    //return;

	vec2 uv = fragCoord/iResolution.xy;
    uv -= 0.5;uv *= 1.3;uv += 0.5;
    vec4 col = vec4_splat(1.0);
    float time = iTime;

    int u_maxIterations = 75;

    float r = 0.7885*(sin((time/3.) - 1.57)*0.2+0.85);
    vec2 c = vec2(r*cos((time/3.)), r*sin((time/3.)));

    vec2 z = vec2_splat(0.);
    z.x = 3.0 * (uv.x - 0.5);
    z.y = 2.0 * (uv.y - 0.5);
    bool escaped = false;
    int iterations;
    for (int i = 0; i < 10000; i++) {
        if (i > u_maxIterations) break;
        iterations = i;
        z = f(z, c);
        if (dot(z,z) > 4.0) {
            escaped = true;
            break;
        }
    }

    vec3 iterationCol = vec3(palette(float(iterations)/ float(u_maxIterations),
                                     vec3_splat(0.5),
                                     vec3_splat(0.5),
                                     vec3(1.0, 1.0, 0.0),
                                     vec3(0.3 + 0.3 * sin(time),
                                          0.2 + 0.2 * sin(1. + time),
                                          0.2  + 0.2 * sin(1.5 + time))));
    iterationCol *= vec3(1.0, 0.0, 0.0);

    vec3 coreCol = vec3_splat(0.);

    float f_ite = float(iterations);
    float f_maxIte = float(u_maxIterations);
    gl_FragColor = vec4(escaped ? iterationCol : coreCol, f_ite/f_maxIte );
}