// Copyright (C) 2026 JKX
#include "G0SubtitleTest.inl"
#include "G0SplitTest.inl"
#include "G0SaberLockTest.inl"
#include "MotionConsumerTest.inl"
#include "G2ItemFlightTest.inl"
#include "G2LimbTest.inl"
#include "G2ThrownTest.inl"
#include "ThermalFlightTest.inl"
#include "G0AcademyFixTest.inl"
#include "../../../src/game/jkx/jk3sp/weapon/SaberCombat.h"
#include "../../../src/game/jkx/jk3mp/SaberAttack.h"
#include "../../../src/game/jkx/jk3mp/SaberContact.h"
#include "../../../src/game/jkx/mp/Armor.h"
#include "../../../src/game/jkx/combat/HitRegion.h"
#include "../../../src/game/jkx/jk3mp/LocationScale.h"
#include "../../../src/game/jkx/weapon/SaberLock.h"
#include "../../../src/game/jkx/sp/weapon/SaberGuard.h"

#include "../../../src/idlib/math/RandomInteger.h"

#include <cstring>
#include <cmath>

struct vector_t {
	float x;
	float y;
	float z = 0.0f;

	vector_t Cross( const vector_t &v ) const {
		return { y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x };
	}

	vector_t operator+( const vector_t &other ) const {
		return { x + other.x, y + other.y, z + other.z };
	}

	vector_t operator-( const vector_t &other ) const {
		return { x - other.x, y - other.y, z - other.z };
	}

	vector_t operator*( float factor ) const {
		return { x * factor, y * factor, z * factor };
	}

	float LengthSqr( ) const {
		return x * x + y * y + z * z;
	}

	float Length( ) const {
		return std::sqrt( LengthSqr( ) );
	}

	void Normalize( ) {
		const float length = Length( );
		if ( length > 0 ) {
			*this = *this * ( 1.0f / length );
		}
	}

	float operator*( const vector_t &other ) const {
		return x * other.x + y * other.y + z * other.z;
	}
};

using idVec3 = vector_t;
#include "SaberMenuBladeTest.inl"
#include "../../../src/game/jkx/weapon/BoltFlight.h"
#include "../../../src/game/jkx/weapon/SaberBodyTrace.h"

static bool CheckHitRegions( ) {
	using namespace jkx;
	static_assert( LocationBasedDamageModifierJK3MP( 21, HL_HEAD, false, false ) == 27 );
	static_assert( LocationBasedDamageModifierJK3MP( 21, HL_FOOT_LT, false, false ) == 10 );
	static_assert( LocationBasedDamageModifierJK3MP( 21, HL_LEG_RT, false, false ) == 14 );
	static_assert( LocationBasedDamageModifierJK3MP( 21, HL_ARM_LT, false, false ) == 17 );
	static_assert( LocationBasedDamageModifierJK3MP( 21, HL_HAND_RT, true, false ) == 12 );
	static_assert( LocationBasedDamageModifierJK3MP( 21, HL_CHEST, false, false ) == 21 );
	static_assert( LocationBasedDamageModifierJK3MP( 21, HL_HEAD, false, true ) == 21 );
	static_assert( LocationBasedDamageModifierJK3MP( 1, HL_FOOT_LT, true, false ) == 1 );
	static_assert( LocationBasedDamageModifierJK3MP( 1, HL_FOOT_LT, false, false ) == 0 );
	const gameVariant_t variants[] = { gameVariant_t::JK2SP, gameVariant_t::JK3SP, gameVariant_t::JK2MP,
									   gameVariant_t::JK3MP };
	for ( gameVariant_t variant : variants ) {
		const bool mp = variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP;
		if ( PositionalHitLocation( variant, -0.9f, -0.435f, 0.02f ) != HL_FOOT_RT ||
			 PositionalHitLocation( variant, -0.9f, 0.435f, 0 ) != HL_LEG_LT ||
			 PositionalHitLocation( variant, 0, 0, -1 ) != HL_HAND_LT ||
			 PositionalHitLocation( variant, 0, 0, 1 ) != HL_WAIST ||
			 PositionalHitLocation( variant, 0.75f, 0, 0.66f ) != HL_ARM_RT ||
			 PositionalHitLocation( variant, 0.9f, 0, 0.436f ) != HL_HEAD ||
			 PositionalHitLocation( variant, 0.5f, -0.866f, 0 ) != HL_BACK ||
			 PositionalHitLocation( variant, 0.35f, -0.8f, -0.5f ) != HL_BACK_LT ||
			 PositionalHitLocation( variant, 0.35f, 0.8f, 0.5f ) != HL_CHEST_RT ||
			 PositionalHitLocation( variant, 0.35f, 0.937f, 0 ) != ( mp ? HL_NONE : HL_CHEST ) ) {
			return false;
		}
	}
	return !UsesPosedHitLocation( gameVariant_t::JK2MP, "player" ) &&
		   !UsesPosedHitLocation( gameVariant_t::JK2SP, "probe" ) &&
		   !UsesPosedHitLocation( gameVariant_t::JK2SP, "seeker" ) &&
		   UsesPosedHitLocation( gameVariant_t::JK3SP, "seeker" ) &&
		   UsesPosedHitLocation( gameVariant_t::JK3MP, "player" ) &&
		   PositionalHitLocation( gameVariant_t::NONE, 1, 0, 0 ) == HL_NONE &&
		   JointHitLocation( "origin" ) == HL_NONE && JointHitLocation( "cranium" ) == HL_HEAD &&
		   JointHitLocation( "rclavical" ) == HL_CHEST_RT && JointHitLocation( "lhumerusX" ) == HL_ARM_LT &&
		   JointHitLocation( "rradius" ) == HL_ARM_RT && JointHitLocation( "l_d1_j1" ) == HL_HAND_LT &&
		   JointHitLocation( "rhang_tag_bone" ) == HL_HAND_RT && JointHitLocation( "lower_lumbar" ) == HL_WAIST &&
		   JointHitLocation( "thoracic" ) == HL_CHEST && JointHitLocation( "lfemurYZ" ) == HL_LEG_LT &&
		   JointHitLocation( "rtibia" ) == HL_LEG_RT && JointHitLocation( "rtalus" ) == HL_FOOT_RT &&
		   JointHitLocation( "ltarsal" ) == HL_FOOT_LT;
}

static bool CheckShieldSequence( ) {
	// Both campaigns select full protection from the pre-hit shield count.
	// Crossing half of an odd maximum changes only the following hit.
	const jkx::shieldDamage_t full = jkx::SplitShieldDamage( 7, 57, 101 );
	const jkx::shieldDamage_t low  = jkx::SplitShieldDamage( 7, 57 - full.shieldSpent, 101 );
	const jkx::shieldDamage_t chip = jkx::SplitShieldDamage( 1, 50 - low.shieldSpent, 101 );
	if ( full.healthDamage != 0 || full.shieldSpent != 7 || low.healthDamage != 4 || low.shieldSpent != 3 ||
		 chip.healthDamage != 1 || chip.shieldSpent != 1 ) {
		return false;
	}

	// MP direct-hit absorption rounds up. The next ordinary hit can spend the
	// last point, unlike a campaign's one-point hit that also removes health.
	const jkx::shieldDamage_t direct   = jkx::CheckArmorMP( 7, 5, true, false );
	const jkx::shieldDamage_t next	   = jkx::CheckArmorMP( 1, 5 - direct.shieldSpent, false, false );
	const jkx::shieldDamage_t depleted = jkx::CheckArmorMP( 7, 5 - direct.shieldSpent - next.shieldSpent, true, false );
	// Half reduction is a separate flag and applies *after* limiting protection
	// to available armor. Neither game's shipped sniper requests it.
	const jkx::shieldDamage_t limited = jkx::CheckArmorMP( 9, 3, true, true );
	return direct.healthDamage == 3 && direct.shieldSpent == 4 && next.healthDamage == 0 && next.shieldSpent == 1 &&
		   depleted.healthDamage == 7 && depleted.shieldSpent == 0 && limited.healthDamage == 6 &&
		   limited.shieldSpent == 1;
}

static bool CheckBoundsDamage( ) {
	return jkx::SaberBoundsDamage( 2, 20, 0.75f, false, true ) == 10 &&
		   jkx::SaberBoundsDamage( 2, 20, 0, true, false ) == 20 &&
		   jkx::SaberBoundsDamage( 2, 20, 0, true, true ) == 40 &&
		   jkx::SaberBoundsDamage( 0.5f, 0.25f, 0.5f, false, false ) == 0.25f &&
		   jkx::SaberBoundsDamage( 2, 20, 0.75f, false, false, true ) == 5 &&
		   jkx::SaberBoundsDamage( 0.5f, 20, 0.75f, false, false, true ) == 2.5f;
}

// Front faces of two disjoint slabs, with a different joint for each slab.
// The callback has the renderer's nearest-front-face semantics.
static bool CheckBodyIntervals( ) {
	jkx::saberBodyInterval_t spans[ 2 ];
	const float				 faces[] = { -2.0f, 3.0f, 6.0f, 8.0f };

	struct trace_t {
		const float *faces;
		int			 count;

		bool operator( )( float from, float to, float &hit, int &joint, const char *&surface, vector_t &normal ) const {
			const bool forward = to > from;
			bool	   found   = false;
			hit				   = to;
			for ( int i = 0; i < count; ++i ) {
				if ( ( i % 2 == 0 ) != forward ) {
					continue;
				}
				const float t = faces[ i ];
				if ( forward ? ( t >= from && t < hit ) : ( t <= from && t > hit ) ) {
					found = true;
					hit	  = t;
					joint = i / 2;
					surface = forward ? "entry" : "exit";
					normal	= forward ? vector_t{ -0.6f, 0.8f } : vector_t{ 0.6f, -0.8f };
				}
			}
			return found;
		}
	};

	const trace_t closed = { faces, 4 };
	bool		  open	 = true;
	if ( jkx::SaberBodyIntervals( -4, 12, 10, closed, spans, 2, &open ) != 2 || open || spans[ 0 ].enter != 0 ||
		 spans[ 0 ].exit != 3 || spans[ 0 ].joint != 0 || spans[ 1 ].enter != 6 || spans[ 1 ].exit != 8 ||
		 spans[ 1 ].joint != 1 || std::strcmp( spans[ 0 ].surface, "exit" ) || spans[ 0 ].surfaceDistance != 3 ||
		 std::strcmp( spans[ 1 ].surface, "entry" ) || spans[ 1 ].surfaceDistance != 6 ||
		 spans[ 0 ].ContactDistance( ) != 3 || spans[ 1 ].ContactDistance( ) != 6 || spans[ 0 ].normal.y != -0.8f ||
		 spans[ 1 ].normal.y != 0.8f ) {
		return false;
	}
	if ( jkx::SaberBodyIntervals( -4, 12, 2, closed, spans, 2 ) != 1 || spans[ 0 ].exit != 2 ||
		 spans[ 0 ].ContactDistance( ) != 0 || jkx::SaberBodyIntervals( -4, 12, 10, closed, spans, 1 ) >= 0 ) {
		return false;
	}
	const float	  tangent[] = { 4.0f, 4.0f };
	const trace_t graze		= { tangent, 2 };
	const trace_t openFace	= { tangent, 1 };
	return jkx::SaberBodyIntervals( -4, 12, 10, graze, spans, 2 ) == 0 &&
		   jkx::SaberBodyIntervals( -4, 12, 2, openFace, spans, 2 ) == 0 &&
		   jkx::SaberBodyIntervals( -4, 12, 10, openFace, spans, 2, &open ) == 1 && open && spans[ 0 ].enter == 4 &&
		   spans[ 0 ].exit == 10;
}

