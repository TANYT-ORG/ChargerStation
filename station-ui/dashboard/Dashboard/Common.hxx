#pragma once

#include <draw/units/Blit.hxx>
#include <draw/units/Mesh.hxx>
#include <render/MeshContext.hxx>
#include <render/TransientVertexBuffer.hxx>
#include <render/TransientIndexBuffer.hxx>
#include <ui/container/CenterContainer.hxx>
#include <ui/container/HContainer.hxx>
#include <ui/container/MarginContainer.hxx>
#include <ui/container/ShrinkContainer.hxx>
#include <ui/input/Checkbox.hxx>
#include <ui/pressable/Button.hxx>
#include <ui/common/Label.hxx>
#include <ui/common/Spacer.hxx>
#include <Color.hxx>

#include <string>

using namespace sui;

enum struct Background {
	GRADIENT,
	FRACTAL
};

// The current logged-in user session
struct UserSession {
	std::string mWST{}; // Token for websocket session
	std::string mUserName{};
	std::string mEmail{};
};
static inline UserSession gUserSession{};

// Shared state for the entire dashboard screen tree.
// Screen::of<&gDashState> passes this object down into every control that requests it.
struct DashboardState {
	int mOnAir = 100;
	std::string mUpNext = "Test";
	int mTab = 0;
	int mConfigTab = 0; // Home / Users / Media / Debug Options

	// The unit the graph is displaying (in string form)
	// Either "Monthly", "Weekly", "Daily", "Hourly"
	std::string mGraphUnit = "Monthly";
	int mSelectedUnit = 0; // The selected unit from the segmented

	// Toggles for which demographics are visible on the graph
	bool mTotalDemographics = false;
	bool mMale = false;
	bool mFemale = false;
	bool mOther = false;
	bool mAge18 = false;
	bool mAge25 = false;
	bool mAge35 = false;
	bool mAge45 = false;
	bool mStudents = false;
	bool mNonStudents = false;
	// The data to display on the graph
	std::vector<float> mTotalDemographicsData{
		120, 138, 141, 155, 170, 188, 214, 230, 245, 260, 276, 300
	};
	std::vector<float> mMaleData{
		58, 64, 66, 72, 78, 83, 96, 104, 111, 118, 126, 136
	};
	std::vector<float> mFemaleData{
		52, 60, 62, 70, 79, 90, 101, 108, 115, 123, 130, 144
	};
	std::vector<float> mOtherData{
		10, 14, 13, 13, 13, 15, 17, 18, 19, 19, 20, 20
	};
	std::vector<float> mAge18Data{
		45, 52, 56, 62, 72, 80, 88, 96, 104, 111, 118, 126
	};
	std::vector<float> mAge25Data{
		35, 40, 43, 48, 54, 60, 69, 75, 83, 89, 97, 106
	};
	std::vector<float> mAge35Data{
		24, 26, 27, 29, 31, 34, 38, 41, 43, 46, 49, 52
	};
	std::vector<float> mAge45Data{
		16, 20, 20, 22, 23, 24, 25, 27, 28, 30, 31, 34
	};
	std::vector<float> mStudentsData{
		82, 96, 102, 114, 126, 142, 163, 177, 190, 204, 220, 240
	};
	std::vector<float> mNonStudentsData{
		38, 42, 39, 41, 44, 46, 51, 53, 55, 56, 56, 60
	};

	// If the upload dialog is visible
	bool mUploadDialog = false;

	bool mToggleScaling = false;
	bool mToggleFPS = false;
	bool mToggleSafeArea = false;

	Background mBackground = Background::GRADIENT;

	// If the confirmation dialog is visible
	bool mConfirmationDialog = false;
	bool mUserDialog = false;
	bool mMediaDialog = false;

	int mInputLayer = 0;

	float mPopupAnim = 0.0f;
	glm::vec3 mPopupPosition{ 1.0f };
	glm::vec3 mPopupScale{ 1.0f };

	void updateInputLayer() {
		if (mUserDialog) {
			mInputLayer = 4;
			return;
		}
		if (mConfirmationDialog) {
			mInputLayer = 3;
			return;
		}
		if (mUploadDialog) {
			mInputLayer = 2;
			return;
		}
		if (mMediaDialog) {
			mInputLayer = 1;
			return;
		}
		mInputLayer = 0;
	}
};
static inline DashboardState gDashState{};

struct ConfirmationStateImpl {
	std::string mMessage = "Are you sure?";
	std::function<void()> mYesFn{};
	std::function<void()> mNoFn{};

	void askYN(std::string_view question, std::function<void()> yesFn = nullptr, std::function<void()> noFn = nullptr) {
		gDashState.mConfirmationDialog = true;
		gDashState.updateInputLayer();
		mMessage = question;
		mYesFn = yesFn;
		mNoFn = noFn;
	}
	void closeDialog() {
		gDashState.mConfirmationDialog = false;
		gDashState.updateInputLayer();
	}
};
static inline ConfirmationStateImpl gConfirmationState;

