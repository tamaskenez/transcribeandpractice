# Swift ↔ C++ interop, SwiftUI notes

Reference for the SwiftUI frontend of the C++ core (see `multiplatform_app_architecture.md`). The findings come from an
earlier exploration project. Toolchain: Xcode 26.5, Swift 6.3.2, CMake 3.31/4.3, macOS 26 on Apple Silicon. Unless
marked *untested*, every claim was verified with a small test program.

## 1. Swift ↔ C++ interop reference

### 1.1 What works out of the box

- C++ structs and classes import as Swift **value types**, including copies. `std::string` converts with
  `String(...)`, `std::vector` is iterable, and `std::span` is a `RandomAccessCollection`.
- C++ overloads, namespaces (`app.handle`) and aggregate initialization (`appmsg.SetXY(x: 1, y: 2)`, with labels taken
  from member names) all work.
- Plain C function pointers: a non-capturing Swift closure converts to a C++ function pointer parameter, or can be
  assigned to a function pointer member (as in `struct UI`).
- **Never use references (`T&`, `const T&`) as parameters of function pointers called from C++.** Swift accepts the
  closure and the program links, but the call crashes (segfault) or reads garbage. In one test the Swift compiler
  itself crashed on such a closure. Nothing warns you. Verified on C++ → Swift calls:

  | Parameter type | Works |
  |---|---|
  | trivial struct, struct with a constructor, `enum class`, `bool` (by value) | yes |
  | `std::string` by value | yes (copied on every call) |
  | `const T*`, e.g. `const std::string*` | yes (`p!.pointee`) |
  | `std::span<const T>` | yes (no copy, iterable in Swift) |
  | **`const std::string&`, `const Pod&`** | **no: compiles, segfaults** |

  Use a value type for small data, and `const T*` or `std::span` for large data, which needs no copy. A pointer or span
  passed in a UI call is valid only during the call.
- Swift parses every header the module map exposes and everything they include, which costs build time and can hit
  template constructs the importer can't handle. Keep the exposed headers minimal.
- **Enums:** a C++ `enum class` becomes a closed Swift `enum`. For bit flags, use a plain `enum` with a fixed underlying
  type marked `__attribute__((flag_enum, enum_extensibility(open)))`; Swift imports it as an `OptionSet`
  (`[.wave, .viewRange]`, `.contains(…)`). See `ChangeTarget` in `src/04_the_app/UI.h`:
  - The attributes are Clang-only: wrap them in a macro that is empty on other compilers (`APP_OPTIONS_ENUM`).
  - Swift strips a prefix from the case names only where it is shared by all cases **and** matches the start of the
    enum name, word by word and case-sensitively: `ChangeTargetWave` or `ChangeTarget_Wave` in `enum ChangeTarget`
    becomes `.wave`. Snake_case names such as `change_target_wave` or `nav_wave` come through unchanged; whatever
    remains is not converted to camelCase. Set the Swift name explicitly with
    `__attribute__((swift_name("wave")))` (`APP_SWIFT_NAME(wave)`).
  - In C++, `a | b` on a plain enum is an `int`. Define `operator|` to get the enum back.

### 1.2 Copying behaviour (measured with a copy-counting type)

| Swift expression | C++ copies |
|---|---|
| `let s = state()` (returned by value) | 1 (building the return value; no extra copy) |
| `s.intField` | 0 |
| `s.classField.method()` | 0 |
| `let b = s.classField` | 1 |
| `s.vectorField.count` on a value type | **the whole vector** |
| `s.vectorField.map {…}` / `for x in s.vectorField` | whole vector + each element |
| `span[i]`, iterating a `std::span` | each element read (free for trivial types) |
| `stateRef.value()` on an immortal reference | 0 |

### 1.3 Templates: `std::variant` and `std::any`

- **`std::variant`**: can be passed as an opaque value, and `index()` works. `std::get`, `std::get_if`,
  `std::holds_alternative` and `std::visit` are unavailable, because they need explicit template arguments or C++
  callables. Workaround: non-template C++ helpers, converted into a Swift `enum` in one place.
