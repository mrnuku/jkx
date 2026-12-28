// Copyright (C) 2026 JKX
#include "Corpse.h"
#include "Capture.h"
#include "../entity/ItemMotion.h"
#include "../weapon/SaberBlade.h"

namespace jkx {

static idCVar g_corpseRemovalTime( "g_corpseRemovalTime", "10", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
								   "Minimum Academy campaign corpse lifetime in seconds. Zero keeps bodies." );

static corpseKind_t CorpseKind( const idDict &args ) {
	const char *kind = args.GetString( "npc_class", args.GetString( "npc_type" ) );
	if ( !idStr::Icmp( kind, "remote" ) || !idStr::Icmp( kind, "sentry" ) || !idStr::Icmp( kind, "probe" ) ||
		 !idStr::Icmp( kind, "mark2" ) ) {
		return corpseKind_t::EXPLODES;
	}
	if ( !idStr::Icmp( kind, "r5d2" ) || !idStr::Icmp( kind, "r2d2" ) || !idStr::Icmp( kind, "gonk" ) ||
		 !idStr::Icmp( kind, "mouse" ) || !idStr::Icmp( kind, "seeker" ) ) {
		return corpseKind_t::DROID;
	}
	if ( !idStr::Icmp( kind, "interrogator" ) ) {
		return corpseKind_t::INTERROGATOR;
	}
	if ( !idStr::Icmp( kind, "mark1" ) ) {
		return corpseKind_t::MARK1;
	}
	if ( !idStr::Icmp( kind, "galakmech" ) || !idStr::Icmp( kind, "galak_mech" ) ) {
		return corpseKind_t::GALAK;
	}
	return !idStr::Icmp( kind, "protocol" ) ? corpseKind_t::PROTOCOL : corpseKind_t::ORDINARY;
}

static void CorpsePhysics( idAI &actor, idPhysics &body ) {
	idDict &args = actor.spawnArgs;
	if ( actor.IsHidden( ) ) {
		return;
	}
	if ( !args.FindKey( "corpseGroundChecked" ) && actor.GetPhysics( )->HasGroundContacts( ) ) {
		args.SetBool( "corpseGroundChecked", true );
		if ( NoDrop( actor, OutcastActorOrigin( actor ) ) ) {
			args.SetBool( "corpseNoDrop", true );
			actor.Hide( );
			return;
		}
	}
	if ( actor.GetPhysics( ) == &body && ( body.GetContents( ) & ( CONTENTS_BODY | CONTENTS_SOLID ) ) &&
		 !KeepSolidCorpse( CorpseKind( args ), gameLocal.time - args.GetInt( "deathTime" ) ) ) {
		body.SetContents( CONTENTS_CORPSE );
	}
}

static bool LookingAtCorpse( idAI &actor ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player ) {
		return false;
	}
	const idVec3 origin = OutcastActorOrigin( actor );
	if ( ( OutcastActorOrigin( *player ) - origin ).LengthSqr( ) <= Square( 128.0f ) ) {
		return true;
	}
	// InFOVFromPlayerView uses the camera, including third person.
	// NPC_ClearLOS still tests the player's own sight line to the body.
	const renderView_t *view	= player->GetRenderView( );
	const idVec3		eyes	= view ? view->vieworg : player->GetEyePosition( );
	const idAngles		angles	= view ? view->viewaxis.ToAngles( ) : player->viewAngles;
	const idVec3		spots[] = { origin, actor.GetEyePosition( ), actor.GetPhysics( )->GetOrigin( ) };
	for ( const idVec3 &spot : spots ) {
		const idAngles delta = ( spot - eyes ).ToAngles( ) - angles;
		if ( CorpseInView( idMath::AngleNormalize180( delta.pitch ), idMath::AngleNormalize180( delta.yaw ) ) ) {
			trace_t trace;
			gameLocal.TracePoint( player, trace, player->GetEyePosition( ), origin, MASK_OPAQUE, player );
			return trace.fraction == 1.0f || gameLocal.GetTraceEntity( trace ) == &actor;
		}
	}
	return false;
}

static bool CorpseInUse( idAI &actor, gameVariant_t variant ) {
	const int id = gameLocal.GetSpawnId( &actor );
	if ( variant == gameVariant_t::JK3MP && CapturedJK3( actor ) ) {
		// Defer retirement until the monster relinquishes this specific victim.
		return true;
	}
	if ( idThread::ActorRunning( id ) ) {
		return true;
	}
	idEntityPtr<idEntity> key;
	if ( key.SetSpawnId( actor.spawnArgs.GetInt( "corpseKeyItem" ) ) && key.GetEntity( ) &&
		 key->spawnArgs.GetInt( "corpse_key" ) == id && !key->IsHidden( ) ) {
		return true;
	}
	if ( variant == gameVariant_t::JK3SP ) {
		idEntityPtr<idEntity> holder;
		if ( holder.SetSpawnId( actor.spawnArgs.GetInt( "heldByClient" ) ) && holder.GetEntity( ) &&
			 holder->spawnArgs.GetInt( "heldClient" ) == id ) {
			return true;
		}
		// Killed requests ejection. Keep the rider if it did not succeed.
		return actor.IsInVehicle( );
	}
	return false;
}

static stateResult_t RemoveBody( idAI &actor, gameVariant_t variant ) {
	idDict			  &args = actor.spawnArgs;
	const int		   now	= gameLocal.time;
	const corpseKind_t kind = CorpseKind( args );
	int				   check;
	if ( !args.GetInt( "corpseCheckTime", "0", check ) ) {
		const int pad = BodyRemovalPadTime( variant, kind, g_corpseRemovalTime.GetInteger( ) );
		if ( pad < 0 || now - args.GetInt( "deathTime" ) < pad ) {
			return SRESULT_DELAY( 100 );
		}
		// The shipped NPC_RemoveBodyEffect switch emits no effect.
		// Only the selected droids disappear before the removal pass.
		if ( HideDeadDroid( kind ) ) {
			actor.Hide( );
		}
		// EF_NODRAW skips the second retirement pass and schedules G_FreeEntity next frame.
		check = now + ( variant == gameVariant_t::JK3MP && args.GetBool( "corpseNoDrop" )
							? 100
							: CorpseRetireDelay( variant, kind ) );
		args.SetInt( "corpseCheckTime", check );
	}
	if ( check > now ) {
		return SRESULT_DELAY( check - now );
	}
	if ( CorpseInUse( actor, variant ) ) {
		return SRESULT_DELAY( 100 );
	}
	if ( !args.GetBool( "corpseNoDrop" ) ) {
		if ( KeepCorpse( variant, kind, args.GetInt( "corpseAlertEnemy" ) != 0, args.GetBool( "heal_rosh" ) ) ) {
			return SRESULT_DONE;
		}
		// NPC_RemoveBody frees exploding droids before applying the ordinary enemy visibility test.
		if ( kind != corpseKind_t::INTERROGATOR && kind != corpseKind_t::EXPLODES &&
			 CheckCorpseView( variant, kind, actor.team == AITEAM_STROGG ) && LookingAtCorpse( actor ) ) {
			return SRESULT_DELAY( 1000 );
		}
	}
	actor.PostEventMS( &EV_Remove, 0 );
	return SRESULT_DONE;
}

} // namespace jkx
