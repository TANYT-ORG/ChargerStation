/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "../Toolbar.hxx"
#include "../Window.hxx"

#import <Cocoa/Cocoa.h>
#include <SDL3/SDL.h>
#include "../../util/assert.hxx"

#include <functional>

@interface MenuActionDispatcher : NSObject
@end

@implementation MenuActionDispatcher

- (void)menuItemClicked:(id)sender {
	NSMenuItem* item = (NSMenuItem*)sender;
	NSValue* ptrWrapper = (NSValue*)[item representedObject];
	auto* callback = (std::function<void()>*)[ptrWrapper pointerValue];
	if (callback) {
		(*callback)();
	}
}

- (void)fitToScreen:(id)sender {
	NSWindow *window = [NSApp keyWindow];
	NSScreen *screen = [window screen];
	if (window && screen) {
		NSRect frame = screen.visibleFrame;
		NSEdgeInsets insets = screen.safeAreaInsets;
		frame.origin.x += insets.left;
		frame.origin.y += insets.top;
		frame.origin.x -= insets.right;
		frame.origin.y -= insets.bottom;
		[window setFrame:frame display:YES animate:YES];
	}
}

- (void)center:(id)sender {
	NSWindow *window = [NSApp keyWindow];
	if (window) {
		[window center];
	}
}

@end

NSString* toNSString(std::string_view sv) {
	return [NSString stringWithCString:sv.data()
							  encoding:[NSString defaultCStringEncoding]];
}

NSMenu* createMenu(const sui::ToolbarMenu& entry);

void populateMenu(NSMenu* menu, const sui::ToolbarMenu& entry) {
	for (const auto& child : entry.getItems()) {
		NSString* title = toNSString(child->getName());

		if (child->isMenu()) {
			NSMenuItem* menuItem = [[NSMenuItem alloc] init];
			NSMenu* submenu = createMenu(*child->asMenu());
			[menuItem setSubmenu:submenu];
			[menuItem setTitle:title];
			[menu addItem:menuItem];
		} else if (child->isAction()) {
			static MenuActionDispatcher* dispatcher = [[MenuActionDispatcher alloc] init];

			auto* callback = new std::function<void()>([c = child.get()]() { c->clicked(); });

			NSMenuItem* item = [[NSMenuItem alloc]
				initWithTitle:title
				action:@selector(menuItemClicked:)
				keyEquivalent:@""];

			[item setTarget:dispatcher];

			void* rawPtr = static_cast<void*>(callback);
			NSValue* ptrWrapper = [NSValue valueWithPointer:rawPtr];
			[item setRepresentedObject:ptrWrapper];

			[menu addItem:item];
		}
	}
}

NSMenu* createMenu(const sui::ToolbarMenu& entry) {
	NSMenu* menu = [[NSMenu alloc] initWithTitle:toNSString(entry.getName())];
	populateMenu(menu, entry);
	return menu;
}

bool registerOSXToolbar(const sui::Toolbar& toolbar) {
	SDL_Window* sdlWindow = toolbar.getOwner().getSDLWindow();

	NSWindow *nswindow = (__bridge NSWindow *)SDL_GetPointerProperty(SDL_GetWindowProperties(sdlWindow), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL);
	ASSERT(nswindow != nil, "Invalid window handle");

	const auto& toolbarMenu = toolbar.getMenu();

	NSMenu* mainMenu = [[NSMenu alloc] initWithTitle:toNSString(toolbarMenu.getName())];

	NSMenuItem* appMenuItem = [[NSMenuItem alloc] init];
	NSMenu* appMenu = [[NSMenu alloc] initWithTitle:@"App"];
	[appMenuItem setSubmenu:appMenu];

	NSString* appName = [[NSProcessInfo processInfo] processName];

	[appMenu addItemWithTitle:[@"About " stringByAppendingString:appName]
					   action:@selector(orderFrontStandardAboutPanel:)
				keyEquivalent:@""];

	[appMenu addItem:[NSMenuItem separatorItem]];

	[appMenu addItemWithTitle:[@"Quit " stringByAppendingString:appName]
					   action:@selector(terminate:)
				keyEquivalent:@"q"];

	[mainMenu addItem:appMenuItem];

	populateMenu(mainMenu, toolbarMenu);

	static MenuActionDispatcher* windowHandler = [[MenuActionDispatcher alloc] init];
	NSMenuItem* windowMenuItem = [[NSMenuItem alloc] init];
	NSMenu* windowMenu = [[NSMenu alloc] initWithTitle:@"Window"];
	[windowMenuItem setSubmenu:windowMenu];

	NSMenuItem* minimizeItem = [[NSMenuItem alloc] initWithTitle:@"Minimize"
		action:@selector(performMiniaturize:)
		keyEquivalent:@"m"];
	[minimizeItem setKeyEquivalentModifierMask:NSEventModifierFlagCommand];
	[windowMenu addItem:minimizeItem];

	NSMenuItem* zoomItem = [[NSMenuItem alloc] initWithTitle:@"Zoom"
		action:@selector(performZoom:)
		keyEquivalent:@""];
	[windowMenu addItem:zoomItem];

	[windowMenu addItem:[NSMenuItem separatorItem]];

	NSMenuItem* bringToFrontItem = [[NSMenuItem alloc] initWithTitle:@"Bring All to Front"
		action:@selector(arrangeInFront:)
		keyEquivalent:@""];
	[windowMenu addItem:bringToFrontItem];

	[windowMenu addItem:[NSMenuItem separatorItem]];

	NSMenuItem* centerItem = [[NSMenuItem alloc] initWithTitle:@"Center Window"
		action:@selector(center:)
		keyEquivalent:@"c"];
	[centerItem setTarget:windowHandler];
	[centerItem setKeyEquivalentModifierMask:NSEventModifierFlagControl | NSEventModifierFlagFunction];
	[windowMenu addItem:centerItem];

	NSMenuItem* fitItem = [[NSMenuItem alloc] initWithTitle:@"Fit to Screen"
		action:@selector(fitToScreen:)
		keyEquivalent:@"f"];
	[fitItem setTarget:windowHandler];
	[fitItem setKeyEquivalentModifierMask:NSEventModifierFlagControl | NSEventModifierFlagFunction];
	[windowMenu addItem:fitItem];

	// Add to the main menu
	[mainMenu addItem:windowMenuItem];

	[NSApp setMainMenu:mainMenu];

	return true;
}