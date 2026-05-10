/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "NTToolbarBackend.hxx"

#include "../Toolbar.hxx"
#include "../Window.hxx"

#include <SDL3/SDL.h>

using namespace sui;
using namespace sui::detail;
using namespace sui::nt;

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

static std::unordered_map<int, ToolbarItem*> gActionIDs;
HMENU createPopupMenu(const ToolbarMenu& menu) {
	HMENU hMenu = CreatePopupMenu();

	for (auto& item : menu.getItems()) {
		if (item->isMenu()) {
			HMENU hSubMenu = createPopupMenu(*item->asMenu());
			AppendMenuA(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hSubMenu), item->getName().data());
		} else if (item->isAction()) {
			auto nextId = gActionIDs.size();
			gActionIDs[static_cast<int>(nextId)] = item.get();
			AppendMenuA(hMenu, MF_STRING, nextId, item->getName().data());
		} else {
			auto nextId = gActionIDs.size();
			gActionIDs[static_cast<int>(nextId)] = item.get();
			AppendMenuA(hMenu, MF_STRING, nextId, item->getName().data());
		}
	}

	return hMenu;
}

static WNDPROC ogWndProc;
LRESULT CALLBACK hkWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	if (WM_COMMAND == uMsg) {
		auto* item = gActionIDs.at(static_cast<int>(wParam));
		if (item != nullptr) {
			item->clicked();
			return 0;
		}
	}
	return CallWindowProcA(ogWndProc, hWnd, uMsg, wParam, lParam);
}

void NTToolbarBackend::registerToolbar(const Toolbar& toolbar) {
	auto& menu = toolbar.getMenu();
	auto& window = toolbar.getOwner();

	HWND hwnd = (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(window.getSDLWindow()), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);

	// Get old wndproc
	ogWndProc = reinterpret_cast<WNDPROC>(GetWindowLongPtr(hwnd, GWLP_WNDPROC));
	SetWindowLongPtrA(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(hkWndProc));

	HMENU hMenu = CreateMenu();

	for (auto& item : menu.getItems()) {
		if (item->isMenu()) {
			HMENU hSubMenu = createPopupMenu(*item->asMenu());
			AppendMenuA(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hSubMenu), item->getName().data());
		} else if (item->isAction()) {
			AppendMenuA(hMenu, MF_STRING, reinterpret_cast<UINT_PTR>(item.get()), item->getName().data());
		} else {
			AppendMenuA(hMenu, MF_STRING, reinterpret_cast<UINT_PTR>(item.get()), item->getName().data());
		}
	}

	SetMenu(hwnd, hMenu);
}
