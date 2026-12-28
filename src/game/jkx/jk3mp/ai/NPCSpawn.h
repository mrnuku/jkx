// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// SP_NPC_spawner schedules automatic spawns after the temporary map
// entities have been removed. Only triggered spawns use the map delay.
constexpr int NPC_AUTO_SPAWN_MS = 350;
constexpr int NPC_BEGIN_MS		= 100;

constexpr int NPCSpawnCountJK3MP( int count ) {
	return count ? count : 1;
}

// Only SP_NPC_spawner applies the zero default. A later SET_COUNT of
// zero still allows the pending spawn and then disables the use callback.
constexpr int NPCRemainingJK3MP( bool triggered, int count ) {
	return !triggered ? 0 : count == -1 ? -1 : count > 1 ? count - 1 : 0;
}

constexpr int NPCSpawnWaitJK3MP( float seconds ) {
	return seconds == 0 ? 500 : int( seconds * 1000 );
}

// NPC_Begin increases the turn rate of Reborn and Shadowtroopers by
// class, including the cultists carrying a blaster or fighting unarmed.
constexpr float RebornYawSpeedJK3MP( float rate, int skill ) {
	return skill == 1 ? rate * 1.25f : skill == 2 ? rate * 1.5f : rate;
}

constexpr int NPCSpawnHealthJK3MP( int authored, int profile, int skill, bool excluded ) {
	// NPC_Begin adds a quarter per skill level after truncating that
	// quarter. A mapper override skips the skill adjustment entirely.
	return authored ? authored : !profile ? 100 : excluded ? profile : profile + ( profile / 4 ) * skill;
}

constexpr int NPCInitialHealthJK3MP( int authored, int profile, int skill, bool excluded, bool rancor ) {
	// NPC_SetMiscDefaultData multiplies the entity field before the
	// fallback copies max health. A profile alone is not quadrupled.
	if ( rancor && authored > 0 ) {
		return authored > 536870911 ? 2147483647 : authored * 4;
	}
	return NPCSpawnHealthJK3MP( authored, profile, skill, excluded );
}

constexpr int NPCTeamJK3MP( bool assigned, int team, int owner, int ally, int protectedTeam ) {
	return assigned ? team : owner ? owner : ally ? ally : protectedTeam;
}

constexpr bool NPCTelefragJK3MP( bool self, bool client, bool solid, bool owner ) {
	// Dead clients still count while their body remains solid.
	return !self && client && solid && !owner;
}

enum class npcSpawnDecision_t {
	Begin,
	Retry,
	Fail
};

constexpr npcSpawnDecision_t NPCBeginJK3MP( int flags, bool occupied, int wait ) {
	return ( flags & 64 ) || !occupied ? npcSpawnDecision_t::Begin
		   : wait < 0				   ? npcSpawnDecision_t::Fail
									   : npcSpawnDecision_t::Retry;
}

} // namespace jkx
