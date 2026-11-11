# Bounded native JPEG decoding

The shared image library now exposes `R_DecodeJpegMemory` for tools that already
hold encoded bytes. It uses the bundled IJG codec, native `idList` output and no
filesystem or renderer state. Baseline, multiple-scan and progressive YCbCr and
grayscale JPEGs produce top-to-bottom RGBA8 with initialized opaque alpha.
Other color spaces are explicitly unsupported; no placeholder pixels are returned.

The ordinary `LoadJPG` path also uses this decoder. Invalid files now produce a
warning and return no pixels instead of terminating the engine or padding an
unbounded memory source. Existing image-manager default substitution remains
separate from successful decoding. Timestamp-only probes keep their existing
behavior. Generated images can bypass source decoding, so this change does not
revalidate every existing cache entry.

## Bounds and ownership

Defaults allow 64 MiB of encoded input, an 8192-pixel maximum dimension,
16,777,216 pixels, 256 MiB of accounted working memory and 64-million work units.
The caller can supply tighter limits and a cancellation callback. Input bytes,
decoder context, owned RGBA output and actual codec pool allocations contribute
to the working budget. A fixed allowance covers local/allocator overhead; this
is not a whole-process RSS limit. Work includes input size, scanline processing
and codec progress, rather than elapsed time.

The first-party JPEG memory backend preserves the existing non-backed-store
allocation contract. Budget accounting is associated with each managed decoder's
error context; ordinary JPEG users retain ordinary allocation behavior. No global
budget, thread-local state or runtime module interface is introduced. Bundled
codec implementation files remain unchanged; its configuration enables the
existing multiple-scan/progressive decoder. Source discovery replaces the old
`jmemnobs.c` backend with the first-party equivalent, avoiding duplicate symbols.

The memory source never supplies bytes beyond its declared span or manufactures
an end-of-image marker. Malformed data, truncation, cancellation and limit failures
clear partial output and leave dimensions zero. Aliased encoded/output storage
is rejected without freeing or changing the input. Codec recovery state lives
off the setjmp stack; no nontrivial C++ lifetime is skipped by an error jump.
Input bytes remain unchanged.

## Reproducible validation

Build `openq4-image-decode-test` and run the Meson `image-tools` suite. Its original
fixtures are encoded with the bundled codec and decoded by the production helper.
They cover baseline/progressive color/grayscale, RGB channel order, initialized
alpha, all truncation prefixes, cancellation, work/pixel/memory limits, codec pool
budgets, aliased output and input preservation. The support header replaces only
runtime allocation services; the codec and native `idList` are real implementations.
The test uses the production codec source list, so accidentally retaining both
allocator backends causes a link failure instead of an unrelated green fixture.

`rendererMaterialImageInfo <material> <stage>` explicitly loads a native stage's
image and reports its uploaded dimensions, texture type and default-substitution
state. It adds no rendering algorithm or image-policy change. Like the UV
diagnostic, indices refer to parsed/sorted native stages.

The Python `tools/tests/image_decode_runtime.py` harness reuses the fixed baseline
runtime and an isolated quiet profile, without changing the playable stage. Its
fixture generator writes an original progressive JPEG; one hidden engine session
checks real 2D upload and malformed-image recovery. Generated-cache hits cannot
qualify the source path. New fixture cache writes are disabled for that session.
Example invocation from a qualified integrated checkout:

```
python tools/tests/image_decode_runtime.py --runtime .tmp/runtime/baseline --generator builddir/openq4-image-decode-test.exe --q4-base "D:/games/steam/steamapps/common/Quake 4" --test-cfg .tmp/jkx/test-profiles/converter-export/jkx/jkx_test.cfg
```

Windows Clang 22.1.3 Release client, dedicated and OpenGL renderer builds pass.
The native image suite and all three converter test targets pass. Fresh
selected-file clangd checks have no errors;
pre-existing warnings outside the new code remain. The hidden engine test uploads
the valid image at 7×5, type 2D, without substitution; the malformed image reports
failure and uses the existing 8×8 default while the engine continues to quit normally.
Source-list review found and corrected a legacy-allocator exclusion error before
final qualification. The integrated rebuild has no duplicate-allocator warning;
the built static library contains `JpegMemory.cpp` and excludes `jmemnobs.c`.
The engine upload/recovery harness passes again on that corrected build, followed
by the existing material/UV/scene binding and sealed native compiler fixtures.
The earlier build with both backends is excluded from allocator qualification.

All six source Kejim sky JPEGs decode at their expected dimensions: five 1024×1024
faces and one 64×64 face. Retail metadata remains unchanged. This verifies decoding,
not cubemap conversion, source-to-cube orientation, rendered pixel color, gameplay
or native Linux/macOS execution. Those gates remain outside this scoped evidence.

## Bounded TGA memory input for native tools

`R_DecodeTgaMemory` shares the JPEG decoder's limits, cancellation and output
contract. It accepts raw/RLE 24/32-bit true-color and 8-bit grayscale data,
normalizes all four image origins to top-left RGBA8, and retains source alpha.
Palette, 16-bit and interleaved formats fail explicitly. This adds a shared tool
API; the ordinary runtime TGA file loader is unchanged.

Native fixtures cover raw/RLE packets, maximum repeat runs crossing row boundaries,
24/32-bit channels, grayscale, image IDs, all four origins, every truncated prefix,
overflowing packets, resource limits, cancellation after partial output, alias
rejection and input preservation. These CPU fixtures pass with Windows Clang;
converter use, skybox export and rendered orientation remain separate gates.
