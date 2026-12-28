// Copyright (C) 2026 JKX
#pragma once

class jkxMultiplayerPlayer;

namespace jkx {
enum class botSoundMP_t {
	Other,
	Step,
	Attack
};

// Touch_Item writes successful weapon, ammo, armor and health pickups to
// playerState even when item prediction is off. Only team items and
// holdables consult userinfo. Powerups always use an external event.
constexpr bool BotPickupEventMP( bool powerup, bool holdableOrTeam, bool predictItems ) {
	return !powerup && ( !holdableOrTeam || predictItems );
}

struct botHearingMP_t {
	int			 forceUntil	 = 0;
	int			 forceRange	 = 0;
	int			 stepUntil	 = 0;
	botSoundMP_t events[ 2 ] = { };
	unsigned int sequence	 = 0;
	unsigned int tracked	 = 0;
	int			 eventTime	 = -1;
	int			 eventRange	 = 0;

	constexpr void Force( int now, bool lightning ) {
		forceUntil = now + 100;
		forceRange = lightning ? 512 : 256;
	}

	constexpr void Footstep( int commandTime ) {
		stepUntil = commandTime + 300;
	}

	constexpr void AddEvent( botSoundMP_t event ) {
		events[ sequence++ & 1 ] = event;
	}

	constexpr void Track( int now ) {
		if ( tracked == sequence ) {
			return;
		}
		tracked = sequence;
		// BG_AddPredictableEventToPlayerstate advances the two-slot cursor
		// after writing. Both BotCanHear implementations read that next slot,
		// including the very large default range for an unrecognized event.
		const botSoundMP_t sound = events[ tracked & 1 ];
		eventRange				 = sound == botSoundMP_t::Attack ? 512 : sound == botSoundMP_t::Step ? 256 : 999999;
		eventTime				 = now;
	}

	constexpr bool Heard( int now, float distance, bool hidden ) const {
		// Raven's tracker deadline is level.time + 0.5 milliseconds.
		// Only the same integer game tick qualifies. Force takes priority.
		const int range = forceUntil > now ? forceRange : stepUntil > now ? 256 : eventTime == now ? eventRange : 0;
		return range > 0 && distance <= ( hidden ? 0.25f * range : float( range ) );
	}
};

enum class arenaItemType_t;
void BotPickupSoundMP( int slot, arenaItemType_t type );
void ResetBotHearingMP( int slot );
void BotSoundEventMP( int slot, botSoundMP_t event );
void BotForceSoundMP( int slot, bool lightning = false );
void BotFootstepMP( int slot, int commandTime );
void UpdateEventTrackerMP( );
bool BotCanHearMP( const jkxMultiplayerPlayer &enemy, float distance, bool hidden );
} // namespace jkx
