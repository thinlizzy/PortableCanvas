# PortableCanvas

A small portable library that hides the window-system API (Win32, X11) and
OpenGL behind high-level objects for windows, their events, drawing and
images. The Win32 backend is exercised on every change; the Linux/X11 backend
mirrors it but is only compiled on CI machines (agents on Windows cannot
build it).

This file is a briefing for AI agents. Keep it concise and current.

## What it is

- **Platform-neutral public API** lives in `src/base/`: `Application`,
  `Window`, `Canvas`, `Image`, plus header-only value types (`Point`,
  `Dimensions`, `Rect`, `Color`) and literals (`_x`, `_y`, `_w`, `_h`,
  `_r`, `_g`, `_b`).
- **Platform backends** live in `src/win32/` and `src/linux/` (both
  fixed-function OpenGL; GL entry points newer than GL 1.1 load through
  `src/gl/GlExt.h`). Platform code that must stay identical goes into the
  shared `src/gl/` library (`CanvasImpl`, `GlExt`).
- Consumers depend on `@portable-canvas//src/base` for headers and
  `@portable-canvas//:pc` for the implementation. `//:pc` selects
  `//src/win32` or `//src/linux` by platform and has no sources of its own —
  do not put code there.
- `src/base` must never include or depend on platform headers. Keeping the
  split clean is what makes the Linux port tractable.

```
src/base   headers only, no deps          (include as "portablecanvas/...")
src/gl     shared GL code: CanvasImpl, GlExt (extension entry-point loader)
src/win32  Application, Window(Impl), Win32CanvasImpl, Image(Impl), Win32SurfaceImpl, GlContext, windows_error
src/linux  the same shape over X11/GLX, plus FontImpl (bundled DejaVu)
examples   SimpleExample, ImageExample, WidgetSmoke, SurfaceSmoke (smoke tests)
```

## Object model and lifetime invariants

- **`Application` is a process-wide singleton.** Win32 needs one `WndProc`,
  so `src/win32/Application.cpp` keeps `applicationImplSingleton`. A second
  live `Application` throws; `~Application` resets the pointer and destroys
  its `ApplicationImpl`, which clears the window map (destroying each
  `WindowImpl`/HWND) and unregisters the window class, so a later
  `Application` can be created again.
- **Windows live in `unordered_map<HWND, Window>` owned by
  `ApplicationImpl`.** `createWindow` returns a `Window &` into that map.
  The entry is erased on `WM_NCDESTROY`, so a cached reference dangles once
  the window is closed/destroyed. `Window::close()` posts `WM_CLOSE`; the
  `CloseEvent` runs first and can veto the close. Afterwards the OS destroys
  the window, so clear assets and stored window pointers in `onClose`.
- **`Application::run` blocks in `WaitMessage`.** `stop()` only breaks the
  loop when called from inside a message callback; it does not post
  `WM_QUIT`. Do not call UI APIs from other threads — the backend is
  single-threaded.
- **`Window` is a pimpl owning `WindowImpl`** (HWND + GL context). It is
  non-copyable and effectively non-movable (user-declared destructor).
- **`Canvas` is ephemeral.** `CanvasImpl` is constructed on the stack inside
  `WM_PAINT`, inside `GlContext::withCurrent`, and swaps the buffers in its
  destructor. Never store or reuse a `Canvas`. A swap does not reliably keep
  the previous frame in the back buffer, so a repaint clipped to the update
  region would paint onto stale pixels: `WindowImpl` therefore redraws the
  whole window on every paint, and `CanvasImpl` is always built with
  `nullopt` (full clear).
- **`Image` is move-constructible, not move-assignable**, and owns an
  `ImageImpl` texture handle bound to the creating window's context. `impl`
  is public because `CanvasImpl` needs the texture id.
