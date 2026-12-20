#pragma once

namespace jkx {

constexpr bool SpeakerVoiceBank( bool academyMP, bool player, bool duelBank, bool duel, bool teamGame ) {
	// CG_CustomSound calls the team bank "Siege", but it is available
	// from GT_TEAM onward. Power Duel shares the Duel taunts.
	return academyMP && player && ( duelBank ? duel : teamGame );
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
