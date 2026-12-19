#pragma once
#include "../GameVariant.h"
#include "../gamesys/Jump.h"

namespace jkx {
// A server veto lasts for this press. Replaying a release must clear
// only that input, so a later command can immediately request it again.
struct rejectedInput_t {
	bool jump	= false;
	bool attack = false;
	// Only the existing attack veto crosses the wire. Retain its origin
	// across replay, without treating later server denials as a new life.
	bool fromSpawn = false;

	void RestoreAttack( bool rejected, bool newLife ) {
		attack	  = rejected;
		fromSpawn = rejected && ( newLife || fromSpawn );
	}

	bool SpawnHeld( bool primary ) const {
		return fromSpawn && attack && primary;
	}

	void Update( bool up, bool fire ) {
		jump   = jump && up;
		attack = attack && fire;
	}
};

// Replay can overwrite idPlayer::usercmd before the next newly simulated
// frame. Reliable impulses must compare consecutive fresh command edges.
inline bool ConsumeImpulseEdge( bool fresh, bool current, bool &previous ) {
	if ( !fresh || current == previous ) {
		return false;
	}
	previous = current;
	return true;
}

// Raven JK2MP bg_pmove.c, PM_CheckJump. The caller integrates velocity with Q4 physics.
constexpr float normalJumpVelocity = 225.0f;

enum class jumpMove_t {
	None,
	FlipForward,
	FlipBack,
	FlipRight,
	FlipLeft,
	ForceForward,
	ForceBack,
	ForceRight,
	ForceLeft,
	Backflip,
	WallFlipBack,
	WallFlipLeft,
	WallFlipRight,
	WallRunLeft,
	WallRunRight,
	DismountLeft,
	DismountRight,
	StopLeft,
	StopRight,
	// Append only. predictionState_t keeps the existing five-bit
	// movement identity and original start time for rolls too.
	RollForward,
	RollBack,
	RollLeft,
	RollRight,
	WallRunUp,
	WallRunEnd,
	WallRunAlt,
	ReboundForward,
	ReboundBack,
	ReboundLeft,
	ReboundRight,
	AerialLeft,
	AerialRight
};
static_assert( int( jumpMove_t::AerialRight ) == 31 );

constexpr bool AerialMP( jumpMove_t move ) {
	return move == jumpMove_t::AerialLeft || move == jumpMove_t::AerialRight;
}

constexpr bool InReboundMP( jumpMove_t move ) {
	return move >= jumpMove_t::ReboundForward && move <= jumpMove_t::ReboundRight;
}

constexpr bool InVerticalWallMoveMP( jumpMove_t move ) {
	return move >= jumpMove_t::WallRunUp && move <= jumpMove_t::ReboundRight;
}
static_assert( int( jumpMove_t::StopRight ) == 18 && int( jumpMove_t::RollRight ) < 32 );

constexpr bool InRollMP( jumpMove_t move ) {
	return move >= jumpMove_t::RollForward && move <= jumpMove_t::RollRight;
}

inline jumpMove_t GroundJump( int rank, int forward, int right, bool attack ) {
	if ( rank < 1 ) {
		return jumpMove_t::None;
	}
	if ( rank > 1 && right ) {
		if ( forward > 0 ) {
			return right > 0 ? jumpMove_t::WallRunRight : jumpMove_t::WallRunLeft;
		}
		if ( !forward ) {
			return right > 0 ? jumpMove_t::WallFlipRight : jumpMove_t::WallFlipLeft;
		}
		return jumpMove_t::None;
	}
	if ( rank > 1 && forward > 0 ) {
		return jumpMove_t::WallFlipBack;
	}
	return forward < 0 && !attack ? jumpMove_t::Backflip : jumpMove_t::None;
}

// Outcast PM_CheckJump records only traced flips against players. Academy
// retained the consumer but disabled every producer of forceKickFlip.
constexpr bool KickFlipContact( gameVariant_t variant, jumpMove_t move ) {
	return variant == gameVariant_t::JK2MP && ( move == jumpMove_t::WallFlipLeft || move == jumpMove_t::WallFlipRight ||
												move == jumpMove_t::WallFlipBack );
}

// ClientThink_real truncates the speed after air movement and collision.
constexpr int KickFlipDamage( float speed ) {
	return static_cast<int>( speed ) / 20;
}

constexpr bool KickFlipKnockdown( int roll ) {
	return roll <= 3;
}

inline bool CanDismount( int elapsed, int remaining ) {
	return elapsed > 400 && remaining > 400;
}

inline jumpMove_t JumpForDirection( int rank, int forward, int right, bool lateral, float speed,
									bool directFlip = false ) {
	// Already flipping? Skip the directional replay but still allow the
	// higher-rank velocity choice in PM_CheckJump.
	if ( !directFlip && forward ) {
		return forward > 0 ? jumpMove_t::FlipForward : jumpMove_t::FlipBack;
	}
	if ( !directFlip && right ) {
		return right > 0 ? jumpMove_t::FlipRight : jumpMove_t::FlipLeft;
	}
	if ( rank > 1 ) {
		if ( speed > 150 ) {
			return lateral ? jumpMove_t::ForceRight : jumpMove_t::ForceForward;
		}
		if ( speed < -150 ) {
			return lateral ? jumpMove_t::ForceLeft : jumpMove_t::ForceBack;
		}
	}
	return jumpMove_t::None;
}

inline const char *JumpClip( jumpMove_t move ) {
	if ( AerialMP( move ) ) {
		return move == jumpMove_t::AerialLeft ? "BOTH_ARIAL_LEFT" : "BOTH_ARIAL_RIGHT";
	}
	if ( InVerticalWallMoveMP( move ) ) {
		static const char *const walls[] = { "BOTH_FORCEWALLRUNFLIP_START", "BOTH_FORCEWALLRUNFLIP_END",
											 "BOTH_FORCEWALLRUNFLIP_ALT",	"BOTH_FORCEWALLREBOUND_FORWARD",
											 "BOTH_FORCEWALLREBOUND_BACK",	"BOTH_FORCEWALLREBOUND_LEFT",
											 "BOTH_FORCEWALLREBOUND_RIGHT" };
		return walls[ int( move ) - int( jumpMove_t::WallRunUp ) ];
	}
	if ( InRollMP( move ) ) {
		static const char *const rolls[] = { "BOTH_ROLL_F", "BOTH_ROLL_B", "BOTH_ROLL_L", "BOTH_ROLL_R" };
		return rolls[ int( move ) - int( jumpMove_t::RollForward ) ];
	}
	if ( move >= jumpMove_t::Backflip && move <= jumpMove_t::StopRight ) {
		static const char *const specials[] = {
			"BOTH_FLIP_BACK1",		   "BOTH_WALL_FLIP_BACK1",	  "BOTH_WALL_FLIP_LEFT",	 "BOTH_WALL_FLIP_RIGHT",
			"BOTH_WALL_RUN_LEFT",	   "BOTH_WALL_RUN_RIGHT",	  "BOTH_WALL_RUN_LEFT_FLIP", "BOTH_WALL_RUN_RIGHT_FLIP",
			"BOTH_WALL_RUN_LEFT_STOP", "BOTH_WALL_RUN_RIGHT_STOP" };
		return specials[ int( move ) - int( jumpMove_t::Backflip ) ];
	}
	if ( move < jumpMove_t::FlipForward || move > jumpMove_t::ForceLeft ) {
		return nullptr;
	}
	const bool flip		 = move <= jumpMove_t::FlipLeft;
	const int  direction = int( move ) - int( flip ? jumpMove_t::FlipForward : jumpMove_t::ForceForward );
	return DirectionalJumpClip( direction == 0	 ? 1
								: direction == 1 ? -1
												 : 0,
								direction == 2	 ? 1
								: direction == 3 ? -1
												 : 0,
								true, flip );
}

// Raven BG_ForcePowerDrain replaces every non-zero levitation charge,
// even a Duel discount or a wall release, with the current ascent cost.
constexpr int LevitationCostMP( int rank, float speed ) {
	const int drain = speed > 250	? 20
					  : speed > 200 ? 16
					  : speed > 150 ? 12
					  : speed > 100 ? 8
					  : speed > 50	? 6
					  : speed > 0	? 4
									: 0;
	return rank > 0 ? drain / rank : drain;
}

inline void SpendLevitationMP( int rank, float speed, int &power ) {
	const int drain = LevitationCostMP( rank, speed );
	power			= power >= drain ? power - drain : 0;
}

inline void DrainJump( int rank, float speed, int now, int &power, int &drainTime ) {
	if ( drainTime < now ) {
		SpendLevitationMP( rank, speed, power );
		drainTime = now + ( rank >= 2 ? 300 : 200 );
	}
}

// PM_SetForceJumpZStart reserves zero for a cleared jump on slopes.
// Q4 stores the feet, 24 units below Raven's player origin. Preserve
// Outcast's unadjusted height and Academy's direct saber launch writes.
constexpr float ForceJumpZStartMP( bool academy, float feet ) {
	return academy && feet == -24.0f ? feet - 0.1f : feet;
}

static constexpr float jumpHeightsMP[] = { 32, 96, 192, 384 };

inline float ForceJumpVelocity( int rank, float height, float speed, bool held, int power, bool &levitating ) {
	static const float strengths[] = { 0, 420, 590, 840 };
	// Releasing jump clears PMF_JUMP_HELD before PM_ForceJumpingUp.
	if ( !held || rank < 1 || rank > 3 || speed <= 0 || height < 0 ) {
		return speed;
	}
	if ( height >= jumpHeightsMP[ rank ] || ( height > jumpHeightsMP[ 0 ] && !power ) ) {
		return speed > normalJumpVelocity ? normalJumpVelocity : speed;
	}
	if ( height > jumpHeightsMP[ 0 ] ) {
		levitating = true;
	}
	return normalJumpVelocity + ( jumpHeightsMP[ rank ] - height ) / jumpHeightsMP[ rank ] * strengths[ rank ] / 10;
}
}
