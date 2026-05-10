#pragma once

#include "PassHandle.hxx"
#include "RenderPass.hxx"

namespace sui::ro {
	struct RenderGraph;
	struct RenderItem;
	struct RenderPass;

	struct PassRef {
		RenderGraph* mGraph = nullptr;
		PassHandle mPassHandle{};

		[[nodiscard]] RenderPass& get() const;
		[[nodiscard]] PassHandle handle() const { return mPassHandle; }
		void add(const RenderItem& item) const;
		decltype(auto) emplace(auto&&... args) const {
			return get().emplace(std::forward<decltype(args)>(args)...);
		}

		RenderPass* operator->() const {
			return &get();
		}

		inline void debugSetName(const std::string_view name) const {
#ifdef DEBUG
			get().mViewName = name;
#endif
		}

		// ReSharper disable once CppNonExplicitConversionOperator
		operator PassHandle() const { return mPassHandle; } // NOLINT(*-explicit-constructor)
	};
}