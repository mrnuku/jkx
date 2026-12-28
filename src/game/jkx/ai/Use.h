// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

enum class useResponse_t {
	Ignore,
	Script,
	Respond
};

// Raven's NPC_UseResponse keeps a non-player or hostile activation script,
// even though only the player's allies and neutral NPCs will talk to them.
constexpr useResponse_t NPCUseResponse( bool player, bool friendly, bool scripted, bool blocked, bool talking ) {
	if ( !player || !friendly ) {
		return scripted ? useResponse_t::Script : useResponse_t::Ignore;
	}
	if ( blocked ) {
		return useResponse_t::Ignore;
	}
	if ( scripted ) {
		return useResponse_t::Script;
	}
	return talking ? useResponse_t::Ignore : useResponse_t::Respond;
}

// MP deliberately leaves the voice-volume test disabled. ICARUS tasks
// still own their voice channel when the final speech event is requested.
constexpr bool AllowSpeech( bool alive, bool blocked, bool task, bool combat, bool alert, bool noCombat, bool noAlert,
							bool response ) {
	return alive && !blocked && !task && !( combat && noCombat && !response ) && !( alert && noAlert );
}

constexpr int SpeechDelay( int requested ) {
	return requested ? requested : 5000;
}

constexpr bool TouchEnemyJK3MP( bool untargetable, bool enemyTeam, bool matchingTeam, bool hunting, bool temporary,
								bool current ) {
	return !untargetable && enemyTeam && matchingTeam && !hunting && !temporary && !current;
}

} // namespace jkx
