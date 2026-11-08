# Shared engine rebuild evidence

These independently scoped ports belong to `feature/engine-fixes`. The active
rebuild plan remains `docs/dev/roadmap.md` on `jkx`. Historical source branches
and the staged working runtime remain unchanged.

## SDL console keyboard identity

Ported from `86dde26c` on the complete lighting-experiments reference. Preserve
physical backtick identity independently of SDL layout text, so Hungarian zero,
o-diaeresis and numpad zero cannot accidentally toggle or be filtered by the
console. Existing SDL event/text ownership remains intact.

`tools/tests/android_console_input.py` compiles production functions against SDL
headers and runs Android/desktop branches, including US, Hungarian and alternate
console layouts. Both passed with Windows Clang 22.1.3 after staged-range
formatting. No interactive keyboard/gameplay qualification is claimed.

## GL face-culling state

Ported from `23080c9a`. Re-enable face culling after the cached state is marked
unknown, including mirrored views. Otherwise a prior UI/subview can leave
culling disabled during depth fill and obscure receivers.

`tools/tests/renderer_backend_cull_state.py` executes production GL_Cull against
counted GL calls. The corrected path passed and a compiled old-behavior mutation
failed as required. This checks state transitions, not final scene screenshots.
