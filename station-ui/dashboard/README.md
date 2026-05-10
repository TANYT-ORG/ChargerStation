# `dashboard/` Guide

This folder is the application built on top of the `src/` UI/rendering framework.

## How It Is Organized

- `DashboardApp.*` is the app entry point. It opens the websocket connection and renders the dashboard screen every frame.
- `DashboardScreen.hxx` assembles the top-level UI tree: background, tab selector, active tab content, and the upload modal.
- `Dashboard/Common.hxx` holds shared state and small reusable controls/helpers used across multiple tabs.
- `Dashboard/HomePage.hxx`, `MediaTab.hxx`, `ScheduleTab.hxx`, and `ConfigTab.hxx` define the major content areas.

## Patterns To Expect

- The dashboard is mostly "configuration by composition". Large UI trees are built with nested `Control.of(...).with<...>()` calls.
- Shared mutable state lives in global `static inline` structs such as `gDashState` and `gUploadState`. That may look unusual if you are used to dependency injection or MVC objects, but it matches how the `Screen`/`Control` DSL binds state.
- Event handlers are often tiny types with a `static void on(...)` method. Those handler types are then passed through bind helpers.
- `SwitchContainer` is the main way the app swaps one tab/page for another.
- `OptionalContainer` is used whenever a control should exist only when a boolean flag is true.

## Suggested Reading Order

1. `DashboardApp.cxx`
2. `Dashboard/Common.hxx`
3. `DashboardScreen.hxx`
4. One tab file at a time

That order makes it easier to see the state first, then the top-level shell, and finally the individual pages.
