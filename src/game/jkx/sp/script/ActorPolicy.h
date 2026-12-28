// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int ScriptVital( int value, int maximum, bool capped, bool armor ) {
	// Both campaigns only cap the local player. Arena caps every client,
	// including NPCs. Q3_SetArmor, unlike Q3_SetHealth, has no lower clamp.
	if ( !armor && value < 0 ) {
		return 0;
	}
	return capped && value > maximum ? maximum : value;
}

constexpr float ScriptDesiredPitch( float pitch, int up, int down ) {
	if ( pitch < -1 && pitch < 1 - up ) {
		return float( 1 - up );
	}
	if ( pitch > 1 && pitch > down - 1 ) {
		return float( down - 1 );
	}
	return pitch;
}

// Q3_SetAggression writes the authored stat directly. Jedi combat applies its own bounds later.
constexpr bool ScriptAggression( int value ) {
	return value >= 1 && value <= 5;
}

// Both SP versions of Q3_SetSolid preserve the movement mask for SFB_NOTSOLID spawns.
constexpr bool ScriptChangesBodyMask( bool npc, int spawnFlags ) {
	constexpr int notSolid = 64;
	return npc && !( spawnFlags & notSolid );
}

constexpr int NonSolidClipMask( int mask, int body, bool npc, int spawnFlags ) {
	return ScriptChangesBodyMask( npc, spawnFlags ) ? mask & ~body : mask;
}

// SolidifyOwner narrows the unconditional write made on immediate Q3_SetSolid success.
constexpr int SolidClipMask( int mask, int body, bool npc, int spawnFlags, bool retry ) {
	return !retry || ScriptChangesBodyMask( npc, spawnFlags ) ? mask | body : mask;
}

// Only Academy G_Damage checks PW_INVINCIBLE independently of FL_GODMODE.
// In Outcast, SET_INVINCIBLE false can leave the powerup visual running.
constexpr bool ScriptDamageGuardSP( bool academy, bool god, bool power, bool noProtection = false ) {
	return !noProtection && ( god || ( academy && power ) );
}

// Both G_Damage implementations strip DAMAGE_NO_PROTECTION from hits
// against non-player entities carrying FL_GODMODE or FL_UNDYING.
constexpr bool ScriptBypassNPCSP( bool noProtection, bool god, bool undying ) {
	return noProtection && !god && !undying;
}

constexpr bool InvincibilityActiveSP( bool scripted, int now, int twinUntil, int swordUntil ) {
	return scripted || twinUntil > now || swordUntil > now;
}

// G_Damage allows the player to kill an ally marked FL_UNDYING. The
// explicit no-kill flag still wins, including for a friendly saber touch.
constexpr bool ScriptThresholdSP( bool undying, bool bypass, bool playerHitAlly, bool noKill ) {
	return noKill || ( undying && !bypass && !playerHitAlly );
}

// Raven G_Damage checks FL_UNDYING after damage and before Killed.
constexpr bool ScriptSurvives( int before, int after, bool undying, bool bypass, bool playerHitAlly = false,
							   bool noKill = false ) {
	return before > 0 && after <= 0 && ScriptThresholdSP( undying, bypass, playerHitAlly, noKill );
}

// Academy only suppresses BSET_DEATH in the opposing-client branch.
// The twins do not grant FL_UNDYING by themselves.
constexpr bool ScriptDeathCallbackSP( bool opposingClient, bool roshTwinPresent ) {
	return !opposingClient || !roshTwinPresent;
}
}