static bool CheckGuardLock( ) {
	if ( jkx::LockLeadCut( jkx::LS_A_T2B, jkx::LS_A_BR2TL ) != jkx::LS_A_BR2TL ||
		 jkx::LockLeadCut( jkx::LS_A_BR2TL, jkx::LS_A_T2B ) != jkx::LS_A_BR2TL ||
		 jkx::LockLeadCut( jkx::LS_A_T2B, jkx::LS_A_T2B ) != jkx::LS_A_T2B ||
		 jkx::LockLeadCut( jkx::LS_READY, jkx::LS_PARRY_UP ) != jkx::LS_NONE ) {
		return false;
	}
	if ( jkx::ClashPower( 3, true, true ) != 2 || jkx::ClashPower( 3, false, true ) != 3 ||
		 jkx::ClashPower( 3, true, false ) != 3 || jkx::ClashPower( 0, true, true ) != 0 ||
		 jkx::ClashPower( 4, true, true ) != 4 ) {
		return false;
	}
	int		   draws  = 0;
	const bool locked = jkx::GuardLockEligible( jkx::LS_PARRY_UP, 2, 3, true, false, [ & ]( int bound ) {
		++draws;
		return bound == 3 ? 0 : 1;
	} );
	if ( locked || draws != 1 ) {
		return false;
	}
	// A defender tracing into the same attacking blade skips the active-defense gate.
	return jkx::GuardLockEligible( jkx::LS_PARRY_UP, 2, 3, false, false,
								   []( int ) {
									   return 0;
								   } ) &&
		   !jkx::GuardLockEligible( jkx::LS_READY, 2, 3, false, false,
									[]( int ) {
										return 0;
									} ) &&
		   jkx::GuardLockEligible( jkx::LS_READY, 2, 3, true, true, []( int n ) {
			   return n == 7 ? 6 : 0;
		   } );
}

static bool CheckReleaseMoves( ) {
	using namespace jkx;
	return LockRelease( LOCK_BF2, LOCK_VICTORY, true ).move == LS_NONE &&
		   LockRelease( LOCK_BF2, LOCK_VICTORY, true, LOCK_FINISH_DISARM ).move == LS_NONE &&
		   LockRelease( LOCK_BF1, LOCK_VICTORY, true ).move == LS_NONE &&
		   LockRelease( LOCK_BF1, LOCK_STALEMATE, false ).move == LS_A_T2B &&
		   LockRelease( LOCK_BF2, LOCK_STALEMATE, false ).move == LS_K1_T_ &&
		   LockRelease( LOCK_CW, LOCK_VICTORY, false ).move == LS_V1_BL &&
		   LockRelease( LOCK_CCW, LOCK_DRAW, true ).move == LS_NONE &&
		   LockRelease( LOCK_CCW, LOCK_DRAW, false ).move == LS_V1_BR &&
		   LockRelease( LOCK_BF1, LOCK_DRAW, false ).move == LS_NONE &&
		   LockRelease( LOCK_CCW, LOCK_VICTORY, true ).move == LS_NONE;
}

static bool CheckLockFinishers( ) {
	int						  draws	   = 0;
	const int				  values[] = { 0, 6, 5 };
	const int				  bounds[] = { 2, 26, 11 };
	const bool				  player   = true;
	const bool				  npc	   = false;
	const bool				  master   = true;
	const bool				  ordinary = false;
	const jkx::lockFinisher_t result = jkx::LockFinisher( jkx::LOCK_BF2, 3, 6, npc, ordinary, 100, [ & ]( int bound ) {
		if ( draws >= 3 || bound != bounds[ draws ] ) {
			return bound;
		}
		return values[ draws++ ];
	} );
	return result == jkx::LOCK_FINISH_DISARM && draws == 3 &&
		   jkx::LockFinisher( jkx::LOCK_CW, 3, 6, npc, master, 50,
							  []( int ) {
								  return 0;
							  } ) == jkx::LOCK_FINISH_HAND &&
		   jkx::LockFinisher( jkx::LOCK_CW, 3, 6, npc, master, 51,
							  []( int ) {
								  return 0;
							  } ) == jkx::LOCK_FINISH_NONE &&
		   jkx::LockFinisher( jkx::LOCK_BF1, 3, 6, player, ordinary, 25,
							  []( int ) {
								  return 0;
							  } ) == jkx::LOCK_FINISH_DISARM &&
		   jkx::LockFinisher( jkx::LOCK_BF1, 3, 6, player, ordinary, 26,
							  []( int ) {
								  return 0;
							  } ) == jkx::LOCK_FINISH_NONE &&
		   jkx::LockFinisher( jkx::LOCK_CCW, 3, 6, npc, ordinary, 40,
							  []( int ) {
								  return 0;
							  } ) == jkx::LOCK_FINISH_NONE &&
		   jkx::LockFinisher( jkx::LOCK_BF1, 1, 6, npc, ordinary, 40, []( int ) {
			   return 0;
		   } ) == jkx::LOCK_FINISH_NONE;
}

#include "../../../src/game/jkx/jk3sp/Movement.h"
#include "../../../src/game/jkx/gamesys/Jump.h"

static_assert( jkx::LevitationBalance( 0 ) == 0 && jkx::LevitationBalance( 9 ) == 0 );
static_assert( jkx::LevitationBalance( 10 ) == 0 && jkx::LevitationBalance( 11 ) == 1 );
static_assert( jkx::LevitationBalance( 50, 20 ) == 30 && jkx::LevitationBalance( 50, 0 ) == 40 );
#include "../../../src/game/jkx/sp/MovementSpeed.h"
#include "../../../src/game/jkx/jk3sp/Grab.h"

static_assert( jkx::BodyDragAction( 12.0f ) == jkx::DRAG_HOLD );
static_assert( jkx::BodyDragAction( 12.01f ) == jkx::DRAG_PULL );
static_assert( jkx::BodyDragAction( 64.0f ) == jkx::DRAG_PULL );
static_assert( jkx::BodyDragAction( 64.01f ) == jkx::DRAG_RELEASE );
#include "../../../src/game/jkx/movement/Gait.h"
#include "../../../src/game/jkx/movement/Movement.h"
#include "../../../src/game/jkx/sp/Roll.h"
#include "TeamDamageTest.inl"
#include "ClassDamageTest.inl"
#include "LocationDamageTest.inl"
#include "LedgeDiveTest.inl"
#include "../../../src/game/jkx/sp/PlayerPain.h"
static_assert( jkx::PlayerPainPose( true, true, false, false, true, false, 5, 5 ) );
static_assert( !jkx::PlayerPainPose( false, true, false, false, true, false, 5, 5 ) );
static_assert( !jkx::PlayerPainPose( true, true, true, false, true, false, 5, 6 ) );
static_assert( jkx::PlayerPainPose( false, false, true, true, false, false, 1, 10 ) );
static_assert( jkx::PlayerPainPose( false, false, true, false, false, true, 0, 0 ) );
static_assert( !jkx::PlayerPainPose( true, true, true, false, false, false, 99, 0 ) );
static_assert( !jkx::PlayerPainLock( false, true, 30, false ) && jkx::PlayerPainLock( false, true, 31, false ) );
static_assert( !jkx::PlayerPainLock( false, false, 11, true ) && jkx::PlayerPainLock( true, false, 11, true ) );
static_assert( !jkx::PlayerPainLock( true, false, 10, true ) && !jkx::PlayerPainLock( true, false, 31, false ) );
static_assert( jkx::PlayerPainTier( 24 ) == 0 && jkx::PlayerPainTier( 25 ) == 1 && jkx::PlayerPainTier( 50 ) == 2 &&
			   jkx::PlayerPainTier( 75 ) == 3 );
#include "PainPoseTest.inl"
#include "DeathPoseTest.inl"
#include "RadiusTest.inl"
#include "EnvironmentTest.inl"
#include "DeathDropsTest.inl"
#include "../../../src/game/jkx/jk3/Ragdoll.h"
#include "../../../src/game/jkx/sp/Ragdoll.h"
static_assert( jkx::AuthoredDeathFigure( true, true, true, false ) &&
			   !jkx::AuthoredDeathFigure( false, true, true, false ) &&
			   jkx::AuthoredDeathFigure( false, false, true, false ) &&
			   !jkx::AuthoredDeathFigure( true, true, true, true ) &&
			   !jkx::AuthoredDeathFigure( true, true, false, false ) );
static_assert( !jkx::RagDollEligibleJK3( 0, 0, 100, false ) && !jkx::RagDollEligibleJK3( 2, -1, 100, false ) );
static_assert( !jkx::RagDollEligibleJK3( 1, 100, 100, false ) && jkx::RagDollEligibleJK3( 1, 100, 101, false ) );
static_assert( !jkx::RagDollEligibleJK3( 2, 0, 101, true ) && !jkx::RagDollImmediateJK3( 1, true, 400.0f ) );
static_assert( jkx::RagDollImmediateJK3( 1, true, 401.0f ) && !jkx::RagDollImmediateJK3( 1, false, 401.0f ) );
static_assert( jkx::RagDollImmediateJK3( 2, false, 0.0f ) );
static_assert( jkx::RagDollImmediateJK3( 1, false, 0.0f, true ) && !jkx::RagDollImmediateJK3( 1, false, 0.0f, false ) );
#include "../../../src/game/jkx/mp/Dismemberment.h"
static_assert( !jkx::DismemberMP( true, 0, 0, 100 ) && !jkx::DismemberMP( true, 75, 76, 100 ) );
static_assert( !jkx::DismemberMP( false, 100, 100, 19 ) && jkx::DismemberMP( false, 100, 100, 20 ) );
static_assert( !jkx::DismemberMP( true, 75, 75, 4 ) && jkx::DismemberMP( true, 75, 75, 5 ) );
static_assert( !jkx::ShowLimbMP( 0, jkx::HL_LEG_RT ) && jkx::ShowLimbMP( 1, jkx::HL_LEG_RT ) );
static_assert( !jkx::ShowLimbMP( 1, jkx::HL_HEAD ) && !jkx::ShowLimbMP( 1, jkx::HL_WAIST ) );
static_assert( jkx::ShowLimbMP( 2, jkx::HL_HEAD ) && jkx::ShowLimbMP( 2, jkx::HL_WAIST ) );
static_assert( jkx::LimbLocationMP( false, jkx::HL_FOOT_LT, -48, -1 ) == jkx::HL_WAIST );
static_assert( jkx::LimbLocationMP( true, jkx::HL_FOOT_LT, -48, -1 ) == jkx::HL_LEG_LT );
static_assert( jkx::LimbLocationMP( true, jkx::HL_HAND_RT, 0, 0 ) == jkx::HL_HAND_RT );
static_assert( jkx::LimbLocationMP( false, jkx::HL_HAND_RT, 0, 0 ) == jkx::HL_ARM_RT );
static_assert( jkx::LimbLocationMP( true, jkx::HL_HEAD, 2, 0.6f ) == jkx::HL_HEAD );
static_assert( jkx::LimbLocationMP( false, jkx::HL_HEAD, 2, 0.6f ) == jkx::HL_ARM_RT );
static_assert( jkx::HitQuadMP( -20, 0 ) == jkx::HL_LEG_RT && jkx::HitQuadMP( -19, 0 ) == jkx::HL_HEAD );
#include "../../../src/game/jkx/sp/KnockbackPolicy.h"
static_assert( jkx::KnockbackStrength( 60, jkx::impulseMode_t::DIRECT ) == 120 );
static_assert( jkx::KnockbackStrength( 4, jkx::impulseMode_t::EXTRA ) == 16 );
static_assert( jkx::KnockbackStrength( 2, jkx::impulseMode_t::FLECHETTE ) == 96 );
static_assert( jkx::KnockbackStrength( 3, jkx::impulseMode_t::FLECHETTE ) == 120 );
static_assert( jkx::KnockbackTime( 24 ) == 50 && jkx::KnockbackTime( 31 ) == 62 && jkx::KnockbackTime( 120 ) == 200 );
static_assert( jkx::TeamImpulse( jkx::GAME_JK2, jkx::impulseMode_t::DIRECT, true, true ) == jkx::impulseMode_t::NONE );
static_assert( jkx::TeamImpulse( jkx::GAME_JK3, jkx::impulseMode_t::DIRECT, true, true ) == jkx::impulseMode_t::DEATH );
static_assert( jkx::TeamImpulse( jkx::GAME_JK3, jkx::impulseMode_t::DIRECT, true, false ) == jkx::impulseMode_t::NONE );
static_assert( jkx::PlayerKnockdownChance( 0, true, false ) == 0 && jkx::PlayerKnockdownChance( 1, true, false ) == 3 );
static_assert( jkx::PlayerKnockdownChance( 2, true, false ) == 2 && jkx::PlayerKnockdownChance( 2, true, true ) == 0 );
static_assert( jkx::KnockdownAnim( true, 0.5f, 160 ) == 4 && jkx::KnockdownAnim( false, 0.3f, 160 ) == 3 );
static_assert( jkx::KnockdownAnim( false, 0.2f, 150 ) == 1 && jkx::KnockdownAnim( false, 0.2f, 151 ) == 2 );

