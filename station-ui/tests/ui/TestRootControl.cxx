#include <ui/controls/container/Container.hxx>
#include <ui/controls/container/RootContainer.hxx>
#include <ui/screens/Screen.hxx>
#include <App.hxx>

#include <spdlog/spdlog.h>

using namespace sui;

static int32_t gExitCode = 0;

struct MeasurementControl {
    Layout mLayout;
    auto& layout() { return mLayout; }

    void calcSize(auto& ctx, auto& screen) {
        spdlog::info("MeasurementControl::calcSize({}, {})", layout().mSize.x, layout().mSize.y);
    }
};
using TestControl = Container::of<RootContainer>::build::with<MeasurementControl>;

struct TestApp : public App {
    void onAppStart() override {}
    void onAppLoop() override {
        auto& dc = get<DrawContext>();

        ScreenNoneState state;

        TestControl control;
        control.layout().mSize = glm::vec2{ 1280.0f, 720.0f };
        control.calcSize(dc, state);
        control.forEach([&]<typename cell_t>(cell_t& cell) {
            static_assert(std::is_same_v<typename cell_t::control_type, MeasurementControl>);

            if (cell.layout().mPos != control.layout().mPos) {
                spdlog::error("RootContainer did not set the contained control's position to its own position!");
                gExitCode = 1;
                clearWindows();
                return;
            }

            if (cell.layout().mSize != control.layout().mSize) {
                spdlog::error("RootContainer did not set the contained control's size to its own size!");
                gExitCode = 1;
                clearWindows();
                return;
            }
        });

        gExitCode = 0;
        clearWindows();
    }
};

int main() {
    TestApp app;
    app.run();
    return gExitCode;
}