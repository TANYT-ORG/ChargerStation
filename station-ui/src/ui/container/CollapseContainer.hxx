/*
 * (c) Fuck gorney
 * ZOO GRONG FOREVER
 */
#pragma once
#include <spatial/Layout.hxx>
#include <Color.hxx>
#include <draw/units/Drawing.hxx>
#include <draw/units/Text.hxx>
#include <draw/units/TextSize.hxx>
#include <ui/Alignment.hxx>

#include <util/consteval_float.hxx>
#include <util/fixed_string.hxx>
#include <util/poof.hxx>
namespace sui {
	struct CollapseContainerImplementation {
		void calcLayout(sdu::Drawing& drawing, auto& state, Layout& layout, auto& wrapper) {
			auto titleSize = wrapper.usingCell<0>([](auto& cell){return cell.layout().minSize();});
		}
	};
	static constexpr CollapseContainerImplementation CollapseContainer;

}