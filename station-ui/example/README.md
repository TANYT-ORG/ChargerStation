# `example/` Guide

This folder is the learning sandbox for the UI system.

## What Lives Here

- `ExampleApp.*` is a minimal app that renders one chosen example screen and a small debug overlay.
- `screens/` contains self-contained demos of layout, controls, text, and navigation features.
- `controls/` contains reusable demo controls that some screens reference.

## How To Use It

- Pick a screen include in `ExampleApp.cxx`.
- Change the `static ... screen;` declaration inside `ExampleApp::onAppLoop()`.
- Run the app and inspect that screen in isolation.

## Why This Folder Matters For Learning

The code in `src/` is generic and highly reusable, which can make it hard to see the intended usage right away. The examples show the same patterns in a smaller and more concrete setting:

- how screen state is declared
- how controls bind to that state
- how containers nest
- how a finished screen is laid out and drawn each frame

If you are new to this project, reading `example/` before the larger dashboard files is usually the fastest way to build intuition.
