# Native shader records and authored lighting metadata

The native converter now indexes Raven shader text into immutable token,
definition, stage and directive-line records. This extends
[scoped PK3 access](q3-converter-native-archives.md) under JKX-R06 in
[the roadmap](roadmap.md). It is a source-record decoder, not yet a native
material generator or a rendered-material qualification.
The subsequent [native material stage](q3-converter-native-materials.md) consumes
these records for a strict supported subset; the decoder evidence below retains
its original scope.

```
q3Convert shader-info <OS shader source path>
```

The engine command reads an explicit source file and reports definition/stage
counts and authored lighting metadata categories. It writes no materials or
lights. Source PK3 archives remain outside the running SDK search path.

`shaderView_t` uses native `idList` arrays with borrowed original source bytes.
It preserves token spelling, case, literal backslashes, line numbers, parentheses,
stage order, duplicate definitions and unknown directives. Queries compare ASCII
case-insensitively. Definition matching enumerates source-order duplicates rather
than deciding a whole-library precedence policy. Directive records retain their
shader and absolute stage identities; global directives use stage index -1.

Line boundaries remain explicit because variable-length `animMap` frame lists
depend on them. A line can contain several keywords: retaining its tokens does
not establish semantic translation of every operation. Braces inside quoted
strings do not change stage ownership, and block-comment newlines remain visible
to directive grouping. Quoted names retain complete source extents. The decoder
rejects incomplete quotes/comments, nested stages, incomplete definitions, empty
directive keys and hidden payload after NUL termination. Unknown valid directive
lines remain available rather than becoming successful no-ops.

Lighting classification identifies surface brightness, sunlight, light images,
light RGB and subdivision directives, including legacy surface/sun aliases.
`q3map_sunExt` remains distinct, with all extra tokens retained. Uninterpreted
`q3map_light*` families remain identifiable as other lighting/bake metadata.
Arguments are still raw source tokens: no brightness normalization, emission
color averaging, sun evaluation or unsupported-parameter approximation is claimed
here. Material and authored-light export can consume this same representation.

The default input limit is 16 MiB, with 65,536-byte tokens, two million tokens,
65,536 definitions, 262,144 stages and one million directive lines. Count passes
precede allocation, under the shared 512 MiB memory and 64-million-work defaults.
Scanning and structural passes check cancellation and work; failed opens expose
no partial records. Diagnostics identify a source byte and line, including EOF
for unclosed definitions. Memory estimates include source bytes, metadata and
allocator allowance, not whole-engine RSS. This is an original native decoder
rebuilt against the complete old JKX material reference; the old STL parser is
neither linked nor used as a second runtime.

Native fixtures pass for compact/quoted definitions, stage/global ownership,
duplicate enumeration, animation lists, vector punctuation, unknown directives,
lighting categories, deterministic spans/lines, invalid indices, malformed input,
EOF locations, limits and cancellation. The production parser compiles into the
Windows Clang 22.1.3 Release client and dedicated server. Fresh selected-command
clangd checks and both registered Q3 converter test targets pass.

All 100 per-archive retail shader files parsed successfully, including package
overrides: 4,668 definition records, 9,446 stages, 36,993 directive lines and
202,055 tokens. These include 182 surface-light lines, 72 sun lines and 252 other
lighting/bake metadata lines. They are source records across both titles, not
counts of generated lights or unique runtime materials. The existing independent
ZIP/SHA-256 comparison still verifies the original 1,571,838 bytes and unchanged
retail archive metadata. The audit now retains parser failure locations in its
report if a file fails.

A hidden native engine tool session with accepted `fs_game jkx` and the quiet
test CFG parsed an original fixture as one definition, one stage and three
directive lines, retaining its surface-light and extended-sun records. It exited
zero. No map was played or native material rendered. The fixed baseline runtime
and converter-export profile were reused; playable content and saves remain
unchanged. Raw inputs, reports and logs remain local and ignored.

Ordered shader-library resolution, numeric/operation semantics, image dependency
conversion, native declarations, lighting export and rendered retail scene
qualification remain open. Native Linux/macOS execution also remains unqualified.
