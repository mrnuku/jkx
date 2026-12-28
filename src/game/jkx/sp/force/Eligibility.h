// Copyright (C) 2026 JKX
#pragma once

#include "Lifecycle.h"
#include "../ItemFeedback.h"
#include "../../weapon/SaberForce.h"
#include "../../gamesys/ForceBindings.h"
#include "../script/ScriptAnimation.h"
#include "../../jk3sp/force/SaberPose.h"
#include "../../jk3/weapon/SaberEquipment.h"

namespace jkx {

enum class forceActionSP_t {
	Heal,
	Push,
	Pull,
	MindTrick,
	Grip,
	Lightning,
	Drain,
	Speed,
	Rage,
	Throw,
	Protect,
	Absorb,
	Sight,
	Count
};

// Rosh_TwinNearBy checks the first Kothos twin, trying the second only
// when the first is absent or dead. A blocked sight line is final.
inline bool RoshTwinNearBy( idActor &actor ) {
	const char		 *group	  = actor.spawnArgs.GetString( "encounter" );
	const char *const types[] = { "dkothos", "vkothos" };
	for ( const char *type : types ) {
		for ( idEntity *other = gameLocal.spawnedEntities.Next( ); other; other = other->spawnNode.Next( ) ) {
			if ( other == &actor || !other->IsType( idActor::Type ) ||
				 other->GetGameTitle( ) != actor.GetGameTitle( ) ||
				 idStr::Icmp( group, other->spawnArgs.GetString( "encounter" ) ) ||
				 idStr::Icmp( type, other->spawnArgs.GetString( "npc_type" ) ) ) {
				continue;
			}
			if ( other->health < 0 ) {
				break;
			}
			if ( !RoshTwinInRangeJK3(
					 ( actor.GetPhysics( )->GetOrigin( ) - other->GetPhysics( )->GetOrigin( ) ).LengthSqr( ) ) ) {
				return false;
			}
			trace_t trace;
			gameLocal.TracePoint( &actor, trace, actor.GetEyePosition( ),
								  static_cast<idActor *>( other )->GetEyePosition( ), MASK_OPAQUE, other );
			if ( trace.fraction < 1.0f ) {
				return false;
			}
			actor.spawnArgs.SetInt( "chargeMeUp", gameLocal.time + 2000 + gameLocal.random.RandomInt( 2001 ) );
			return true;
		}
	}
	return false;
}

// WP_ForcePowerUsable gates fresh requests. A lock imposed during a cast
// does not prevent the existing power from finishing or being switched off.
inline bool ForceStartBlockedSP( idActor &actor, forceActionSP_t action = forceActionSP_t::Heal ) {
	const idDict &args = actor.spawnArgs;
	if ( args.GetBool( "lock_player_weapons" ) ) {
		// WP_ForcePowerUsable checks the learned level before speaking. Some
		// native callers test it later, so don't speak for an unknown power.
		static const char *const ranks[] = { "force_heal_level",	  "force_push_level",	 "force_pull_level",
											 "force_mindtrick_level", "force_grip_level",	 "force_lightning_level",
											 "force_drain_level",	  "force_speed_level",	 "force_rage_level",
											 "saber_throw",			  "force_protect_level", "force_absorb_level",
											 "force_sight_level" };
		static_assert( sizeof( ranks ) / sizeof( ranks[ 0 ] ) == static_cast<int>( forceActionSP_t::Count ) );
		if ( actor.IsType( idPlayer::Type ) && args.GetInt( ranks[ static_cast<int>( action ) ] ) > 0 ) {
			LockedWeaponSpeechSP( static_cast<idPlayer &>( actor ), false );
		}
		return true;
	}
	if ( args.GetBool( "emplaced" ) || !idStr::Icmp( args.GetString( "npc_class" ), "atst" ) ) {
		return true;
	}
	if ( !AcademyForce( actor ) ) {
		return false;
	}
	if ( args.GetInt( "twinWeaponLockUntil" ) > gameLocal.time ) {
		return true;
	}
	if ( TimedLockedChannelJK3( actor, ANIMCHANNEL_TORSO ) ||
		 ForceSuperBreakJK3( actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) ) ) {
		return true;
	}
	if ( args.GetBool( "darkRosh" ) &&
		 ( action == forceActionSP_t::Speed || action == forceActionSP_t::Grip || action == forceActionSP_t::Rage ||
		   action == forceActionSP_t::Throw ) &&
		 !RoshTwinNearBy( actor ) ) {
		return true;
	}
	if ( !args.GetBool( "saber_active" ) ) {
		return false;
	}
	const bool	  player	= actor.IsType( idPlayer::Type );
	const idDict *primary	= SaberDefinition( args.GetString( player ? "sab_primary" : "saber" ) );
	const bool	  secondary = player ? args.GetInt( "sab_mask2" ) != 0 : *args.GetString( "saber2" ) != '\0';
	const int	  mask		= args.GetInt( "sab_mask1", primary && primary->GetInt( "numBlades" ) > 1 ? "3" : "1" );
	if ( !RestrictForceHandsJK3( primary && primary->GetBool( "twoHanded" ), secondary,
								 primary && primary->GetBool( "singleBladeThrowable" ), mask ) ) {
		return false;
	}
	// WP_ForcePowerUsable checks the active hilts independently. The
	// server switch adds the hand gestures to the authored exclusions.
	static const char *const names[] = { "FP_HEAL",		 "FP_PUSH",	  "FP_PULL",  "FP_TELEPATHY", "FP_GRIP",
										 "FP_LIGHTNING", "FP_DRAIN",  "FP_SPEED", "FP_RAGE",	  "FP_SABERTHROW",
										 "FP_PROTECT",	 "FP_ABSORB", "FP_SEE" };
	static_assert( sizeof( names ) / sizeof( names[ 0 ] ) == static_cast<int>( forceActionSP_t::Count ) );
	const char *name = names[ static_cast<int>( action ) ];
	if ( ( mask && SaberRestrictsPower( primary, name ) ) ||
		 ( secondary &&
		   SaberRestrictsPower( SaberDefinition( args.GetString( player ? "sab_secondary" : "saber2" ) ), name ) ) ) {
		return true;
	}
	return g_saberRestrictForce.GetBool( ) &&
		   ( action == forceActionSP_t::Push || action == forceActionSP_t::Pull ||
			 action == forceActionSP_t::MindTrick || action == forceActionSP_t::Grip ||
			 action == forceActionSP_t::Lightning || action == forceActionSP_t::Drain );
}

} // namespace jkx
