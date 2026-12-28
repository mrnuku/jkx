// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool KeepScriptEnemySP( bool academy, bool locked, bool valid ) {
	return academy && locked && valid;
}

// NPC_ApplyScriptFlags gives SCF_RUNNING precedence but leaves both
// script bits intact. Clearing running may uncover the walking order.
constexpr bool ScriptWalkSP( bool walking, bool running ) {
	return walking && !running;
}

constexpr bool SuspendStanceSP( bool charmed, bool moving ) {
	return charmed && moving;
}

// Q3_GetFloat masks with the SET enum, not SCF_FORCED_MARCH. The enum
// values differ and only Academy accidentally exposes SCF_LEAN_LEFT.
constexpr int ScriptMarchReadSP( bool academy, bool crouch, bool noResponse, int lean ) {
	return ( crouch ? 1 : 0 ) | ( noResponse ? 128 : 0 ) | ( academy && lean < 0 ? 16 : 0 );
}
}
