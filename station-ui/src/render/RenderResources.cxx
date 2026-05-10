#include "RenderResources.hxx"

#include "MeshContext.hxx"
#include "Shaders.hxx"

using namespace sui;
using namespace sui::ro;

static const bgfx::EmbeddedShader gPolyVert = BGFX_EMBEDDED_SHADER(vs_poly);
static const bgfx::EmbeddedShader gPolyFrag = BGFX_EMBEDDED_SHADER(fs_poly);

static const bgfx::EmbeddedShader gCircleVert = BGFX_EMBEDDED_SHADER(vs_circle);
static const bgfx::EmbeddedShader gCircleFrag = BGFX_EMBEDDED_SHADER(fs_circle);
static const bgfx::EmbeddedShader gRoundedRectFrag = BGFX_EMBEDDED_SHADER(fs_rounded_rect);

static const bgfx::EmbeddedShader gFontVert = BGFX_EMBEDDED_SHADER(vs_font);
static const bgfx::EmbeddedShader gFontFrag = BGFX_EMBEDDED_SHADER(fs_font);

static const bgfx::EmbeddedShader gBlitVert = BGFX_EMBEDDED_SHADER(vs_blit);
static const bgfx::EmbeddedShader gBlitFrag = BGFX_EMBEDDED_SHADER(fs_blit);

static const bgfx::EmbeddedShader gBlurFrag = BGFX_EMBEDDED_SHADER(fs_blur);
static const bgfx::EmbeddedShader gTunnelFrag = BGFX_EMBEDDED_SHADER(fs_tunnel);
static const bgfx::EmbeddedShader gMengerFrag = BGFX_EMBEDDED_SHADER(fs_menger);
static const bgfx::EmbeddedShader gFractalFrag = BGFX_EMBEDDED_SHADER(fs_fractal);

RenderResources::RenderResources() {
	if (not has<"rect">()) {
		MeshContext<> ctx;
		ctx.vertex(glm::vec3{0.0f, 0.0f, 0.0f}, Colors::WHITE);
		ctx.vertex(glm::vec3{1.0f, 0.0f, 0.0f}, Colors::WHITE);
		ctx.vertex(glm::vec3{0.0f, 1.0f, 0.0f}, Colors::WHITE);
		ctx.vertex(glm::vec3{1.0f, 1.0f, 0.0f}, Colors::WHITE);
		store<"rect">(ctx.vertices());
	}
	if (not has<"char">()) {
		MeshContext<Mesh<VertexBuffer<FontVertex>>> ctx;
		ctx.vertex(glm::vec4{0.0f}, glm::vec4{0.0f}, glm::vec4{0.0f}, glm::vec4{0.0f});
		ctx.vertex(glm::vec4{0.0f}, glm::vec4{0.0f}, glm::vec4{0.0f}, glm::vec4{0.0f});
		ctx.vertex(glm::vec4{0.0f}, glm::vec4{0.0f}, glm::vec4{0.0f}, glm::vec4{0.0f});
		ctx.vertex(glm::vec4{0.0f}, glm::vec4{0.0f}, glm::vec4{0.0f}, glm::vec4{0.0f});
		store<"char">(ctx.vertices());
	}
	if (not has<"blit_m">()) {
		auto bl = bgfx::getCaps()->originBottomLeft ? 1.0f : 0.0f;

		MeshContext<Mesh<VertexBuffer<PosUVVertex>>> ctx;
		ctx.vertex(glm::vec3{ 0.0f, 0.0f, 0.0f }, glm::vec2{ 0.0f, bl });
		ctx.vertex(glm::vec3{ 1.0f, 0.0f, 0.0f }, glm::vec2{ 1.0f, bl });
		ctx.vertex(glm::vec3{ 0.0f, 1.0f, 0.0f }, glm::vec2{ 0.0f, 1.0f - bl });
		ctx.vertex(glm::vec3{ 1.0f, 1.0f, 0.0f }, glm::vec2{ 1.0f, 1.0f - bl });
		store<"blit_m">(ctx.vertices());
	}
	if (not has<"poly">()) {
		store<"poly">(
			Shader::fromEmbedded(gPolyVert, bgfx::getRendererType(), "vs_poly"),
			Shader::fromEmbedded(gPolyFrag, bgfx::getRendererType(), "fs_poly")
		);
	}
	if (not has<"circle">()) {
		store<"circle">(
			Shader::fromEmbedded(gCircleVert, bgfx::getRendererType(), "vs_circle"),
			Shader::fromEmbedded(gCircleFrag, bgfx::getRendererType(), "fs_circle")
		);
	}
	if (not has<"rounded_rect">()) {
		store<"rounded_rect">(
			Shader::fromEmbedded(gCircleVert, bgfx::getRendererType(), "vs_circle"),
			Shader::fromEmbedded(gRoundedRectFrag, bgfx::getRendererType(), "fs_rounded_rect")
		);
	}
	if (not has<"font">()) {
		store<"font">(
			Shader::fromEmbedded(gFontVert, bgfx::getRendererType(), "vs_font"),
			Shader::fromEmbedded(gFontFrag, bgfx::getRendererType(), "fs_font")
		);
	}
	if (not has<"blit_s">()) {
		store<"blit_s">(
			Shader::fromEmbedded(gBlitVert, bgfx::getRendererType(), "vs_blit"),
			Shader::fromEmbedded(gBlitFrag, bgfx::getRendererType(), "fs_blit")
		);
	}
	/*if (not has<"blur">()) {
		store<"blur">(
			// Use blit vert shader for blur
			ro::Shader::fromEmbedded(gBlitVert, bgfx::getRendererType(), "vs_blit"),
			ro::Shader::fromEmbedded(gBlurFrag, bgfx::getRendererType(), "fs_blur")
		);
	}*/
	if (not has<"tunnel">()) {
		store<"tunnel">(
			// Use blit vert shader for blur
			Shader::fromEmbedded(gBlitVert, bgfx::getRendererType(), "vs_blit"),
			Shader::fromEmbedded(gTunnelFrag, bgfx::getRendererType(), "fs_tunnel")
		);
	}
	if (not has<"menger">()) {
		store<"menger">(
			// Use blit vert shader for blur
			Shader::fromEmbedded(gBlitVert, bgfx::getRendererType(), "vs_blit"),
			Shader::fromEmbedded(gMengerFrag, bgfx::getRendererType(), "fs_menger")
		);
	}
	if (not has<"fractal">()) {
		store<"fractal">(
			// Use blit vert shader for blur
			Shader::fromEmbedded(gBlitVert, bgfx::getRendererType(), "vs_blit"),
			Shader::fromEmbedded(gFractalFrag, bgfx::getRendererType(), "fs_fractal")
		);
	}
	if (not has<"s_tex">()) {
		store<"s_tex">(bgfx::UniformType::Sampler);
	}
	if (not has<"s_mask">()) {
		store<"s_mask">(bgfx::UniformType::Sampler);
	}
	if (not has<"s_curveData">()) {
		store<"s_curveData">(bgfx::UniformType::Sampler);
	}
	if (not has<"s_bandData">()) {
		store<"s_bandData">(bgfx::UniformType::Sampler);
	}
	if (not has<"u_color">()) {
		store<"u_color">(bgfx::UniformType::Vec4);
	}
	if (not has<"u_params">()) {
		store<"u_params">(bgfx::UniformType::Vec4);
	}
	if (not has<"default_mask">()) {
		store<"default_mask">(1, 1, bgfx::TextureFormat::RGBA8, Colors::WHITE);
	}
}
