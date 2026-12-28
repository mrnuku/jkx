// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {
// Academy PM_CanRollFromSoulCal in both campaign and multiplayer.
// The callers verify the live staff kata before using the legs timer.
constexpr bool CanRollFromSoulCal( int remaining ) {
	return remaining > 250 && remaining < 700;
}

// PM_SetBounds and PM_CheckDuck use a box about a point 24 units above
// the feet. Q4 measures both the top of the hull and the eye from the floor.
constexpr bool MultiplayerBounds( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP;
}

// Only normal airborne movement reaches this SP branch. A native gravity
// area can remove gravity without rotating the axis of the player hull.
constexpr bool ZeroGravityFlight( gameVariant_t variant, bool zeroGravity ) {
	return zeroGravity && ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP );
}

// PM_FlyMove records the current height even without a ground contact.
// The projected height is zero when the gravity normal vanishes.
constexpr float DepartureHeightSP( bool zeroGravity, float z, float projected ) {
	return zeroGravity ? z : projected;
}

constexpr bool CheckPushOff( int up, bool held ) {
	return up >= 10 && !held;
}

constexpr int PushOffSpeed( float fraction ) {
	// Both releases pass JUMP_VELOCITY / 2 to VectorMA as integer division.
	return fraction < 1.0f ? 225 / 2 : 0;
}

// PM_CorrectAllSolid deliberately retries support at the original position.
// The first open neighbor only authorizes the retry. It is not a new origin.
constexpr int SolidProbeCount( gameVariant_t variant ) {
	return MultiplayerBounds( variant ) ? 27 : 0;
}

constexpr int SolidProbeOffset( int probe, int axis ) {
	return probe / ( axis == 0 ? 9 : axis == 1 ? 3 : 1 ) % 3 - 1;
}

// ClientThink_real adds a physical barrier for bots only. Academy's
// BOTCLIP is a navigation hint, its MONSTERCLIP is the physical barrier.
enum class botClip_t {
	None,
	Bot,
	Monster
};

constexpr botClip_t BotClip( gameVariant_t variant, bool bot, bool passBodies ) {
	if ( !bot || passBodies ) {
		return botClip_t::None;
	}
	if ( variant == gameVariant_t::JK2MP ) {
		return botClip_t::Bot;
	}
	return variant == gameVariant_t::JK3MP ? botClip_t::Monster : botClip_t::None;
}

constexpr float PlayerHalfWidth( gameVariant_t variant, float standard ) {
	return variant == gameVariant_t::NONE ? standard : MultiplayerBounds( variant ) ? 15.0f : 16.0f;
}

// Both multiplayer PM_WalkMove paths use air control on slick surfaces
// and during knockback. They do not inherit Q4's faster MP acceleration.
constexpr float AccelerationMP( bool air ) {
	return air ? 1.0f : 10.0f;
}

constexpr float GroundDragMP( bool academy, bool onPlayer, bool wet, float ground, float water ) {
	// Wading adds to ground friction. Only Academy suppresses drag while
	// standing on a client, and only if there is no water friction.
	return wet ? ground + water : academy && onPlayer ? 0.0f : ground;
}

constexpr float SpectatorSpeed( gameVariant_t variant, float standard ) {
	return MultiplayerBounds( variant ) ? 400.0f : standard;
}

// SpectatorThink and Grip both select PM_FlyMove. Only a spectator
// can steer or boost. A floating Grip victim retains nearly all momentum.
struct flightMP_t {
	bool academy;
	bool floating;

	constexpr bool CanMove( bool noSpecMove ) const {
		return !academy || floating || !noSpecMove;
	}

	constexpr bool KeepVertical( ) const {
		return floating || !academy;
	}

	constexpr float Drag( ) const {
		return floating ? 0.1f : 5.0f;
	}

	constexpr float Scale( float planar, bool alternate ) const {
		return floating ? 0.0f : academy && alternate ? planar * 10.0f : planar;
	}

	constexpr float PureVertical( float speed, int up ) const {
		// Academy handles pure ascent separately, outside the turbo branch.
		// Outcast deliberately leaves a zero horizontal scale at rest.
		return academy && !floating ? speed * ( up / 127.0f ) : 0.0f;
	}
};

constexpr float HullHeight( bool crouched ) {
	return 24.0f + ( crouched ? 16.0f : 40.0f );
}

constexpr float ViewHeight( bool crouched ) {
	return HullHeight( crouched ) - 4.0f;
}

constexpr float DeadHeight( gameVariant_t variant, float standard ) {
	return MultiplayerBounds( variant ) ? 24.0f - 8.0f : standard;
}

constexpr float DeadViewHeight( gameVariant_t variant, float standard ) {
	return MultiplayerBounds( variant ) ? 24.0f - 16.0f : standard;
}

// PM_CheckDuck tests get-ups before knockdowns. A standing get-up has
// already passed a clearance test, but keeps the low view until it ends.
enum class playerPosture_t {
	Free,
	Down,
	Rising,
	Rolling
};

// Both retail PM_CheckDuck paths test the entire standing volume at rest.
// In SP the same volume check protects an airborne untuck at its lowered origin.
constexpr bool CheckStandingHull( gameVariant_t variant, bool tuckFeet ) {
	return MultiplayerBounds( variant ) || tuckFeet;
}

// All four PM_CheckDuck paths keep the short hull if standing would
// overlap a ceiling. PM_WalkMove still tries the jump before applying
// duck speed. Forced poses and room-scale crouching remain distinct.
constexpr bool CrouchedJump( gameVariant_t variant, playerPosture_t posture, bool vrCrouch ) {
	return variant != gameVariant_t::NONE && posture == playerPosture_t::Free && !vrCrouch;
}

// PM_FLOAT takes away movement input, but PM_CheckDuck still runs before flight.
// Q4 uses the same movement mode for Grip and for spectators without a body.
constexpr bool CheckFloatingHull( gameVariant_t variant, bool spectatorMove, bool body ) {
	return MultiplayerBounds( variant ) && spectatorMove && body;
}

constexpr bool PostureCrouches( playerPosture_t posture, bool requested ) {
	return posture == playerPosture_t::Down || posture == playerPosture_t::Rolling ||
		   ( posture == playerPosture_t::Free && requested );
}

constexpr bool PostureLowersEyes( playerPosture_t posture, bool crouched ) {
	// PMF_ROLLING lowers the hull but retains DEFAULT_VIEWHEIGHT.
	return posture != playerPosture_t::Rolling && ( crouched || posture != playerPosture_t::Free );
}

constexpr bool SpecialKnockdownJK3( int remaining, bool superBreak, bool thrown ) {
	return ( superBreak && remaining < 550 ) || ( thrown && remaining < 300 );
}

struct movementState_t {
	gameVariant_t variant;
	bool		  grounded;
	int			  lastGround;
	int			  poseEnd;

	bool Campaign( ) const {
		return variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP;
	}

	bool Academy( ) const {
		return variant == gameVariant_t::JK3SP;
	}
};
} // namespace jkx