struct UploadState {
	std::string mTitle;
	std::string mAuthor;
	std::string mTags;
	std::string mFilename;
	std::string mMimeType;
	std::string mFileBuffer;
	std::string mStatus;
	std::string mError;
	std::string mUploadId;
	bool mFileSelected = false;

	enum struct Step {
		SELECT,
		UPLOAD,
		SUCCESS,
		FAIL
	};
	Step mUploadStep = Step::SELECT;
	float mUploadProg = 0.0f;

	void reset() {
		// Reuse the same state object between modal openings instead of reallocating it.
		mTitle = "";
		mAuthor = "";
		mTags = "";
		mFilename = "";
		mMimeType = "";
		mFileBuffer = "";
		mStatus = "";
		mError = "";
		mUploadId = "";
		mFileSelected = false;
		mUploadStep = Step::SELECT;
		mUploadProg = 0.0f;

		gDashState.updateInputLayer();
	}
};
static inline UploadState gUploadState{};

// The handler to switch the tab at the top
template<int tab = 0>
struct TabButtonHandler {
	static void on(ButtonPressed* event, DashboardState& impl, Layout& layout, auto& wrapper) {
		// Event handlers in this UI system are just types with a static on(...) function.
		impl.mTab = tab;
	}
};

// Check label control
template<fixed_string label, auto member_v>
static constexpr auto CheckLabel = Control.mixin(MarginContainer).of(HContainer).cells<Shrink>().with<[] {
	return Control.of(Checkbox.uses<member_v>());
}>().template with<[] {
	return Control.of(Label.text<label>());
}>();

// Icon label control
template<Icons icon, fixed_string label>
static constexpr auto IconLabel = Control.of(HContainer).with<[] {
	return Control.of(ShrinkContainer).with<[] {
		return Control.of(Icon.icon<icon>());
	}>();
}>().template with<[] {
	return Control.of(Spacer.space<glm::vec2{5.0f}>());
}>().template with<[] {
	return Control.of(CenterContainer).with<[] {
		return Control.of(Label.text<label>().template color<Colors::WHITE>());
	}>();
}>();

// Icon label in a button
template<Icons icon, fixed_string label, typename bind_t = Bind>
static constexpr auto IconLabelButton = Control.mixin(MarginContainer.margin<glm::vec4{5.0f}>()).of(Button.that<bind_t>()).template with<[] {
	return IconLabel<icon, label>;
}>();

// The red/black gradient background
struct BackgroundControlImpl {
	void drawFractal(sdu::Drawing& drawing, DashboardState& state, auto& layout, auto& wrapper) {
		// Clamp delta time so a breakpoint or hitch does not suddenly jump the animation.
		t += std::min(static_cast<float>(drawing.getDeltaTime().count()), 0.016f);

		sdu::Drawing blank = drawing.derive();
		blank.draw<sdu::Rect>(glm::vec2{}, blank.getResolution(), Colors::TRANSPARENT);

		auto& renderer = App::inst().get<Renderer>();
		auto& resources = renderer.resources();

		ro::Transform transform;
		transform.scale(glm::vec3{ drawing.getSafeRegion().size(), 0.0f });
		drawing.pushTransform(transform);
		drawing.draw<sdu::Mesh>([&]() { resources.get<"blit_m">().bind(); }, resources.get<"fractal">().handle(), glm::vec4{ drawing.getResolution(), t, 0.0f }, blank);
		drawing.popTransform();
	}

	void drawGradient(sdu::Drawing& drawing, DashboardState& state, auto& layout, auto& wrapper) {
		// Build a simple 4-vertex gradient mesh directly for the current layout rectangle.
		drawing.draw<sdu::Mesh>([layout]() {
			ro::MeshContext<ro::Mesh<ro::TransientVertexBuffer<>, ro::TransientIndexBuffer>> shape;
			shape.vertex(glm::vec3{ layout.min(), 0.0f }, Colors::BLACK);
			shape.vertex(glm::vec3{ layout.min() + glm::vec2{ layout.size().x, 0.0f }, 0.0f }, Colors::RED.lerp(Colors::BLACK, 0.75f));
			shape.vertex(glm::vec3{ layout.min() + glm::vec2{ 0.0f, layout.size().y }, 0.0f }, Colors::RED.lerp(Colors::BLACK, 0.75f));
			shape.vertex(glm::vec3{ layout.max(), 0.0f }, Colors::RED.lerp(Colors::BLACK, 0.5f));
			if (const auto mesh = shape.end()) {
				mesh->bind();
			}
		});
	}

	void draw(sdu::Drawing& drawing, DashboardState& state, auto& layout, auto& wrapper) {
		switch (state.mBackground) {
			case Background::FRACTAL:
				drawFractal(drawing, state, layout, wrapper);
				break;
			case Background::GRADIENT:
			default:
				drawGradient(drawing, state, layout, wrapper);
				break;
		}

		// Draw the child controls
		wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
			cell.control().draw(drawing, state);
		});
	}

	static inline float t = 0.0f;
};
static constexpr BackgroundControlImpl BgCtl;

// A color value for the background of cards
static constexpr auto CardColor = Colors::BLACK.lerp(Colors::TRANSPARENT, 0.25f);
