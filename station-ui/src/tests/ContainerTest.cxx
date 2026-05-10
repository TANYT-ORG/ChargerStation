#include <ui/controls/container/Container.hxx>
#include <ui/controls/container/RootContainer.hxx>

using namespace sui;

using A = Control::of<Control::of<RootContainer>>::build;
using B = Control::of<RootContainer>::build;
static_assert(std::is_same_v<A,B>);