- **`Window::createSurface(Dimensions)` returns a `Surface` by value**
  (`src/base/Surface.h`), a move-only handle onto a `SurfaceImpl` just like
  `Image` and `Font` are handles onto their impls, so user code writes
  `surface.line(...)` rather than dereferencing a pointer. A surface is an
  offscreen RGBA texture + framebuffer that *is* a `Canvas` and exposes
  itself as a drawable `Image` through `image()`. Every drawing operation
  binds the framebuffer, retargets viewport/projection and restores the
  previous state, so a surface may be painted even in the middle of a window
  paint. The surface's texture and image belong to the window's
  `GlContext`: destroy the surface (`image()` is a non-owning view, so there
  is nothing else to destroy) before its window. A surface with no
  framebuffer support in the driver throws at creation;
  `Window::canCreateSurface()` answers that capability without throwing, so
  callers that paint repeatedly can check once instead of catching the
  throw per call.
- **Backends derive `SurfaceImpl` (`src/base/SurfaceImpl.h`), never
  `Surface`**, which is the concrete facade: it forwards the `Canvas`
  operations and `image()` to its impl. `SurfaceImpl` re-exports `Canvas`'s
  protected `pushClip`/`popClip` publicly because a class holding a
  `SurfaceImpl` pointer is not itself derived from those implementations,
  and a derived class may only reach a base member through its own type.
- **`WindowImpl` owns its `HWND` and a `std::shared_ptr<GlContext>`.** Its
  constructor creates the HWND, then the context; if context creation throws
  it calls `DestroyWindow` before rethrowing, so no HWND leaks on a failed
  construction. `createWindow` builds a `unique_ptr<WindowImpl>` and only
  releases it into the map after `try_emplace` succeeds, so a container
  allocation failure also cleans up the HWND.
- **`GlContext` (new, `src/win32/GlContext.*`) owns one window's `HDC` and
  `HGLRC`.** The class sets/restores the process-wide current context,
  builds the font display lists per context, and tears everything down in
  `invalidate()`. `CS_OWNDC` means the DC lives as long as the window, so it
  is not released explicitly.

## OpenGL context model (important)

GL's current context is **process-global**; `wglMakeCurrent` switches it for
the whole process. The library now supports **several windows**, each with
its own `GlContext`:

- `GlContext(HWND)` creates the pixel format and `HGLRC`, makes it current,
  runs `initOpenGLContext()` (font display lists 1000..1255, `GL_BLEND`),
  then unbinds. Nothing stays current between operations.
- Every GL operation borrows the context: `GlContext::withCurrent(f)` makes
  this window's context current, runs `f`, and restores the previously
  current context (even on exceptions). Use it for paint, resize, image
  creation/deletion, and teardown; never assume "the current context is
  mine".
- `WM_PAINT` constructs `CanvasImpl` *inside* `withCurrent` so the destructor
  can `SwapBuffers` before the context is released.
- Display lists are per context, so each window builds and deletes its own
  copy (`glDeleteLists(1000,256)` in `invalidate()`).
- **Textures belong to the context that created them.** `ImageImpl` keeps a
  `shared_ptr` to the owning `GlContext` and makes it current for upload and
  deletion. An image created by window A cannot be drawn by window B — its
  texture name does not exist there.
- `invalidate()` is idempotent and no-throw. It runs on `WM_DESTROY` (while
  the HWND/DC are still valid) and from the destructor. Images that outlive
  the window keep the `GlContext` object alive but see `valid() == false`
  and skip GPU calls, leaking nothing at destruction time.
- Do not destroy a window's context implicitly via
  `wglGetCurrentContext()`-style lookups. The old `destroyOpenGLContext`
  did exactly that and deleted the wrong window's context; it is gone.

## Rendering details

