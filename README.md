# WAE Engine

WAE Engine is an independent browser-engine project, initially targeting Android 13 (API 33) and newer.

The project goal is to develop an original web platform implementation. It is not a wrapper around Android WebView and does not embed or fork Chromium, Blink, WebKit, Gecko, Servo, or another browser engine.

## Engineering principles

- **Correctness before optimization.** Every optimization must preserve observable web-platform behavior and be backed by tests and measurements.
- **Security by construction.** Treat web content, network responses, downloads, extensions, and inter-process messages as untrusted input.
- **Android-first resource discipline.** Design for mobile memory pressure, thermal constraints, battery use, lifecycle changes, and process death.
- **Explicit subsystem boundaries.** Parsing, DOM, CSS, style, layout, painting, graphics, networking, scripting, and Android integration must have independently testable contracts.
- **No silent privilege escalation.** Website and extension capabilities require explicit, enforceable permission decisions.
- **Standards-driven development.** Track standards behavior and use applicable Web Platform Tests without copying another engine's implementation.

## Initial platform target

- Minimum Android version: Android 13 / API 33.
- Primary ABI: arm64-v8a.
- Development ABI: x86_64 for emulator and CI.
- Android host: Kotlin.
- Native engine core: C++20.
- Boundary: a narrow, versioned JNI interface.
- Build: Gradle and CMake.

These are initial engineering targets, not claims of current web compatibility.

## Planned architecture

The engine is organized around explicit stages:

`network response → HTML tokenizer/parser → DOM → CSS parsing and cascade → computed style → layout → display list → graphics backend`

JavaScript execution and web APIs will be introduced only after the document, style, layout, and rendering contracts are stable. Networking, storage, security policy, and Android lifecycle integration remain separate subsystems.

## Development status

This repository is at project initialization. No production browser engine, standards-complete parser, CSS implementation, JavaScript runtime, or compatibility claim is implied by this document.

Implementation will proceed in reviewable increments, each with tests, documented invariants, and measurable acceptance criteria.