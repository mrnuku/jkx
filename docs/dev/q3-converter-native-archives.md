# Scoped native PK3 source access

The integrated converter now reads source PK3 archives through the engine's
existing unzip implementation. This is the archive dependency stage of JKX-R06
in [the roadmap](roadmap.md), ahead of shader interpretation and native material
generation. It does not mount JK archives in the SDK filesystem search path.

```
q3Convert extract <OS PK3 path> <logical member> <output stem>
```

The command writes `source/q3convert/<stem>.bin` under the active mod's writable
profile. An explicit portable stem owns the output name; archive member names
are never used as destination filesystem paths. Existing final/pending outputs
are rejected. The CRC-checked member is synchronized, closed and promoted from a
pending file; failed writes remove only that pending file. The console records
member identity, byte count and native SHA-256. BSP bytes can then be passed to
the existing scene/model commands through their explicit OS input path.

## Adapter behavior and bounds

`archiveView_t` indexes one archive and owns one scoped native unzip handle. The
caller supplies the actual file length from a read-only native handle and keeps
the archive immutable while it is indexed/read. Entry records retain original
central-directory ordinals and positions, compressed/uncompressed lengths and
CRC. Native `idList` heap operations produce deterministic name/ordinal ordering;
case-insensitive normalized lookup selects the last duplicate within an archive.
Cross-archive precedence remains a later source-collection responsibility.

The adapter rejects unsafe file paths, embedded-NUL names, non-portable aliases,
symlink/special entries, unsupported compression/encryption/format versions and
out-of-range directory positions. Directory entries do not become files. It
supports the existing engine's stored/deflated ZIP32 path, with archive lengths
below the native signed-int file limit and fewer than 65,535 central records.
ZIP64 and multi-volume formats are unsupported. Windows Unicode archive paths
and native Linux/macOS execution remain unqualified; the adapter inherits the
existing unzip library's host-path handling.

The library offers both a bounded buffer read and a native `idFile` streaming
sink. Buffer reads default to 64 MiB per member, while streaming defaults to a
512 MiB output ceiling and uses a 64 KiB transfer buffer. Metadata, sorting copies,
output storage and a conservative 1 MiB unzip-workspace reservation are charged
against the 512 MiB working-memory default. This is operation accounting, not
whole-engine process RSS. The caller separately accounts for retained data it
supplies to a streaming sink.

Indexing and transfer chunks check cancellation and work limits. Read failures
clear owned output buffers; a failed streaming destination may contain a partial
write and remains the caller's transaction responsibility. The native backend
validates the selected member and its CRC on complete reads. This stage does not
claim a new hardened ZIP implementation or archive-format support beyond that
native backend. No upstream unzip code was copied into the converter or changed.

## Evidence

Eight generated-archive regression cases pass with the production adapter and
actual engine unzip/hash translation units. They cover stored and deflated
payloads, normalized lookup, duplicate precedence, directory/empty members,
missing/truncated archives, CRC failure, unsafe paths, symlinks, unsupported
compression/encryption/version, indexing/read budgets, cancellation and partial
sink failure. Independent Python ZIP/SHA-256 verifies content, while every case
also verifies input files are unchanged. Only native allocator/filesystem service
scaffolding is supplied to the standalone fixture target; containers and archive
decoding are not replaced.

All eight installed JK2/JK3 `assets*.pk3` archives passed the retail audit: 37,167
file entries and 100 per-archive shader files, including cross-package overrides.
The 1,571,838 shader bytes matched independent Python ZIP/SHA-256 reads. The audit
checks both buffer and streaming results and verifies archive size/mtime remains
unchanged. Maximum recorded indexing/read working estimate was 17,533,912 bytes.
Reports remain ignored in the reusable rebuild scratch directory.

Windows Clang 22.1.3 Release client/dedicated builds, fresh selected-command clangd
diagnostics and native archive fixtures pass. A hidden engine tool session used
`fs_game jkx` and the quiet test CFG to extract a 2,061-byte compressed synthetic
Raven BSP. Its bytes matched the source independently. The same session converted
the extracted BSP; native dmap then compiled the authored-start room and emitted
collision data without a leak. Both tool processes exited zero. The fixed
baseline runtime/profile was reused, preserving the playable runtime, saves and
retail inputs. No gameplay or vanilla Q4 map test was performed.

Shader parsing, image resolution/conversion, native material response, ordered
multi-archive collection and complete retail scene qualification remain open.
