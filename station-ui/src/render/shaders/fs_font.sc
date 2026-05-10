/*
 * Slug reference fragment shader by Eric Lengyel (MIT License).
 * Adapted to StationUI's existing shader slot names.
 */
$input v_texcoord0, v_banding, v_glyph

#include "common.sh"

#define kLogBandTextureWidth 12

SAMPLER2D(s_curveData, 0);
SAMPLER2D(s_bandData,  1);

uniform vec4 u_params;
uniform vec4 u_color;

int calcRootCode(float y1, float y2, float y3)
{
	int i1 = (y1 < 0.0) ? 1 : 0;
	int i2 = (y2 < 0.0) ? 2 : 0;
	int i3 = (y3 < 0.0) ? 4 : 0;
	int shift = i1 + i2 + i3;
	return (0x2E74 >> shift) & 0x0101;
}

vec2 solveHorizPoly(vec4 p12, vec2 p3)
{
	vec2 a = p12.xy - p12.zw * 2.0 + p3;
	vec2 b = p12.xy - p12.zw;
	float ra = 1.0 / a.y;
	float rb = 0.5 / b.y;

	float d = sqrt(max(b.y * b.y - a.y * p12.y, 0.0));
	float t1 = (b.y - d) * ra;
	float t2 = (b.y + d) * ra;

	if (abs(a.y) < 1.0 / 65536.0) {
		t1 = t2 = p12.y * rb;
	}

	return vec2(
		(a.x * t1 - b.x * 2.0) * t1 + p12.x,
		(a.x * t2 - b.x * 2.0) * t2 + p12.x
	);
}

vec2 solveVertPoly(vec4 p12, vec2 p3)
{
	vec2 a = p12.xy - p12.zw * 2.0 + p3;
	vec2 b = p12.xy - p12.zw;
	float ra = 1.0 / a.x;
	float rb = 0.5 / b.x;

	float d = sqrt(max(b.x * b.x - a.x * p12.x, 0.0));
	float t1 = (b.x - d) * ra;
	float t2 = (b.x + d) * ra;

	if (abs(a.x) < 1.0 / 65536.0) {
		t1 = t2 = p12.x * rb;
	}

	return vec2(
		(a.y * t1 - b.y * 2.0) * t1 + p12.y,
		(a.y * t2 - b.y * 2.0) * t2 + p12.y
	);
}

ivec2 calcBandLoc(ivec2 glyphLoc, int offset)
{
	ivec2 bandLoc = ivec2(glyphLoc.x + offset, glyphLoc.y);
	bandLoc.y += bandLoc.x >> kLogBandTextureWidth;
	bandLoc.x &= (1 << kLogBandTextureWidth) - 1;
	return bandLoc;
}

float calcCoverage(float xcov, float ycov, float xwgt, float ywgt)
{
	float coverage = max(abs(xcov * xwgt + ycov * ywgt) / max(xwgt + ywgt, 1.0 / 65536.0), min(abs(xcov), abs(ycov)));
	return clamp(coverage, 0.0, 1.0);
}

