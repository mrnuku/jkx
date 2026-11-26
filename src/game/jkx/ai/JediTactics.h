#pragma once

#include "../weapon/JK2CombatPolicy.h"
#include "../weapon/SaberMoveData.h"

namespace jk2 {

inline int JediRankStyle( bool enemyTeam, jediRank_t rank ) {
	if ( enemyTeam ) {
		if ( rank == RANK_CIVILIAN || rank == RANK_LT_JG ) {
			return 1;
		}
		if ( rank == RANK_CREWMAN || rank == RANK_ENSIGN ) {
			return 2;
		}
	}
	return 0;
}

// WP_SaberInitBladeData chooses the opening style before any combat adjustments.
template<class Random>
inline int JediOpeningStyle( Random &random, int authored, bool enemyTeam, jediRank_t rank, bool shadowtrooper,
							 bool kyle, int playerStyle ) {
	if ( authored > 0 ) {
		return authored;
	}
	const int fixed = JediRankStyle( enemyTeam, rank );
	if ( fixed ) {
		return fixed;
	}
	if ( enemyTeam && shadowtrooper ) {
		return 1 + random( 3 );
	}
	if ( enemyTeam && rank == RANK_LT ) {
		return 3;
	}
	return kyle ? playerStyle : 1 + random( 3 );
}

// Jedi_AdjustSaberAnimLevel applies the offense cap after the enemy rank overrides.
inline int JediSaberStyle( bool enemyTeam, jediRank_t rank, int requested, int offense ) {
	const int fixed = JediRankStyle( enemyTeam, rank );
	if ( fixed ) {
		return fixed;
	}
	if ( requested > offense ) {
		return offense;
	}
	return requested < 1 ? 1 : requested;
}

enum class lockInput_t {
	WAIT,
	ATTACK,
	PUSH
};

// AI_Jedi chooses ForceThrow before rolling an attack tap.
template<class IntDraw, class FloatDraw>
inline lockInput_t JediLockInput( int remaining, int pushRank, bool held, jediRank_t rank, int skill, bool desann,
								  bool tavion, IntDraw integer, FloatDraw fraction ) {
	if ( pushRank > 2 && remaining < 5000 && integer( 11 ) == 0 ) {
		return lockInput_t::PUSH;
	}
	float		chance = rank * 0.5f + ( skill ? 1.0f : 0.0f );
	const float cap	   = RANK_LT * 0.5f + 3.0f;
	if ( chance > cap ) {
		chance = cap;
	}
	if ( desann ) {
		chance = skill ? 4.0f : 3.0f;
	} else if ( tavion ) {
		chance = 2.0f + skill;
	}
	return fraction( ) * ( 4.0f + chance ) >= 4.0f && !held ? lockInput_t::ATTACK : lockInput_t::WAIT;
}

inline int JediRoamAggression( weapon_t weapon, bool saberActive, int reach, int attackUntil, int now ) {
	if ( weapon == weapon_t::WP_SABER ) {
		return saberActive ? 1 : 2;
	}
	if ( weapon >= weapon_t::WP_BRYAR_PISTOL && weapon <= weapon_t::WP_ROCKET_LAUNCHER ) {
		return int( attackUntil < now ) + int( reach < 256 );
	}
	return 0;
}

template<class Random> inline bool JediPositionalLunge( Random &random, int style, jediRank_t rank, bool desann ) {
	return rank >= RANK_LT_JG && ( rank == RANK_LT_JG || random( rank + 1 ) >= RANK_ENSIGN ) &&
		   ( ( style == 1 && random( 3 ) == 0 ) || ( desann && random( 5 ) == 0 ) );
}

template<class Random>
inline int JediRearTraceRange( Random &random, int style, jediRank_t rank, bool tavion, bool desann,
							   float distanceSquared, bool positional, bool enemyDead ) {
	int range = 0;
	if ( positional ) {
		if ( distanceSquared > 200.0f * 200.0f || enemyDead ) {
			range = 100;
		}
	} else if ( ( style == 1 || tavion || ( desann && random( 4 ) == 0 ) ) &&
				( distanceSquared > 128.0f * 128.0f || enemyDead ) ) {
		range = 128;
	} else if ( ( style >= 2 || desann ) && ( distanceSquared > 200.0f * 200.0f || enemyDead ) ) {
		range = 164;
	}
	return range && rank >= RANK_LT_JG && random( rank + 1 ) > RANK_ENSIGN ? range : 0;
}

template<class Random>
inline jkx::saberMoveName_t JediPickBackStab( Random &random, int style, bool tavion, bool desann, bool ready,
											  bool crouched ) {
	if ( tavion || ( desann ? ( ready || random( 4 ) == 0 ) : style != 2 ) ) {
		return jkx::LS_A_BACKSTAB;
	}
	return crouched ? jkx::LS_A_BACK_CR : jkx::LS_A_BACK;
}

// Jedi_Attack returns during pain before Jedi_CanPullBackSaber. FollowLeader
// reaches the same decision even with an enemy and exempts the four named classes.
inline bool JediRequestsGroundedSaber( bool following, bool hasEnemy, bool inPain, bool ignoresPickupPain ) {
	return ( following || hasEnemy ) && ( !inPain || ( following && ignoresPickupPain ) );
}

inline bool JediAllowsLocomotion( jkx::saberMoveName_t move, int remaining ) {
	switch ( move ) {
		case jkx::LS_A_BACKSTAB:
		case jkx::LS_A_BACK_CR:
		case jkx::LS_A_BACK:
			return false;
		case jkx::LS_A_LUNGE:
			return remaining > 500;
		default:
			return true;
	}
}

// PM_AttackForEnemyPos uses a normalized eye direction and three Tavion outcomes.
// PM_SaberAttackForMovement uses the origin displacement and two Tavion outcomes.
template<class Random>
inline jkx::saberMoveName_t JediRearAttack( Random &random, int style, jediRank_t rank, bool tavion, float facing,
											float distanceSquared, bool crouched, bool positional,
											bool targetGrounded ) {
	if ( positional ? ( facing > 0.0f || !targetGrounded ) : facing >= 0.0f ) {
		return jkx::LS_NONE;
	}
	if ( facing < -0.75f && distanceSquared < 128.0f * 128.0f &&
		 ( style == 1 || ( tavion && random( positional ? 3 : 2 ) != 0 ) ) ) {
		return !crouched && rank >= RANK_LT_JG ? jkx::LS_A_BACKSTAB : jkx::LS_NONE;
	}
	if ( style > 1 ) {
		return crouched ? jkx::LS_A_BACK_CR : jkx::LS_A_BACK;
	}
	return jkx::LS_NONE;
}

// PM_WeaponLightsaber prefers a quadrant choice more often at higher styles.
template<class Random> inline bool JediUsesAttackQuadrant( Random &random, int style, jediRank_t rank ) {
	return random( style ) != 0 || ( style == 1 && rank >= RANK_LT_JG && random( 2 ) != 0 );
}

// Ordinary PM_NPCSaberAttackFromQuad selection after the positional special check.
template<class Random>
inline jkx::saberMoveName_t JediAttackFromQuad( Random &random, jkx::saberQuadrant_t from, jediRank_t rank ) {
	using namespace jkx;
	if ( from == SABER_T ) {
		return random( 2 ) ? LS_A_T2B : LS_A_TR2BL;
	}
	if ( from == SABER_B ) {
		return rank >= RANK_LT_JG && random( rank + 1 ) >= RANK_LT_JG ? LS_A_LUNGE : LS_NONE;
	}
	static const saberMoveName_t choices[][ 3 ] = {
		{ LS_A_BR2TL, LS_T1_BR_TR, LS_A_R2L }, { LS_A_R2L, LS_T1__R_T_, LS_A_L2R },
		{ LS_A_R2L, LS_A_TR2BL, LS_T1_TR_BR }, { LS_NONE, LS_NONE, LS_NONE },
		{ LS_A_L2R, LS_A_TL2BR, LS_T1_TL_BL }, { LS_A_L2R, LS_T1__L_T_, LS_A_R2L },
		{ LS_A_BL2TR, LS_T1_BL_TL, LS_A_L2R } };
	if ( random( 3 ) == 0 ) {
		return choices[ from ][ 0 ];
	}
	return choices[ from ][ 1 + random( 2 ) ];
}

// WP_ForcePowerRun: a saber NPC that knows Push may escape an established Grip.
template<class Random> inline bool JediBreakGrip( Random &random, int evasion, int skill ) {
	return random( 101 - 10 * evasion - 10 * skill ) == 0;
}

// Jedi_CheckFlipEvasions draws once to attempt a flip and again to pick its clip.
template<class Random>
inline const char *JediLateralFlip( Random &draw, bool desann, jediRank_t rank, bool occupied, bool left ) {
	if ( desann || ( rank != RANK_CREWMAN && rank < RANK_LT ) || !draw( 2 ) || occupied ) {
		return nullptr;
	}
	if ( draw( 2 ) ) {
		return left ? "BOTH_ARIAL_LEFT" : "BOTH_ARIAL_RIGHT";
	}
	return left ? "BOTH_CARTWHEEL_LEFT" : "BOTH_CARTWHEEL_RIGHT";
}

// Outcast TIMER_Done treats an absent timer as done and holds through its deadline.
inline bool JediTimerActive( int deadline, int now ) {
	return deadline != 0 && deadline >= now;
}

// Jedi_ApplyTimers evaluates the debounced movement command before pmove.
inline bool JediWalkButton( int forward, int now, int walkingUntil, int tauntingUntil ) {
	return JediTimerActive( tauntingUntil, now ) || ( forward == 0 && JediTimerActive( walkingUntil, now ) );
}

// Outcast Jedi_ReCalcParryTime uses the executed evasion as well as the actor's rank.
enum class jediDefense_t {
	NONE,
	PARRY,
	DUCK,
	DUCK_PARRY,
	JUMP,
	JUMP_PARRY,
	FORCE_JUMP,
	OTHER,
	CARTWHEEL,
	DODGE
};

template<class Random>
inline int JediParryDelay( Random &random, int skill, jediRank_t rank, bool tavion,
						   jediDefense_t defense = jediDefense_t::PARRY, int torsoRemaining = 0,
						   bool saberInFlight = false ) {
	if ( skill == 2 || ( skill == 1 && tavion ) ) {
		return tavion ? 0 : random( 151 );
	}
	if ( defense == jediDefense_t::CARTWHEEL || defense == jediDefense_t::DODGE ) {
		return torsoRemaining;
	}
	if ( saberInFlight ) {
		return ( 1 + random( 3 ) ) * 50;
	}
	int delay = skill == 0 ? 200 : 100;
	const bool parry =
		defense == jediDefense_t::PARRY || defense == jediDefense_t::DUCK_PARRY || defense == jediDefense_t::JUMP_PARRY;
	if ( tavion || ( rank >= RANK_LT_JG && random( 3 ) == 0 ) ) {
		delay /= 2;
	} else if ( rank < RANK_LT_JG && ( rank != RANK_CREWMAN || parry ) ) {
		delay *= 1 + random( rank == RANK_CIVILIAN ? 3 : 2 );
	}
	switch ( defense ) {
		case jediDefense_t::DUCK:
		case jediDefense_t::DUCK_PARRY:
		case jediDefense_t::OTHER:
		case jediDefense_t::FORCE_JUMP:
			return delay + 100;
		case jediDefense_t::JUMP:
		case jediDefense_t::JUMP_PARRY:
			return delay + 50;
		default:
			return delay;
	}
}

// Jedi_EvasionSaber uses irand( aggression, 12 ) even for Desann's aggression above 12.
// Retail irand scales a 15-bit draw using a signed arithmetic right shift.
template<class Random> inline int JediCloseDefense( Random &random, float facing, float reach, int aggression ) {
	int low	 = 2;
	int high = 16;
	if ( facing < 0.5f ) {
		low = 5;
	} else if ( reach < 56.0f ) {
		low	 = aggression;
		high = 12;
	}
	const int scaled = random( 32768 ) * ( high - low + 1 );
	return low + ( scaled >> 15 );
}

enum class jediEvade_t {
	NONE,
	BLOCK,
	PUSH,
	JUMP
};

// Failed strafe in Jedi_EvasionSaber. Preserve short-circuit random draws.
template<class Random>
inline jediEvade_t JediFailedStrafe( Random &random, bool lightning, bool throwing, float reach, bool attacking,
									 int aggression, bool parryDone, bool pushRank, bool acrobat ) {
	if ( !lightning && !throwing && reach >= 80.0f ) {
		return jediEvade_t::NONE;
	}
	if ( lightning || ( random( 3 ) == 0 && aggression < 4 && parryDone ) ) {
		if ( pushRank && !lightning && random( 3 ) != 0 ) {
			return jediEvade_t::PUSH;
		}
		return acrobat ? jediEvade_t::JUMP : jediEvade_t::NONE;
	}
	return attacking || throwing ? jediEvade_t::BLOCK : jediEvade_t::NONE;
}

// Jedi_EvasionSaber records all three choices before Jedi_CheckJumps tests the landing.
struct jediJumpGuard_t {
	int	 chaseDelay;
	int	 forward;
	bool lowerRight;
};

template<class Random> inline jediJumpGuard_t JediJumpGuard( Random &random ) {
	jediJumpGuard_t intent;
	intent.chaseDelay = 2000 + random( 3001 );
	intent.forward	  = random( 3 ) ? 127 : -127;
	intent.lowerRight = random( 2 ) != 0;
	return intent;
}

// PM_CheckJump tests medium/Tavion style first. On an opening attack the
// strong-style check is independent. Desann draws only when strong is false.
template<class Random>
inline bool JediStrongJump( Random &random, int style, bool desann, bool midCut, bool advancing, bool recentlyStill,
							bool recentlyGrounded, int levitation, bool weaponsLocked, jediRank_t rank ) {
	if ( midCut && ( style == 2 || style == 5 ) ) {
		return false;
	}
	return ( style == 3 || ( desann && random( 2 ) == 0 ) ) && advancing && ( !midCut || recentlyStill ) &&
		   recentlyGrounded && levitation > 1 && !weaponsLocked && ( rank == RANK_CREWMAN || rank >= RANK_LT );
}

// PM_CheckJump and PM_AttackForEnemyPos share the flip-over target gates.
inline bool JediFlipTarget( int style, jediRank_t rank, int levitation, float distance, float facing ) {
	return ( style == 2 || style == 5 ) && ( rank == RANK_CREWMAN || rank >= RANK_LT ) && levitation > 1 &&
		   distance < 100.0f && facing > 0.3f;
}

// PM_AttackForEnemyPos and PM_SaberAttackForMovement roll before testing the target hull.
template<class Random>
inline bool JediTryFlipAttack( Random &random, int style, int levitation, bool locked, bool recentGround, bool jumping,
							   jediRank_t rank ) {
	return ( style == 2 || style == 5 ) && levitation > 1 && !locked && recentGround &&
		   ( random( 3 ) == 0 || jumping ) && ( rank == RANK_CREWMAN || rank >= RANK_LT ) && random( 3 ) == 0;
}

inline bool JediInPowerRange( float reach, bool dontFire ) {
	return reach > ( dontFire ? 64.0f : 50.0f ) && reach <= 256.0f;
}

// Jedi_CombatDistance holds alt attack for a guided saber. WP_SaberThrow checks release after the launch debounce.
inline bool JediHoldThrow( int rank, bool dontFire, bool speed, bool broken ) {
	return rank > 1 && !dontFire && !speed && !broken;
}

inline bool JediReleaseThrow( int elapsed, int rank, bool dontFire, bool speed, bool broken ) {
	return elapsed > 1000 && !JediHoldThrow( rank, dontFire, speed, broken );
}

// PM_AdjustAnglesForSpinningFlip measures elapsed time from the full leg animation.
inline bool JediFlipYaw( float launchYaw, int elapsed, float &yaw ) {
	if ( elapsed < 300 || elapsed > 1400 ) {
		return false;
	}
	yaw = launchYaw + 180.0f * ( elapsed - 300 ) / 1100.0f;
	return true;
}

// Jedi_CombatDistance checks these gates before its ordinary mid-range power choice.
template<class Random>
inline bool JediRangedOpportunity( Random &random, float reach, int scale, bool dontFire, bool enemyHasSaber ) {
	if ( !JediInPowerRange( reach, dontFire ) || scale <= 0 ) {
		return false;
	}
	if ( reach <= 100 + random( 101 ) && !dontFire ) {
		return false;
	}
	return random( scale * 10 + 1 ) < 5 || ( !enemyHasSaber && random( scale + 1 ) == 0 );
}

template<class Random>
inline bool JediGripThrower( Random &random, bool activeThrow, bool weaponReady, bool gripAvailable, int skill,
							 jediRank_t rank ) {
	return activeThrow && weaponReady && gripAvailable && random( 11 ) == 0 && random( 7 ) < skill &&
		   random( RANK_CAPTAIN + 1 ) < rank;
}

template<class Random> inline bool JediChooseHandPower( Random &random, jediRank_t rank ) {
	return ( rank == RANK_ENSIGN || rank > RANK_LT_JG ) && random( 2 ) == 0;
}

// ForceGrip and ForceLightning check these after the AI requests an available power.
inline bool JediCanStartChannel( bool grip, bool lightning, int energy, int now, int lightningDebounce ) {
	if ( grip ) {
		return energy >= GRIP_MIN_ENERGY;
	}
	return !lightning || ( energy >= 25 && now >= lightningDebounce );
}

// Final enemy-speed response in Outcast Jedi combat processing.
template<class Random>
inline bool JediMatchSpeed( Random &random, int skill, jediRank_t rank, bool tavion, bool desann, bool playerUsingSpeed,
							bool alreadyFast ) {
	if ( !tavion && ( skill == 0 || ( !desann && rank < RANK_CREWMAN + random( RANK_CAPTAIN - RANK_CREWMAN + 1 ) ) ) ) {
		return false;
	}
	if ( !playerUsingSpeed || alreadyFast ) {
		return false;
	}
	const int bounds[] = { 10, 4, 2 };
	return random( bounds[ skill ] ) == 0;
}

enum class jediIdle_t {
	NONE,
	VOICE,
	LOWER_AND_VOICE,
	LOWER_AND_GESTURE
};

enum class jediTauntResponse_t {
	WAIT,
	IGNITE,
	ATTACK
};

// Jedi_CombatDistance receives integer predicted reach, including the endpoints.
inline jediTauntResponse_t JediTauntResponse( int reach, bool gesture, int remaining ) {
	if ( reach <= 64 ) {
		return jediTauntResponse_t::ATTACK;
	}
	return gesture && remaining < 2000 ? jediTauntResponse_t::IGNITE : jediTauntResponse_t::WAIT;
}

// Both Grip branches in Jedi_CombatDistance request speech before executing the power.
template<class Random>
inline int JediGripTaunt( Random &random, int now, int chatter, int speakerUntil, int teamUntil ) {
	if ( JediTimerActive( chatter, now ) || speakerUntil >= now || teamUntil >= now ) {
		return 0;
	}
	return 1 + random( 3 );
}

// AI_Jedi checks this only after a hit has reduced aggression.
template<class Random>
inline int JediHitGloat( Random &random, int now, int speakerUntil, int teamUntil, int painUntil ) {
	if ( random( 4 ) || speakerUntil >= now || teamUntil >= now || painUntil >= now - 1000 ) {
		return 0;
	}
	return 1 + random( 3 );
}

// Jedi_Attack rolls the style, wound severity and chance in order before choosing EV_COMBAT1..3.
template<class Random> inline bool JediAttackVoice( Random &random, int style, int health, int maxHealth ) {
	return random( style + 1 ) > 0 && random( maxHealth + 11 ) > health && random( 4 ) == 0;
}

// Jedi_BattleTaunt uses strict speech deadlines and a separate five-to-ten-second chatter timer.
template<class Random>
inline int JediTauntEvent( Random &random, int now, int chatter, int speakerUntil, int teamUntil, bool training,
						   bool trainer ) {
	if ( JediTimerActive( chatter, now ) || random( 4 ) != 0 || speakerUntil >= now || teamUntil >= now ) {
		return 0;
	}
	if ( training ) {
		return trainer ? 1 : 0;
	}
	return 1 + random( 3 );
}

// A distant chase consumes the speech cooldown even when the enemy is out of sight.
// A successful hunt only consumes it when the enemy has actually been lost.
template<class Random, class Sight>
inline int JediPursuitSpeech( Random &random, const Sight &visible, int reach, bool hunting, int now, int speaker,
							  int team ) {
	if ( ( hunting ? reach >= 384 : reach <= 384 ) || random( 11 ) != 0 || speaker >= now || team >= now ) {
		return 0;
	}
	if ( visible( ) == hunting ) {
		return hunting ? 0 : -1;
	}
	return 1 + random( 3 );
}

// Jedi_CombatIdle from Outcast SP. RandomInt takes an exclusive upper bound.
template<class Random>
inline jediIdle_t JediCombatIdle( Random &random, float distance, int aggression, bool shadowtrooper, bool friendly,
								  bool bladeActive, bool chatterReady, bool parrying, bool inFlight ) {
	if ( parrying || inFlight || distance < 64.0f ) {
		return jediIdle_t::NONE;
	}
	if ( 2 + random( shadowtrooper ? 9 : 19 ) >= aggression || !chatterReady ) {
		return jediIdle_t::NONE;
	}
	if ( distance > 200.0f && bladeActive && random( 6 ) == 0 ) {
		return !friendly && random( 2 ) == 0 ? jediIdle_t::LOWER_AND_GESTURE : jediIdle_t::LOWER_AND_VOICE;
	}
	return jediIdle_t::VOICE;
}

// Outcast wp_saber.h, consumed in Jedi_CombatTimersUpdate.
enum saberEventFlag_t {
	SEF_HITENEMY  = 0x01,
	SEF_HITOBJECT = 0x02,
	SEF_PARRIED	  = 0x08,
	SEF_DEFLECTED = 0x10,
	SEF_BLOCKED	  = 0x20
};

inline bool JediSwingApproaches( float displacementTowardActor ) {
	return displacementTowardActor >= 0.2f;
}

// Jedi_SaberBlockGo selects the guard from offsets relative to the defender's eyes.
enum class guardSide_t {
	TOP,
	UPPER_RIGHT,
	UPPER_LEFT,
	LOWER_RIGHT,
	LOWER_LEFT
};

inline bool JediSaberBusy( bool quickReactions, int remaining, bool strongCut, bool spinningOrSpecial,
						   bool brokenParry ) {
	return !quickReactions && remaining > 300 && ( strongCut || spinningOrSpecial || brokenParry );
}

// Jedi_SaberBlockGo uses a charged jump for acrobats and senior Jedi on these draws.
template<class Random> inline int JediLowJump( Random &random, jediRank_t rank, bool moving ) {
	if ( ( rank == RANK_CREWMAN || rank > RANK_LT_JG ) && ( random( 11 ) == 0 || ( random( 3 ) == 0 && moving ) ) ) {
		return 320;
	}
	return 225;
}

// A failed superjump request in Jedi_SaberBlockGo never falls back to a normal jump.
inline int JediEvasionCharge( int selected, bool acrobatics, bool knockedDown ) {
	return acrobatics && ( selected != 320 || !knockedDown ) ? selected : 0;
}

// Jedi_CheckFlipEvasions tests the signed 128-unit side probe. The
// original left and right distance tests are intentionally asymmetric.
inline bool JediCanUseWall( bool botClip, bool nonBrush, float facing, float forwardSpeed ) {
	return !botClip && ( nonBrush || facing > 0.7f ) && forwardSpeed < 200.0f;
}

// PM_JumpForDir and ForceJump give forward/backward input precedence over strafing.
// ClientThink_real evaluates the supporting NPC's rank before its team.
template<class Random>
inline bool JediLandingKnockdown( Random &random, bool supportDesann, bool jumperLuke, bool jumperDesann,
								  bool supportSaber, int rank, bool enemyTeam ) {
	if ( supportDesann && !jumperLuke ) {
		return false;
	}
	const bool vulnerable = !supportSaber || rank < random( RANK_CAPTAIN + 2 );
	return ( vulnerable && enemyTeam ) || jumperDesann;
}

// ClientThink_real chooses a direction only when the NPC has neither movement command.
template<class Random> inline void JediJumpOffDirection( Random &random, int &forward, int &right ) {
	if ( forward || right ) {
		return;
	}
	if ( random( 4 ) == 0 ) {
		forward = 127;
	} else if ( random( 4 ) == 0 ) {
		forward = -127;
	} else {
		right = random( 2 ) == 0 ? 127 : -127;
	}
}

inline const char *JediTakeoffClip( int forward, int right, bool charged, jediRank_t rank ) {
	const bool flip = charged && ( rank == RANK_CREWMAN || rank > RANK_LT_JG );
	if ( forward > 0 ) {
		return flip ? "BOTH_FLIP_F" : ( charged ? "BOTH_FORCEJUMP1" : "BOTH_JUMP1" );
	}
	if ( forward < 0 ) {
		return flip ? "BOTH_FLIP_B" : ( charged ? "BOTH_FORCEJUMPBACK1" : "BOTH_JUMPBACK1" );
	}
	if ( right > 0 ) {
		return flip ? "BOTH_FLIP_R" : ( charged ? "BOTH_FORCEJUMPRIGHT1" : "BOTH_JUMPRIGHT1" );
	}
	if ( right < 0 ) {
		return flip ? "BOTH_FLIP_L" : ( charged ? "BOTH_FORCEJUMPLEFT1" : "BOTH_JUMPLEFT1" );
	}
	return "BOTH_JUMP1";
}

// PM_GetLandingAnim selects by the legs clip. Charged flips use the saved
// backwards-jump flag, while directional jump clips have their own landings.
inline const char *JediLandingClip( int forward, int right, bool charged, jediRank_t rank, bool backwardsJump ) {
	if ( charged && ( forward || right ) && ( rank == RANK_CREWMAN || rank > RANK_LT_JG ) ) {
		return backwardsJump ? "BOTH_LANDBACK1" : "BOTH_LAND1";
	}
	if ( forward < 0 ) {
		return charged ? "BOTH_FORCELANDBACK1" : "BOTH_LANDBACK1";
	}
	if ( forward > 0 ) {
		return charged ? "BOTH_FORCELAND1" : "BOTH_LAND1";
	}
	if ( right < 0 ) {
		return charged ? "BOTH_FORCELANDLEFT1" : "BOTH_LANDLEFT1";
	}
	if ( right > 0 ) {
		return charged ? "BOTH_FORCELANDRIGHT1" : "BOTH_LANDRIGHT1";
	}
	return "BOTH_LAND1";
}

// Jedi_TryJump offsets the previous candidate on world X and Y.
template<class Random, class Supported>
inline bool JediChaseLanding( Random &random, bool enemy, float minX, float maxX, float minY, float maxY,
							  Supported supported ) {
	float x = 0.0f;
	float y = 0.0f;
	if ( enemy ) {
		for ( int i = 0; i < 10; ++i ) {
			x += ( random( 2 ) ? maxX : minX ) * 1.25f;
			y += ( random( 2 ) ? maxY : minY ) * 1.25f;
			if ( supported( x, y ) ) {
				return true;
			}
		}
	}
	return supported( 0.0f, 0.0f );
}

// NPC_UpdateAngles writes unsigned short angles to the movement command.
inline float JediFacingCommand( float desired, float error, float step ) {
	if ( error > 0.01f ) {
		error = error > step ? error - step : 0.0f;
	} else if ( error < -0.01f ) {
		error = error < -step ? error + step : 0.0f;
	}
	const int command = static_cast<int>( ( desired + error ) * 65536.0f / 360.0f ) & 65535;
	return command * ( 360.0f / 65536.0f );
}

// NPC_FacePosition wraps the yaw difference and compares pitch directly.
inline bool JediFacingEnemy( float desiredYaw, float yaw, float desiredPitch, float pitch ) {
	float deltaYaw = desiredYaw - yaw;
	if ( deltaYaw < 0.0f ) {
		deltaYaw += 360.0f;
	}
	return deltaYaw <= 2.0f && desiredPitch - pitch <= 2.0f && pitch - desiredPitch <= 2.0f;
}

inline bool JediRecentOpponent( int now, int lastSeen, bool sameOpponent ) {
	return sameOpponent && lastSeen > now - 500;
}

// G_CheckForStrongAttackMomentum compares the move with the playing torso
// animation before testing the strict 750 ms start and return boundaries.
inline bool StrongAttackMomentum( jkx::saberMoveName_t move, int animStyle, bool matches, int length, int remaining ) {
	if ( !matches || ( animStyle != 3 && animStyle != 4 ) ) {
		return false;
	}
	if ( move >= jkx::LS_S_TL2BR && move <= jkx::LS_S_T2B ) {
		return length - remaining > 750;
	}
	if ( move >= jkx::LS_R_TL2BR && move <= jkx::LS_R_T2B ) {
		return remaining > 750;
	}
	return true;
}

enum class painSource_t {
	ORDINARY,
	MELEE,
	ELECTROCUTION,
	CRUSH
};

inline float ThrowRadius( int rank ) {
	static const float ranges[] = { 0.0f, 384.0f, 448.0f, 512.0f };
	return ranges[ rank ];
}

inline float JediThrowStrength( bool pull, int rank, float distance ) {
	if ( pull ) {
		const float strength = distance < 200.0f ? distance : 200.0f;
		return rank < 3 ? strength / 3.0f : strength;
	}
	const float strength = distance < 100.0f ? 200.0f - distance : 100.0f;
	return rank < 2 ? strength / 3.0f : strength;
}

// ForceThrow writes weaponTime separately from torsoAnimTimer.
inline int ForceThrowHold( bool pull, bool speedActive, float timeScale ) {
	const int hold = pull ? 200 : 650;
	return speedActive ? static_cast<int>( hold * timeScale ) : hold;
}

// NPC_ChoosePainAnimation and NPC_GetPainChance use health after damage.
inline float JediPainChance( painSource_t source, bool saber, bool alliedPlayer, bool desann, bool surprised, int rank,
							 int skill, int health, int maximum, int damage ) {
	if ( alliedPlayer ) {
		return 1.1f;
	}
	float chance = 1.0f;
	if ( !saber && source == painSource_t::MELEE ) {
		chance = 1.0f - ( RANK_CAPTAIN - rank ) / static_cast<float>( RANK_CAPTAIN );
	} else if ( !saber && source == painSource_t::ORDINARY && !surprised && damage <= maximum / 2.0f && maximum > 0 ) {
		chance = ( maximum - health ) / ( maximum * 2.0f ) + damage / ( maximum / 2.0f );
		if ( skill == 1 ) {
			chance *= 0.5f;
		} else if ( skill != 0 ) {
			chance *= 0.1f;
		}
	}
	return desann ? chance * 0.5f : chance;
}

inline int JediPainDefenseDelay( bool desann, int rank, int skill ) {
	const int interval = desann ? 50 : ( rank >= RANK_LT_JG ? 100 : 200 );
	return ( 3 - skill ) * interval;
}

enum class jediHunt_t {
	RESUME_COMBAT,
	FOLLOW_ROUTE,
	TRY_BLOCKED_DEST,
	HOLD_POSITION
};

// NPC_BSJedi_FollowLeader retries the attempted goal only for a blocked vertical separation over 64 units.
inline bool JediRetryFollowJump( bool blocked, bool followingGuide, float rise ) {
	return blocked && followingGuide && ( rise < -64.0f || rise > 64.0f );
}

// NPC_MoveToGoal reports navigation success; native MoveToEnemy also succeeds after StopMove.
inline jediHunt_t JediHuntResult( bool navigating, bool done, bool blocked, bool holdPosition = false ) {
	if ( holdPosition ) {
		return blocked ? jediHunt_t::TRY_BLOCKED_DEST : jediHunt_t::HOLD_POSITION;
	}
	if ( done ) {
		return jediHunt_t::RESUME_COMBAT;
	}
	if ( blocked ) {
		return jediHunt_t::TRY_BLOCKED_DEST;
	}
	return navigating ? jediHunt_t::FOLLOW_ROUTE : jediHunt_t::RESUME_COMBAT;
}

enum class jediChaseStep_t {
	NONE,
	ADVANCE,
	JUMP,
	FORCE_JUMP
};

// AI_Jedi.cpp: Jedi_TryJump treats a wounded downhill approach as handled.
inline jediChaseStep_t JediChaseStep( int health, float horizontal, float rise ) {
	if ( horizontal >= 550.0f || rise <= -400.0f ) {
		return jediChaseStep_t::NONE;
	}
	if ( health < 150 && ( rise < -128.0f || ( health < 30 && rise < 0.0f ) ) ) {
		return jediChaseStep_t::ADVANCE;
	}
	if ( rise < 32.0f && horizontal < 200.0f ) {
		return jediChaseStep_t::JUMP;
	}
	return rise > 0.0f || horizontal > 128.0f ? jediChaseStep_t::FORCE_JUMP : jediChaseStep_t::NONE;
}

inline bool JediJumpFloorProbe( float startHeight, float endHeight, float &bottom ) {
	if ( startHeight - endHeight > 400.0f ) {
		return false;
	}
	bottom = ( endHeight < startHeight ? endHeight : startHeight ) - 128.0f;
	return true;
}

inline bool JediWallJumpEligible( jediRank_t rank, int levitation, int elapsed, int remaining ) {
	return ( rank == RANK_CREWMAN || rank > RANK_LT_JG ) && levitation > 0 && elapsed > 400 && remaining > 400;
}

enum class jediWallMove_t {
	NONE,
	FLIP,
	RUN_LEFT,
	RUN_RIGHT
};

inline jediWallMove_t JediWallMove( float probe, float fraction, float oppositeFraction, float forwardSpeed ) {
	float		side	 = probe;
	const float opposite = -probe * oppositeFraction;
	if ( probe * fraction <= 32.0f ) {
		if ( oppositeFraction >= 1.0f ) {
			return jediWallMove_t::FLIP;
		}
		if ( forwardSpeed < 0.0f ) {
			return jediWallMove_t::NONE;
		}
		if ( opposite <= 32.0f && opposite < probe ) {
			side = -probe;
		}
	} else if ( opposite <= 32.0f ) {
		side = -probe;
	} else {
		return jediWallMove_t::NONE;
	}
	return side < 0.0f ? jediWallMove_t::RUN_LEFT : jediWallMove_t::RUN_RIGHT;
}

// Jedi_SaberBlockGo rolls Tavion's butterfly before Jedi_CheckFlipEvasions.
template<class Random> inline const char *JediButterfly( Random &random, bool tavion, int jumpCharge, bool occupied ) {
	if ( jumpCharge != 225 || !tavion || random( 3 ) != 0 || occupied ) {
		return nullptr;
	}
	return random( 2 ) ? "BOTH_BUTTERFLY_LEFT" : "BOTH_BUTTERFLY_RIGHT";
}

// Grounded branches of Jedi_SaberBlockGo. The middle band ducks even when dodging sideways.
template<class Random>
inline int JediDuckDuration( Random &random, float height, guardSide_t guard, bool dodge, bool grounded ) {
	if ( !grounded || height <= -22.0f ) {
		return 0;
	}
	if ( height >= -5.0f ) {
		if ( guard == guardSide_t::TOP ) {
			if ( random( 5 ) != 0 ) {
				return 0;
			}
		} else if ( dodge || ( height <= 5.0f && random( 7 ) != 0 ) ) {
			return 0;
		}
	}
	return 500 + random( 1001 );
}

inline guardSide_t JediGuardSide( float height, float side, float verticalMotion ) {
	if ( height >= -5.0f ) {
		if ( side > 12.0f || ( side > 3.0f && height < 5.0f ) ||
			 ( verticalMotion > -0.25f && verticalMotion < 0.25f ) ) {
			return guardSide_t::UPPER_RIGHT;
		}
		if ( side < -12.0f || ( side < -3.0f && height < 5.0f ) ) {
			return guardSide_t::UPPER_LEFT;
		}
	} else if ( height > -22.0f ) {
		if ( side > 8.0f || ( side > 3.0f && height < -11.0f ) ) {
			return guardSide_t::UPPER_RIGHT;
		}
		if ( side < -8.0f || ( side < -3.0f && height < -11.0f ) ) {
			return guardSide_t::UPPER_LEFT;
		}
	} else {
		return side >= 0.0f ? guardSide_t::LOWER_RIGHT : guardSide_t::LOWER_LEFT;
	}
	return guardSide_t::TOP;
}

// Outcast Jedi_AttackDecide, evaluated after pursuit and defensive intent.
enum class jediAttack_t {
	HOLD,
	CUT,
	COUNTER,
	PRESS_LOCK
};

// Jedi_DebounceDirectionChanges keeps lateral input or pauses it on a reversal.
template<class Random>
inline int JediLateralCommand( Random &random, int now, int request, int &left, int &right, int &center ) {
	if ( !request ) {
		return JediTimerActive( right, now ) ? 127 : ( JediTimerActive( left, now ) ? -127 : 0 );
	}
	int &same	  = request > 0 ? right : left;
	int &opposite = request > 0 ? left : right;
	if ( JediTimerActive( opposite, now ) || JediTimerActive( center, now ) ) {
		opposite = 0;
		if ( !JediTimerActive( center, now ) ) {
			center = now + 1000 + random( 1001 );
		}
		return 0;
	}
	if ( !JediTimerActive( same, now ) ) {
		same = now + 250 + random( 1251 );
	}
	return request;
}

// G_MissileImpact gives higher defense a second roll when the first misses.
template<class Random> inline bool JediReflectBolt( Random &random, int defense ) {
	return ( defense > 1 && random( 4 ) != 0 ) || ( defense > 0 && random( 2 ) != 0 );
}

// G_ReflectMissile tests defense before drawing for a preferred opponent.
template<class Random> inline bool JediAimReflectedBolt( Random &random, int defense ) {
	return defense > 2 || ( defense == 2 && random( 4 ) == 0 );
}

template<class Random> inline bool JediAttackStrafe( Random &random, jediAttack_t request, bool strafing ) {
	return request == jediAttack_t::CUT && !strafing && random( 4 ) == 0;
}

// Jedi_AttackDecide draws once from [0,30] after winning a lock.
inline int JediLockPressChance( int rank, bool lukeOrDesann, bool tavion, bool rebornFencer ) {
	if ( lukeOrDesann ) {
		return 20;
	}
	if ( tavion ) {
		return 10;
	}
	return rebornFencer ? 5 : rank;
}

inline jediAttack_t JediAttackRequest( bool lockedEnemy, bool pressLock, bool canCounter, bool inReach, bool parrying,
									   bool dontFire ) {
	if ( lockedEnemy ) {
		return jediAttack_t::HOLD;
	}
	if ( pressLock ) {
		return jediAttack_t::PRESS_LOCK;
	}
	if ( canCounter ) {
		return jediAttack_t::COUNTER;
	}
	return inReach && !parrying && !dontFire ? jediAttack_t::CUT : jediAttack_t::HOLD;
}
} // namespace jk2
