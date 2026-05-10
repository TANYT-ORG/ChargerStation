/*
 * Slug reference vertex shader by Eric Lengyel (MIT License).
 * Adapted to StationUI's existing shader slot names.
 */
$input a_position, a_texcoord0, a_texcoord1, a_texcoord2
$output v_texcoord0, v_banding, v_glyph

#include "common.sh"

uniform vec4 u_params;

vec2 slugDilate(vec2 pos, vec2 normal, vec2 tex, vec4 jac, vec2 dim, out vec2 outPos)
{
	vec2 n = normalize(normal);

	vec4 pClip = mul(u_modelViewProj, vec4(pos, 0.0, 1.0));
	vec4 nClip = mul(u_modelViewProj, vec4(n, 0.0, 0.0));

	float s = pClip.w;
	float t = nClip.w;

	float u = (s * nClip.x - t * pClip.x) * dim.x;
	float v = (s * nClip.y - t * pClip.y) * dim.y;

	float s2 = s * s;
	float st = s * t;
	float uv = u * u + v * v;
	vec2 d = normal * (s2 * (st + sqrt(uv)) / (uv - st * st));

	outPos = pos + d;
	return vec2(tex.x + dot(d, jac.xy), tex.y + dot(d, jac.zw));
}

void main()
{
	vec2 p;
	vec4 jacobian = vec4(u_params.x, 0.0, 0.0, u_params.y);

	vec2 pos    = a_position.xy;
	vec2 normal = a_position.zw;
	vec2 uv     = a_texcoord0.xy;

	v_texcoord0 = slugDilate(pos, normal, uv, jacobian, u_viewRect.zw, p);
	gl_Position = mul(u_modelViewProj, vec4(p, 0.0, 1.0));

	v_banding = a_texcoord1;
	v_glyph = a_texcoord2;
}
