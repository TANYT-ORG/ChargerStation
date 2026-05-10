/*
 * ControlsScreen example
 *
 * This example shows some more interactive controls and how one could use them
 */
#pragma once

#include <draw/units/Mesh.hxx>
#include <render/MeshContext.hxx>
#include <render/Mesh.hxx>
#include <render/TransientVertexBuffer.hxx>
#include <render/TransientIndexBuffer.hxx>
#include <ui/Alignment.hxx>
#include <ui/Control.hxx>
#include <ui/common/FormatLabel.hxx>
#include <ui/common/Spinner.hxx>
#include <ui/common/Label.hxx>
#include <ui/common/Icon.hxx>
#include <ui/common/WebImage.hxx>
#include <ui/container/HContainer.hxx>
#include <ui/container/MarginContainer.hxx>
#include <ui/container/RootContainer.hxx>
#include <ui/container/ScrollContainer.hxx>
#include <ui/container/VContainer.hxx>
#include <ui/input/Checkbox.hxx>
#include <ui/input/Knob.hxx>
#include <ui/input/Slider.hxx>
#include <ui/pressable/TextButton.hxx>
#include <ui/Screen.hxx>

using namespace sui;

// Interactive examples need state so controls like sliders and checkboxes have somewhere
// to write their current values.
struct ControlsScreenState {
	float mSliderVal = 0.0f;
	bool mCheckVal = false;
};
static inline ControlsScreenState gState;

// A struct defining a function to handle a slider's events
struct SliderHandler {
	// In this case, SliderChanged. Just like any other ui function, you take the event, state, layout, and wrapper.
	// Often you'll see 'state' defined as "auto& state" (auto reference state) which is because you may not always
	// necessarily know what data type (which struct) is being used for state. In this case though, we know it will be
	// ControlScreenState because that's the state the Screen below is defined to use. If this handler were to be used
	// in a different screen, it wouldn't work without changing the 'state' variable's type to the correct state type
	// or changing it to "auto& state" like elsewhere.
	static void on(SliderChanged* event, ControlsScreenState& state, Layout& layout, auto& wrapper) {
		spdlog::info("Slider is now at: {}", event->mValue);
	}
};

// A control for testing I guess idk
struct TestControlImpl {
	// A draw function. Remember: drawing, state, layout, wrapper
	void draw(Drawing& drawing, auto& state, auto& layout, auto& wrapper) {
		// This function creates a mesh with the vertices shown
		drawing.draw<sdu::Mesh>([layout] {
			MeshContext<ro::Mesh<ro::TransientVertexBuffer<PosColorVertex>, ro::TransientIndexBuffer>> shape;
			shape.vertex(glm::vec3{ layout.pos(), 0.0f }, Colors::BLACK);
			shape.vertex(glm::vec3{ layout.pos() + glm::vec2{ layout.size().x, 0.0f }, 0.0f }, Colors::RED.lerp(Colors::BLACK, 0.5f));
			shape.vertex(glm::vec3{ layout.pos() + glm::vec2{ 0.0f, layout.size().y }, 0.0f }, Colors::RED.lerp(Colors::BLACK, 0.5f));
			shape.vertex(glm::vec3{ layout.pos() + layout.size(), 0.0f }, Colors::RED);
			if (const auto mesh = shape.end()) {
				mesh->bind();
			}
		});

		// Draw any child controls
		wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
			cell.control().draw(drawing, state);
		});
	}
};
static constexpr TestControlImpl TestControl;

// Struct to handle the orange button's events
struct OrangeButtonHandler {
	// In this case, ButtonPressed
	static void on(ButtonPressed* event, auto& state, auto& layout, auto& wrapper) {
		spdlog::info("Orange pressed!");
	}
};

// Struct for blue button's events
struct BlueButtonHandler {
	// Also ButtonPressed
	static void on(ButtonPressed* event, auto& state, auto& layout, auto& wrapper) {
		spdlog::info("Blue pressed!");
	}
};

