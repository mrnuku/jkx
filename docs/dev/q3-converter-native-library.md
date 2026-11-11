# Native effective shader library

The converter now owns a bounded collection of shader records over its ordered
retail PK3 inputs. It supplies automatic source lookup to
[native material export](q3-converter-native-materials.md), under JKX-R06 in the
[roadmap](roadmap.md). Map-wide material binding remains a subsequent gate.

```
q3Convert material <retail base directory> - <shader name> <output stem>
```

The `-` selector searches the effective library instead of requiring the caller
to name the containing shader file. Explicit member selection remains available
and still rejects duplicate definitions within that selected file. Neither mode
mounts source game archives or activates campaign state.

## Ownership and precedence

`assetSet_t::List` enumerates immediate directory children with a normalized
extension, resolves archive overrides and returns deterministic lexical paths.
Nested directories are excluded. Source files shadowed by a later archive are
not parsed; a malformed effective file fails the library explicitly.

`shaderLibrary_t` retains each effective file's bytes and immutable decoded view.
Records remain valid after the source archive collection is closed. Every
definition records its logical name, source-file identity and original shader
index. Duplicate records remain enumerable. Lookup uses the highest lexical
effective filename first, then the first definition within that file. It does
not silently discard duplicate provenance.

The Raven renderer reference concatenates shader files in reverse filesystem
list order and accepts the first matching definition. This rebuild fixes the
file order lexically rather than inheriting filesystem traversal order. Exact
retail behavior for conflicting definitions is therefore not claimed. The
existing standalone converter reference also traversed ordered paths, but used
last assignment for same-file duplicates; this native policy makes the choice
explicit. JK2's installed effective library contains no duplicate names.

## Resource and failure behavior

Defaults allow 4,096 effective files and 65,536 definition records under the
shared 512 MiB memory and 64-million-work limits. Listing, source parsing,
definition indexing, array growth and sorting are budgeted. Native array-growth
accounting includes temporary ownership of old and replacement arrays. Individual
shader files retain the parser's 16 MiB input limit. Cancellation is propagated
through listing and parsing. Failed opens release all partial files and expose
no usable partial library; diagnostics retain source, archive and parser context.
Memory figures are bounded working-state estimates, not whole-process RSS.

## Evidence

All three converter test targets pass. The archive driver now runs 11 generated
fixture cases, including file overrides, normalized lookup, first-definition
selection, cross-file duplicates, missing names, nonrecursive listing,
deterministic output and retained ownership after archive closure. Malformed
later files, unsafe names, work exhaustion, memory exhaustion, file/definition
limits and cancellation fail without exposing partial records.

The retail audit independently verifies each original shader-file SHA-256 with
Python ZIP reads, then compares the library's counts with the effective set of
those decoded files. The effective sets differ from per-archive totals because
later archive members replace earlier versions:

| Title | Effective files | Definition records | Duplicate records | Supported plans | Peak estimate |
| --- | ---: | ---: | ---: | ---: | ---: |
| JK2 | 29 | 1,191 | 0 | 240 | 15,191,336 bytes |
| JK3 | 68 | 3,391 | 26 | 596 | 25,021,546 bytes |

Supported-plan counts include duplicate records; they do not establish rendered
material coverage. All eight archive checks and both library checks pass, with
unchanged retail file size/modification metadata. The reusable audit writes only
its explicit ignored report destination.

Windows Clang 22.1.3 Release client and dedicated builds pass. Fresh clangd checks
for the library, archive collection and converter command are clean. Linux/macOS
runtime execution remains unqualified. No STL or inferred types were added to
the native converter; Python remains orchestration and independent auditing.

A hidden native engine session using the fixed baseline runtime and quiet test
profile selected `shaders/imperial.shader`, definition 2, through automatic
library lookup. It generated the JK2 `textures/impdetention/lpanel6tuw` material,
forced native parsing (opaque coverage, four native stages), verified the copied
images against independent retail ZIP reads and exited zero. No map was played
or material rendered; this establishes command integration and source/image
identity rather than visual qualification.

The complete lighting-experiments reference remains in rebuild scope. This
library retains its source lighting metadata but does not yet regenerate native
lights, grids, ray-trimmed projectors, tags or gameplay. Existing staged scenes,
saves and interactive profiles remain unchanged.
