/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#include "InputManager.hxx"

#include "MouseInput.hxx"
#include "TouchInput.hxx"

#include <util/assert.hxx>

#include <SDL3/SDL_keyboard.h>

#include "platform/Window.hxx"

using namespace sui;

InputManager::InputManager() = default;
InputManager::~InputManager() = default;

void InputManager::onEvent(MouseMotion* event) {
	mMousePos = event->mPosition;
}

void InputManager::onEvent(MouseButton* mouse) {
	ASSERT(mouse->getTypeHash() != RTTI::typeHash<MouseMotion>());
	mMouseState.set(static_cast<uint8_t>(mouse->mButton), mouse->mPressed);
}

void InputManager::onEvent(TouchDown* event) {
	mMousePos = event->mPosition;
	mMouseState.set(static_cast<uint8_t>(MouseInput::Button::Left), true);
}
void InputManager::onEvent(TouchMotion* event) {
	mMousePos = event->mPosition;
}
void InputManager::onEvent(TouchUp* event) {
	mMouseState.set(static_cast<uint8_t>(MouseInput::Button::Left), false);
	mMousePos = event->mPosition;
}