- Fixed-function GL only: `glBegin`/`glEnd`, `glOrtho`, `GL_TEXTURE_2D`.
- **`GlExt` (`src/gl/GlExt.*`) loads every GL entry point newer than the
  headers we compile against** (the Windows SDK ships GL 1.1 only): first
  the core name, then the EXT suffix; wgl's 1/2/3/-1 failure codes normalize
  to null. `GlExt::instance()` must first be called while a context is
  current (context init resolves it for the process); wglGetProcAddress
  returns garbage otherwise.
- **The library's standard blend is `GlExt::blendStandard()`**:
  `glBlendFuncSeparate(SRC_ALPHA, ONE_MINUS, ONE, ONE_MINUS)`, set at context
  init. Compositing with the alpha channel additively makes content drawn
  over transparency end up as **premultiplied colour + correct alpha**, which
  is what a surface stores.
- **`drawImage` adapts to the texture's convention** through two
  `ImageImplBase` virtuals: `bottomUp()` (FBO-rendered textures are flipped
  in the texcoords so they display upright — the library's blit convention
  maps t=0 to the destination's top, matching stb's top-row-first uploads)
  and `premultiplied()` (blended with `glBlendFunc(ONE, ONE_MINUS_SRC_ALPHA)`
  so the alpha is not applied a second time; the standard blend is restored
  afterwards). Surface `image()`s set both; uploaded images set neither.
- `CanvasImpl`'s constructor clears color/depth (scissored to the update
  region when it is a partial repaint); each draw call sets color itself
  (`glColor3ub`) — there is no persistent drawing state.
- **Partial repaints.** Widget event hooks return the client area they
  changed (`std::optional<Rect>`: a valid `Rect` repaints only it, `Rect{}`
  (invalid, see `Rect::valid`) repaints the whole window, `nullopt` repaints
  nothing; `Widget::changed()/changedEverything()` helpers).
  `WindowImplBase` unions those reports and calls the virtual
  `invalidate(Rect)`, which Win32 maps to `InvalidateRect` with the region;
  `WM_PAINT` hands `ps.rcPaint` to `dispatchPaint`, which clips and only
  paints widgets whose rects intersect the update region. Never paint or
  clip a `Rect` that was not checked with `Rect::valid()` — an intersect of
  disjoint rects is inverted.
- Text uses display lists 1000..1255 built by `wglUseFontBitmaps(hdc,0,256,1000)`
  and `glCallLists`; it is single-line ASCII only.
- `bppToOpenGlFormat`: 1→`GL_RED`, 3→`GL_RGB`, 4→`GL_RGBA`; the internal
  format is always `GL_RGBA`. Only 3/4 are realistically exercised.
- `drawImage` sets `glColor4f(1,1,1,1)` as a workaround (marked TODO).

## Events

- Hooks are `std::function`s in `WindowEvents.h`: `PaintEvent`
  (`Canvas &`, update `Rect`), `KeyDownEvent` (`Key`), `CharEvent`
  (Unicode code point), `MouseDownEvent`, `MouseMoveEvent`, `MouseUpEvent`
  (`MouseHits`, `Point`), and `CloseEvent` (`bool`, false vetoes the close).
  There is still no wheel/scroll hook.
- `processMessage` returns nonzero only for user events it handled.
  `Application::processMessages` calls `TranslateMessage` before the direct
  call and skips `DispatchMessageW` for handled events, so handled keydowns
  still produce `WM_CHAR` and user callbacks do not fire twice. Internal
  messages (`WM_SIZE`, `WM_DESTROY`, `WM_NCDESTROY`) are seen twice — once
  directly and once via `WndProc` — so keep any new internal handling
  idempotent.
- Mouse buttons are captured on down and released on up so dragging keeps
  receiving move/up messages outside the window. `WM_MOUSEMOVE` reports the
  held button in `MouseHits`; `button` is value 0 when none is held.
- `WindowImplBase` routes platform events to the widgets before the user
  hooks run; the widget hooks report their dirty region (see Rendering
  details) instead of the router blindly invalidating the whole window.
  `Window::invalidate(Rect)` lets user code do the same.
