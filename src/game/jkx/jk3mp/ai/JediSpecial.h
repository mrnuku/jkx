// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/JediAmbush.h"

namespace jkx {
// Jedi_CheckCloak leaves the previous state alone on the exact pain deadline.
constexpr bool JediCloakStateJK3MP( bool cloaked, bool lit, bool flying, int remaining ) {
	return !lit && !flying && ( remaining < 0 || ( !remaining && cloaked ) );
}

// Only the explicit melee profile gets OpenJK's destroyer behavior.
// The map alias NPC_Cultist_Destroyer actually spawns "cultist".
constexpr bool JediDestroyerJK3MP( bool reborn, bool melee, bool named ) {
	return reborn && melee && named;
}

constexpr bool JediArmDestroyerJK3MP( int reach ) {
	return reach <= 32;
}

constexpr bool JediExplodeJK3MP( int deadline, int now ) {
	return deadline > 0 && deadline <= now;
}

// ForcePowerUsableOn exits for vehicles before the Siege NPC veto.
constexpr bool JediLightningTargetJK3MP( bool siege, bool vehicle ) {
	return vehicle || !siege;
}

constexpr bool JediIncomingBladeJK3MP( float distance, float approach ) {
	return distance < 200 && approach > 0.5f;
}

// Jedi_CheckDanger deliberately checks the ambusher's own side.
constexpr bool JediAmbushDangerJK3MP( bool self, bool sameTeam ) {
	return self || sameTeam;
}

constexpr bool JediFollowHiltJK3MP( float speedSquared ) {
	return speedSquared == 0;
}

constexpr bool JediVictoryWalkJK3MP( bool chase, float horizontalSquared ) {
	return chase && horizontalSquared > 4096;
}
}
