/*
 * HelloWorld screen example by Michael Gorney 16/3/26
 *
 * This is probably one of the more simple examples of making a screen
 */
#pragma once

// include the necessary headers
#include <ui/common/Label.hxx> // Label is a Control for some simple text. Best for short, single-line labels.
#include <ui/container/CenterContainer.hxx> // CenterContainer is a container that centers it's content
#include <ui/container/RootContainer.hxx> // The RootContainer that fits the controls to the surface (window)
#include <ui/Screen.hxx> // The Screen header

// You shouldn't do this in a header, but it's convenient
using namespace sui;

// Before continuing, here's some vocabulary:
// C++ vocab:
// type - Just a way for you to say what some bits represent.
//        E.g. a uint32_t is an unsigned 32-bit integer, or in other words you're going to represent the numbers
//        0 to 4 billion whatever with the 32 bits provided by the compiler.
//        https://en.cppreference.com/w/cpp/language/type-id.html
// using - basically a typedef. Just an alias for another type. See https://en.cppreference.com/w/cpp/keyword/using.html
// identifier - In this case, "HelloWorld". We're referring to this screen as "HelloWorld" and we're just letting
//				the compiler know.
// "::" - This is the syntax for referencing something within a class/namespace/struct
// "<[] {" - The goal is to return a control, this syntax creates an anonymous function/lambda for us to do it in
//			(within a template, that's the "<" part but dw abt that too much unless ur curious).
// "}>();" - Close your with's with this. Its like a close tag in html or something idk guys its just some wacky
//			C++ syntax. Don't stress on it too hard.
//
// this shit vocab:
// Screen - Like a menu or ui. Idk how to clearly define something like this yet. It's just a screen man.
// with - The function you use to add child controls to something (a screen or control)
// Control - This is some element on the Screen. It can be anything.
// of - You use this function on Control to specify what kind of control it is.
// RootContainer - This is a container type that fits itself to the screen/window size. Anything inside will fill the
//					screen.
// CenterContainer - This container centers anything put inside. More specifically,
//					child.pos = container.pos + ((container.size * 0.5) - (child.size * 0.5))
//					Do the math, see how it works in your mind :)
// Label - A label of text. This is a good way to display a short piece of text on the screen.
//		   Anything longer than 1 line, and you may want to try something else.
using HelloWorld = Screen::with<[] {
	return Control.of(RootContainer).with<[] {
		return Control.of(CenterContainer).with<[] {
			// Label has functions to change a variety of settings:
			// text - Changes the label's text
			// text_size - Change the size of the label's text
			// color - Change the label's text color
			// align - Change the alignment settings of the text within the label
			// align_x - Change the horizontal alignment settings
			// align_y - Change the vertical alignment settings
			// Usually in a C++ IDE you can use control+click (or command+click on mac) on anything to see where it is
			// defined. DO THAT!! That's how you figure this stuff out!
			return Control.of(Label.text<"Hello, new drawing!">().text_size<36.0f>().color<Colors::WHITE>());
		}>();
	}>();
}>;