- `WM_CHAR` decodes UTF-16, including surrogate pairs, into a Unicode code
  point for `CharEvent`.
- `wParamToKey` maps `WM_KEYDOWN` virtual-key codes to `pc::Key`, including
  the full letter/digit/numpad/punctuation/function-key set and the extended
  keys that share a virtual-key code (right modifiers, numpad Enter). Key
  events also carry the current Ctrl/Shift/Alt state. `MouseHits` reports
  button plus Ctrl/Shift only, and `extra1`/`extra2` are unused.
- Unhandled messages fall through to `DefWindowProcW`.

## Value types and literals

```cpp
using namespace pc::literals;
auto dims = 300_w + 300_h;          // Dimensions{300,300}
auto p    = 10_x + 20_y;            // Point{10,20}
auto col  = 255_g + 32_r;           // Color, no alpha
auto r    = Rect::open(p, dims);    // Rect{leftTop, rightBottom}
```

- `Point`/`Dimensions` support `+ - * /` (arithmetic concept), compound
  assignment and per-axis literals. Combining `_w` and `_h` is how you build
  a `Dimensions`.
- `Rect` is two corner `Point`s; `contains` uses **inclusive** bounds, and
  `intersect` clamps the corners to the overlapping region.
- `pc::Utf8` in `src/base/Utf8.h` is the single home for UTF-8 encoding,
  decoding and code-point navigation. Widgets and text layout must call it
  instead of keeping local byte decoders.
- `Color` is `uint8_t r,g,b` — no alpha, no equality/printing operators.
- `WindowParameters::name` is
  `std::variant<std::monostate, std::string, std::wstring>`; empty dimensions
  mean "use the platform default".

## Build & test

Build system: **Bazel** (Bzlmod, `MODULE.bazel`). Run from the repo root.

- Build the aggregate library: `bazel build //:pc`
- Bazel 9 removed the native `cc_*` rules, so every `BUILD.bazel` and the
  generated repo build files must `load("@rules_cc//cc:...")`; `MODULE.bazel`
  depends on `rules_cc` and `platforms`. Platform selects use
  `@platforms//os:windows`, not `@bazel_tools//src/conditions:windows`.
  This repo has no `.bazelversion`, so the installed Bazel version decides
  whether the files load.
- Run examples:
  `bazel run //examples:SimpleExample`, `bazel run //examples:ImageExample`,
  `bazel run //examples:WidgetSmoke` (widget/partial-repaint smoke test; it
  repaints via the focused caret timer and exits by itself after ~4s),
  `bazel run //examples:SurfaceSmoke` (offscreen surface: paints every
  drawing operation onto a surface, blits it scaled three times and paints
  the surface mid-window-paint; exits by itself after ~2s)
- There are **no `cc_test` targets**. `//examples:*` are the smoke tests.
  Geometry/value types in `src/base` are header-only and can be unit-tested
  without a window; add tests there for logic changes, not for GL behavior.
- `MODULE.bazel` contains **machine-specific absolute paths** for the Windows
  SDK (`C:/Program Files (x86)/Windows Kits/...`) and `/usr/lib`. Don't edit
  or commit them without asking; the README tells users to set their own.
- Local sibling-checkout override:
  `bazel <cmd> --override_module=portable-canvas=../PortableCanvas`
  (from a consumer repo).
- `examples/BUILD.bazel` hardcodes `BAZEL_DATA_PATH=../../../../../examples/`
  to find assets under `bazel run`. That hack is example-only; don't reuse it
  in library code — use runfiles or an explicit tool.

Agent rules (carried over from the CardsServer briefing):

- Use a dedicated output base, e.g.
  `bazel --output_base=<agent-only path> <cmd> ...`. Sharing the interactive
  user's output base with different flags can shut down their Bazel server
  and discard its analysis cache.
- **Never run `bazel shutdown` or `bazel clean`.**
- Prefer `bazel build`/`bazel test` on the narrow target rather than the whole
  repo; combine selectors in one invocation.

