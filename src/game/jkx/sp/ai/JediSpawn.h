// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// NPC_Begin tests the class before the Academy boss list. In particular,
// tavion_scepter uses CLASS_REBORN and keeps her profile health.
constexpr int JediHealthSP( int mapHealth, int profile, int skill, bool exempt, bool academyBoss, int increment ) {
	if ( mapHealth ) {
		return mapHealth;
	}
	if ( !profile ) {
		return 100;
	}
	if ( exempt ) {
		return profile;
	}
	if ( academyBoss ) {
		return ( profile * ( 3 + skill ) + 3 ) / 4;
	}
	return profile + increment * skill;
}

constexpr int JediHealthSP( int mapHealth, int profile, int skill, bool exempt, bool academyBoss ) {
	return JediHealthSP( mapHealth, profile, skill, exempt, academyBoss, profile / 4 );
}

// Academy's Reborn Masters share CLASS_SHADOWTROOPER, not its cloaking device.
constexpr bool JediCloakSP( bool academy, bool shadowClass, bool shadowType ) {
	return shadowClass && ( !academy || shadowType );
}

// The pain timer's exact boundary leaves the device in its previous state.
// Academy sets EF_FORCE_DRAINED on grabs, not ordinary ranged Drain hits.
constexpr bool JediCloakedSP( bool academy, bool cloaked, bool lit, bool thrown, int health, int gripUntil,
							  int grabbedUntil, int painUntil, int now ) {
	if ( lit || thrown || health <= 0 || gripUntil > now || ( academy && grabbedUntil > now ) || painUntil > now ) {
		return false;
	}
	return painUntil < now || cloaked;
}
}
