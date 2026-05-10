#include "ShapeVertex.hxx"

#include <render/MeshContext.hxx>
#include <render/IndexBuffer.hxx>
#include <render/TransientIndexBuffer.hxx>
#include <render/TransientVertexBuffer.hxx>
#include <render/VertexBuffer.hxx>

#include <glm/vec4.hpp>

#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <utility>
#include <vector>

using namespace sdu;

namespace {
	constexpr size_t gMaxShapeBatchVertices = static_cast<size_t>(std::numeric_limits<ro::IndexBuffer::index_type>::max()) + 1;
}

void ShapeVertex::draw(Drawing& drawing, ro::PosColorVertex vertex) {
	auto& shapeVertices = drawing.mShapeVertices;
	if (shapeVertices.size() >= gMaxShapeBatchVertices) {
		spdlog::warn("Exceeded shape hatch size");
		flush(drawing);
	}

	drawing.mShapeVertices.emplace_back(vertex);
}

void ShapeVertex::draw(Drawing& drawing, const glm::vec2 position, const Color color) {
	const auto transformed = drawing.transform().getMatrix() * glm::vec4{ position, 0.0f, 1.0f };
	draw(drawing, ro::PosColorVertex{ glm::vec3{ transformed }, color });
}

void ShapeVertex::flush(Drawing& drawing) {
	auto shapeVertices = std::move(drawing.mShapeVertices);
	drawing.mShapeVertices.clear();
	if (shapeVertices.empty()) {
		return;
	}

	for (size_t offset = 0; offset < shapeVertices.size(); offset += gMaxShapeBatchVertices) {
		const auto batchSize = std::min(gMaxShapeBatchVertices, shapeVertices.size() - offset);
		const std::span batchVertices{ shapeVertices.data() + offset, batchSize };

		// 1) Take the collected gShapeVertices
		// 2) Create an index buffer
		// 3) Create a new vertex buffer without the duplicates (and use the index buffer for that)
		ro::MeshContext<ro::Mesh<ro::VertexBuffer<>, ro::IndexBuffer>> shapeMesh;
		shapeMesh.reserve(batchVertices.size());
		for (const auto& vertex : batchVertices) {
			shapeMesh.indexedUnique(vertex);
		}

		if (shapeMesh.vertices().empty() || shapeMesh.indices().empty()) {
			continue;
		}

		auto& resources = drawing.mRenderer.resources();
		const bool canUseTransient =
			shapeMesh.vertices().size() <= std::numeric_limits<uint32_t>::max() &&
			shapeMesh.indices().size() <= std::numeric_limits<uint32_t>::max() &&
			bgfx::getAvailTransientVertexBuffer(static_cast<uint32_t>(shapeMesh.vertices().size()), ro::PosColorVertex::mLayout) >= shapeMesh.vertices().size() &&
			bgfx::getAvailTransientIndexBuffer(static_cast<uint32_t>(shapeMesh.indices().size())) >= shapeMesh.indices().size();

		if (canUseTransient) {
			// 4) Upload the vertices and indices to the GPU via a transient vertex & index buffer
			drawing.draw<ro::RenderItem>(
				ro::Transform{},
				[vertices = shapeMesh.mVertices, indices = shapeMesh.mIndices]() {
					const bool canUseTransient =
						vertices.size() <= std::numeric_limits<uint32_t>::max() &&
						indices.size() <= std::numeric_limits<uint32_t>::max() &&
						bgfx::getAvailTransientVertexBuffer(static_cast<uint32_t>(vertices.size()), ro::PosColorVertex::mLayout) >= vertices.size() &&
						bgfx::getAvailTransientIndexBuffer(static_cast<uint32_t>(indices.size())) >= indices.size();
					if (not canUseTransient) {
						spdlog::warn("Not enough transient buffers available");
						return;
					}

					ro::TransientVertexBuffer tvb{ std::span(vertices) };
					ro::TransientIndexBuffer tib{ std::span(indices) };
					tvb.bind();
					tib.bind();
				},
				nullptr,
				resources.get<"poly">().handle(),
				Colors::WHITE, // Let the vertices decide the color
				ro::Sampler{},
				ro::Sampler{},
				true
			);
			continue;
		}

		// 5) If that fails, try using regular, non transient, vertex/index buffer
		auto vertexBuffer = std::make_shared<ro::VertexBuffer<>>(shapeMesh.vertices());
		auto indexBuffer = std::make_shared<ro::IndexBuffer>(shapeMesh.indices());

		// 6) Submit to the drawing as a single RenderItem
		drawing.draw<ro::RenderItem>(
			ro::Transform{},
			[vertexBuffer = std::move(vertexBuffer), indexBuffer = std::move(indexBuffer)]() {
				vertexBuffer->bind();
				indexBuffer->bind();
			},
			nullptr,
			resources.get<"poly">().handle(),
			Colors::WHITE, // Let the vertices decide the color
			ro::Sampler{},
			ro::Sampler{},
			true
		);
	}
}