## Linux/X11 backend

- `src/linux/` implements the full backend over X11/GLX (Application,
  WindowImpl, LinuxCanvasImpl, ImageImpl, LinuxSurfaceImpl, GlContext,
  FontImpl with the bundled DejaVu font), mirroring `src/win32/` file for
  file; keep the two backends in lockstep when touching shared behavior.
- Agents working on Windows cannot compile or run the Linux backend; CI
  builds it. Mirror changes on both platforms anyway, and say so when a
  win32-only change needs a linux twin.
- The Linux-side GL entry points load through the same `GlExt` class
  (`glXGetProcAddressARB`); `src/linux/GlContext.cpp` keeps using the GLX
  extension loader for `glXCreateContextAttribsARB` directly.

## Style and code quality

Follow the sibling repo's `style_guide/README.md`: Google C++, **tabs for
indentation**, C++20. Do **not** run clang-format on this codebase: no
formatter option expresses the house style (`if( cond )`, `f(a,b)`, one-line
`if( x ) throw ...;`), so a formatted hunk silently becomes foreign code.
Match surrounding code and don't reformat unrelated whitespace (some files,
e.g. `Color.h`, already use spaces — leave them).

- Every line of a multi-line edit or generated file must carry its own full
  leading tabs; when replacing an anchored snippet, re-indent the whole
  replacement instead of letting continuation lines inherit extra tabs.
  After bulk edits (regex rewrites, multi-line replacements), grep the
  touched files for double-tab runs that should be single (`^\t\t` where the
  block is one level) and fix them before building.
- After any bulk edit, verify the touched ranges by reading them back: line
  numbers shift as replacements change line counts, so re-dump before each
  splice. `powershell -File tools/check_indent.ps1` (run from the repo root;
  pass touched files as arguments to narrow the run) flags space-indented
  lines, under-indented block bodies, and unexplained tab jumps; run it and
  fix every finding before declaring success.

- Always use braces around the body of an `if( ... )`, except for a single
  `return`, `break` or `continue` statement that fits on the same line. A
  braced body never shares its line with the braces: the statement goes on
  its own line after the opening brace, and the closing brace goes on its
  own line.
 - An `else` body always uses braces; the single-statement exception applies
  only to a brace-less `if`. A plain `else` never starts its own line: it is
  written `} else {`, so the braced `if` body it follows closes on the same
  line as the `else`. An `else if` keeps the usual line break: it goes on its
  own line after the closing brace of the preceding block.
- Function and lambda declarations and definitions put a space after the comma
  between parameters (`void func(int a, bool b);`, `[](int a, bool b) { ... }`),
  while calls do not (`func(1,false);`).
- When a line is too long and must break, break it at the first opening
  parenthesis, brace or bracket — never in the middle of an argument or
  expression. Each argument or element goes on its own line exactly one
  indentation level deeper, and the closing delimiter on its own line at the
  construct's own indentation. A braced initialization that does not fit on one
  line breaks the line after the opening brace, and the closing brace goes on
  its own line.
- Designated initializers put a space after the opening brace, after each
  comma and before the closing brace: `T{ .a = 1, .b = 2 }`, not
  `T{.a = 1,.b = 2}`. When one must break, each designated member goes on its
  own line and the closing brace on its own line.
- Braces are used to initialize an object only with designated initializers.
  Constructor calls always use parentheses: `T(1,2)`, `T name(1,2);`, not
  `T{1,2}` or `T name{1,2};`. Types initialized from an element list with no
  designations available (e.g. `std::vector<int>`) are the exception; when a
  constructor overload could silently match, build such containers with
  `push_back` instead.
- Enumerations, array constants and initializer lists put a space after each
  comma and end with a trailing comma: `enum class Suit { clubs, spades, };`,
  `T const values[] = { 1, 2, 3, };`. When such a list breaks, the line-break
  rule applies (one element per line, closing delimiter on its own line) and
  the last element keeps its trailing comma.