- **`std::any`**: same problem with `std::any_cast<T>` (*untested*). Swift's own `Any` (`as?`, `as!`, `type(of:)`) is
  unrelated and does not convert to or from `std::any`.

### 1.4 Ownership and references

| C++ return type | In Swift | Lifetime |
|---|---|---|
| `std::unique_ptr<T>` | move-only value, `.pointee` | freed at scope exit |
| `std::shared_ptr<T>` | copies share ownership, `.pointee` | freed after the last copy |
| `T*` | optional pointer | manual |
| `struct SWIFT_NONCOPYABLE` | `~Copyable` type | scope exit |
| `class SWIFT_SHARED_REFERENCE(retain, release)` | real Swift class, automatic refcounting | refcount reaches 0 |
| `class SWIFT_IMMORTAL_REFERENCE` | class reference, no refcounting | your responsibility |

The `SWIFT_*` macros come from `<swift/bridging>`. Include it only if available (`__has_include`), with empty fallback
macros, so the headers still compile in C++-only builds on other platforms.

- Methods returning **references** (`const T&`) are unavailable ("may return an interior pointer"). This also applies
  to reference-type results. Fixes: return by value, return a pointer (`const T* _Nonnull`), use a free function, or
  add `SWIFT_RETURNS_INDEPENDENT_VALUE`.
- Factory functions for shared references: mark them `SWIFT_RETURNS_RETAINED`, and mark the return type `_Nonnull` to
  avoid optionals.
- **Annotation pitfalls:**
  - Attributes must be on the class **definition**, not on a later redeclaration.
  - Retain/release functions were found only at **global** scope; namespaced ones were not found, even when fully
    qualified.
  - A C++ namespace and a Swift property with the same name clash ("circular reference").
- `===` does not work on C++ reference types. Compare addresses through a C++ accessor instead.

### 1.5 Virtual functions

| Case | Result |
|---|---|
| `unique_ptr<AbstractBase>` returned to Swift | Works; the virtual destructor runs correctly (C++ deletes) |
| Calling a **pure** virtual through `.pointee` | Compile error: "not available in Swift because it is pure" |
| Calling a **non-pure** virtual through `.pointee` | **Compiles but calls the base version** (static dispatch). Dangerous. |
| Non-virtual C++ forwarding helper | Correct dynamic dispatch |
| Abstract class marked `SWIFT_SHARED_REFERENCE` | **Full dynamic dispatch**, automatic refcounting |

### 1.6 C++ calling Swift

Compiling a Swift module with `-cxx-interoperability-mode=default -emit-clang-header-path X.h` generates a C++ header.
Public functions, structs, enums (`Shape::circle(1.0)`, `isCircle()`) and classes (refcounted, `getX()`/`setX()`
properties) were usable from C++. Swift `String` converts to `std::string`.

- To compile against the header, add the toolchain's `lib/swift` directory to the include path.
- Link through `swiftc`.
- `async`, closures, protocols as types and most generics are not exposed (*untested in detail*).
- CMake has no built-in support for the header. Apple's `swift-cmake-examples` repo shows a custom command for it.
- Beware of cyclic dependencies: if Swift imports a C++ library that also includes the Swift header, the two depend on
  each other. Our architecture avoids the need: C++ reaches the UI only through the `UI` function pointers.

### 1.7 Observation

- Setting an `Equatable` property of an `@Observable` class to its current value does **not** notify. (Our `AppModel`
  calls `registrar.withMutation` directly, which always notifies.)
- Invalidation is deferred to the next update pass, so several changes in one main-loop turn cause one re-evaluation.
- `MainActor.assumeIsolated` asserts at runtime that the code runs on the main thread, and lets the compiler accept
  main-actor-only access. It crashes if the assumption is ever false.

## 2. Build notes

