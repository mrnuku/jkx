# JKX C/C++ source style

The JKX rebuild uses the root `.clang-format`, qualified with **clang-format
23.1.7**. Use the 23.x formatter family for this profile; validate another major
version before changing that requirement. This is a layout contract, not a
change to the project's C++20 language level.

## Source basis

The profile follows the dominant id/Raven style in the pristine `main` baseline
`ef29a3c2`, rather than the compressed additions on the old JKX branches:

| Reference | Observed convention |
| --- | --- |
| `src/idlib/containers/List.h`, `idList::Clear` and `idSwap` | Tab indentation, attached braces, explicit types, separate statements. |
| `src/game/Light.cpp`, `idLight::SetLightLevel` and `GetColor` | Spaces inside parentheses and subscripts, pointers/references beside names, aligned adjacent assignments. |
| `src/framework/FileSystem.cpp`, `idModInfoCompare` | Readable control blocks, explicit locals, existing comment-divider convention. |

Those files contain historical inconsistencies. The formatter is a consistent
approximation, not a byte-for-byte reproduction of every original layout.
The four-column tab stops and 120-column code limit are explicit rebuild choices.
Existing comment dividers, copyright notices, include order and qualifier order
are preserved. Templates use the formatter's compact angle-bracket spacing;
original mixed template spacing is not reproduced. Comments and string literals
may exceed the code column limit.

## Layout

- Use tabs for indentation, with four-column stops; continuation indentation is
  four columns. Let clang-format handle alignment.
- Attach opening braces to declarations and control statements. Keep `} else {`
  on one line. Write each branch and loop body as a braced block.
- Put spaces inside nonempty parentheses and square brackets: `Call( value )`,
  `if ( ready )`, `values[ index ]`. Keep pointers and references next to their
  names: `const idDict *rules`, `const idVec3 &origin`.
- Write one statement and one variable declaration per line. A conventional
  `for` header still contains its two semicolons. Expand short functions,
  lambdas, loops and conditional bodies over multiple lines.
- Use blank lines to separate logical steps. Do not manually pad statements to
  reproduce incidental whitespace in a particular old file.
- Preserve existing function signature spelling and comment dividers. Formatting
  does not add `void` parameters, rename APIs or change declaration order.

## Explicit types

New and rebuilt JKX code must not use `auto`, including range-loop variables,
structured bindings, generic-lambda parameters or `decltype(auto)`. Spell the
actual type, a meaningful type alias, or the container's iterator type. Do not
replace `auto` with `decltype(expression)` merely to hide deduction.

Use clangd's semantic type information when converting existing declarations.
Preserve references, constness, signedness, decay, lifetime and ownership. An
inferred lambda closure has no spellable type: use a named helper/function
object where a stored callable is needed, or pass a lambda with explicit
parameter types directly to the consuming algorithm. Do not blanket-convert
closures to `std::function`; that can add allocation and change semantics.

These are migration requirements. Existing upstream or unported code is not
silently declared compliant, and the formatter does not remove `auto` or split
multi-variable declarations. Type rewrites need their own review, diagnostics,
build and focused behavior checks.

## Game and integrated converter library policy: no STL

Game code in `src/game/`, `src/mpgame/` and game-owned headers/helpers compiled
into the JKX module, plus the rebuilt reusable Q3-family converter under `src/tools/q3converter/`,
must use the existing idTech/SDK libraries. Do not use STL
containers, algorithms, strings, smart pointers, callable wrappers, or related
standard-library abstractions for memory, files, time or threading in the game.
This applies to the completed rebuilt module, including any older game code
carried forward; untouched or unported code has not thereby passed this gate.

Use `idList`/`idStaticList` for collections, `idStr` for strings, `idDict` and
`idHashIndex` where appropriate, `idMath` for engine math, and the established
memory, event, filesystem and platform interfaces. Inspect the existing library
before writing a substitute. When an operation is missing, add a small reusable
method to that library/class, independently of JK gameplay, and validate its
bounds, ownership, ordering and allocation behavior. Keep a generic shared
library extension independently reviewable with the shared engine changes.

Do not hide STL behind an alias or adapter, or create a parallel set of JKX
collection classes. Preserve reference and ownership semantics during migration;
replacing a smart pointer requires identifying the engine's actual owner and
cleanup path. Callback work must use the existing SDK event/callback interfaces
where suitable, rather than introducing `std::function`.

The rebuilt converter is an engine tool following the native compiler/tool
structure, with idTech types and no STL. The old standalone converter remains a
reference until its operations have been rebuilt; its existing STL use is not a
compliance precedent for the integrated implementation. Unrelated standalone
developer tools may use STL with explicit types. C runtime functions and primitive types are not STL, and
should follow the existing engine conventions. Third-party implementation code
is outside the style migration. Clang-format cannot enforce this policy: the
semantic inventory and game-module review must establish compliance.

## Applying the profile

Start with explicitly selected rebuilt files. Do not format the repository,
third-party dependencies, ignored reference checkouts, generated files or staged
runtime trees. `.clang-format-ignore` excludes the local dependency/output trees.
Keep layout-only changes separate from semantic and behavior changes. In shared
upstream files, format only the rebuilt section; preserve unrelated code to keep
upstream merges reviewable. The root profile does not retroactively restyle main.

With clang-format 23.x on PATH:

```powershell
clang-format --style=file --dry-run --Werror docs/dev/style/jkx-format-sample.cpp
clang-format --style=file -i path/to/an/explicitly-selected-file.cpp
```

The [compressed specimen](style/jkx-format-before.txt) and
[formatted specimen](style/jkx-format-sample.cpp) contain the same code. They are
documentation specimens, not a placeholder game module or a ported feature.
Generate the latter with:

```powershell
clang-format --style=file --assume-filename=docs/dev/style/jkx-format-sample.cpp docs/dev/style/jkx-format-before.txt
```

Clang-format supplies layout, not semantic validation. `InsertBraces` and other
syntax-removal transformations are disabled. New code must supply the required
braces and separate declarations itself. The next rebuild stage connects
clangd-resolverator to a freshly generated Meson compilation database; this first
stage does not qualify the old build directory or import gameplay code.

## Validation, 13 December 2026

Clang-format 23.1.7 reproduced the checked-in sample from the compressed
specimen and passed the sample dry run with warnings treated as errors.
The Git wrapper reported no layout changes on the C++ diff in `ee4534303`.

## Validation, 8 November 2026

The profile parses with clang-format 22.1.3. The checked-in specimen is a fixed
point of the formatter. Both versions pass C++20 syntax checking and have the
same 168-token compiler stream after locations and whitespace flags are removed.
The reference source files remain unchanged. No game binaries, runtime assets,
input bindings or gameplay behavior change in this stage.

The option semantics are documented by [LLVM's clang-format reference](https://clang.llvm.org/docs/ClangFormatStyleOptions.html).
The active rebuild work and remaining gates live in [the roadmap](roadmap.md).
