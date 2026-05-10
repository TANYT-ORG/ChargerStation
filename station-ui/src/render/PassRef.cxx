#include "PassRef.hxx"

#include "RenderGraph.hxx"

#include <util/assert.hxx>

using namespace sui;
using namespace sui::ro;

RenderPass& PassRef::get() const {
	ASSERT(mGraph, "PassRef is invalid");
	return mGraph->mRenderPasses.at(mPassHandle);
}
void PassRef::add(const RenderItem& item) const {
	ASSERT(mGraph, "PassRef is invalid");
	get().add(item);
}
