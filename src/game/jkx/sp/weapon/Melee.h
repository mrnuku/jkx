// Copyright (C) 2026 JKX
#pragma once

class idActor;

namespace jkx {

bool DroidMeleeSP( const idActor &actor );
int PickMeleeAnimSP( idActor &actor, bool alternate, bool droid );
int MeleeDurationSP( idActor &actor, int animation );

constexpr int MeleeReachSP( bool player ) {
	return player ? 32 : 64;
}

// NPC_SetMiscDefaultData's comparison is nonzero for every NPC except
// Chewie, despite the adjacent comment about him losing his bowcaster.
constexpr bool HeavyMeleeSP( bool academy, bool npc, bool chewie ) {
	return academy && npc && !chewie;
}

constexpr int MeleeDamageSP( bool player, bool alternate, bool droid, bool heavy, int skill, int roll ) {
	const int base	= player ? 3 : 2 * skill + 1;
	const int scale = droid ? 1 : ( player && !alternate ? 1 : 2 ) + roll;
	return base * scale * ( heavy ? 4 : 1 );
}

constexpr int MeleeDelaySP( bool droid, int now, int debounce ) {
	return droid || debounce > now ? 0 : 300;
}

constexpr int MeleeHoldSP( bool academy, int frames, int frameTime ) {
	return frames > 0 ? ( frames - ( academy ? 1 : 0 ) ) * frameTime : 0;
}

} // namespace jkx