float slugRender(vec2 renderCoord, vec4 bandTransform, ivec2 glyphLoc, ivec2 bandMax)
{
	vec2 emsPerPixel = u_params.xy;
	vec2 pixelsPerEm = 1.0 / emsPerPixel;
	ivec2 bandIndex = clamp(ivec2(renderCoord * bandTransform.xy + bandTransform.zw), ivec2(0, 0), bandMax);

	float xcov = 0.0;
	float xwgt = 0.0;

	vec4 hbandRaw = texelFetch(s_bandData, ivec2(glyphLoc.x + bandIndex.y, glyphLoc.y), 0);
	int hbandCount = int(hbandRaw.x + 0.5);
	int hbandOffset = int(hbandRaw.y + 0.5);
	ivec2 hbandLoc = calcBandLoc(glyphLoc, hbandOffset);

	for (int hCurveIndex = 0; hCurveIndex < hbandCount; ++hCurveIndex) {
		vec4 locRaw = texelFetch(s_bandData, ivec2(hbandLoc.x + hCurveIndex, hbandLoc.y), 0);
		ivec2 curveLoc = ivec2(int(locRaw.x + 0.5), int(locRaw.y + 0.5));

		vec4 p12 = texelFetch(s_curveData, curveLoc, 0) - vec4(renderCoord, renderCoord);
		vec2 p3 = texelFetch(s_curveData, ivec2(curveLoc.x + 1, curveLoc.y), 0).xy - renderCoord;

		if (max(max(p12.x, p12.z), p3.x) * pixelsPerEm.x < -0.5) {
			break;
		}

		int code = calcRootCode(p12.y, p12.w, p3.y);
		if (code != 0) {
			vec2 r = solveHorizPoly(p12, p3) * pixelsPerEm.x;

			if ((code & 1) != 0) {
				xcov += clamp(r.x + 0.5, 0.0, 1.0);
				xwgt = max(xwgt, clamp(1.0 - abs(r.x) * 2.0, 0.0, 1.0));
			}

			if (code > 1) {
				xcov -= clamp(r.y + 0.5, 0.0, 1.0);
				xwgt = max(xwgt, clamp(1.0 - abs(r.y) * 2.0, 0.0, 1.0));
			}
		}
	}

	float ycov = 0.0;
	float ywgt = 0.0;

	vec4 vbandRaw = texelFetch(s_bandData, ivec2(glyphLoc.x + bandMax.y + 1 + bandIndex.x, glyphLoc.y), 0);
	int vbandCount = int(vbandRaw.x + 0.5);
	int vbandOffset = int(vbandRaw.y + 0.5);
	ivec2 vbandLoc = calcBandLoc(glyphLoc, vbandOffset);

	for (int vCurveIndex = 0; vCurveIndex < vbandCount; ++vCurveIndex) {
		vec4 locRaw = texelFetch(s_bandData, ivec2(vbandLoc.x + vCurveIndex, vbandLoc.y), 0);
		ivec2 curveLoc = ivec2(int(locRaw.x + 0.5), int(locRaw.y + 0.5));

		vec4 p12 = texelFetch(s_curveData, curveLoc, 0) - vec4(renderCoord, renderCoord);
		vec2 p3 = texelFetch(s_curveData, ivec2(curveLoc.x + 1, curveLoc.y), 0).xy - renderCoord;

		if (max(max(p12.y, p12.w), p3.y) * pixelsPerEm.y < -0.5) {
			break;
		}

		int code = calcRootCode(p12.x, p12.z, p3.x);
		if (code != 0) {
			vec2 r = solveVertPoly(p12, p3) * pixelsPerEm.y;

			if ((code & 1) != 0) {
				ycov -= clamp(r.x + 0.5, 0.0, 1.0);
				ywgt = max(ywgt, clamp(1.0 - abs(r.x) * 2.0, 0.0, 1.0));
			}

			if (code > 1) {
				ycov += clamp(r.y + 0.5, 0.0, 1.0);
				ywgt = max(ywgt, clamp(1.0 - abs(r.y) * 2.0, 0.0, 1.0));
			}
		}
	}

	return calcCoverage(xcov, ycov, xwgt, ywgt);
}

void main()
{
	ivec2 glyphLoc = ivec2(v_glyph.xy);
	ivec2 bandMax  = ivec2(v_glyph.zw);
	bandMax.y &= 0x00FF;

	float coverage = slugRender(v_texcoord0, v_banding, glyphLoc, bandMax);
	vec4 fg = u_color;
	vec4 bg = vec4_splat(0.0);

	vec4 result = mix(bg, fg, coverage);
	if (coverage > 0.0)
	    result.w = 1.0;
	gl_FragColor = result;
}