- CMake builds Swift with the **Ninja** or **Xcode** generators only, the Makefile generator doesn't support Swift.
- `CMAKE_OSX_DEPLOYMENT_TARGET` must be set **before** `project()`.
- `cmake -G Xcode` generates a project from the same files when Xcode is needed (SwiftUI Previews, Instruments).
- What CMake doesn't do:
  - **Asset catalogs** (`.xcassets`, app icons): needs a custom command that runs `actool`.
  - **Code signing / entitlements**: run `codesign` manually. Ad-hoc signing is enough for running locally.
  - **SwiftUI Previews**: require Xcode (`-G Xcode`).

## 3. Platform status (as of mid-2026)

- **SwiftUI is Apple's default** for new apps, and new UI features usually arrive there first. AppKit and UIKit are
  still maintained.
- **Mixing is well supported:** `NSViewRepresentable` / `NSHostingView` on macOS, and `UIViewRepresentable` /
  `UIHostingController` on iOS.
- **On macOS, AppKit is still stronger for:**
  - very large or custom tables and outlines
  - heavy custom rendering (host an `MTKView`)
  - complex text editing
  - fine-grained window, menu and responder-chain control
- **Portability:** the C++ core and the messages work unchanged on iOS. SwiftUI code mostly carries over.
  AppKit-specific views would need UIKit counterparts.
- **Developer reception:** SwiftUI is seen as very productive, and `@Observable` as a big improvement over
  `ObservableObject`. Common complaints are hard-to-debug implicit behaviour (`Self._printChanges()` helps), identity
  and lifetime subtleties, OS-version-gated APIs, compiler diagnostics in view builders, and the Swift 6 concurrency
  migration. Our architecture keeps the implicit part small: all state and logic are explicit C++.

## 4. SwiftUI primer for C++ developers

- **Views are descriptors, not widgets.** `Button`, `Stepper`, `HStack` and the rest are cheap struct values describing
  the UI. SwiftUI owns the real AppKit controls, calls `body` again when dependencies change, compares old and new
  descriptions, and updates only what differs.
- **Telling declarations from references.** New names are introduced only by keywords: `let`, `var`, `func`,
  `struct`, `class`, `enum`, `protocol`, `init`, or a closure parameter list before `in`. A bare name (`HStack`,
  `frame`, `disabled`) refers to an existing declaration, usually in SwiftUI. One exception: `body` is your own
  declaration, but its name is fixed by the `View` protocol.
- **Calls:**
  - `Stepper("…", value: x, in: 1...10)` is an initializer call; `value:` and `in:` are argument labels, which are
    part of the function's name.
  - A trailing `{ … }` is a closure argument.
  - `"\(expr)"` is string interpolation.
- **Modifiers.** `.frame(width:)` and `.disabled(…)` return a **new** value of a different type
  (`ModifiedContent<Button<Text>, …>`) wrapping the original. `.disabled(true)` makes the view greyed out, unclickable
  and unreachable by keyboard. It works through the environment, so it applies to all descendants and can't be undone
  below.
- **View builders.** `HStack { a; b }` takes a `@ViewBuilder` closure. The compiler collects the expressions into a
  single `TupleView` value; the lines are not run as ordinary statements.
- **`struct ContentView: View` vs `var body: some View`.**
  - `: View` declares protocol conformance.
  - `some View` is an opaque type: one fixed concrete type (a large nested generic), inferred by the compiler and
    hidden from callers, like a concept-constrained `auto` return.
  - `any View` would be a type-erased box, which loses the static structure SwiftUI uses to compare descriptions
    cheaply.
- **Where the chain ends.** Primitive views (`Text`, `VStack`, `HStack`, `TupleView`, `ModifiedContent`) have
  `Body == Never`. SwiftUI renders them itself and never calls their `body`. Containers hold their children as stored
  properties, not in a `body`. Only your own composite views have a `body` that SwiftUI calls.
- **Tracking granularity.** Dependencies are recorded per view `body`, not per descriptor, and they never propagate to
  parent views. Split a large view into smaller view structs so a change re-evaluates only the parts that read it.
