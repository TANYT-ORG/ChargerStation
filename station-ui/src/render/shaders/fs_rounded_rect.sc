/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
$input v_color0, v_uv0

#include <bgfx_shader.sh>

uniform vec4 u_color;
uniform vec4 u_params;

void main()
{
	vec2 radius = clamp(u_params.xy, vec2_splat(0.0), vec2_splat(0.5));
	vec2 cornerDelta = abs(v_uv0 - vec2_splat(0.5)) - (vec2_splat(0.5) - radius);
	vec2 cornerExtent = max(cornerDelta, vec2_splat(0.0));
	vec2 safeRadius = max(radius, vec2_splat(1.0 / 4096.0));
	vec2 normalized = cornerExtent / safeRadius;

	if (dot(normalized, normalized) > 1.0) {
		discard;
	}

	gl_FragColor = v_color0 * u_color;
}