- Use `auto` whenever the initializer already spells out the type on the
  right side; never repeat it in the declaration. `int x = 0;` is fine (the
  right side names no type), but write `auto x = static_cast<int>(func());`,
  `auto p = Point(1,2);` and `auto r = Rect{ .leftTop=p,.rightBottom=q };`,
  not `int x = ...`, `Point p = ...` or `Rect r = ...`. This covers
  constructor and aggregate/brace construction, casts, `new`,
  `std::make_unique` / `std::make_shared` and any other expression that
  names the declared type.
  Keep the explicit type when the right side does not name it, e.g.
  `int count = items.size();` or `HWND hWnd = CreateWindowExW(...)`. The
  one exception C++ forces: non-static data members must name their type
  (`std::size_t scroll_ = std::size_t(-1);`, no `auto` members).
- Avoid raw pointers when possible; use references, values or `std::optional`
  for ownership-free state, and `observer_ptr` when an observer is needed.
- Prefer `std::unordered_map` over `std::map` when a container only needs key
  lookups; keep `std::map` when iteration order is part of the behavior.
- Keep header + implementation pairs per class; non-trivial classes do not put
  their whole body in the header.
- Compact style: `if( ... )`, `for( auto && x : ... )`, pimpl with a private
  `std::unique_ptr<Impl>` and the destructor defined in the `.cpp`.
- Head-style include guards: `PORTABLE_CANVAS_<FILE>_<YYYY_MM_DD>_H`.
- IWYU: include what you name directly. Platform headers (`<windows.h>`,
  `<gl/GL.h>`) belong only in `src/win32`. Don't include headers for types
  that only flow through `auto`, return values, or members.
- Don't copy header comments into the `.cpp`.
- No cargo-cult comments and none that restate the C++ standard; comment only
  non-obvious behavior (GL context assumptions, `processMessage` return
  protocol, singleton).
- Error handling: use `std::runtime_error` with `lastWindowsError()` for
  Win32/GL failures (all fixed throw sites now do this). Never let a
  destructor throw; `~ImageImpl`, `~CanvasImpl` and `GlContext::invalidate`
  swallow errors.
- Logging: `windows_error.h` defines `LOG_MESSAGE` (active) and
  `LOG_APP_MESSAGE` (deliberately empty). It used to define `LOG_MESSAGE`
  twice, which warned on every compile; that is fixed. Keep new logging
  behind `LOG_MESSAGE` rather than always-on `std::cerr`.

## Known TODOs and defects

- `Image`'s move constructor is not `noexcept`; move assignment is absent.
- An image that outlives its window cannot free its GPU storage (the context
  is already gone); it only drops the handle. Prefer destroying images while
  their window lives.
- `CanvasImpl` draws `Image`s from other windows' contexts as if the texture
  existed; guard against cross-window images if you expose longer-lived
  canvases.
- No wheel/scroll event yet.
- `CanvasImpl` still swaps buffers through `wglGetCurrentDC()`; that is safe
  only because paint runs inside `GlContext::withCurrent`.
- `Application::stop()` does not post `WM_QUIT`; it relies on the message
  loop checking `running` after `processMessages`.
- `windows_error.cpp` truncation warning on `HWND` was fixed by formatting
  with `uintptr_t`; keep pointer formats width-safe on x64.

## Working rules for agents

- Make surgical changes; preserve the base/platform split and public API.
- Any behavior change in the backend should be verified through
  `bazel build //:pc` plus `bazel build //examples:all`. GL behavior cannot
  be validated headlessly, but window lifetime can: run a two-window binary,
  close one window and confirm the other keeps painting, then close the last
  one and confirm the process exits. There is no `--config=ci` in this repo.
- Update this file when you add a backend, change an invariant, or fix one of
  the defects above.
