target_sources(station-ui PRIVATE
	"Camera.cxx"
	"FrameBuffer.cxx"
	"Image.cxx"
	"Mesh.cxx"
	"PassRef.cxx"
	"Renderer.cxx"
	"RenderGraph.cxx"
	"RenderItem.cxx"
	"RenderPass.cxx"
	"RenderResources.cxx"
	"RenderTarget.cxx"
	"RenderTargetPool.cxx"
	"RenderTexture.cxx"
	"Sampler.cxx"
	"Shader.cxx"
	"ShaderProgram.cxx"
	"View.cxx"
	"Texture.cxx"
	"Uniform.cxx"
)

add_subdirectory(shaders)