static_assert( jkx::InitialSingleStyleJK3( 0, 0 ) == 2 );
static_assert( jkx::InitialSingleStyleJK3( 0, 14 ) == 1 );
static_assert( jkx::InitialSingleStyleJK3( 0, 12 ) == 3 );
static_assert( jkx::InitialSingleStyleJK3( 3, 14 ) == 3 );

static_assert( jkx::AcademyAttack( jkx::LS_ROLL_STAB ) && jkx::AcademyAttack( jkx::LS_HILT_BASH ) );
static_assert( !jkx::AcademyAttack( jkx::LS_REFLECT_LL ) && !jkx::AcademyAttack( jkx::LS_MOVE_MAX ) );
static_assert( jkx::SaberStartTransAnimJK3( jkx::LS_A_T2B, 6, true, true ) == 0.5625f );
static_assert( jkx::SaberStartTransAnimJK3( jkx::LS_PARRY_UP, 7, false, true ) == 1.0f );
static_assert( jkx::SaberStartTransAnimJK3( jkx::LS_PARRY_UP, 3, false, true ) == 0.75f );
static_assert( jkx::SaberStartTransAnimJK3( jkx::LS_KICK_F, 6, true, true ) == 1.0f );
static_assert( jkx::SaberBladeEffectsJK3( 0, true ) && jkx::SaberBladeEffectsJK3( 8, true ) );
static_assert( !jkx::SaberBladeEffectsJK3( 1, true ) && !jkx::SaberBladeEffectsJK3( 9, true ) );
static_assert( jkx::SaberBladeEffectsJK3( 1, false ) );

#include "ItemMotionTest.inl"
#include "X113SPTest.inl"
#include "MissileRestTest.inl"
#include "../../../src/game/jkx/entity/MoverPolicy.h"

static bool CheckWorldMovers( ) {
	using variant_t = jkx::gameVariant_t;
	if ( jkx::PlatReady( variant_t::JK2MP, 300, 500, 500 ) || !jkx::PlatReady( variant_t::JK2MP, 300, 500, 501 ) ||
		 !jkx::PlatReady( variant_t::JK3MP, 300, 500, 500 ) || jkx::HoldPlatform( variant_t::JK2MP, 300, 1 ) ||
		 !jkx::HoldPlatform( variant_t::JK2MP, 0, 1 ) || !jkx::HoldPlatform( variant_t::JK3MP, 300, 1 ) ||
		 jkx::HoldPlatform( variant_t::JK2SP, 0, 0 ) || !jkx::HoldPlatform( variant_t::JK3SP, 0, 1 ) ||
		 jkx::ButtonDistance( -0.6f, 0.8f, 0, 10, 20, 32, 4 ) != 18.0f ||
		 jkx::ButtonDistance( 0, 0, -1, 10, 20, 32, 4 ) != 28.0f ) {
		return false;
	}
	if ( jkx::RotateAxis( 12 ) != 2 || jkx::RotateAxis( 8 ) != 0 || jkx::RotateAxis( 0 ) != 1 ||
		 jkx::BobAxis( 3 ) != 0 || jkx::BobAxis( 2 ) != 1 || jkx::BobAxis( 0 ) != 2 || !jkx::BobStarts( true, 4 ) ||
		 jkx::BobStarts( false, 4 ) || !jkx::RotationStarts( true, 0 ) || jkx::RotationStarts( false, 0 ) ||
		 !jkx::RotationStarts( false, 1 ) || !jkx::RotationImpact( variant_t::JK2SP, 2 ) ||
		 !jkx::RotationImpact( variant_t::JK3SP, 2 ) || jkx::RotationImpact( variant_t::JK2MP, 18 ) ||
		 jkx::RotationImpact( variant_t::JK3MP, 2 ) || !jkx::RotationImpact( variant_t::JK3MP, 16 ) ) {
		return false;
	}
	const float factor	= std::sqrt( 0.5f );
	const int	quarter = jkx::SineQuarter( 2000 );
	const int	start	= jkx::SineEpoch( 500, 2000, 0 );
	if ( quarter != 500 || start != -1500 || jkx::SineEpoch( 500, 2000, 500 ) != 500 ||
		 jkx::SineQuarter( 1879 ) != 470 || jkx::SineQuarter( 0 ) != 1 ) {
		return false;
	}
	const float expected[] = { -32, 0, 32, 0, -32 };
	for ( int i = 0; i <= 4; ++i ) {
		const float phase = ( i * quarter - start ) * 1.570796327f / quarter;
		const float sdk	  = std::sin( phase ) * quarter * 0.001f * factor;
		if ( std::fabs( sdk * 32 * jkx::SineScale( quarter, factor ) - expected[ i ] ) > 0.0001f ) {
			return false;
		}
	}
	return true;
}

