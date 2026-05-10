/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <spdlog/spdlog.h>

#include <cstddef>

namespace sui {
	template<std::size_t cols_v = 1, std::size_t rows_v = 1>
	struct GridContainerImpl {
		static constexpr std::size_t cols = cols_v;
		static constexpr std::size_t rows = rows_v;
		static constexpr std::size_t total_cells = cols * rows;

		void draw(auto& drawing, auto& state, auto& layout, auto& wrapper) {
			using wrapper_t = std::decay_t<decltype(wrapper)>;
			if (total_cells != wrapper_t::num_children) {
				spdlog::warn("GridContainer has unused cells");
			}
		}
	};
	static constexpr GridContainerImpl<> GridContainer;
}