// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// ForceGrip checks forceJumpZStart only on acquisition. The held target
// normally leaves the floor and must not be rejected just for doing so.
constexpr bool GripJumpingSP( bool player, float playerStart, bool jumping, float npcStart ) {
	return player ? playerStart != 0.0f : jumping && npcStart != 0.0f;
}

constexpr bool LightningParrySP( bool qualified, bool held, bool ready, bool down, bool special ) {
	// Rank zero still receives the parry and its attack delay. The separate
	// defense roll cannot prevent damage without at least one rank.
	return qualified && held && ready && !down && !special;
}

constexpr int LightningShockTimeSP( bool dead, bool droid ) {
	return dead || droid ? 4000 : 500;
}

constexpr int LightningAbsorbedSP( int damage, int residual ) {
	return residual == 0 ? 0 : residual == 1 ? damage / 4 : residual == 2 ? damage / 2 : damage;
}

constexpr bool CounterGlowSP( bool running, bool noPenalty ) {
	return !running && !noPenalty;
}

// Jedi_PlayBlockedPushSound reserves speech even when G_AddVoiceEvent
// declines a busy voice channel. Academy filters friendly pushes first.
constexpr bool BlockedPushSoundSP( bool academy, bool enemy, bool sameSide, int health, int deadline, int now ) {
	return ( !academy || enemy || !sameSide ) && health > 0 && deadline < now;
}

} // namespace jkx