int main( ) {
	if ( !CheckSaberMenuBlade( ) ) {
		return 1;
	}
	if ( !CheckWorldMovers( ) ) {
		return 204;
	}
	if ( !CheckItemMotion( ) ) {
		return 203;
	}
	if ( jkx::ImpulseMode( jkx::GAME_JK2, "rocket_damage", false ) != jkx::impulseMode_t::DEATH ||
		 jkx::ImpulseMode( jkx::GAME_JK2, "rocket_damage", true ) != jkx::impulseMode_t::DIRECT ||
		 jkx::ImpulseMode( jkx::GAME_JK3, "concussion_damage", false ) != jkx::impulseMode_t::EXTRA ||
		 jkx::ImpulseMode( jkx::GAME_JK3, "damage_vehicle_impact", false ) != jkx::impulseMode_t::EXTRA ||
		 jkx::ImpulseMode( jkx::GAME_JK2, "damage_vehicle_impact", false ) != jkx::impulseMode_t::NONE ||
		 jkx::ImpulseMode( jkx::GAME_JK3, "concussion_alt_damage", false ) != jkx::impulseMode_t::NONE ||
		 jkx::ImpulseMode( jkx::GAME_JK3, "noghri_gas_damage", true ) != jkx::impulseMode_t::NONE ) {
		return 202;
	}
	if ( !CheckLocationBypass( ) ) {
		return 201;
	}
	if ( !CheckShieldSequence( ) ) {
		return 149;
	}
	const idVec3 stationary = { 0, 0, 0 };
	const idVec3 heading	= { 0, -4, 0 };
	static_assert( jkx::BryarFlightLayers( 1 ) == 3 );
	static_assert( jkx::BryarFlightLayers( 2 ) == 5 );
	static_assert( jkx::BryarFlightLayers( 3 ) == 7 );
	static_assert( jkx::BryarFlightLayers( 4 ) == 9 );
	static_assert( jkx::BryarFlightLayers( 5 ) == 11 );
	static_assert( jkx::BryarFlightLayers( 6 ) == 11 );
	static_assert( jkx::BoltTailScale( false, true, 0, 0 ) == 0.05f );
	static_assert( jkx::BoltTailScale( false, true, 74, 0 ) < 1.0f );
	static_assert( jkx::BoltTailScale( false, true, 75, 0 ) == 1.0f );
	static_assert( jkx::BoltTailScale( true, true, 0, 0 ) == 1.0f );
	static_assert( jkx::BoltTailScale( true, false, 1, 0 ) == 1.0f );
	if ( jkx::BoltFlightDirection( { 2, 0, 0 }, heading ).x != 1.0f ||
		 jkx::BoltFlightDirection( stationary, heading, true ).z != 1.0f ||
		 jkx::BoltFlightDirection( stationary, heading ).y != -1.0f ||
		 jkx::BoltFlightDirection( stationary, stationary ).z != 1.0f ) {
		return 110;
	}
	if ( jkx::GroundKickoff( 100, 25, false ) || !jkx::GroundKickoff( 101, 11, false ) ||
		 jkx::GroundKickoff( 225, 10, true ) || !jkx::GroundKickoff( 1, 11, true ) ||
		 jkx::GroundKickoff( 0, 11, true ) || !jkx::KeepVerticalSpeed( true, 0.6859943f ) ||
		 jkx::KeepVerticalSpeed( true, 0.7f ) || jkx::KeepVerticalSpeed( false, 0.6859943f ) ) {
		return 201;
	}
	if ( jkx::GroundSlideOkay( 0.1f, 1, "BOTH_WALL_RUN_RIGHT", false ) ||
		 jkx::GroundSlideOkay( 0.1f, 1, "BOTH_WALL_RUN_LEFT_STOP", true ) ||
		 !jkx::GroundSlideOkay( 0, 1, "BOTH_WALL_RUN_LEFT", false ) ||
		 !jkx::GroundSlideOkay( 0.1f, 0, "BOTH_WALL_RUN_LEFT", true ) ||
		 !jkx::GroundSlideOkay( 0.1f, -1, "BOTH_FORCELONGLEAP_LAND", true ) ||
		 !jkx::GroundSlideOkay( 0.1f, 1, "BOTH_FORCEWALLHOLD_LEFT", true ) ) {
		return 1;
	}
	const char *const academyMoves[] = { "BOTH_FORCEWALLRUNFLIP_START",	  "BOTH_FORCELONGLEAP_START",
										 "BOTH_FORCELONGLEAP_ATTACK",	  "BOTH_FORCELONGLEAP_LAND",
										 "BOTH_FORCEWALLREBOUND_FORWARD", "BOTH_FORCEWALLREBOUND_BACK",
										 "BOTH_FORCEWALLREBOUND_LEFT",	  "BOTH_FORCEWALLREBOUND_RIGHT" };
	for ( const char *move : academyMoves ) {
		if ( jkx::GroundSlideOkay( 0.1f, 1, move, true ) || !jkx::GroundSlideOkay( 0.1f, 1, move, false ) ) {
			return 1;
		}
	}
	for ( int i = 0; i < 4; ++i ) {
		const bool running	= ( i & 1 ) != 0;
		const bool backward = ( i & 2 ) != 0;
		if ( jkx::UseSaberGaitJK3MP( true, false, false, running, backward ) ||
			 !jkx::UseSaberGaitJK3MP( true, true, false, running, backward ) ||
			 !jkx::UseSaberGaitJK3MP( false, false, false, running, backward ) ||
			 jkx::UseSaberGaitJK3MP( false, false, true, running, backward ) != ( running || backward ) ) {
			return 1;
		}
	}
	if ( strcmp( jkx::SwimGaitMP( jkx::gameVariant_t::JK2MP, 90.0f ), "BOTH_SWIM1" ) ||
		 strcmp( jkx::SwimGaitMP( jkx::gameVariant_t::JK3MP, 60.0f ), "BOTH_SWIM_IDLE1" ) ||
		 strcmp( jkx::SwimGaitMP( jkx::gameVariant_t::JK3MP, 60.1f ), "BOTH_SWIMFORWARD" ) ||
		 strcmp( jkx::WeaponGait( jkx::gameVariant_t::JK2MP, true, 2, true, false ), "BOTH_RUN1" ) ||
		 strcmp( jkx::WeaponGait( jkx::gameVariant_t::JK2SP, true, 2, true, false ), "BOTH_RUN2" ) ||
		 strcmp( jkx::WeaponGait( jkx::gameVariant_t::JK2SP, true, 2, false, false, true ), "BOTH_WALK2" ) ||
		 strcmp( jkx::WeaponGait( jkx::gameVariant_t::JK3MP, true, 6, true, false ), "BOTH_RUN_DUAL" ) ||
		 strcmp( jkx::WeaponGait( jkx::gameVariant_t::JK3MP, true, 7, true, false, false, true ), "BOTH_RUN1" ) ||
		 strcmp( jkx::WeaponGait( jkx::gameVariant_t::JK3MP, true, 7, true, false, false, true, false ),
				 "BOTH_RUN2" ) ||
		 strcmp( jkx::WeaponGait( jkx::gameVariant_t::JK3MP, false, 7, false, true ), "BOTH_WALKBACK1" ) ||
		 !jkx::WalkingAnim( "BOTH_WALKTORUN1", jkx::gameVariant_t::JK2SP ) ||
		 jkx::WalkingAnim( "BOTH_WALKTORUN1", jkx::gameVariant_t::JK3SP ) ||
		 !jkx::WalkingAnim( "BOTH_WALKBACK_DUAL", jkx::gameVariant_t::JK3MP ) ||
		 jkx::SaberTorsoGait( "BOTH_RUNBACK_DUAL", jkx::gameVariant_t::JK3MP ) ||
		 !jkx::SaberTorsoGait( "BOTH_RUNBACK_STAFF", jkx::gameVariant_t::JK3MP ) ||
		 jkx::LegSpeedMP( "BOTH_WALK_DUAL", jkx::gameVariant_t::JK3MP, true ) != 1.7f ||
		 jkx::LegSpeedMP( "BOTH_JUMP1", jkx::gameVariant_t::JK3MP, true ) != 1.0f ||
		 jkx::LegSpeedMP( "BOTH_JUMP1", jkx::gameVariant_t::JK2MP, true ) != 1.7f ||
		 !jkx::BackwardSaberGaitJK3SP( "BOTH_WALKBACK1" ) || !jkx::BackwardSaberGaitJK3SP( "BOTH_RUNBACK1" ) ||
		 !jkx::BackwardSaberGaitJK3SP( "BOTH_WALKBACK2" ) || !jkx::BackwardSaberGaitJK3SP( "BOTH_RUNBACK2" ) ||
		 !jkx::BackwardSaberGaitJK3SP( "BOTH_WALKBACK_DUAL" ) ||
		 !jkx::BackwardSaberGaitJK3SP( "BOTH_WALKBACK_STAFF" ) ||
		 jkx::BackwardSaberGaitJK3SP( "BOTH_CROUCH1WALKBACK" ) || jkx::BackwardSaberGaitJK3SP( "BOTH_RUNBACK_STAFF" ) ||
		 jkx::BackwardSaberGaitJK3SP( "BOTH_RUNBACK_DUAL" ) || jkx::BackwardSaberGaitJK3SP( "BOTH_WALK1" ) ||
		 strcmp( jkx::SaberGaitJK3( 2, false, false ), "BOTH_WALK2" ) ||
		 strcmp( jkx::SaberGaitJK3( 6, true, false ), "BOTH_RUN_DUAL" ) ||
		 strcmp( jkx::SaberGaitJK3( 7, true, false ), "BOTH_RUN_STAFF" ) ||
		 strcmp( jkx::SaberGaitJK3( 6, false, true ), "BOTH_WALKBACK_DUAL" ) ||
		 strcmp( jkx::SaberGaitJK3( 7, false, true ), "BOTH_WALKBACK_STAFF" ) ||
		 strcmp( jkx::SaberGaitJK3( 7, true, true ), "BOTH_RUNBACK2" ) ) {
		return 1;
	}
	static_assert( !jkx::DualJumpWindow( 399, 1450 ) && jkx::DualJumpWindow( 400, 1450 ) );
	static_assert( !jkx::DualJumpWindow( 400, 1449 ) && !jkx::DualJumpWindow( 1099, 400 ) );
	static_assert( jkx::DualJumpWindow( 1100, 400 ) && !jkx::DualJumpWindow( 1100, 399 ) );
	static_assert( jkx::DualJumpAttackJK3MP( 6, jkx::LS_READY, 1, 0, true, true, 0, false, 25 ) );
	static_assert( !jkx::DualJumpAttackJK3MP( 6, jkx::LS_READY, 1, 0, true, true, 0, false, 24 ) );
	static_assert( !jkx::DualJumpAttackJK3MP( 6, jkx::LS_READY, 1, 0, true, true, -1, false, 25 ) );
	static_assert( !jkx::DualJumpAttackJK3MP( 6, jkx::LS_READY, 1, 1, true, true, 0, false, 25 ) );
	static_assert( !jkx::DualJumpAttackJK3MP( 6, jkx::LS_READY, 1, 0, true, true, 0, true, 25 ) );
	static_assert( !jkx::DualJumpAttackJK3MP( 6, jkx::LS_A_T2B, 1, 0, true, true, 0, false, 25 ) );
	static_assert( !jkx::DualJumpAttackJK3MP( 3, jkx::LS_READY, 1, 0, true, true, 0, false, 100 ) );
	static_assert( jkx::DualJumpMotion( 249, 1600 ).forward == 0 && jkx::DualJumpMotion( 250, 1600 ).forward == 127 );
	static_assert( !jkx::DualJumpMotion( 399, 1600 ).jump && jkx::DualJumpMotion( 400, 1600 ).jump );
	static_assert( !jkx::DualJumpMotion( 400, 1599 ).jump && !jkx::DualJumpMotion( 949, 900 ).jump );
	static_assert( jkx::DualJumpMotion( 950, 900 ).jump && !jkx::DualJumpMotion( 950, 899 ).jump );
	static_assert( jkx::CartwheelAttackJK3MP( 2, 0, 1, true, true, 21, 69, 10 ) == jkx::LS_JUMPATTACK_ARIAL_RIGHT );
	static_assert( jkx::CartwheelAttackJK3MP( 6, 6, -1, true, true, 21, 69, 10 ) == jkx::LS_JUMPATTACK_ARIAL_LEFT );
	static_assert( jkx::CartwheelAttackJK3MP( 7, 7, -1, true, true, 21, 69, 10 ) == jkx::LS_BUTTERFLY_LEFT );
	static_assert( jkx::CartwheelAttackJK3MP( 7, 7, 1, true, true, 21, 69, 10 ) == jkx::LS_BUTTERFLY_RIGHT );
	static_assert( jkx::CartwheelAttackJK3MP( 2, 7, 1, true, true, 21, 69, 10 ) == jkx::LS_NONE );
	static_assert( jkx::CartwheelAttackJK3MP( 2, 0, 1, true, true, 20, 69, 10 ) == jkx::LS_NONE );
	static_assert( jkx::CartwheelAttackJK3MP( 2, 0, 1, true, true, 21, 70, 10 ) == jkx::LS_NONE );
	static_assert( jkx::CartwheelAttackJK3MP( 2, 0, 1, true, true, 21, 69, 9 ) == jkx::LS_NONE );
	static_assert( jkx::CartwheelLiftJK3MP( jkx::LS_BUTTERFLY_LEFT ) == 250 );
	static_assert( jkx::CartwheelLiftJK3MP( jkx::LS_JUMPATTACK_ARIAL_RIGHT ) == 300 );
	static_assert( jkx::ButterflyMotionJK3MP( jkx::LS_BUTTERFLY_LEFT, 1200 ).lift == 350 );
	static_assert( jkx::ButterflyMotionJK3MP( jkx::LS_BUTTERFLY_LEFT, 1400 ).lift == 0 );
	static_assert( jkx::ButterflyMotionJK3MP( jkx::LS_BUTTERFLY_RIGHT, 1799 ).lift == 250 );
	static_assert( jkx::ButterflyMotionJK3MP( jkx::LS_BUTTERFLY_RIGHT, 1800 ).lift == 0 );
	static_assert( jkx::ButterflyMotionJK3MP( jkx::LS_BUTTERFLY_RIGHT, 451 ).right == 127 );
	static_assert( jkx::ButterflyMotionJK3MP( jkx::LS_BUTTERFLY_LEFT, 450 ).right == 0 );
	static_assert( jkx::HeldMoveAllowedMP( jkx::LS_BUTTERFLY_LEFT, 7, true ) );
	static_assert( !jkx::HeldMoveAllowedMP( jkx::LS_BUTTERFLY_LEFT, 6, true ) );
	static_assert( !jkx::HeldMoveAllowedMP( jkx::LS_BUTTERFLY_LEFT, 7, false ) );
	static_assert( !jkx::HeldMoveAllowedMP( jkx::LS_JUMPATTACK_ARIAL_RIGHT, 7, true ) );
	static_assert( jkx::HeldMoveAllowedMP( jkx::LS_JUMPATTACK_DUAL, 6, true ) );
	static_assert( !jkx::HeldMoveAllowedMP( jkx::LS_JUMPATTACK_DUAL, 6, false ) );
	static_assert( !jkx::HeldMoveAllowedMP( jkx::LS_JUMPATTACK_DUAL, 3, true ) );
	// With d_saberSPStyleDamage 0 the common special pass ramps again at peak + 5.
	static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_JUMPATTACK_DUAL, 6, 1000, 0, 2000, 0, 0 ) == 95 );
	static_assert( jkx::SaberTraceDamageJK3MP( jkx::LS_BUTTERFLY_LEFT, 7, 500, 0, 2000, 0, 0 ) == 25 );
	static_assert( jkx::SaberPowerJK3( jkx::LS_DUAL_SPIN_PROTECT, 6, 249, 650 ) == 3 );
	static_assert( jkx::SaberPowerJK3MP( jkx::LS_DUAL_SPIN_PROTECT, 6, 249, 650 ) == 0 );
	static_assert( jkx::SaberPowerJK3( jkx::LS_DUAL_SPIN_PROTECT, 6, 250, 650 ) == 3 );
	static_assert( jkx::SaberPowerJK3MP( jkx::LS_DUAL_SPIN_PROTECT, 6, 250, 650 ) == 3 );
	static_assert( jkx::SaberPowerJK3( jkx::LS_SPINATTACK_DUAL, 6, 201, 500 ) == 3 );
	static_assert( jkx::SaberPowerJK3MP( jkx::LS_SPINATTACK_DUAL, 6, 201, 500 ) == 2 );
	static_assert( jkx::SaberPowerJK3( jkx::LS_A_FLIP_SLASH, 2, 550, 901 ) == 3 );
	static_assert( jkx::SaberPowerJK3MP( jkx::LS_A_FLIP_SLASH, 2, 550, 901 ) == 0 );
	static_assert( jkx::SaberPowerJK3( jkx::LS_A1_SPECIAL, 1, 200, 600 ) == 3 );
	static_assert( jkx::SaberPowerJK3MP( jkx::LS_A1_SPECIAL, 1, 200, 600 ) == 3 );
	static_assert( jkx::SaberPowerJK3( jkx::LS_JUMPATTACK_DUAL, 6, 400, 1450 ) == 3 );
	static_assert( jkx::SaberPowerJK3MP( jkx::LS_JUMPATTACK_DUAL, 6, 400, 1450 ) == 3 );
	static_assert( jkx::SaberPowerJK3MP( jkx::LS_JUMPATTACK_DUAL, 6, 399, 1500 ) == 0 );
	static_assert( jkx::SaberPowerJK3MP( jkx::LS_JUMPATTACK_DUAL, 6, 400, 1500 ) == 3 );
	static_assert( jkx::SaberPowerJK3MP( jkx::LS_JUMPATTACK_DUAL, 6, 1099, 900 ) == 0 );
	static_assert( jkx::SaberPowerJK3MP( jkx::LS_JUMPATTACK_DUAL, 6, 1100, 900 ) == 3 );
	static_assert( jkx::FixMins( 1.0f, 0.0f, 0 ) == jkx::fixMins_t::Expand );
	static_assert( jkx::FixMins( 0.5f, 1.0f, 201 ) == jkx::fixMins_t::Lift );
	static_assert( jkx::FixMins( 0.5f, 0.5f, 201 ) == jkx::fixMins_t::Retry );
	static_assert( jkx::FixMins( 0.5f, 0.5f, 200 ) == jkx::fixMins_t::Crouch );
	if ( jkx::AttackMotionJK3( jkx::LS_JUMPATTACK_DUAL, 399, 1700 ).jump ||
		 !jkx::AttackMotionJK3( jkx::LS_JUMPATTACK_DUAL, 400, 1600 ).jump ||
		 !jkx::AttackMotionJK3( jkx::LS_JUMPATTACK_DUAL, 950, 900 ).jump ||
		 jkx::AttackMotionJK3( jkx::LS_JUMPATTACK_STAFF_LEFT, 400, 1800 ).jump ||
		 !jkx::AttackMotionJK3( jkx::LS_JUMPATTACK_STAFF_RIGHT, 400, 1700 ).jump ||
		 jkx::AttackMotionJK3( jkx::LS_DUAL_SPIN_PROTECT, 400, 2400 ).forward != 0 ||
		 !jkx::AttackMotionJK3( jkx::LS_STAFF_SOULCAL, 1150, 2800 ).jump ) {
		return 1;
	}
	if ( jkx::ChainRuleJK3( 1, -1, true, true ) != jkx::chainRule_t::Recover ||
		 jkx::ChainRuleJK3( 2, 2, true, false ) != jkx::chainRule_t::Continue ||
		 jkx::ChainRuleJK3( 2, 2, false, false ) != jkx::chainRule_t::Recover ||
		 jkx::ChainRuleJK3( 4, -1, false, false ) != jkx::chainRule_t::Continue ||
		 jkx::ChainRuleJK3( 2, 0, false, false ) != jkx::chainRule_t::Style ) {
		return 1;
	}
	int lockA = 15;
	int lockB = 15;
	if ( !jkx::IncrementLockJK3( 6, 7, false ) || jkx::IncrementLockJK3( 7, 6, true ) ||
		 jkx::IncrementLockJK3( 7, 7, false ) || !jkx::IncrementLockJK3( 7, 7, true ) ||
		 jkx::AdvanceLockJK3( true, true, 3, 30, 30, lockA, lockB ) || lockA != 18 || lockB != 12 ||
		 jkx::AdvanceLockJK3( false, true, 2, 30, 30, lockA, lockB ) || lockA != 16 || lockB != 16 ||
		 !jkx::AdvanceLockJK3( false, true, 16, 30, 30, lockA, lockB ) ) {
		return 1;
	}
	if ( !jkx::CanDoKataJK3( true, false, 1, 0, 0, 50 ) || jkx::CanDoKataJK3( true, false, 0, 0, 0, 49 ) ||
		 jkx::CanDoKataJK3( true, true, 0, 0, 0, 100 ) || jkx::CanDoKataJK3( false, false, 0, 0, 0, 100 ) ||
		 jkx::CanDoKataJK3( true, false, 0, 1, 0, 100 ) ) {
		return 1;
	}
	if ( jkx::SaberPowerJK3( jkx::LS_A_R2L, 6, 50, 90 ) != 2 || jkx::SaberPowerJK3( jkx::LS_A_T2B, 7, 100, 100 ) != 2 ||
		 jkx::SaberPowerJK3( jkx::KataJK3( 7 ), 7, 599, 700 ) != 0 ||
		 jkx::SaberPowerJK3( jkx::KataJK3( 7 ), 7, 600, 650 ) != 3 ||
		 jkx::SaberPowerJK3( jkx::KataJK3( 6 ), 6, 700, 649 ) != 0 ||
		 jkx::SaberPowerJK3( jkx::LS_JUMPATTACK_DUAL, 6, 1099, 900 ) != 0 ||
		 jkx::SaberPowerJK3( jkx::LS_JUMPATTACK_DUAL, 6, 1100, 900 ) != 3 ) {
		return 181;
	}
	for ( int title = 0; title <= 2; ++title ) {
		for ( int mode = 0; mode < 2; ++mode ) {
			const jkx::movementState_t state = { jkx::GameVariant( static_cast<jkx::gameTitle_t>( title ), mode != 0 ),
												 true, 0, 0 };
			if ( state.Academy( ) != ( title == 2 && !mode ) || state.Campaign( ) != ( title != 0 && !mode ) ) {
				return 91;
			}
		}
	}
	// ClientAlterSpeed truncates each modifier separately, starting at g_speed.
	if ( jkx::ClientAlterSpeed( 0, false, false, false, false, true, true, false, 1.0f, false, false, 317 ) != 317 ||
		 jkx::ClientAlterSpeed( 2, true, false, true, true, true, true, false, 1.0f, false, false, 317 ) != 142 ||
		 jkx::ClientAlterSpeed( 7, true, false, true, true, true, true, false, 1.0f, true, false, 317 ) != 106 ||
		 jkx::ClientAlterSpeed( 0, false, false, false, false, true, true, false, 1.0f, false, false, 0 ) != 0 ) {
		return 179;
	}
	// Soulcal can force forward motion after the backwards attack penalty is set.
	if ( jkx::ClientAlterSpeed( 7, jkx::AcademyAttack( jkx::LS_STAFF_SOULCAL ), false, true, true, true, true, false,
								1.0f, true ) != 84 ||
		 jkx::ClientAlterSpeed( 0, false, false, false, true, true, true, false, 1.0f, true ) != 140 ||
		 jkx::ClientAlterSpeed( 3, true, true, true, false, true, true, false, 0.5f, false, true ) != 75 ||
		 jkx::ClientAlterSpeed( 3, true, true, true, true, true, true, false, 0.5f, true, true ) != 42 ||
		 jkx::ClientAlterSpeed( 0, false, true, false, false, true, true ) != 125 ||
		 jkx::ClientAlterSpeed( 6, true, false, true, true, true, true ) != 112 ||
		 jkx::ClientAlterSpeed( 7, false, false, true, false, true, true ) != 212 ||
		 jkx::ClientAlterSpeed( 7, false, true, true, false, true, true, true ) != 250 ||
		 jkx::ClientAlterSpeed( 7, true, true, true, true, true, true, true ) != 112 ||
		 jkx::ClientAlterSpeed( 2, false, false, true, false, true, true, false, 0.5f ) != 106 ||
		 jkx::ClientAlterSpeed( 4, true, false, true, true, true, true ) != 187 ||
		 jkx::CampaignMoveSpeed( 250, true ) != 250 || jkx::CampaignMoveSpeed( 250, false ) != 250 * 64.0f / 127 ||
		 jkx::AirWishSpeed( 127, true, false ) != 127 || jkx::AirWishSpeed( 127, false, true ) != 64 * 1.35f ||
		 jkx::groundAccelerate != 12 || jkx::airAccelerate != 4 ||
		 jkx::ClientAlterSpeed( 0, false, false, false, true, true, true ) != 187 ||
		 jkx::ClientAlterSpeed( 1, true, true, true, true, true, true ) != 140 ||
		 jkx::ClientAlterSpeed( 2, true, false, true, true, true, true ) != 112 ||
		 jkx::ClientAlterSpeed( 2, false, false, false, false, true, true ) != 250 ||
		 jkx::ClientAlterSpeed( 3, true, false, true, true, true, true ) != 84 ||
		 jkx::ClientAlterSpeed( 2, false, true, true, false, true, true ) != 125 ||
		 jkx::ClientAlterSpeed( 2, false, false, true, false, true, true ) != 212 ||
		 jkx::ClientAlterSpeed( 1, false, false, false, true, true, false ) != 250 ) {
		return 1;
	}
	const jkx::rollSounds_t kyleRoll  = jkx::RollSoundsSP( jkx::gameVariant_t::JK2SP );
	const jkx::rollSounds_t jadenRoll = jkx::RollSoundsSP( jkx::gameVariant_t::JK3SP );
	if ( strcmp( kyleRoll.voice, "jk2/movement/kyle_jump1" ) ||
		 strcmp( kyleRoll.body, "jk2/anim/0/player/roll1_0_0" ) || strcmp( jadenRoll.voice, "snd_jk3frame_0_jump1" ) ||
		 strcmp( jadenRoll.body, "jk3/anim/player/roll1" ) || jkx::RollSoundsSP( jkx::gameVariant_t::JK2MP ).voice ||
		 jkx::RollSoundsSP( jkx::gameVariant_t::JK3MP ).body || jkx::RollSoundsSP( jkx::gameVariant_t::NONE ).body ) {
		return 1;
	}
	if ( jkx::RollLandingSeverity( 80.0f, true ) != 40.0f || jkx::RollLandingSeverity( 80.0f, false ) != 80.0f ) {
		return 1;
	}
	if ( jkx::RollPathClear( false, false, false, false ) || !jkx::RollPathClear( false, false, false, true ) ||
		 jkx::RollPathClear( true, false, false, true ) || !jkx::RollPathClear( true, false, true, false ) ||
		 !jkx::RollPathClear( true, true, false, false ) ) {
		return 1;
	}
	if ( jkx::CanFlipOnAscent( "BOTH_FLIP_R", false ) || jkx::CanFlipOnAscent( "BOTH_FLIP_B", true ) ||
		 jkx::CanFlipOnAscent( "BOTH_ALORA_FLIP_2", true ) || !jkx::CanFlipOnAscent( "BOTH_JUMP1", false ) ||
		 !jkx::CanFlipOnAscent( "BOTH_JUMPBACK1", true ) || !jkx::HoldAirKickJK3( "BOTH_A7_KICK_F_AIR", 1 ) ||
		 jkx::HoldAirKickJK3( "BOTH_A7_KICK_F_AIR", 0 ) || jkx::HoldAirKickJK3( "BOTH_A7_KICK_F", 1 ) ) {
		return 1;
	}
	if ( !jkx::GroundKickJK3( "BOTH_A7_KICK_BF" ) || !jkx::GroundKickJK3( "BOTH_A7_HILT" ) ||
		 jkx::GroundKickJK3( "BOTH_A7_KICK_F_AIR" ) || !jkx::GroundKickJK3( "BOTH_GETUP_BROLL_B" ) ||
		 jkx::GroundKickJK3( "BOTH_GETUP_BROLL_L" ) || jkx::SpecialJumpJK3( "BOTH_FLIP_B" ) ||
		 !jkx::SpecialJumpJK3( "BOTH_BUTTERFLY_FL1" ) || !jkx::SpecialJumpJK3( "BOTH_JUMPATTACK6" ) ||
		 !jkx::SpecialJumpJK3( "BOTH_FORCEWALLHOLD_LEFT" ) ||
		 jkx::ReboundPoseJK3( "BOTH_FORCEWALLRELEASE_BACK", 101, false ) ||
		 !jkx::ReboundPoseJK3( "BOTH_FORCEWALLRELEASE_BACK", 100, false ) ||
		 !jkx::ReboundPoseJK3( "BOTH_FORCEWALLREBOUND_BACK", 400, false ) ||
		 !jkx::ReboundPoseJK3( "BOTH_ALORA_FLIP_B", 400, false ) ||
		 !jkx::ReboundPoseJK3( "BOTH_FLIP_BACK3", 400, true ) ||
		 jkx::ReboundPoseJK3( "BOTH_ARIAL_RIGHT", 101, true ) ) {
		return 93;
	}
	if ( !jkx::CanReboundJK3( 3, 11, 251, 249, -1199 ) || jkx::CanReboundJK3( 3, 10, 251, 0, 0 ) ||
		 jkx::CanReboundJK3( 3, 11, 250, 0, 0 ) || jkx::CanReboundJK3( 3, 11, 251, 250, 0 ) ||
		 jkx::CanReboundJK3( 3, 11, 251, 0, -1200 ) ) {
		return 93;
	}
	if ( !jkx::WallRunSurfaceJK3( 0.4f ) || jkx::WallRunSurfaceJK3( -0.01f ) || jkx::WallRunSurfaceJK3( 0.41f ) ||
		 !jkx::CanLongLeapJK3( 3, 20, 250, 127, 0 ) || jkx::CanLongLeapJK3( 3, 20, 251, 127, 0 ) ||
		 jkx::CanLongLeapJK3( 2, 20, 0, 127, 0 ) || jkx::CanLongLeapJK3( 3, 19, 0, 127, 0 ) ||
		 jkx::CanLongLeapJK3( 3, 20, 0, 127, 1 ) ) {
		return 92;
	}
	if ( !jkx::TryingCartwheelJK3( 1, 127, true, true, 1, false, -1 ) ||
		 jkx::TryingCartwheelJK3( 0, 127, true, true, 1, false, -1 ) ||
		 jkx::TryingCartwheelJK3( 3, 127, true, true, 0, true, 0 ) ||
		 jkx::TryingCartwheelJK3( 3, 0, true, true, 127, false, 0 ) ||
		 jkx::TryingCartwheelJK3( 3, -127, false, true, 127, false, 0 ) ||
		 jkx::TryingCartwheelJK3( 3, -127, true, false, 127, false, 0 ) ||
		 !jkx::TryingCartwheelJK3( 1, -127, true, false, 0, true, 50 ) ||
		 jkx::TryingCartwheelJK3( 3, -127, true, false, 127, true, 51 ) ||
		 jkx::AttackMotionJK3( jkx::LS_BUTTERFLY_RIGHT, 400, 1800 ).jump ||
		 !jkx::AttackMotionJK3( jkx::LS_BUTTERFLY_LEFT, 400, 1700 ).jump ||
		 jkx::AttackMotionJK3( jkx::LS_BUTTERFLY_LEFT, 400, 1699 ).jump ||
		 jkx::AttackMotionJK3( jkx::LS_BUTTERFLY_RIGHT, 400, 1750 ).forward ) {
		return 92;
	}
	for ( int i = jkx::LS_A_TL2BR; i <= jkx::LS_S_T2B; ++i ) {
		if ( jkx::PlayerCanRoll( static_cast<jkx::saberMoveName_t>( i ), false, false, true ) ) {
			return 1;
		}
	}
	if ( jkx::RollHold( 0, 1.0f ) || jkx::RollHold( 750, 1.0f ) != 749 || jkx::RollHold( 750, 2.0f ) != 375 ||
		 jkx::RollLanding( true, 500 ) || !jkx::RollLanding( true, 501 ) || jkx::RollLanding( false, 600 ) ||
		 jkx::CanRollFromSoulCal( 250 ) || !jkx::CanRollFromSoulCal( 251 ) || !jkx::CanRollFromSoulCal( 699 ) ||
		 jkx::CanRollFromSoulCal( 700 ) ||
		 jkx::PlayerCanRoll( jkx::LS_KICK_R, false, false, true, jkx::AcademyAttack( jkx::LS_KICK_R ) ) ||
		 !jkx::PlayerCanRoll( jkx::LS_STAFF_SOULCAL, true, false, true, true, true ) ||
		 jkx::PlayerCanRoll( jkx::LS_STAFF_SOULCAL, true, false, false, true, true ) ||
		 !jkx::PlayerCanRoll( jkx::LS_READY, false, false, true ) ||
		 !jkx::PlayerCanRoll( jkx::LS_R_TL2BR, false, false, true ) ||
		 jkx::PlayerCanRoll( jkx::LS_READY, true, false, true ) ||
		 jkx::PlayerCanRoll( jkx::LS_READY, false, true, true ) ||
		 jkx::PlayerCanRoll( jkx::LS_READY, false, false, false ) ) {
		return 1;
	}
	const float damageDefinitions[] = { 1, 40, 60, 100 };
	for ( const float nominal : damageDefinitions ) {
		for ( int points = 0; points <= 2048; ++points ) {
			const float actorDamage	 = nominal * jkx::SaberDamageScale( points, nominal, false );
			const float playerDamage = nominal * jkx::SaberDamageScale( points, nominal, true );
			if ( static_cast<int>( actorDamage ) != points || ceilf( playerDamage ) != points ) {
				return 102;
			}
		}
	}
	jkx::saberRadiusRay_t ray;
	vector_t			  normal;
	const vector_t		  a{ 1.9f, 1.9f, 6 };
	const vector_t		  b{ 3, 1.9f, 6 };
	const vector_t		  c{ 1.9f, 3, 6 };
	if ( !ray.Set( { 0, 0, 0 }, { 0, 0, 10 }, 2 ) || ( ray.Outside( a ) & ray.Outside( b ) & ray.Outside( c ) ) ||
		 ray.ContactDistance( a, b, c, normal ) != 6 || normal.z != 1 ||
		 !( ray.Outside( { 2, 1, 5 } ) & ray.Outside( { 3, 0, 4 } ) & ray.Outside( { 3, 3, 8 } ) ) ||
		 ray.ContactDistance( { 3, 0, 4 }, { 3, 0, 5 }, { 3, 1, 5 }, normal ) != 5 ) {
		return 101;
	}
	// A grazing Luke triangle from the Pit trace. Ghoul2 reports the distance
	// to the projected plane even when it lies beyond the end of the sweep.
	if ( !ray.Set( { 6.67724514f, 22.3377686f, 41.2535477f }, { 0.473267764f, -26.3779297f, 40.2759705f }, 2 ) ) {
		return 104;
	}
	const float grazingExit =
		ray.ContactDistance( { 3.38387775f, 8.06238174f, 42.9406586f }, { 2.2480135f, -1.24901867f, 42.9584465f },
							 { 4.17710686f, 8.19626617f, 45.7334061f }, normal );
	if ( fabsf( grazingExit - 2711.1237793f ) > 0.001f ) {
		return 105;
	}
	// Ghoul2 adds 0.5 before comparing with 1. The nearest float inside
	// the positive edge rounds onto it. The negative edge remains distinct.
	const float adjacent = std::nextafter( 2.0f, 0.0f );
	const float inside	 = std::nextafter( adjacent, 0.0f );
	if ( !ray.Set( { 0, 0, 0 }, { 0, 0, 8 }, 2 ) ||
		 !( ray.Outside( { adjacent, 0, 4 } ) & ray.Outside( { adjacent, 1, 5 } ) & ray.Outside( { 3, 0, 5 } ) ) ||
		 ray.Outside( { inside, 0, 4 } ) || ray.Outside( { -adjacent, 0, 4 } ) || !ray.Outside( { -2, 0, 4 } ) ||
		 !ray.Outside( { 0, 0, 8 } ) ) {
		return 103;
	}
	const jkx::saberMoveName_t rebounds[] = { jkx::LS_B1_BR, jkx::LS_B1__R, jkx::LS_B1_TR, jkx::LS_B1_T_,
											  jkx::LS_B1_TL, jkx::LS_B1__L, jkx::LS_B1_BL, jkx::LS_B1_BR };
	for ( int quadrant = jkx::SABER_BR; quadrant <= jkx::SABER_B; ++quadrant ) {
		if ( jkx::SaberBounceForAttack( static_cast<jkx::saberQuadrant_t>( quadrant ) ) != rebounds[ quadrant ] ) {
			return 54;
		}
	}
	const vector_t swing[ 3 ]		  = { { 0, 0, 0 }, { 8, 0, 0 }, { 0, 8, 0 } };
	const vector_t crossingSwing[ 3 ] = { { 2, 2, -2 }, { 2, 2, 2 }, { 6, 1, 1 } };
	const vector_t above[ 3 ]		  = { { 0, 0, 1 }, { 8, 0, 1 }, { 0, 8, 1 } };
	const vector_t coplanarMiss[ 3 ]  = { { 5, 5, 0 }, { 7, 5, 0 }, { 5, 7, 0 } };
	const vector_t stillBlade[ 3 ]	  = { { 2, 2, -2 }, { 2, 2, 2 }, { 2, 2, -2 } };
	if ( !jkx::SweepTrianglesMeet( swing, crossingSwing ) || !jkx::SweepTrianglesMeet( crossingSwing, swing ) ||
		 !jkx::SweepTrianglesMeet( swing, stillBlade ) || !jkx::SweepTrianglesMeet( swing, swing ) ||
		 jkx::SweepTrianglesMeet( swing, above ) || jkx::SweepTrianglesMeet( swing, coplanarMiss ) ) {
		return 1;
	}
	for ( int move = jkx::LS_R_TL2BR; move <= jkx::LS_R_T2B; ++move ) {
		const jkx::saberMoveName_t cut = static_cast<jkx::saberMoveName_t>( move );
		if ( !jkx::SaberInTransitionAny( cut, true ) || !jkx::CanStartJumpAttack( cut, 499, true ) ||
			 jkx::CanStartJumpAttack( cut, 500, true ) || !jkx::AttackingAtClash( cut, 3, false, true ) ||
			 jkx::AttackingAtClash( cut, 2, false, true ) ||
			 jkx::AttackAgainstGuard( cut, 3, false, jkx::LS_READY, false ) != ( move == jkx::LS_R_TL2BR ) ||
			 !jkx::AttackAgainstGuard( cut, 3, false, jkx::LS_READY, true ) ) {
			return 1;
		}
	}
	for ( int move = jkx::LS_S_TL2BR; move <= jkx::LS_R_T2B; ++move ) {
		if ( jkx::SaberInTransitionAny( static_cast<jkx::saberMoveName_t>( move ) ) != ( move <= jkx::LS_R_TL2BR ) ) {
			return 1;
		}
	}
	if ( !jkx::CanStartJumpAttack( jkx::LS_S_TL2BR, 0 ) || !jkx::CanStartJumpAttack( jkx::LS_A_T2B, 499 ) ||
		 !jkx::CanStartJumpAttack( jkx::LS_R_TL2BR, 499 ) || jkx::CanStartJumpAttack( jkx::LS_R_T2B, 32 ) ||
		 jkx::CanStartJumpAttack( jkx::LS_A_T2B, 500 ) || jkx::CanStartJumpAttack( jkx::LS_A_LUNGE, 16 ) ) {
		return 1;
	}
	// Outcast requires a rank-two player. Academy permits rank one with jump held.
	int			recoveryDraws = 0;
	const char *clip =
		jkx::KnockdownRecovery( jkx::gameVariant_t::JK2SP, 1, false, true, true, true, 1, [ &recoveryDraws ]( int ) {
			++recoveryDraws;
			return 0;
		} );
	if ( strcmp( clip, "BOTH_GETUP1" ) || recoveryDraws ) {
		return 48;
	}
	if ( jkx::KnockdownInputJK3( "BOTH_KNOCKDOWN2", 2, 0, 0 ) != jkx::knockdownInput_t::Locked ||
		 jkx::KnockdownInputJK3( "BOTH_RELEASED", 4, 4, 800 ) != jkx::knockdownInput_t::Locked ||
		 jkx::KnockdownInputJK3( "BOTH_PLAYER_PA_3_FLY", 2, 2, 300 ) != jkx::knockdownInput_t::Free ||
		 jkx::KnockdownInputJK3( "BOTH_PLAYER_PA_3_FLY", 2, 2, 299 ) != jkx::knockdownInput_t::Locked ||
		 jkx::KnockdownInputJK3( "BOTH_LK_DL_ST_T_SB_1_L", 5, 5, 550 ) != jkx::knockdownInput_t::Free ||
		 jkx::KnockdownInputJK3( "BOTH_LK_DL_ST_T_SB_1_L", 5, 5, 549 ) != jkx::knockdownInput_t::Locked ||
		 jkx::KnockdownInputJK3( "BOTH_GETUP_CROUCH_B1", 0, 0, 1 ) != jkx::knockdownInput_t::Locked ||
		 jkx::KnockdownInputJK3( "BOTH_GETUP1", 0, 0, 0 ) != jkx::knockdownInput_t::Free ||
		 jkx::KnockdownInputJK3( "BOTH_FORCE_GETUP_F1", 0, 0, 700 ) != jkx::knockdownInput_t::TurnOnly ||
		 jkx::KnockdownInputJK3( "BOTH_GETUP_BROLL_L", 0, 0, 1 ) != jkx::knockdownInput_t::TurnOnly ) {
		return 148;
	}
	if ( jkx::RollGetupJK3( 2, 1, 0, 0 ) || jkx::RollGetupJK3( 3, 0, 0, 3 ) ||
		 strcmp( jkx::RollGetupJK3( 2, 1, -1, 0 ), "BOTH_GETUP_BROLL_F" ) ||
		 strcmp( jkx::RollGetupJK3( 4, 0, -1, 0 ), "BOTH_GETUP_BROLL_L" ) ||
		 strcmp( jkx::RollGetupJK3( 3, 0, 1, 0 ), "BOTH_GETUP_FROLL_R" ) ||
		 strcmp( jkx::RollGetupJK3( 5, -1, 0, 1 ), "BOTH_GETUP_FROLL_B" ) ||
		 jkx::CmdForRollJK3( "BOTH_GETUP1", 1, 1, 800 ).active ||
		 jkx::CmdForRollJK3( "BOTH_GETUP_FROLL_R", 250, 500, 1300 ).right ||
		 jkx::CmdForRollJK3( "BOTH_GETUP_FROLL_L", 251, 100, 1300 ).right != -48 ||
		 jkx::CmdForRollJK3( "BOTH_GETUP_BROLL_R", 1, 100, 1300 ).right != 48 ||
		 jkx::CmdForRollJK3( "BOTH_GETUP_FROLL_B", 700, 1150, 1350 ).forward != -64 ||
		 jkx::CmdForRollJK3( "BOTH_GETUP_FROLL_F", 700, 100, 1350 ).forward ||
		 jkx::CmdForRollJK3( "BOTH_GETUP_BROLL_B", 500, 951, 1300 ).forward ||
		 jkx::CmdForRollJK3( "BOTH_GETUP_BROLL_B", 500, 950, 1300 ).forward != -64 ||
		 jkx::CmdForRollJK3( "BOTH_GETUP_BROLL_F", 600, 550, 1300 ).forward ||
		 jkx::CmdForRollJK3( "BOTH_GETUP_BROLL_F", 600, 551, 1300 ).forward != 64 ||
		 jkx::CmdForRollJK3( "BOTH_LK_DL_ST_T_SB_1_L", 3050, 0, 0 ).forward ||
		 jkx::CmdForRollJK3( "BOTH_LK_DL_ST_T_SB_1_L", 3049, 0, 0 ).forward != -64 ||
		 jkx::CmdForRollJK3( "BOTH_LK_DL_ST_T_SB_1_L", 550, 0, 0 ).forward ) {
		return 71;
	}
	static_assert( jkx::ReleaseGetUpLeadJK3( true ) == 100 && jkx::ReleaseGetUpLeadJK3( false ) == 200 );
	const int releaseFalls[] = { 2, 4, 5 };
	for ( int fall : releaseFalls ) {
		for ( int input = 0; input < 4; ++input ) {
			int		   draws  = 0;
			const bool jump	  = input != 0;
			const bool crouch = input == 2;
			const bool clear  = input != 3;
			clip			  = jkx::KnockdownRecovery( jkx::gameVariant_t::JK3SP, fall, crouch, clear, true, jump, 1,
														[ &draws ]( int count ) {
											   ++draws;
											   return count - 1;
														} );
			const char *ordinary = fall == 2 ? "BOTH_GETUP2" : fall == 4 ? "BOTH_GETUP4" : "BOTH_GETUP5";
			const char *expected = !jump		? ordinary
								   : input == 1 ? ( fall == 5 ? "BOTH_FORCE_GETUP_F2" : "BOTH_FORCE_GETUP_B6" )
												: ( fall == 5 ? "BOTH_GETUP_CROUCH_F1" : "BOTH_GETUP_CROUCH_B1" );
			if ( strcmp( clip, expected ) || draws != int( input == 1 ) ) {
				return 48;
			}
		}
	}
	for ( int fall = 1; fall <= 5; ++fall ) {
		const bool front = fall == 3 || fall == 5;
		for ( int input = 0; input < 4; ++input ) {
			int		   draws	 = 0;
			const bool player	 = input != 1;
			const bool blocked	 = input == 2;
			const bool crouch	 = input == 3;
			clip = jkx::KnockdownRecovery( jkx::gameVariant_t::JK2SP, fall, crouch, !blocked, player, player,
										   player ? 2 : 1, [ &draws ]( int count ) {
											   ++draws;
											   return count - 1;
										   } );
			const char *expected = ( blocked || crouch ) ? ( front ? "BOTH_GETUP_CROUCH_F1" : "BOTH_GETUP_CROUCH_B1" )
														 : ( front ? "BOTH_FORCE_GETUP_F2" : "BOTH_FORCE_GETUP_B6" );
			if ( strcmp( expected, clip ) || draws != int( !blocked && !crouch ) ) {
				return 49;
			}
		}
	}
	// The random range follows style and disarm outcome. A successful roll still requires an upper guard.
	const int				   bounds[ 2 ][ 3 ] = { { 7, 6, 4 }, { 4, 4, 2 } };
	const jkx::saberMoveName_t guards[]			= { jkx::LS_PARRY_UP, jkx::LS_PARRY_UL, jkx::LS_PARRY_UR,
													jkx::LS_H1_BR,	  jkx::LS_H1_B_,	jkx::LS_H1_BL };
	for ( jkx::saberMoveName_t guard : guards ) {
		if ( !jkx::ParryKnockdown( 3, true, false, guard,
								   []( int ) {
									   return 0;
								   } ) ||
			 jkx::ParryKnockdown( 3, true, false, guard, []( int ) {
				 return 1;
			 } ) ) {
			return 43;
		}
	}
	for ( int style = 3; style <= 4; ++style ) {
		for ( int outcome = 0; outcome < 3; ++outcome ) {
			int		  calls			= 0;
			const int expectedBound = bounds[ style - 3 ][ outcome ];
			if ( !jkx::ParryKnockdown( style, outcome != 0, outcome == 2, jkx::LS_PARRY_UR,
									   [ & ]( int bound ) {
										   ++calls;
										   return bound == expectedBound ? 0 : 1;
									   } ) ||
				 calls != 1 ) {
				return 41;
			}
		}
	}
	int knockdownDraws = 0;
	if ( jkx::ParryKnockdown( 5, true, false, jkx::LS_PARRY_UP,
							  [ & ]( int ) {
								  ++knockdownDraws;
								  return 0;
							  } ) ||
		 jkx::ParryKnockdown( 3, true, false, jkx::LS_PARRY_LL,
							  [ & ]( int ) {
								  ++knockdownDraws;
								  return 0;
							  } ) ||
		 knockdownDraws != 1 ) {
		return 42;
	}
	const jkx::saberMoveName_t expectedDeflections[][ 3 ] = { { jkx::LS_D1_BL, jkx::LS_D1__L, jkx::LS_D1_TL },
															  { jkx::LS_D1_B_, jkx::LS_D1_T_, jkx::LS_D1_T_ },
															  { jkx::LS_D1_BR, jkx::LS_D1__R, jkx::LS_D1_TR } };
	for ( int right = -1; right <= 1; ++right ) {
		for ( int up = -1; up <= 1; ++up ) {
			if ( jkx::DeflectionMove( right * 0.5f, up * 0.5f ) != expectedDeflections[ right + 1 ][ up + 1 ] ) {
				return 40;
			}
		}
	}
	if ( jkx::DeflectionMove( 0.25f, -0.25f ) != jkx::LS_D1_TR ||
		 jkx::DeflectionMove( -0.25f, 0.25f ) != jkx::LS_D1_TL ) {
		return 40;
	}
	bool follow = false;
	int	 calls	= 0;
	for ( int first = 0; first < 2; ++first ) {
		for ( int second = 0; second < 2; ++second ) {
			calls			  = 0;
			const bool broken = jkx::WeakGuardBreak( 0.249f, 2, 1, 3, follow, [ & ]( int bound ) {
				++calls;
				if ( bound != ( calls == 1 ? 2 : 3 ) ) {
					return 0;
				}
				return calls == 1 ? first : second;
			} );
			if ( broken != ( first != 0 ) || follow != ( first && second ) || calls != 1 + first ) {
				return 36;
			}
		}
	}
	calls					= 0;
	// irand advances at zero width; inverted widths can return a negative nonzero value.
	unsigned int seed = 0x89abcdefu;
	if ( jkx::GuardSkillDraw( RavenRandomInteger( seed, 32768 ), 0 ) != 0 || seed != 0x6fa3b0f6u ||
		 jkx::GuardSkillDraw( RavenRandomInteger( seed, 32768 ), -1 ) != -1 ||
		 jkx::GuardSkillDraw( RavenRandomInteger( seed, 32768 ), -2 ) != -1 || jkx::GuardSkillDraw( 0, -2 ) != 0 ||
		 jkx::GuardSkillDraw( 32767, -2 ) != -2 || jkx::GuardSkillDraw( 32767, 4 ) != 3 ) {
		return 52;
	}
	seed = 0u;
	if ( jkx::WeakGuardBreak( 0, 1, 3, 1, follow,
							  [ &seed ]( int bound ) {
								  return jkx::GuardSkillDraw( RavenRandomInteger( seed, 32768 ), bound );
							  } ) ||
		 follow || seed != 2531011u ) {
		return 53;
	}
	const float deflected[] = { -0.25f, 0.25f };
	for ( float angleDot : deflected ) {
		if ( jkx::WeakGuardBreak( angleDot, 2, 1, 3, follow,
								  [ & ]( int ) {
									  return ++calls;
								  } ) ||
			 calls != 0 ) {
			return 37;
		}
	}
	int		   rolls	  = 0;
	const int  results[]  = { 2, 1, 0 };
	const bool expected[] = { false, false, false, false, true };
	for ( int i = 0; i < 5; ++i ) {
		if ( jkx::BrokenGuardDisarm( jkx::LS_A_T2B, 3, false, jkx::LS_READY, i != 0, false, i == 1 ? 2 : 1,
									 [ & ]( int bound ) {
										 return bound == 3 && rolls < 3 ? results[ rolls++ ] : -1;
									 } ) != expected[ i ] ) {
			return 34;
		}
	}
	for ( int defense = 0; defense <= 3; ++defense ) {
		int		   draws = 0;
		const bool disarm =
			jkx::BrokenGuardDisarm( jkx::LS_A_T2B, 3, false, jkx::LS_READY, false, true, defense, [ & ]( int count ) {
				++draws;
				return count == 3 ? 0 : -1;
			} );
		if ( disarm != ( defense < 2 ) || draws != ( defense < 2 ? 1 : 0 ) ||
			 jkx::CanDisarmOnParry( false, false, defense ) ) {
			return 34;
		}
	}
	// PM_BrokenParryForParry uses the defender's existing pose. Only the top parry draws.
	const jkx::saberMoveName_t guardPoses[] = { jkx::LS_READY,	  jkx::LS_PARRY_UP, jkx::LS_PARRY_UP, jkx::LS_PARRY_UR,
												jkx::LS_PARRY_UL, jkx::LS_PARRY_LR, jkx::LS_PARRY_LL, jkx::LS_NONE };
	const jkx::saberMoveName_t broken[]		= { jkx::LS_H1_B_, jkx::LS_H1_T_, jkx::LS_H1_B_, jkx::LS_H1_TR,
												jkx::LS_H1_TL, jkx::LS_H1_BR, jkx::LS_H1_BL, jkx::LS_NONE };
	int						   parryDraws	= 0;
	for ( int i = 0; i < 8; ++i ) {
		if ( jkx::BrokenParryForParry( guardPoses[ i ], [ & ]( int count ) {
				 return count == 2 ? parryDraws++ : -1;
			 } ) != broken[ i ] ) {
			return 51;
		}
	}
	if ( parryDraws != 2 ) {
		return 51;
	}
	const vector_t forward	= { 1, 0 };
	const vector_t right	= { 0, 1 };
	const vector_t up		= { 0, 0 };
	const vector_t lateral	= jkx::CutDisarmVelocity( jkx::SABER_L, jkx::SABER_R, forward, right, up );
	const vector_t vertical = jkx::CutDisarmVelocity( jkx::SABER_T, jkx::SABER_B, forward, up, right );
	if ( rolls != 3 || lateral.x != 2 || lateral.y != 4 || vertical.x != 2 || vertical.y != -4 ) {
		return 35;
	}
	if ( !CheckGuardLock( ) || !CheckLockFinishers( ) || !CheckReleaseMoves( ) ) {
		return 33;
	}
	// ResolveGuardSP tests the original move and power before applying
	// the master defender adjustment to the response.
	if ( !jkx::AttackAgainstGuard( jkx::LS_A_T2B, 2, false, jkx::LS_READY ) ||
		 !jkx::AttackAgainstGuard( jkx::LS_A_LUNGE, 1, true, jkx::LS_PARRY_LL ) ||
		 !jkx::AttackAgainstGuard( jkx::LS_A_FLIP_SLASH, 3, true, jkx::LS_READY ) ||
		 jkx::AttackAgainstGuard( jkx::LS_S_TL2BR, 2, false, jkx::LS_READY ) ||
		 !jkx::AttackAgainstGuard( jkx::LS_S_TL2BR, 3, false, jkx::LS_READY ) ||
		 jkx::AttackAgainstGuard( jkx::LS_A_T2B, 2, false, jkx::LS_A_T2B ) ||
		 jkx::AttackAgainstGuard( jkx::LS_READY, 1, false, jkx::LS_PARRY_LL ) ) {
		return 31;
	}
	const int masterPower = jkx::ClashPower( 3, true, true );
	const int normalPower = jkx::ClashPower( 3, true, false );
	if ( !jkx::CanKnockAwaySP( false, 2, masterPower, 3, 1, 0 ) ||
		 jkx::CanKnockAwaySP( false, 2, normalPower, 3, 1, 0 ) || jkx::StrongGuardBreakSP( false, masterPower, 3 ) ||
		 !jkx::StrongGuardBreakSP( false, normalPower, 3 ) ) {
		return 31;
	}
	// Vary the supplied draw across the style-two range. Only a weak
	// guard with defense above two can change its answer with the roll.
	for ( int draw = 0; draw <= 2; ++draw ) {
		if ( jkx::CanKnockAwaySP( false, 5, 2, 3, 3, draw ) || !jkx::CanKnockAwaySP( true, 5, 2, 3, 3, draw ) ||
			 !jkx::CanKnockAwaySP( false, 2, 2, 3, 1, draw ) || jkx::CanKnockAwaySP( false, 2, 2, 1, 2, draw ) ||
			 jkx::CanKnockAwaySP( false, 2, 2, 1, 3, draw ) != ( draw != 0 ) ) {
			return 31;
		}
	}
	if ( !jkx::SaberInBrokenParry( jkx::LS_V1_BR ) || !jkx::SaberInBrokenParry( jkx::LS_H1_BL ) ||
		 jkx::SaberInBrokenParry( jkx::LS_K1_T_ ) ) {
		return 31;
	}

	int frame	  = 12;
	int peerFrame = 12;
	if ( jkx::AdvanceLockFrame( jkx::LOCK_CW, -1, 20, 22, frame, peerFrame ) || frame != 12 || peerFrame != 12 ||
		 jkx::AdvanceLockFrame( jkx::LOCK_CW, 0, 20, 22, frame, peerFrame ) || frame != 12 || peerFrame != 14 ||
		 jkx::AdvanceLockFrame( jkx::LOCK_CW, 3, 20, 22, frame, peerFrame ) || frame != 15 || peerFrame != 17 ||
		 jkx::AdvanceLockFrame( jkx::LOCK_CCW, 2, 22, 20, peerFrame, frame ) || frame != 15 || peerFrame != 15 ||
		 !jkx::AdvanceLockFrame( jkx::LOCK_CCW, 15, 22, 20, peerFrame, frame ) || peerFrame != 0 ||
		 !jkx::AdvanceLockFrame( jkx::LOCK_CW, 5, 20, 22, frame, peerFrame ) || frame != 20 ) {
		return 32;
	}
	static_assert( jkx::RestoreContestFrame( true, false ) );
	static_assert( !jkx::RestoreContestFrame( false, false ) );
	static_assert( !jkx::RestoreContestFrame( true, true ) );
	static_assert( jkx::CanPushOutOfLock( false, false, 3 ) );
	static_assert( !jkx::CanPushOutOfLock( false, true, 3 ) );
	static_assert( !jkx::CanPushOutOfLock( false, false, 2 ) );
	static_assert( !jkx::CanPushOutOfLock( true, false, 3 ) );
	static_assert( !jkx::SaberPoseBlockedJK3( false, true, true ) );
	static_assert( !jkx::SaberPoseBlockedJK3( true, false, false ) );
	static_assert( jkx::SaberPoseBlockedJK3( true, true, false ) );
	static_assert( jkx::SaberPoseBlockedJK3( true, false, true ) );
	for ( int pose = jkx::LOCK_BF2; pose <= jkx::LOCK_CCW; ++pose ) {
		const jkx::saberLockPose_t first = static_cast<jkx::saberLockPose_t>( pose );
		const jkx::saberLockPose_t other = jkx::LockPair( first );
		if ( jkx::LockPair( other ) != first || jkx::LockStep( first, 3 ) != -jkx::LockStep( other, 3 ) ) {
			return 13;
		}
		for ( int result = jkx::LOCK_VICTORY; result <= jkx::LOCK_STALEMATE; ++result ) {
			if ( !*jkx::LockRelease( first, static_cast<jkx::saberLockResult_t>( result ), true ).clip ||
				 !*jkx::LockRelease( other, static_cast<jkx::saberLockResult_t>( result ), false ).clip ) {
				return 14;
			}
		}
	}
	float fraction;
	if ( !jkx::AttackingAtClash( jkx::LS_S_T2B, 3, false ) || jkx::AttackingAtClash( jkx::LS_S_T2B, 2, false ) ||
		 !jkx::AttackingAtClash( jkx::LS_READY, 2, true ) || !jkx::AttackingAtClash( jkx::LS_A_LUNGE, 1, false ) ||
		 jkx::DefendingAtClash( jkx::LS_REFLECT_LL ) || jkx::DefendingAtClash( jkx::LS_H1_T_ ) ||
		 !jkx::DefendingAtClash( jkx::LS_PARRY_LL ) || !jkx::DefendingAtClash( jkx::LS_READY ) ) {
		return 1;
	}
	if ( jkx::LockForCut( jkx::LS_A_BR2TL, fraction ) != jkx::LOCK_CW || fraction != 0.85f ||
		 jkx::LockForCut( jkx::LS_A_T2B, fraction ) != jkx::LOCK_BF2 || fraction != 0.5f ||
		 jkx::LockForCut( jkx::LS_READY, fraction ) != jkx::LOCK_NONE ) {
		return 15;
	}
	if ( !CheckHitRegions( ) ) {
		return 150;
	}
	if ( !CheckBoundsDamage( ) || !CheckBodyIntervals( ) ) {
		return 11;
	}
	// Actors 0 and 2 both hit 1. Only 1 reciprocates, striking 0.
	for ( int reverse = 0; reverse < 2; ++reverse ) {
		const int guards[]	   = { 1, 0, 1 };
		int		  clashes[ 3 ] = { };
		for ( int k = 0; k < 3; ++k ) {
			const int attacker = reverse ? 2 - k : k;
			const int defender = guards[ attacker ];
			if ( jkx::SaberClashForSweep( attacker, defender, guards[ defender ], true ) ) {
				++clashes[ attacker ];
			}
		}
		if ( clashes[ 0 ] != 0 || clashes[ 1 ] != 1 || clashes[ 2 ] != 1 ||
			 !jkx::SaberClashForSweep( 0, 1, 0, false ) || jkx::SaberClashForSweep( 0, -1, -1, false ) ) {
			return 1;
		}
	}
	if ( jkx::SaberDamageBeforeGuard( 0.2f, 0.4f, true, false, true ) ||
		 jkx::SaberDamageBeforeGuard( 0.2f, 1.0f, false, true, true ) ||
		 jkx::SaberDamageBeforeGuard( 0.6f, 0.4f, true, false ) ||
		 jkx::SaberDamageBeforeGuard( 0.4f, 0.4f, true, false ) ||
		 !jkx::SaberDamageBeforeGuard( 0.2f, 0.4f, true, false ) ||
		 !jkx::SaberDamageBeforeGuard( 0.6f, 0.4f, true, true ) ||
		 !jkx::SaberDamageBeforeGuard( 0.6f, 0.4f, false, false ) ) {
		return 12;
	}
	using namespace jkx;
	vector_t	blade;
	vector_t	axis;
	const float impact =
		SaberClosestPoints( vector_t{ 0, 5 }, vector_t{ 20, 5 }, vector_t{ 16, 0 }, vector_t{ 16, 40 }, blade, axis );
	if ( impact != 0.8f || blade.x != 16.0f || axis.y != 5.0f ) {
		return 10;
	}
	if ( SaberStrikeDirection( 127, 127, SABER_R ) != SABER_TL ||
		 SaberStrikeDirection( 127, -127, SABER_R ) != SABER_TR ||
		 SaberStrikeDirection( -127, 127, SABER_R ) != SABER_BL ||
		 SaberStrikeDirection( -127, -127, SABER_R ) != SABER_BR ||
		 SaberStrikeDirection( 0, 127, SABER_R ) != SABER_L || SaberStrikeDirection( 0, -127, SABER_R ) != SABER_R ||
		 SaberStrikeDirection( -127, 0, SABER_R ) != SABER_T || SaberStrikeDirection( 0, 0, SABER_L ) != SABER_L ) {
		return 6;
	}
	const float partial = SaberBladeLengthAt( 0, true, 250, 1000 );
	if ( SaberBladeLengthAt( 0, true, 1000, 1000, 32 ) != 32 || SaberBladeLengthAt( 0, true, 500, 1000, 48 ) != 24 ||
		 partial != 10.0f || SaberBladeLengthAt( partial, false, 0, 300 ) != partial ||
		 SaberBladeLengthAt( partial, false, 75, 300 ) != 0 ||
		 SaberBladeLengthAt( partial, true, 2000, 1000 ) != SABER_BLADE_LENGTH ) {
		return 7;
	}
	if ( std::strcmp( jkx::SaberStyleDamageDef( 1 ), "damage_saber_1" ) != 0 ||
		 std::strcmp( jkx::SaberStyleDamageDef( 2 ), "damage_saber_2" ) != 0 ||
		 std::strcmp( jkx::SaberStyleDamageDef( 3 ), "damage_saber_3" ) != 0 ||
		 std::strcmp( jkx::SaberStyleDamageDef( 4 ), "damage_saber_1" ) != 0 ) {
		return 8;
	}
	static_assert( jkx::CycleSaberStyleJK2( 2, 0 ) == 1 );
	static_assert( jkx::CycleSaberStyleJK2( 1, 1 ) == 2 && jkx::CycleSaberStyleJK2( 2, 1 ) == 2 );
	static_assert( jkx::CycleSaberStyleJK2( 1, 2 ) == 2 && jkx::CycleSaberStyleJK2( 2, 2 ) == 1 );
	static_assert( jkx::CycleSaberStyleJK2( 2, 3 ) == 3 && jkx::CycleSaberStyleJK2( 3, 3 ) == 1 );
	static_assert( jkx::SaberOffenseSupported( 4, true ) && jkx::SaberOffenseSupported( 7, true ) &&
				   !jkx::SaberOffenseSupported( 8, true ) && !jkx::SaberOffenseSupported( 4, false ) );
	if ( jkx::SaberOffenseSupported( -1 ) || !jkx::SaberOffenseSupported( 0 ) || !jkx::SaberOffenseSupported( 1 ) ||
		 !jkx::SaberOffenseSupported( 2 ) || !jkx::SaberOffenseSupported( 3 ) || jkx::SaberOffenseSupported( 4 ) ) {
		return 1;
	}
	const vector_t oldBase = { 0.0f, 0.0f };
	if ( jkx::FlipDamageWindow( 1299, 1000, 2000 ) || !jkx::FlipDamageWindow( 1300, 1000, 2000 ) ||
		 !jkx::FlipDamageWindow( 1699, 1000, 2000 ) || jkx::FlipDamageWindow( 1700, 1000, 2000 ) ||
		 jkx::FlipDamageWindow( 1300, 1000, 1600 ) ) {
		return 10;
	}
	const vector_t base	   = { 12.0f, 0.0f };
	vector_t	   crossing;
	if ( !SaberIntercepts( oldBase, base, vector_t{ 6, -5 }, vector_t{ 6, 5 }, 1, &crossing ) || crossing.x != 6.0f ||
		 crossing.y != 0.0f || SaberIntercepts( oldBase, base, vector_t{ 14, -5 }, vector_t{ 14, 5 }, 1 ) ||
		 !SaberIntercepts( oldBase, base, vector_t{ 18, 1 }, vector_t{ 9, 1 }, 1 ) ||
		 SaberIntercepts( oldBase, base, vector_t{ 9, 2 }, vector_t{ 18, 2 }, 1 ) ||
		 SaberIntercepts( oldBase, base, oldBase, oldBase, 10 ) ) {
		return 9;
	}
	// A discontinuity at the hilt drops history. Tip motion alone never does.
	if ( !HeldSweepContinuous( 10, 11, 0, base, oldBase ) ||
		 !HeldSweepContinuous( 10, 11, 0, vector_t{ 64, 0 }, oldBase ) ||
		 HeldSweepContinuous( 10, 11, 0, vector_t{ 64, 1 }, oldBase ) ) {
		return 2;
	}
	if ( HeldSweepContinuous( 9, 11, 0, base, oldBase ) || HeldSweepContinuous( 10, 11, -1, base, oldBase ) ) {
		return 3;
	}
	// A right-angle turn advances through .33, .66, .99 and the clamped endpoint.
	const float step = SaberArcIncrement( true, 0.0f );
	if ( step != 0.33f || SaberArcIncrement( false, 0.0f ) != 1.0f || SaberArcIncrement( true, -0.67f ) != 1.0f ||
		 SaberArcIncrement( true, 0.67f ) != 1.0f || SaberArcIncrement( true, -0.5f ) != 0.33f / 1.5f ||
		 SaberArcIncrement( true, 0.5f ) != 0.66f ) {
		return 4;
	}
	if ( SaberArcFinished( false, 1.0f, step * 3 ) || !SaberArcFinished( false, 1.0f, 1.0f ) ||
		 !SaberArcFinished( true, 1.0f, step ) || !SaberArcFinished( false, 0.5f, step * 2 ) ) {
		return 5;
	}
	return 0;
}

#include "CampaignDropTest.inl"
#include "WorldTargetTest.inl"
#include "UsableTest.inl"
#include "CampaignTriggerTest.inl"
#include "UseResponseTest.inl"
