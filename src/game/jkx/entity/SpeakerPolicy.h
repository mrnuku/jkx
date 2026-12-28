// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// CG_CustomSound searches Duel before the matching combat and Jedi
// slots. NPCs register neither player-only bank, so these collisions
// resolve to silence in Duel even when the NPC has its own sample.
constexpr bool NPCVoiceBankJK3( bool duel, bool duelAlias, bool teamAlias ) {
	return !teamAlias && !( duel && duelAlias );
}

constexpr bool NPCSpeechPendingJK3MP( int token, int voiceUntil, int now ) {
	// No playback completion is sent back to an Academy arena server.
	return token > 0 || voiceUntil > now;
}

constexpr bool SpeakerVoiceBank( bool academyMP, bool player, bool duelBank, bool duel, bool teamGame ) {
	// CG_CustomSound calls the team bank "Siege", but it is available
	// from GT_TEAM onward. Power Duel shares the Duel taunts.
	return academyMP && player && ( duelBank ? duel : teamGame );
}

constexpr bool SpeakerBroadcast( int flags, bool localSet ) {
	// SP_target_speaker returns before processing spawnflags for sound sets.
	return !localSet && ( flags & 4 ) != 0;
}

constexpr bool PermanentSpeakerInRange( float distanceSquared ) {
	// CG_BuildSolidList uses the snapshot player, independently of the
	// sound's own radius, camera position and the server's distanceCull.
	return distanceSquared <= 5500.0f * 5500.0f;
}

constexpr int SpeakerVoiceClientJK2( int entityNum, int maxClients ) {
	return entityNum < 0 || entityNum >= maxClients ? 0 : entityNum;
}

constexpr bool SpeakerVoiceClientJK3( int entityNum, int maxClients, bool player ) {
	// CG_CustomSound needs npcClient outside the player slots, even for
	// basic aliases. An entity's own snd_* keys do not supply a voice bank.
	return player && entityNum >= 0 && entityNum < maxClients;
}

enum class speakerAction_t {
	Loop,
	ActorLoop,
	Local,
	Global,
	Actor
};

constexpr speakerAction_t SpeakerAction( bool multiplayer, int flags ) {
	// Use_Target_Speaker tests looping before activator and global. Only
	// campaign loops can be transferred to the activator.
	if ( flags & 3 ) {
		return !multiplayer && ( flags & 8 ) ? speakerAction_t::ActorLoop : speakerAction_t::Loop;
	}
	return flags & 8 ? speakerAction_t::Actor : flags & 4 ? speakerAction_t::Global : speakerAction_t::Local;
}

constexpr int SpeakerTenths( float seconds ) {
	return int( seconds * 10 );
}

constexpr int SpeakerRepeatTime( int now, float wait, float random, float draw ) {
	// The client gets two integer fields. A zero variance field disables
	// CG_Speaker entirely, even when a positive wait is present.
	return int( now + SpeakerTenths( wait ) * 100 + SpeakerTenths( random ) * 100 * draw );
}

constexpr bool SpeakerReady( bool multiplayer, int now, int deadline ) {
	return multiplayer || now >= deadline;
}

constexpr int SpeakerDeadline( int time, float wait ) {
	return int( time + wait * 1000 );
}

} // namespace jkx
