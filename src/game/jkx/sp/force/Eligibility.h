#pragma once

#include "Lifecycle.h"
#include "../../gamesys/ForceBindings.h"
#include "../script/ScriptAnimation.h"
#include "../../jk3sp/force/SaberPose.h"
#include "../../weapon/SaberEquipment.h"

namespace jkx {

enum class forceActionSP_t {
	Other,
	PushPull,
	MindTrick,
	Grip,
	Lightning,
	Drain,
	Speed,
	Rage,
	Throw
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
inline bool ForceStartBlockedSP( idActor &actor, forceActionSP_t action = forceActionSP_t::Other ) {
	const idDict &args = actor.spawnArgs;
	if ( args.GetBool( "lock_player_weapons" ) || args.GetBool( "emplaced" ) ||
		 !idStr::Icmp( args.GetString( "npc_class" ), "atst" ) ) {
		return true;
	}
	if ( !AcademyForce( actor ) ) {
		return false;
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
	if ( !g_saberRestrictForce.GetBool( ) || !args.GetBool( "saber_active" ) ||
		 ( action != forceActionSP_t::PushPull && action != forceActionSP_t::MindTrick &&
		   action != forceActionSP_t::Grip && action != forceActionSP_t::Lightning &&
		   action != forceActionSP_t::Drain ) ) {
		return false;
	}
	const bool	  player	= actor.IsType( idPlayer::Type );
	const idDict *primary	= SaberDefinition( args.GetString( player ? "sab_primary" : "saber" ) );
	const bool	  secondary = player ? args.GetInt( "sab_mask2" ) != 0 : *args.GetString( "saber2" ) != '\0';
	const int	  mask		= args.GetInt( "sab_mask1", primary && primary->GetInt( "numBlades" ) > 1 ? "3" : "1" );
	return RestrictForceHandsJK3( primary && primary->GetBool( "twoHanded" ), secondary,
								  primary && primary->GetBool( "singleBladeThrowable" ), mask );
}

} // namespace jkx
