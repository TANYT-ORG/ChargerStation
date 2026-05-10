# `src/` Guide

This folder contains the reusable engine/framework code that the dashboard and examples build on top of.

## Big Picture

- `App.*` owns process-wide systems such as the renderer, input manager, font manager, asset loading, and the SDL event loop.
- `ui/` contains the declarative UI system. Most widgets are assembled at compile time by chaining `Control.of(...).with<...>().use<...>()`.
- `draw/` builds frame-local drawing commands.
- `render/` turns those drawing commands into bgfx render passes, textures, buffers, and shader bindings.
- `event/` is a small observer/dispatcher system used to fan input or websocket messages out to screens and controls.
- `platform/` adapts the same code to SDL/web/desktop/mobile backends.
- `util/` contains the most template-heavy helpers. If something feels "magical", the implementation is usually here.

## Terms That Show Up Everywhere

- `Control`: a compile-time description of a widget tree. Chaining methods usually creates a new type, not a new runtime object.
- `Screen`: the top-level owner of one control tree plus its event subscriptions.
- `Layout`: the rectangle and minimum-size bookkeeping for a control.
- `Cell`: metadata wrapper for a child control inside a container.
- `state_ptr`: many templates store a pointer-to-state or pointer-to-member as a non-type template parameter so controls can bind directly to state without string lookups.
- `poof<T>()`: helper that returns a lightweight wrapper/value used to carry types through the DSL.

## A Good Reading Order For Newer C++ Readers

1. `App.hxx` and `App.cxx`
2. `ui/Traits.hxx`
3. `ui/Cell.hxx`
4. `ui/Control.hxx`
5. `ui/Screen.hxx`
6. A simple leaf widget in `ui/common/` such as `Label.hxx`
7. A container in `ui/container/` such as `HContainer.hxx` or `VContainer.hxx`
8. `draw/units/Drawing.hxx`
9. `render/RenderGraph.*`

## Parts That Are Intentionally Advanced

- `util/RTTI.hxx`, `util/TypeStorage.hxx`, `util/fixed_string.hxx`, and `util/soa.hxx` rely on modern template features and low-level storage tricks.
- Many UI types use `consteval`, non-type template parameters, and concepts. That keeps runtime overhead low, but it also means the code reads more like "type programming" than ordinary object-oriented C++.
- Several controls are `static inline` objects. That is normal in this codebase: the type itself carries most of the structure, and the shared object simply holds the runtime fields for that concrete type.

## Practical Rule Of Thumb

If a file in `src/` looks difficult, ask two questions first:

1. "Is this describing a type at compile time?"
2. "Is this adapting low-level graphics/platform APIs into a safer wrapper?"

A lot of the "why is it written like this?" confusion clears up once you know which of those two jobs a file is doing.