// The "state" function allows you to change which struct is the state to use. If any controls change this, they will
// have their own state from that point on, and it won't be your screen state anymore.
using ControlsScreen = Screen::state<&gState>::with<[] {
	return Control.mixin(TestControl).of(RootContainer).with<[] {
		// Margin container allows us to add a margin
		// This works by shrinking whatever control inside by margin pixels on all sides
		// You can specify different values for the vec4 to alter specific sides of the margin
		return Control.mixin(MarginContainer.margin<glm::vec4{20.0f}>()).of(VContainer).with<[] {
			return Control.of(HContainer).with<[] {
				return Control.of(Label.text<"This is a label">().color<Colors::WHITE>().align<AlignmentX::Center, AlignmentY::Center>());
			}>().with<[] {
				// This is the loading spinner
				return Control.of(Spinner);
			}>().with<[] {
				// Checkboxes, like all input controls, can be bound to variables in the screen's state.
				// You use the .uses<>() function to do this.
				// You need to give it a "Member Variable Pointer" as the template argument.
				//
				// Let's break down what this means, then how to get one.
				// Member variable - This is a variable defined within a class/struct. It is a "data member" to the memory or something.
				// Pointer - The address of.
				//
				// So here's the syntax: &Type::member
				// Look: &ControlsScreenState::mCheckVal
				// Type = ControlsScreenState
				// member = mCheckVal
				return Control.of(Checkbox.uses<&ControlsScreenState::mCheckVal>());
				// Now the checkbox will use mCheckVal as it's state. To be clear, the checkbox isn't changing mCheckVal
				// when it's state is updated - mCheckVal IS it's state now.
			}>();
		}>().with<[] {
			return Control.mixin(MarginContainer.margin<glm::vec4{5.0f}>()).of(HContainer).with<[] {
				// TextButton is a Button with a Label. Check out how its defined!
				return Control.of(TextButton.text<"This is a TextButton">().that<Binds::handler<BlueButtonHandler>>());
			}>().with<[] {
				return Control.mixin(MarginContainer.margin<glm::vec4{5.0f}>()).of(Button.color<Colors::ORANGE>().that<Binds::handler<OrangeButtonHandler>>()).with<[] {
					// WebImage allows you to put an image on the screen via any url
					// scale - Change how the image is scaled
					// source - What's the link for this image?
					// WebImage is an Image control, but the image's source is code that fetches the image via it's url
					// and downloads it (to memory, not disk) before uploading it to the GPU and rendering it.
					// Literally the same thing ur browser does but this lets u see fr.
					return Control.of(WebImage.scale<ImageScaleMode::Free>().source<"https://cdn3.emoji.gg/emojis/1220-goofy-thumbsup.png">());
				}>();
			}>();
		}>().with<[] {
			// More examples of "uses" for binding state. All of these controls will now use "mSliderVal" and have
			// shared state. Both can update and read the state value, and both react to the changes of the other.
			return Control.of(HContainer).with<[] {
				return Control.of(Slider.uses<&ControlsScreenState::mSliderVal>().that<Binds::handler<SliderHandler>>());
			}>().with<[] {
				return Control.of(Knob.uses<&ControlsScreenState::mSliderVal>());
			}>();
		}>().with<[] {
			// FormatLabel can be used for binding format text to variables in a label.
			// format - Define the format string for std::format. https://en.cppreference.com/w/cpp/utility/format/format.html
			// uses - Set member variable pointers to use when formatting the text.
			// The text will update according to the state every frame.
			return Control.of(FormatLabel.format<"Slider Value: {}">().uses<&ControlsScreenState::mSliderVal>());
		}>().with<[] {
			return Control.of(HContainer).with<[] {
				return Control.of(Icon.icon<Icons::BACKWARD>().icon_size<48.0f>());
			}>().with<[] {
				return Control.of(Icon.icon<Icons::FAST_BACKWARD>().icon_size<48.0f>());
			}>().with<[] {
				return Control.of(Icon.icon<Icons::FAST_FORWARD>().icon_size<48.0f>());
			}>().with<[] {
				return Control.of(Icon.icon<Icons::FORWARD>().icon_size<48.0f>());
			}>().with<[] {
				return Control.of(Icon.icon<Icons::PAUSE>().icon_size<48.0f>());
			}>().with<[] {
				return Control.of(Icon.icon<Icons::PLAY>().icon_size<48.0f>());
			}>().with<[] {
				return Control.of(Icon.icon<Icons::USB>().icon_size<48.0f>());
			}>().with<[] {
				return Control.of(Icon.icon<Icons::GAMEPAD>().icon_size<48.0f>());
			}>();
		}>();
	}>();
}>;
