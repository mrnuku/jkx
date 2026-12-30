
#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"
#include "ai/AI_Manager.h"
#include "script/Script_Thread.h"
#include "mp/match/MatchDeadline.h"
#include "jkx/mp/Player.h"
#include "jkx/entity/TriggerPolicy.h"
#include "jkx/script/Association.h"
#include "jkx/weapon/WeaponFire.h"
#include "jkx/entity/TargetActions.h"
#include "jkx/entity/Hazard.h"
#include "jkx/vehicle/Mount.h"
#include "jkx/ai/Stormtrooper.h"
#include "jkx/jk3mp/Siege.h"
#include "jkx/jk3mp/SiegeItem.h"

/*
===============================================================================

  idTrigger
	
===============================================================================
*/

const idEventDef EV_Enable( "enable", NULL );
const idEventDef EV_Disable( "disable", NULL );

CLASS_DECLARATION( idEntity, idTrigger )
	EVENT( EV_Enable,	idTrigger::Event_Enable )
	EVENT( EV_Disable,	idTrigger::Event_Disable )
END_CLASS

/*
================
idTrigger::DrawDebugInfo
================
*/
void idTrigger::DrawDebugInfo( void ) {
	idMat3		axis = gameLocal.GetLocalPlayer()->viewAngles.ToMat3();
	idVec3		up = axis[ 2 ] * 5.0f;
	idBounds	viewTextBounds( gameLocal.GetLocalPlayer()->GetPhysics()->GetOrigin() );
	idBounds	viewBounds( gameLocal.GetLocalPlayer()->GetPhysics()->GetOrigin() );
	idBounds	box( idVec3( -4.0f, -4.0f, -4.0f ), idVec3( 4.0f, 4.0f, 4.0f ) );
	idEntity	*ent;
	idEntity	*target;
	int			i;
	bool		show;
	const function_t *func;

	viewTextBounds.ExpandSelf( 128.0f );
	viewBounds.ExpandSelf( 512.0f );
	for( ent = gameLocal.spawnedEntities.Next(); ent != NULL; ent = ent->spawnNode.Next() ) {
		if ( ent->GetPhysics()->GetContents() & ( CONTENTS_TRIGGER | CONTENTS_FLASHLIGHT_TRIGGER ) ) {
			show = viewBounds.IntersectsBounds( ent->GetPhysics()->GetAbsBounds() );
			if ( !show ) {
				for( i = 0; i < ent->targets.Num(); i++ ) {
					target = ent->targets[ i ].GetEntity();
					if ( target && viewBounds.IntersectsBounds( target->GetPhysics()->GetAbsBounds() ) ) {
						show = true;
						break;
					}
				}
			}

			if ( !show ) {
				continue;
			}

			gameRenderWorld->DebugBounds( colorOrange, ent->GetPhysics()->GetAbsBounds() );
			if ( viewTextBounds.IntersectsBounds( ent->GetPhysics()->GetAbsBounds() ) ) {
				gameRenderWorld->DrawText( ent->name.c_str(), ent->GetPhysics()->GetAbsBounds().GetCenter(), 0.1f, colorWhite, axis, 1 );
				gameRenderWorld->DrawText( ent->GetEntityDefName(), ent->GetPhysics()->GetAbsBounds().GetCenter() + up, 0.1f, colorWhite, axis, 1 );
				if ( ent->IsType( idTrigger::Type ) ) {
					func = static_cast<idTrigger *>( ent )->GetScriptFunction();
				} else {
					func = NULL;
				}

				if ( func ) {
					gameRenderWorld->DrawText( va( "call script '%s'", func->Name() ), ent->GetPhysics()->GetAbsBounds().GetCenter() - up, 0.1f, colorWhite, axis, 1 );
				}
			}

			for( i = 0; i < ent->targets.Num(); i++ ) {
				target = ent->targets[ i ].GetEntity();
				if ( target ) {
					gameRenderWorld->DebugArrow( colorYellow, ent->GetPhysics()->GetAbsBounds().GetCenter(), target->GetPhysics()->GetOrigin(), 10, 0 );
					gameRenderWorld->DebugBounds( colorGreen, box, target->GetPhysics()->GetOrigin() );
					if ( viewTextBounds.IntersectsBounds( target->GetPhysics()->GetAbsBounds() ) ) {
						gameRenderWorld->DrawText( target->name.c_str(), target->GetPhysics()->GetAbsBounds().GetCenter(), 0.1f, colorWhite, axis, 1 );
					}
				}
			}
		}
	}
}

/*
================
idTrigger::Enable
================
*/
void idTrigger::Enable( void ) {
	GetPhysics()->SetContents( CONTENTS_TRIGGER );
	GetPhysics()->EnableClip();
}

/*
================
idTrigger::Disable
================
*/
void idTrigger::Disable( void ) {
	// we may be relinked if we're bound to another object, so clear the contents as well
	GetPhysics()->SetContents( 0 );
	GetPhysics()->DisableClip();
}

/*
================
idTrigger::CallScript
================
*/
void idTrigger::CallScript( idEntity* scriptEntity ) {
// RAVEN BEGIN
// abahr
	for( int ix = scriptFunctions.Num() - 1; ix >= 0; --ix ) {
		scriptFunctions[ix].InsertEntity( scriptEntity, 0 );//We could pass both the activator and self if wanted
		scriptFunctions[ix].CallFunc( &spawnArgs );
		scriptFunctions[ix].RemoveIndex( 0 );
	}
// RAVEN END

}

/*
================
idTrigger::GetScriptFunction
================
*/
const function_t *idTrigger::GetScriptFunction( void ) const {
// RAVEN BEGIN
// abahr: 
	return (scriptFunctions.Num()) ? scriptFunctions[0].GetFunc() : NULL;
// RAVEN END
}

/*
================
idTrigger::Save
================
*/
void idTrigger::Save( idSaveGame *savefile ) const {
// RAVEN BEGIN
// abahr
	savefile->WriteInt( scriptFunctions.Num() );
	for( int ix = scriptFunctions.Num() - 1; ix >= 0; --ix ) {
		scriptFunctions[ix].Save( savefile );
	}
// RAVEN END
}

/*
================
idTrigger::Restore
================
*/
void idTrigger::Restore( idRestoreGame *savefile ) {
// RAVEN BEGIN
// abahr
	int numScripts = 0;
	savefile->ReadInt( numScripts );
	if ( numScripts < 0 || numScripts > MAX_SAVEGAME_TRIGGER_FUNCTIONS ) {
		savefile->Error( "idTrigger::Restore: invalid script function count %d", numScripts );
	}
	scriptFunctions.SetNum( numScripts );
	for( int ix = scriptFunctions.Num() - 1; ix >= 0; --ix ) {
		scriptFunctions[ix].Restore( savefile );
	}
// RAVEN END
}

/*
================
idTrigger::Event_Enable
================
*/
void idTrigger::Event_Enable( void ) {
	Enable();
}

/*
================
idTrigger::Event_Disable
================
*/
void idTrigger::Event_Disable( void ) {
	Disable();
}

/*
================
idTrigger::idTrigger
================
*/
idTrigger::idTrigger() {
// RAVEN BEGIN
// abahr: scriptFunction init's itself
	//scriptFunction = NULL;
// RAVEN END
}

/*
================
idTrigger::Spawn
================
*/
void idTrigger::Spawn( void ) {
	GetPhysics()->SetContents( CONTENTS_TRIGGER );

// RAVEN BEGIN
// abahr:
	scriptFunctions.SetGranularity( 1 );
	for( const idKeyValue* kv = spawnArgs.MatchPrefix("call"); kv; kv = spawnArgs.MatchPrefix("call", kv) ) {
		if( !kv->GetValue() ) {
			continue;
		}

		rvScriptFuncUtility& utility = scriptFunctions.Alloc();
		if( !utility.Init(kv->GetValue()) ) {
			gameLocal.Warning( "Trigger '%s' at (%s) trying to call an unknown function.", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
		}
	}
// RAVEN END
}


/*
===============================================================================

  idTrigger_Multi
	
===============================================================================
*/

// RAVEN BEGIN
// abahr: changed to 'E' to allow NULL entities
static const idEventDef EV_TriggerExit( "<jkxTriggerExit>", "E" );
const idEventDef EV_TriggerAction( "<triggerAction>", "E" );
// RAVEN END

CLASS_DECLARATION( idTrigger, idTrigger_Multi )
	EVENT( EV_FindTargets,		idTrigger_Multi::Event_FindTargets )

	EVENT( EV_Touch,			idTrigger_Multi::Event_Touch )
	EVENT( EV_SpectatorTouch,	idTrigger_Multi::Event_SpectatorTouch )
	EVENT( EV_Activate,			idTrigger_Multi::Event_Trigger )
	EVENT( EV_TriggerAction,	idTrigger_Multi::Event_TriggerAction )
EVENT( EV_TriggerExit, idTrigger_Multi::Event_Exit )

// RAVEN BEGIN
// kfuller: respond to earthquakes
	EVENT( EV_Earthquake,		idTrigger_Multi::Event_EarthQuake )
// RAVEN END
END_CLASS


/*
================
idTrigger_Multi::idTrigger_Multi
================
*/
idTrigger_Multi::idTrigger_Multi( void ) {
	wait = 0.0f;
	random = 0.0f;
	delay = 0.0f;
	random_delay = 0.0f;
	nextTriggerTime = 0;
	removeItem = 0;
	touchClient = false;
	touchOther = false;
	touchVehicle = false;
	touchSpec = false;
	triggerFirst = false;
	triggerWithSelf = false;
	buyZoneTrigger = 0;
	controlZoneTrigger = 0;
	prevZoneController = TEAM_NONE;
}

/*
================
idTrigger_Multi::Save
================
*/
void idTrigger_Multi::Save( idSaveGame *savefile ) const {
	savefile->WriteFloat( wait );
	savefile->WriteFloat( random );
	savefile->WriteFloat( delay );
	savefile->WriteFloat( random_delay );
	savefile->WriteInt( nextTriggerTime );
	savefile->WriteString( requirement );
	savefile->WriteInt( removeItem );
	savefile->WriteBool( touchClient );
	savefile->WriteBool( touchOther );
	savefile->WriteBool( touchVehicle );
	savefile->WriteBool( triggerFirst );
	savefile->WriteBool( triggerWithSelf );
}

/*
================
idTrigger_Multi::Restore
================
*/
void idTrigger_Multi::Restore( idRestoreGame *savefile ) {
	savefile->ReadFloat( wait );
	savefile->ReadFloat( random );
	savefile->ReadFloat( delay );
	savefile->ReadFloat( random_delay );
	savefile->ReadInt( nextTriggerTime );
	savefile->ReadString( requirement );
	savefile->ReadInt( removeItem );
	savefile->ReadBool( touchClient );
	savefile->ReadBool( touchOther );
	savefile->ReadBool( touchVehicle );
	savefile->ReadBool( triggerFirst );
	savefile->ReadBool( triggerWithSelf );
}

/*
================
idTrigger_Multi::IsTeleporter

Returns true if there is a single target, which is a teleporter
================
*/
bool idTrigger_Multi::IsTeleporter( void ) const {
	if ( targets.Num() != 1 ) {
		return false;
	}

	idEntity *target = targets[ 0 ].GetEntity();
	return ( target != NULL ) && target->IsType( idPlayerStart::GetClassType() );
}

/*
================
idTrigger_Multi::Spawn

"wait" : Seconds between triggerings, 0.5 default, -1 = one time only.
"call" : Script function to call when triggered
"random"	wait variance, default is 0
Variable sized repeatable trigger.  Must be targeted at one or more entities.
so, the basic time between firing is a random time between
(wait - random) and (wait + random)
================
*/
void idTrigger_Multi::Spawn( void ) {
	if ( !gameLocal.isMultiplayer && BrushTrigger( ) ) {
		// InitTrigger consumes the inactive bit once. A later target_activate
		// must be able to enable the brush without rewriting spawnflags.
		const int flags = spawnArgs.GetInt( "source_spawnflags" );
		if ( flags & 128 ) {
			SetInactive( true );
		}
		if ( flags & 2 ) {
			spawnArgs.SetBool( "facing", true );
		}
		if ( flags & 4 ) {
			spawnArgs.SetBool( "require_use", true );
		}
		const char *type = spawnArgs.GetString( "source_classname" );
		if ( !idStr::Icmp( type, "trigger_once" ) ) {
			spawnArgs.SetInt( "wait", -1 );
		} else if ( !idStr::Icmp( type, "trigger_multiple" ) && !spawnArgs.FindKey( "wait" ) ) {
			spawnArgs.SetInt( "wait", 0 );
		}
	}
	if ( BrushTrigger( ) && gameLocal.CampaignTitle( ) == jkx::GAME_JK3 &&
		 ( spawnArgs.GetInt( "source_spawnflags" ) & 32 ) && gameLocal.world ) {
		gameLocal.world->spawnArgs.SetInt( "activePilotCount", 0 );
	}
	spawnArgs.GetFloat( "wait", "0.5", wait );
	spawnArgs.GetFloat( "random", "0", random );
	spawnArgs.GetFloat( "delay", "0", delay );
	spawnArgs.GetFloat( "random_delay", "0", random_delay );

	if ( BrushTrigger( ) && wait > 0 && random >= wait ) {
		// Raven subtracts the 100 ms FRAMETIME constant from the authored seconds.
		random = wait - 100;
		gameLocal.Warning( "trigger_multiple '%s' has random >= wait", GetName( ) );
	} else if ( !BrushTrigger( ) && random && ( random >= wait ) && ( wait >= 0 ) ) {
		random = wait - 1;
		gameLocal.Warning( "idTrigger_Multi '%s' at (%s) has random >= wait", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	if ( random_delay && ( random_delay >= delay ) && ( delay >= 0 ) ) {
		random_delay = delay - 1;
		gameLocal.Warning( "idTrigger_Multi '%s' at (%s) has random_delay >= delay", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	spawnArgs.GetString( "requires", "", requirement );
	spawnArgs.GetInt( "removeItem", "0", removeItem );
	spawnArgs.GetBool( "triggerFirst", "0", triggerFirst );
	spawnArgs.GetBool( "triggerWithSelf", "0", triggerWithSelf );
	spawnArgs.GetInt( "buyZone", "0", buyZoneTrigger);
	spawnArgs.GetInt( "controlZone", "0", controlZoneTrigger);

	if ( buyZoneTrigger == -1 )
		gameLocal.Warning( "trigger_buyzone '%s' at (%s) has no buyZone key set!", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );

	if ( controlZoneTrigger == -1 )
		gameLocal.Warning( "trigger_controlzone '%s' at (%s) has no controlZone key set!", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );


	if ( spawnArgs.GetBool( "onlyVehicle" ) ) {
		touchVehicle = true;
	} else if ( spawnArgs.GetBool( "anyTouch" ) ) {
		touchClient = true;
		touchOther = true;
	} else if ( spawnArgs.GetBool( "noTouch" ) ) {
		touchClient = false;
		touchOther = false;
	} else if ( spawnArgs.GetBool( "noClient" ) ) {
		touchClient = false;
		touchOther = true;
	} else {
		touchClient = true;
		touchOther = false;
	}

	// Raven's default accepts any client, while Q4 defaults to players.
	// TriggerActorSP applies the campaign restrictions at contact time.
	if ( !gameLocal.isMultiplayer && BrushTrigger( ) && !touchVehicle && !spawnArgs.GetBool( "noTouch" ) ) {
		const char *type = spawnArgs.GetString( "source_classname" );
		if ( !idStr::Icmp( type, "trigger_multiple" ) || !idStr::Icmp( type, "trigger_once" ) ) {
			touchOther = true;
		}
	}

	nextTriggerTime = 0;

	if ( spawnArgs.GetBool( "flashlight_trigger" ) ) {
		GetPhysics()->SetContents( CONTENTS_FLASHLIGHT_TRIGGER );
	} else if ( spawnArgs.GetBool( "projectile_trigger" ) ) {
		GetPhysics()->SetContents( CONTENTS_TRIGGER | CONTENTS_PROJECTILE );
	} else {
		GetPhysics()->SetContents( CONTENTS_TRIGGER );
	}

	if ( controlZoneTrigger > 0 ) {
		BecomeActive( TH_THINK );
	}
}

/*
================
idTrigger_Multi::FindTargets
================
*/
void idTrigger_Multi::Event_FindTargets( void ) {
	FindTargets();
	touchSpec = !spawnArgs.GetBool( "noSpec", IsTeleporter() ? "0" : "1" );
}

/*
================
idTrigger_Multi::CheckFacing
================
*/
static idVec3 TriggerDirectionSP( const idVec3 &angles ) {
	// InitTrigger leaves movedir zero when the source has no angles.
	if ( angles == vec3_origin ) {
		return vec3_origin;
	}
	if ( angles.x == 0 && angles.z == 0 && ( angles.y == -1 || angles.y == -2 ) ) {
		return idVec3( 0, 0, angles.y == -1 ? 1 : -1 );
	}
	return idAngles( angles.x, angles.y, angles.z ).ToForward( );
}

bool jkx::TriggerFacingSP( const idEntity &trigger, const idEntity &other ) {
	const idDict &args = trigger.spawnArgs;
	idVec3		  angles;
	if ( !args.GetVector( "trigger_angles", NULL, angles ) ) {
		angles.Set( 0, args.GetFloat( "angleFacing" ), 0 );
	}
	if ( !other.IsType( idActor::Type ) ) {
		return false;
	}
	const idVec3 forward = other.IsType( idPlayer::Type )
							   ? static_cast<const idPlayer &>( other ).viewAngles.ToForward( )
							   : static_cast<const idActor &>( other ).viewAxis[ 0 ];
	return TriggerDirectionSP( angles ) * forward >= 0.5f;
}

bool idTrigger_Multi::CheckFacing( idEntity *activator ) {
	if ( spawnArgs.GetBool( "facing" ) ) {
		if ( !gameLocal.isMultiplayer && BrushTrigger( ) ) {
			return activator && jkx::TriggerFacingSP( *this, *activator );
		}
		if ( !activator || !activator->IsType( idPlayer::GetClassType() ) ) {
			return true;
		}
		idPlayer *player = static_cast< idPlayer* >( activator );

		// Unfortunately, the angle key rotates the trigger entity also.  So I've added
		//	an angleFacing key which is used instead when present, otherwise the code defaults
		//	to the behaviour present prior to this change
		idVec3 tFacing = GetPhysics()->GetAxis()[0];
		if ( spawnArgs.FindKey( "angleFacing" )) {
			idAngles angs(0,spawnArgs.GetFloat( "angleFacing", "0" ),0);
			tFacing = angs.ToForward();
		}
		float dot = player->viewAngles.ToForward() * tFacing;

		float angle = RAD2DEG( idMath::ACos( dot ) );
		if ( angle  > spawnArgs.GetFloat( "angleLimit", "30" ) ) {
			return false;
		}
	}
	return true;
}


/*
================
idTrigger_Multi::TriggerAction
================
*/
bool idTrigger_Multi::BrushTrigger( ) const {
	return spawnArgs.GetBool( "brush_trigger" ) && GetGameTitle( ) != jkx::TITLE_UNSET;
}

static int TriggerSideMP( const idPlayer *player ) {
	if ( !player || player->spectating || !gameLocal.IsTeamGame( ) ) {
		return 0;
	}
	return player->team == TEAM_MARINE ? 1 : ( player->team == TEAM_STROGG ? 2 : 0 );
}

static bool AllowTriggerJK3MP( const idDict &args, const idPlayer *player, bool touch ) {
	const bool siege = jkx::SiegeJK3MP( );
	if ( args.GetBool( "siege_only" ) && !siege ) {
		return false;
	}
	const int side = TriggerSideMP( player );
	if ( !jkx::TriggerTeamJK3MP( touch, siege, args.GetInt( "alliedTeam" ), side ) ) {
		return false;
	}
	if ( !siege ) {
		return true;
	}
	const mpGameState_t state =
		gameLocal.mpGame.GetGameState( ) ? gameLocal.mpGame.GetGameState( )->GetMPGameState( ) : INACTIVE;
	if ( state != GAMEON && state != SUDDENDEATH ) {
		return false;
	}
	const char *required = args.GetString( "idealclass" );
	if ( !*required ) {
		return true;
	}
	if ( !player || player->spawnArgs.GetInt( "siege_class_index", "-1" ) < 0 ) {
		return false;
	}
	// Both Raven call sites pass the installed class as the list operand.
	// An authored pipe in idealclass therefore does not expand the match.
	const char *name = player->spawnArgs.GetString( "siege_class" );
	while ( *name ) {
		const char *end	   = strchr( name, '|' );
		const int	length = end ? int( end - name ) : idStr::Length( name );
		if ( length == idStr::Length( required ) && !idStr::Icmpn( name, required, length ) ) {
			return true;
		}
		if ( !end ) {
			break;
		}
		name = end + 1;
	}
	return false;
}

static bool TriggerObjectivesJK3MP( idEntity &trigger, idPlayer *player ) {
	idDict &args		= trigger.spawnArgs;
	bool	haltTrigger = false;
	if ( args.GetInt( "siegetrig" ) ) {
		if ( !jkx::SiegeJK3MP( ) ) {
			return false;
		}
		haltTrigger = true;
		if ( player && player->IsType( jkxMultiplayerPlayer::Type ) ) {
			jkxMultiplayerPlayer &carrier = *static_cast<jkxMultiplayerPlayer *>( player );
			jkxSiegeItem		 *item	  = carrier.HoldingObjectiveJK3MP( );
			idEntityPtr<idEntity> self( &trigger );
			idEntityPtr<idPlayer> source( player );
			// The item's target3 runs first and can disable or rename the goal.
			if ( item && item->Deliver( carrier, args.GetString( "source_targetname" ) ) ) {
				if ( !self.GetEntity( ) || !source.GetEntity( ) ) {
					return false;
				}
				haltTrigger = !*args.GetString( "source_targetname" );
			}
		}
	}
	if ( args.GetInt( "teambalance" ) ) {
		if ( !jkx::SiegeJK3MP( ) || !TriggerSideMP( player ) ) {
			return false;
		}
		int				counts[ 3 ] = { };
		const idBounds &bounds		= trigger.GetPhysics( )->GetAbsBounds( );
		for ( int i = 0; i < gameLocal.numClients; ++i ) {
			idPlayer *client = gameLocal.GetClientByNum( i );
			const int side	 = TriggerSideMP( client );
			if ( side && client->health > 0 && client->GetInstance( ) == trigger.GetInstance( ) &&
				 bounds.IntersectsBounds( client->GetPhysics( )->GetAbsBounds( ) ) ) {
				++counts[ side ];
			}
		}
		const int owner = jkx::NewTriggerOwnerJK3MP( args.GetInt( "trigger_owner" ), counts[ 1 ], counts[ 2 ] );
		if ( !owner ) {
			return false;
		}
		// multi_trigger records the majority before testing the item and wait
		// gates. A delayed run uses that team even if the occupants move on.
		args.SetInt( "trigger_owner", owner );
		args.SetInt( "trigger_pending_team", owner );
	}
	return !haltTrigger;
}

bool jkx::TriggerActorSP( const idEntity &trigger, const idEntity &other ) {
	const bool player = other.IsType( idPlayer::Type );
	if ( !player && !other.IsType( idAI::Type ) ) {
		return false;
	}
	const int required = trigger.spawnArgs.GetInt( "trigger_team" );
	if ( required ) {
		const int side = ActorSideSP( static_cast<const idActor &>( other ) );
		if ( !TriggerSideSP( required, side == AITEAM_MARINE, side == AITEAM_STROGG, side == AITEAM_NEUTRAL ) ) {
			return false;
		}
	}
	// Touch_Multi gives PLAYERONLY precedence over NPCONLY and NPC_targetname.
	const int flags = trigger.spawnArgs.GetInt( "source_spawnflags" );
	if ( flags & 1 ) {
		return player;
	}
	if ( player && ( ( flags & 16 ) || trigger.spawnArgs.GetBool( "npc_touch" ) ) ) {
		return false;
	}
	const char *name = trigger.spawnArgs.GetString( "npc_touch_name" );
	return !*name || MatchesScriptAlias( other, name );
}

static bool TriggerFiringSP( const idEntity &other, const idPlayer *player ) {
	if ( !player ) {
		const int attack = static_cast<const idAI &>( other ).lastAttackTime;
		return attack > 0 && attack >= gameLocal.previousTime;
	}
	// Touch_Multi excludes weapons beyond MAX_PLAYER_WEAPONS on the
	// player. The old Bryar is above that limit in Academy only.
	const jkx::weapon_t weapon	= jkxWeaponFire::Equipped( *player );
	const bool			academy = player->GetGameTitle( ) == jkx::GAME_JK3;
	if ( weapon == jkx::weapon_t::WP_NONE ||
		 ( academy ? weapon == jkx::weapon_t::WP_BRYAR_PISTOL || weapon > jkx::weapon_t::WP_MELEE
				   : weapon > jkx::weapon_t::WP_STUN_BATON ) ) {
		return false;
	}
	return player->pfl.weaponFired || player->pfl.attackHeld ||
		   ( ( player->usercmd.buttons & BUTTON_ZOOM ) && player->weapon &&
			 ( weapon == jkx::weapon_t::WP_SABER || player->weapon->AmmoInClip( ) ||
			   player->weapon->AmmoAvailable( ) ) );
}

void idTrigger_Multi::MultiTrigger( idEntity *activator, bool touch ) {
	const bool campaignTouch = touch && !gameLocal.isMultiplayer;
	if ( gameLocal.isClient || spawnArgs.GetBool( "inactive" ) || spawnArgs.GetBool( "trigger_retired" ) ||
		 spawnArgs.GetBool( "trigger_firing" ) || ( !campaignTouch && EventIsPosted( &EV_TriggerAction ) ) ) {
		return;
	}
	const bool outcastMP = gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2;
	idPlayer  *player = activator && activator->IsType( idPlayer::Type ) ? static_cast<idPlayer *>( activator ) : NULL;
	const int  flags  = spawnArgs.GetInt( "source_spawnflags" );
	// Only Touch_Multi checks team membership. Use_Multi can still fire a relay.
	if ( campaignTouch && ( !activator || !jkx::TriggerActorSP( *this, *activator ) ) ) {
		return;
	}
	if ( gameLocal.isMultiplayer && !outcastMP && !AllowTriggerJK3MP( spawnArgs, player, touch ) ) {
		return;
	}
	if ( outcastMP && player &&
		 !jkx::TriggerTeamJK2MP( flags, TriggerSideMP( player ), spawnArgs.GetInt( "teamnodmg" ),
								 cvarSystem->GetCVarBool( "g_ff_objectives" ) ) ) {
		return;
	}
	if ( touch && !CheckFacing( activator ) ) {
		return;
	}
	const bool fireRequired = gameLocal.isMultiplayer && !outcastMP && touch && ( flags & 8 ) &&
							  ( !player || !( player->usercmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) );
	const bool campaignUse = campaignTouch && spawnArgs.GetBool( "require_use" );
	if ( campaignUse ) {
		const bool usingButton =
			player ? ( player->usercmd.buttons & BUTTON_USE ) != 0 : activator->spawnArgs.GetBool( "controlledUse" );
		if ( spawnArgs.GetBool( "aim_use_replaced" ) || !usingButton ) {
			return;
		}
	} else if ( gameLocal.isMultiplayer && ( touch || outcastMP ) && spawnArgs.GetBool( "require_use" ) ) {
		if ( spawnArgs.GetBool( "aim_use_replaced" ) || !player || !( player->usercmd.buttons & BUTTON_USE ) ) {
			return;
		}
		if ( !outcastMP && ( player->health <= 0 || !player->IsType( jkxMultiplayerPlayer::Type ) ||
							 !static_cast<jkxMultiplayerPlayer *>( player )->UseButtonReadyJK3MP( ) ) ) {
			return;
		} else if ( !outcastMP ) {
			jkxMultiplayerPlayer &arena	   = *static_cast<jkxMultiplayerPlayer *>( player );
			const int			  duration = spawnArgs.GetInt( "usetime" );
			// A combined USE/FIRE trigger checks fire only after the timed
			// interaction finishes, before setting the ordinary button pose.
			if ( duration && !arena.UseTriggerJK3MP( *this, duration ) ) {
				return;
			}
			if ( !fireRequired ) {
				arena.HoldUseButtonJK3MP( );
			}
		}
	}
	if ( fireRequired || ( campaignTouch && ( flags & 8 ) && !TriggerFiringSP( *activator, player ) ) ) {
		return;
	}

	if ( touch && !gameLocal.isMultiplayer && activator && activator->IsType( idActor::Type ) &&
		 spawnArgs.FindKey( "hide_radius" ) ) {
		idActor &actor = *static_cast<idActor *>( activator );
		// Touch_Multi tests standing eye height, independent of animated head
		// joints and lean. A concealed actor may still peek out of cover.
		idVec3 eye		   = actor.GetPhysics( )->GetOrigin( );
		eye.z			   = actor.GetEyePosition( ).z;
		const bool	firing = player ? player->pfl.weaponFired || player->pfl.attackHeld
									: actor.IsType( idAI::Type ) &&
										  static_cast<idAI &>( actor ).lastAttackTime >= gameLocal.previousTime;
		const float radius = spawnArgs.GetFloat( "hide_radius" );
		if ( jkx::ConcealedByTrigger( radius, GetPhysics( )->GetAbsBounds( ).ContainsPoint( eye ), firing ) ) {
			actor.spawnArgs.SetFloat( "hiddenDist", radius );
			actor.spawnArgs.SetVector( "hiddenDir", TriggerDirectionSP( spawnArgs.GetVector( "hide_angles" ) ) );
		}
	}

	if ( campaignUse ) {
		if ( player ) {
			player->StartUsePose( );
		} else {
			idAnimator &pose = *activator->GetAnimator( );
			const int	hold = pose.GetAnim( "BOTH_BUTTON_HOLD" );
			if ( hold && pose.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != hold ) {
				pose.PlayAnim( ANIMCHANNEL_TORSO, hold, gameLocal.time, 0 );
			}
		}
	}
	// Touch_Multi still updates concealment and the button pose while
	// multi_trigger_run is pending. Only the activation itself is blocked.
	if ( campaignTouch && EventIsPosted( &EV_TriggerAction ) ) {
		return;
	}
	// Touch_Multi refreshes a clear only after checking every touch condition. Keep
	// the original activator on the queued event, even if a different NPC remains.
	const int now = gameLocal.time;
	if ( EventIsPosted( &EV_TriggerExit ) ) {
		if ( touch ) {
			nextTriggerTime = now + SEC2MS( spawnArgs.GetFloat( "exit_delay", "1" ) );
		}
		return;
	}
	if ( gameLocal.CampaignTitle( ) == jkx::GAME_JK3 && ( flags & 32 ) &&
		 !jkx::PilotQuotaJK3SP( touch, flags, !idStr::Icmp( spawnArgs.GetString( "source_classname" ), "trigger_once" ),
								gameLocal.world->spawnArgs.GetInt( "activePilotCount" ),
								spawnArgs.GetInt( "max_pilots", "2" ) ) ) {
		return;
	}
	if ( gameLocal.isMultiplayer && !outcastMP &&
		 ( !TriggerObjectivesJK3MP( *this, player ) || spawnArgs.GetBool( "inactive" ) ) ) {
		return;
	}
	if ( !jkx::MultiTriggerReady( outcastMP, flags, now, nextTriggerTime, spawnArgs.GetInt( "painDebounceTime" ),
								  player != NULL, spawnArgs.GetInt( "aimDebounceTime", "-1" ) ) ) {
		return;
	}
	if ( !gameLocal.RequirementMet( activator, requirement, removeItem ) ) {
		return;
	}
	if ( !outcastMP && delay > 0 ) {
		spawnArgs.SetInt( "painDebounceTime", now );
		PostEventSec( &EV_TriggerAction, delay, activator );
	} else {
		MultiTriggerRun( activator );
	}
}

static void TriggerRoffJK2MP( const idEntity &trigger, idEntity *activator ) {
	const char *path = trigger.spawnArgs.GetString( "roffname" );
	if ( !*path ) {
		return;
	}
	const char *name   = trigger.spawnArgs.GetString( "rofftarget" );
	idEntity   *target = activator;
	if ( *name ) {
		// Outcast picks the first exact non-client match, even if it cannot
		// play the motion. A missing named target never falls back to the activator.
		target = NULL;
		for ( int i = MAX_CLIENTS; i < gameLocal.num_entities; i++ ) {
			idEntity *candidate = gameLocal.entities[ i ];
			if ( candidate && candidate->GetInstance( ) == trigger.GetInstance( ) &&
				 !idStr::Cmp( name, candidate->spawnArgs.GetString( "source_targetname" ) ) ) {
				target = candidate;
				break;
			}
		}
	}
	if ( target && target->GetInstance( ) == trigger.GetInstance( ) && target->IsType( idMover::Type ) ) {
		static_cast<idMover *>( target )->StartNamedRoff( path );
	}
}

void idTrigger_Multi::MultiTriggerRun( idEntity *activator ) {
	const int			  now		= gameLocal.time;
	const bool			  outcastMP = gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2;
	const bool			  player	= activator && activator->IsType( idPlayer::Type );
	idEntityPtr<idEntity> self( this );
	idEntityPtr<idEntity> source( activator );
	spawnArgs.SetBool( "trigger_firing", true );
	if ( !outcastMP && spawnArgs.FindKey( "function" ) ) {
		// multi_trigger_run invokes the current BSET_USE on the volume before
		// firing its targets. SET_USESCRIPT may clear even a cached map callback.
		const idStr callback = spawnArgs.GetString( "function" );
		if ( !callback.IsEmpty( ) && jkx::TargetScriptAuthority( gameLocal.GameVariant( ), gameLocal.isClient ) ) {
			const function_t *function = FindTargetScript( callback, *this );
			if ( function ) {
				RunTargetScript( function, this, callback, *this );
			}
			if ( !self.GetEntity( ) ) {
				return;
			}
		}
	} else if ( !gameLocal.isMultiplayer ) {
		CallScript( this );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	// multi_trigger_run changes the ambient set after BSET_USE and
	// before dispatching targets, including delayed and one-shot uses.
	if ( !outcastMP && gameLocal.world ) {
		gameLocal.world->SetAmbientSet( spawnArgs.GetString( "source_soundset" ) );
	}
	if ( gameLocal.isMultiplayer && !outcastMP && spawnArgs.GetInt( "trigger_pending_team" ) ) {
		const int	side	   = spawnArgs.GetInt( "trigger_pending_team" );
		const idStr teamTarget = spawnArgs.GetString( side == 1 ? "source_target3" : "source_target4" );
		if ( !teamTarget.IsEmpty( ) ) {
			ActivateNamedTargets( teamTarget, GetName( ), source.GetEntity( ) );
			if ( !self.GetEntity( ) ) {
				return;
			}
		}
		spawnArgs.Delete( "trigger_pending_team" );
	}
	const char *target = spawnArgs.GetString( "source_target" );
	if ( *target ) {
		ActivateNamedTargets( target, GetName( ), source.GetEntity( ) );
	} else if ( gameLocal.isMultiplayer ) {
		ActivateTargets( source.GetEntity( ) );
	}
	if ( !self.GetEntity( ) ) {
		return;
	}
	if ( outcastMP && !gameLocal.isClient ) {
		TriggerRoffJK2MP( *this, source.GetEntity( ) );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	spawnArgs.Delete( "trigger_firing" );
	const char *sound = spawnArgs.GetString( "snd_trigger" );
	if ( *sound && source.GetEntity( ) ) {
		source.GetEntity( )->StartSoundShader( declManager->FindSound( sound ), SND_CHANNEL_ANY, 0, false, NULL );
	}
	// SET_WAIT affects the next cooldown, never a delay already posted.
	spawnArgs.GetFloat( "wait", "0.5", wait );
	if ( !outcastMP && wait >= 0 && *spawnArgs.GetString( "exit_target" ) ) {
		const int clearDelay = SEC2MS( spawnArgs.GetFloat( "exit_delay", "1" ) );
		nextTriggerTime		 = now + clearDelay;
		PostEventMS( &EV_TriggerExit, clearDelay, source.GetEntity( ) );
	} else if ( wait > 0 ) {
		if ( outcastMP || spawnArgs.GetInt( "painDebounceTime", "-1" ) != now ) {
			nextTriggerTime = now + SEC2MS( wait + random * gameLocal.random.CRandomFloat( ) );
			spawnArgs.SetInt( "painDebounceTime", now );
		}
	} else if ( jkx::RetireTrigger( outcastMP, wait ) ) {
		// Raven retains the one-shot entity for ICARUS in both campaigns and Academy MP.
		spawnArgs.SetBool( "trigger_retired", true );
		GetPhysics( )->SetContents( GetPhysics( )->GetContents( ) & ~CONTENTS_TRIGGER );
		if ( outcastMP ) {
			PostEventMS( &EV_Remove, 100 );
		}
	}
	if ( !outcastMP && player ) {
		spawnArgs.SetInt( "aimDebounceTime", now );
	}
}

void idTrigger_Multi::TriggerAction( idEntity *activator ) {
// RAVEN BEGIN
// jdischler: added for Aweldon.  The trigger, when activated, will call the listed func with all attached targets, then return.
	if ( spawnArgs.GetBool( "_callWithTargets", "0" )) 
	{
		idEntity *ent;
		for( int i = 0; i < targets.Num(); i++ ) 
		{
			ent = targets[ i ].GetEntity();
			if ( !ent ) 
			{
				continue;
			}
			CallScript( ent );
		}
		return;
	}
// RAVEN END
	if ( BrushTrigger( ) ) {
		MultiTriggerRun( activator );
		return;
	}
	ActivateTargets( triggerWithSelf ? this : activator );
	CallScript( triggerWithSelf ? this : activator );

	if ( wait >= 0 ) {
		nextTriggerTime = gameLocal.time + SEC2MS( wait + random * gameLocal.random.CRandomFloat() );
	} else {
		// we can't just remove (this) here, because this is a touch function
		// called while looping through area links...
		nextTriggerTime = gameLocal.time + 1;
		PostEventMS( &EV_Remove, 0 );
	}
}

/*
================
idTrigger_Multi::Event_TriggerAction
================
*/
void idTrigger_Multi::Event_Exit( idEntity *activator ) {
	if ( BrushTrigger( ) ) {
		if ( nextTriggerTime > gameLocal.time ) {
			PostEventMS( &EV_TriggerExit, nextTriggerTime - gameLocal.time, activator );
			return;
		}
		idEntityPtr<idEntity> self( this );
		ActivateNamedTargets( spawnArgs.GetString( "exit_target" ), GetName( ), activator );
		// trigger_cleared_fire starts the cooldown at release, not activation.
		if ( self.GetEntity( ) ) {
			spawnArgs.GetFloat( "wait", "0.5", wait );
		}
		if ( self.GetEntity( ) && wait > 0 ) {
			nextTriggerTime = gameLocal.time + SEC2MS( wait + random * gameLocal.random.CRandomFloat( ) );
		}
		return;
	}
	nextTriggerTime	   = gameLocal.time + SEC2MS( wait + random * gameLocal.random.CRandomFloat( ) );
	const char *target = spawnArgs.GetString( "exit_target" );
	if ( !spawnArgs.GetBool( "inactive" ) && target[ 0 ] != '\0' ) {
		ActivateNamedTargets( target, GetName( ), activator );
	}
}

void idTrigger_Multi::Event_TriggerAction( idEntity *activator ) {
	TriggerAction( activator );
}

/*
================
idTrigger_Multi::Event_Trigger

the trigger was just activated
activated should be the entity that originated the activation sequence (ie. the original target)
activator should be set to the activator so it can be held through a delay
so wait for the delay time before firing
================
*/
void idTrigger_Multi::Event_Trigger( idEntity *activator ) {
	if ( BrushTrigger( ) ) {
		MultiTrigger( activator, false );
		return;
	}
	if ( spawnArgs.GetBool( "brush_trigger" ) && spawnArgs.GetBool( "inactive" ) ) {
		return;
	}
	if ( name == "trigger_once_47" ) {
		gameLocal.Printf(
			"DBG trigger event name='%s' activator='%s' now=%d nextTriggerTime=%d triggerFirst=%d\n",
			name.c_str(),
			activator ? activator->name.c_str() : "<null>",
			gameLocal.time,
			nextTriggerTime,
			triggerFirst ? 1 : 0
		);
	}
// RAVEN BEGIN
// bdube: moved trigger first 
	if ( triggerFirst ) {
		triggerFirst = false;
		return;
	}

	// A delayed JKX activation must run before the trigger can be rearmed.
	if ( nextTriggerTime > gameLocal.time ||
		 ( spawnArgs.GetBool( "brush_trigger" ) && EventIsPosted( &EV_TriggerAction ) ) ) {
		return;
	}

	// see if this trigger requires an item
	if ( !gameLocal.RequirementMet( activator, requirement, removeItem ) ) {
		return;
	}

	if ( !CheckFacing( activator ) ) {
		return;
	}
// RAVEN END

	// don't allow it to trigger twice in a single frame
	nextTriggerTime = gameLocal.time + 1;

	if ( delay > 0 ) {
		// don't allow it to trigger again until our delay has passed
		nextTriggerTime += SEC2MS( delay + random_delay * gameLocal.random.CRandomFloat() );
		PostEventSec( &EV_TriggerAction, delay, activator );
	} else {
		TriggerAction( activator );
	}
}


static bool IsEligibleDeadZoneController( idPlayer *player, bool requiresToken ) {
	return player != NULL && player->health > 0 && !player->spectating &&
		!player->wantSpectate && player->team >= TEAM_MARINE && player->team < TEAM_MAX &&
		( !requiresToken || player->PowerUpActive( POWERUP_DEADZONE ) );
}

void idTrigger_Multi::HandleControlZoneTrigger()
{
	// This only does something in multiplayer with gameType == DeadZone
	if ( !gameLocal.isMultiplayer || gameLocal.isClient || gameLocal.gameType != GAME_DEADZONE )
		return;

	const int TEAM_DEADLOCK = 2;

	int pCount = 0;
	int count = 0, controllingTeam = TEAM_NONE;
	count = playersInTrigger.Num();
	const bool requiresToken = spawnArgs.GetBool( "requiresDeadZonePowerup", "1" );
	bool haveController = false;
	bool contested = false;

	for ( int i = 0; i<count; i++ )
	{
		idPlayer *player = playersInTrigger[ i ].GetEntity();
		// Eligibility can change between touch collection and this update.
		if ( !IsEligibleDeadZoneController( player, requiresToken ) )
			continue;

		// Token-free custom zones still accrue one unit per eligible player.
		pCount++;

		int team = player->team;

		if ( !haveController ) {
			controllingTeam = player->team;
			haveController = true;
		}

		// Assign the controlling team based on the first player
		// for zones that accept both.
		if ( team != controllingTeam )
		{
			contested = true;
		}
	}
	if ( contested ) {
		controllingTeam = TEAM_DEADLOCK;
		pCount = 0;
	}

	if ( controllingTeam != controlZoneTrigger-1 && controlZoneTrigger != 3 )
	{
		controllingTeam = TEAM_NONE;
		pCount = 0;
	}

	int situation = DZ_NONE;
	if ( controllingTeam != prevZoneController )
	{
		if ( controllingTeam == TEAM_MARINE && prevZoneController == TEAM_NONE )
			situation = DZ_MARINES_TAKEN;
		else if ( controllingTeam == TEAM_STROGG && prevZoneController == TEAM_NONE )
			situation = DZ_STROGG_TAKEN;
		else if ( controllingTeam == TEAM_NONE && prevZoneController == TEAM_MARINE )
			situation = DZ_MARINES_LOST;
		else if ( controllingTeam == TEAM_NONE && prevZoneController == TEAM_STROGG )
			situation = DZ_STROGG_LOST;
		else if ( controllingTeam == TEAM_MARINE && prevZoneController == TEAM_STROGG )
			situation = DZ_STROGG_TO_MARINE;
		else if ( controllingTeam == TEAM_STROGG && prevZoneController == TEAM_MARINE )
			situation = DZ_MARINE_TO_STROGG;

		// DEADLOCK
		else if ( controllingTeam == TEAM_DEADLOCK && prevZoneController == TEAM_MARINE )
			situation = DZ_MARINE_DEADLOCK;
		else if ( controllingTeam == TEAM_DEADLOCK && prevZoneController == TEAM_STROGG )
			situation = DZ_STROGG_DEADLOCK;
		else if ( controllingTeam == TEAM_DEADLOCK && prevZoneController == TEAM_NONE )
			situation = DZ_MARINE_DEADLOCK; // Unlikely case, just use this.
		else if ( controllingTeam == TEAM_MARINE && prevZoneController == TEAM_DEADLOCK )
			situation = DZ_MARINE_REGAIN;
		else if ( controllingTeam == TEAM_STROGG && prevZoneController == TEAM_DEADLOCK )
			situation = DZ_STROGG_REGAIN;
		else if ( controllingTeam == TEAM_NONE && prevZoneController == TEAM_DEADLOCK )
			situation = DZ_MARINES_LOST; // Unlikely case, just use this.
	}

	/// Report individual credits
	for( int i = 0; i < count; i++ )
	{
		idPlayer* player = playersInTrigger[i].GetEntity();

		if ( !IsEligibleDeadZoneController( player, requiresToken ) )
			continue;

		int team = player->team;
		if( team == controllingTeam )
		{
			gameLocal.mpGame.ReportZoneControllingPlayer( player );
		}
	}

	/// Report zone control to multiplayer game manager
	gameLocal.mpGame.ReportZoneController(controllingTeam, pCount, situation, this);

	playersInTrigger.Clear();
	prevZoneController = controllingTeam;
}


/*
================
idTrigger_Multi::Think
================
*/
void idTrigger_Multi::Think()
{
	// Control zone handling
	if ( controlZoneTrigger > 0 ) 
		HandleControlZoneTrigger();
}

void idTrigger_Multi::ThinkMatchPaused( int deltaMsec ) {
	idTrigger::ThinkMatchPaused( deltaMsec );
	mpMatchShiftOptionalDeadline( nextTriggerTime, deltaMsec );
}

/*
================
idTrigger_Multi::Event_Touch
================
*/
void idTrigger_Multi::Event_Touch( idEntity *other, trace_t *trace ) {
	if ( !other ) {
		return;
	}
	const bool npcOnly = spawnArgs.GetBool( "npc_touch" );
	if ( ( gameLocal.isMultiplayer || !BrushTrigger( ) ) && ( npcOnly || spawnArgs.GetBool( "actor_touch" ) ) &&
		 gameLocal.world != NULL && GetGameTitle( ) != jkx::TITLE_UNSET ) {
		const char *requiredName = spawnArgs.GetString( "npc_touch_name" );
		const bool	npc			 = other->IsType( idAI::Type );
		if ( ( !npc && ( npcOnly || !other->IsType( idPlayer::Type ) ) ) ||
			 ( requiredName[ 0 ] != '\0' &&
			   idStr::Icmp( requiredName, other->spawnArgs.GetString( "source_script_targetname" ) ) != 0 ) ) {
			return;
		}
	}
	if ( spawnArgs.GetBool( "brush_trigger" ) && spawnArgs.GetBool( "inactive" ) ) {
		return;
	}
	if ( name == "trigger_once_47" ) {
		gameLocal.Printf(
			"DBG trigger touch name='%s' by='%s' now=%d nextTriggerTime=%d touchClient=%d touchOther=%d touchVehicle=%d traceId=%d otherWorld=%d triggerWorld=%d\n",
			name.c_str(),
			other ? other->name.c_str() : "<null>",
			gameLocal.time,
			nextTriggerTime,
			touchClient ? 1 : 0,
			touchOther ? 1 : 0,
			touchVehicle ? 1 : 0,
			trace ? trace->c.id : -1,
			other ? other->GetClipWorld() : -1,
			GetClipWorld()
		);
	}

	if ( triggerFirst ) {
		return;
	}

// RAVEN BEGIN
// jdischler: vehicle only trigger
	if ( touchVehicle ) {
		if ( !other->IsType(rvVehicle::GetClassType()) ) {
			return;
		}
	} else {
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		bool player = other->IsType( idPlayer::GetClassType() );
// RAVEN END
		if ( player ) {
			if ( !touchClient ) {
				return;
			}
			if ( static_cast< idPlayer * >( other )->spectating ) {
				Event_SpectatorTouch( other, trace );
				return;
			}

		    // Buy zone handling
		    if ( buyZoneTrigger /*&& gameLocal.mpGame.mpGameState.gameState.currentState != 1*/ ) {
			    idPlayer *p = static_cast< idPlayer * >( other );
			    if ( buyZoneTrigger-1 == p->team || buyZoneTrigger == 3)
			    {
				    p->inBuyZone = true;
				    p->inBuyZonePrev = true;
			    }
		    }
    
		    // Control zone handling
		    if ( controlZoneTrigger > 0 ) {
			    idPlayer *p = static_cast< idPlayer * >( other );
				if ( IsEligibleDeadZoneController( p, spawnArgs.GetBool( "requiresDeadZonePowerup", "1" ) ) ) {
					bool alreadyIn = false;
					for ( int idx = 0; idx < playersInTrigger.Num(); idx++ ) {
						if ( playersInTrigger[ idx ].GetEntity() == p ) {
							alreadyIn = true;
							break;
						}
					}
					if ( !alreadyIn ) {
						idEntityPtr<idPlayer> playerPtr = p;
						playersInTrigger.Append( playerPtr );
					}
				}
		    }

		} else if ( !touchOther ) {
			// openQ4: Horde monsters route through MP teleporter triggers even when the map omitted anyTouch.
			bool allowHordeTeleporter = false;
			if ( gameLocal.isMultiplayer && !gameLocal.isClient && gameLocal.gameType == GAME_HORDE &&
				touchClient && other->IsType( idAI::GetClassType() ) &&
				other->health > 0 && !static_cast< idAI * >( other )->aifl.dead &&
				static_cast< idAI * >( other )->HordeTargeting() ) {
				for ( int t = 0; t < targets.Num(); t++ ) {
					idEntity *dest = targets[ t ].GetEntity();
					if ( dest != NULL && dest->IsType( idPlayerStart::GetClassType() ) &&
						idStr::Icmp( dest->spawnArgs.GetString( "classname" ), "info_player_teleport" ) == 0 ) {
						allowHordeTeleporter = true;
						break;
					}
				}
			}
			if ( !allowHordeTeleporter ) {
				return;
			}
		}
	}

	if ( BrushTrigger( ) ) {
		MultiTrigger( other, true );
		return;
	}
	const bool requiresUse	  = spawnArgs.GetBool( "require_use" ) && gameLocal.world != NULL &&
								!gameLocal.isMultiplayer && gameLocal.gameTitle != jkx::TITLE_UNSET;
	idPlayer  *usingPlayer	  = NULL;
	if ( requiresUse ) {
		if ( spawnArgs.GetBool( "aim_use_replaced" ) || !other->IsType( idPlayer::Type ) ) {
			return;
		}
		usingPlayer = static_cast<idPlayer *>( other );
		if ( ( usingPlayer->usercmd.buttons & BUTTON_USE ) == 0 ) {
			return;
		}
	}

	// Raven's Touch_Multi treats a failed use condition as leaving the trigger.
	// Only refresh the exit timer after checking the activator and use button.
	if ( EventIsPosted( &EV_TriggerExit ) ) {
		CancelEvents( &EV_TriggerExit );
		PostEventSec( &EV_TriggerExit, spawnArgs.GetFloat( "exit_delay", "1" ), other );
		return;
	}

	// A pending JKX activation cannot be bypassed by the Horde wait exception.
	if ( spawnArgs.GetBool( "brush_trigger" ) && EventIsPosted( &EV_TriggerAction ) ) {
		return;
	}
	if ( nextTriggerTime > gameLocal.time ) {
		// can't retrigger until the wait is over (except Horde monsters chasing a
		// fighter immediately through an instant teleporter trigger)
		const bool hordeTeleporterChase = gameLocal.isMultiplayer && !gameLocal.isClient &&
			gameLocal.gameType == GAME_HORDE && delay <= 0.0f &&
			other->IsType( idAI::GetClassType() ) && other->health > 0 &&
			!static_cast< idAI * >( other )->aifl.dead &&
			static_cast< idAI * >( other )->HordeTargeting() && IsTeleporter();
		if ( !hordeTeleporterChase ) {
			return;
		}
	}

	// see if this trigger requires an item
	if ( !gameLocal.RequirementMet( other, requirement, removeItem ) ) {
		return;
	}

	if ( !CheckFacing( other ) ) {
		return;
	}

	if ( spawnArgs.GetBool( "toggleTriggerFirst" ) ) {
		triggerFirst = true;
	}

// RAVEN BEGIN
// rjohnson: added block
	if ( developer.GetBool() && *spawnArgs.GetString ( "message" ) ) {
		gameLocal.DPrintf ( "Trigger: %s\n", spawnArgs.GetString ( "message" ) );
	}
// RAVEN END

	if ( spawnArgs.GetString( "exit_target" )[ 0 ] != '\0' ) {
		PostEventSec( &EV_TriggerExit, spawnArgs.GetFloat( "exit_delay", "1" ), other );
	}

	if ( usingPlayer != NULL ) {
		usingPlayer->StartUsePose( );
	}

	nextTriggerTime = gameLocal.time + 1;
	if ( delay > 0 ) {
		// don't allow it to trigger again until our delay has passed
		nextTriggerTime += SEC2MS( delay + random_delay * gameLocal.random.CRandomFloat() );
		PostEventSec( &EV_TriggerAction, delay, other );
	} else {
		TriggerAction( other );
	}
}

/*
================
idTrigger_Multi::Event_Touch
================
*/
void idTrigger_Multi::Event_SpectatorTouch( idEntity *other, trace_t *trace ) {
	idPlayer *player;

	if ( !touchSpec ) {
		return;
	}

	if ( !other || !other->IsType( idPlayer::GetClassType() ) ) {
		return;
	}

	player = static_cast< idPlayer* >( other );
	if ( !player->spectating ) {
		return;
	}

	if ( player->lastSpectateTeleport > (gameLocal.time - 1000) ) {
		// can't retrigger until the wait is over
		return;
	}

	if ( !CheckFacing( other ) ) {
		return;
	}

	player->lastSpectateTeleport = gameLocal.time + 1;
	if ( delay > 0 ) {
		// don't allow it to trigger again until our delay has passed
		player->lastSpectateTeleport += SEC2MS( delay + random_delay * gameLocal.random.CRandomFloat() );
		PostEventSec( &EV_TriggerAction, delay, other );
	} else {
		TriggerAction( other );
	}
}

// RAVEN BEGIN
// kfuller:
void idTrigger_Multi::Event_EarthQuake(float requiresLOS)
{
	// does this entity even care about earthquakes?
	float	quakeChance = 0;

	if (!spawnArgs.GetFloat("quakeChance", "0", quakeChance))
	{
		return;
	}
	if (rvRandom::flrand(0, 1.0f) > quakeChance)
	{
		// failed its activation roll
		return;
	}
	if (requiresLOS)
	{
		// if the player doesn't have line of sight to this fx, don't do anything
		trace_t		trace;
		idPlayer	*player = gameLocal.GetLocalPlayer();
		idVec3		viewOrigin;
		idMat3		viewAxis;

		player->GetViewPos(viewOrigin, viewAxis);
// RAVEN BEGIN
// ddynerman: multiple clip worlds
		gameLocal.TracePoint( this, trace, viewOrigin, GetPhysics()->GetOrigin(), MASK_OPAQUE, player );
// RAVEN END
		if (trace.fraction < 1.0f)
		{
			// something blocked LOS
			return;
		}
	}
	// activate this effect now
	TriggerAction(gameLocal.entities[ENTITYNUM_WORLD]);
}

// RAVEN END

/*
===============================================================================

  idTrigger_EntityName
	
===============================================================================
*/

CLASS_DECLARATION( idTrigger, idTrigger_EntityName )
	EVENT( EV_Touch,			idTrigger_EntityName::Event_Touch )
	EVENT( EV_Activate,			idTrigger_EntityName::Event_Trigger )
	EVENT( EV_TriggerAction,	idTrigger_EntityName::Event_TriggerAction )
END_CLASS

/*
================
idTrigger_EntityName::idTrigger_EntityName
================
*/
idTrigger_EntityName::idTrigger_EntityName( void ) {
	wait = 0.0f;
	random = 0.0f;
	delay = 0.0f;
	random_delay = 0.0f;
	nextTriggerTime = 0;
	triggerFirst = false;
}

/*
================
idTrigger_EntityName::Save
================
*/
void idTrigger_EntityName::Save( idSaveGame *savefile ) const {
	savefile->WriteFloat( wait );
	savefile->WriteFloat( random );
	savefile->WriteFloat( delay );
	savefile->WriteFloat( random_delay );
	savefile->WriteInt( nextTriggerTime );
	savefile->WriteBool( triggerFirst );
	savefile->WriteString( entityName );	
}

/*
================
idTrigger_EntityName::Restore
================
*/
void idTrigger_EntityName::Restore( idRestoreGame *savefile ) {
	savefile->ReadFloat( wait );
	savefile->ReadFloat( random );
	savefile->ReadFloat( delay );
	savefile->ReadFloat( random_delay );
	savefile->ReadInt( nextTriggerTime );
	savefile->ReadBool( triggerFirst );
	savefile->ReadString( entityName );
}

/*
================
idTrigger_EntityName::Spawn
================
*/
void idTrigger_EntityName::Spawn( void ) {
	spawnArgs.GetFloat( "wait", "0.5", wait );
	spawnArgs.GetFloat( "random", "0", random );
	spawnArgs.GetFloat( "delay", "0", delay );
	spawnArgs.GetFloat( "random_delay", "0", random_delay );
	
	if ( random && ( random >= wait ) && ( wait >= 0 ) ) {
		random = wait - 1;
		gameLocal.Warning( "idTrigger_EntityName '%s' at (%s) has random >= wait", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	if ( random_delay && ( random_delay >= delay ) && ( delay >= 0 ) ) {
		random_delay = delay - 1;
		gameLocal.Warning( "idTrigger_EntityName '%s' at (%s) has random_delay >= delay", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	spawnArgs.GetBool( "triggerFirst", "0", triggerFirst );

	entityName = spawnArgs.GetString( "entityname" );
	if ( !entityName.Length() ) {
		gameLocal.Error( "idTrigger_EntityName '%s' at (%s) doesn't have 'entityname' key specified", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	nextTriggerTime = 0;

	if ( !spawnArgs.GetBool( "noTouch" ) ) {
		GetPhysics()->SetContents( CONTENTS_TRIGGER );
	}
}

void idTrigger_EntityName::ThinkMatchPaused( int deltaMsec ) {
	idTrigger::ThinkMatchPaused( deltaMsec );
	mpMatchShiftOptionalDeadline( nextTriggerTime, deltaMsec );
}

/*
================
idTrigger_EntityName::TriggerAction
================
*/
void idTrigger_EntityName::TriggerAction( idEntity *activator ) {
// RAVEN BEGIN
// abahr: want same functionality as trigger_multi.  Need to move this code into these two function calls
	idEntity* scriptEntity = spawnArgs.GetBool("triggerWithSelf") ? this : activator;
	ActivateTargets( scriptEntity );
	CallScript( scriptEntity );
// RAVEN END

	if ( wait >= 0 ) {
		nextTriggerTime = gameLocal.time + SEC2MS( wait + random * gameLocal.random.CRandomFloat() );
	} else {
		// we can't just remove (this) here, because this is a touch function
		// called while looping through area links...
		nextTriggerTime = gameLocal.time + 1;
		PostEventMS( &EV_Remove, 0 );
	}
}

/*
================
idTrigger_EntityName::Event_TriggerAction
================
*/
void idTrigger_EntityName::Event_TriggerAction( idEntity *activator ) {
	TriggerAction( activator );
}

/*
================
idTrigger_EntityName::Event_Trigger

the trigger was just activated
activated should be the entity that originated the activation sequence (ie. the original target)
activator should be set to the activator so it can be held through a delay
so wait for the delay time before firing
================
*/
void idTrigger_EntityName::Event_Trigger( idEntity *activator ) {
	if ( nextTriggerTime > gameLocal.time ) {
		// can't retrigger until the wait is over
		return;
	}

// RAVEN BEGIN
// abahr: so we can exclude an entity by name
	if( !activator ) {
		return;
	}

	if( spawnArgs.GetBool("excludeEntityName") && activator->name == entityName ) {
		return;
	}

	if( !spawnArgs.GetBool("excludeEntityName") && activator->name != entityName ) {
		return;
	}
// RAVEN END

	if ( triggerFirst ) {
		triggerFirst = false;
		return;
	}

	// don't allow it to trigger twice in a single frame
	nextTriggerTime = gameLocal.time + 1;

	if ( delay > 0 ) {
		// don't allow it to trigger again until our delay has passed
		nextTriggerTime += SEC2MS( delay + random_delay * gameLocal.random.CRandomFloat() );
		PostEventSec( &EV_TriggerAction, delay, activator );
	} else {
		TriggerAction( activator );
	}
}

/*
================
idTrigger_EntityName::Event_Touch
================
*/
void idTrigger_EntityName::Event_Touch( idEntity *other, trace_t *trace ) {
	if( triggerFirst ) {
		return;
	}

	if ( nextTriggerTime > gameLocal.time ) {
		// can't retrigger until the wait is over
		return;
	}

// RAVEN BEGIN
// abahr: so we can exclude an entity by name
	if( !other ) {
		return;
	}

	if( spawnArgs.GetBool("excludeEntityName") && other->name == entityName ) {
		return;
	}

	if( !spawnArgs.GetBool("excludeEntityName") && other->name != entityName ) {
		return;
	}
// RAVEN END

	nextTriggerTime = gameLocal.time + 1;
	if ( delay > 0 ) {
		// don't allow it to trigger again until our delay has passed
		nextTriggerTime += SEC2MS( delay + random_delay * gameLocal.random.CRandomFloat() );
		PostEventSec( &EV_TriggerAction, delay, other );
	} else {
		TriggerAction( other );
	}
}

/*
===============================================================================

  idTrigger_Timer
	
===============================================================================
*/

const idEventDef EV_Timer( "<timer>", NULL );

CLASS_DECLARATION( idTrigger, idTrigger_Timer )
	EVENT( EV_Timer,		idTrigger_Timer::Event_Timer )
	EVENT( EV_Activate,		idTrigger_Timer::Event_Use )
END_CLASS

/*
================
idTrigger_Timer::idTrigger_Timer
================
*/
idTrigger_Timer::idTrigger_Timer( void ) {
	random = 0.0f;
	wait = 0.0f;
	on = false;
	delay = 0.0f;
}

/*
================
idTrigger_Timer::Save
================
*/
void idTrigger_Timer::Save( idSaveGame *savefile ) const {
	savefile->WriteFloat( random );
	savefile->WriteFloat( wait );
	savefile->WriteBool( on );
	savefile->WriteFloat( delay );
	savefile->WriteString( onName );
	savefile->WriteString( offName );
}

/*
================
idTrigger_Timer::Restore
================
*/
void idTrigger_Timer::Restore( idRestoreGame *savefile ) {
	savefile->ReadFloat( random );
	savefile->ReadFloat( wait );
	savefile->ReadBool( on );
	savefile->ReadFloat( delay );
	savefile->ReadString( onName );
	savefile->ReadString( offName );
}

/*
================
idTrigger_Timer::Spawn

Repeatedly fires its targets.
Can be turned on or off by using.
================
*/
void idTrigger_Timer::Spawn( void ) {
	spawnArgs.GetFloat( "random", "1", random );
	spawnArgs.GetFloat( "wait", "1", wait );
	spawnArgs.GetBool( "start_on", "0", on );
	spawnArgs.GetFloat( "delay", "0", delay );
	onName = spawnArgs.GetString( "onName" );
	offName = spawnArgs.GetString( "offName" );

	if ( random >= wait && wait >= 0 ) {
		random = wait - 0.001;
		gameLocal.Warning( "idTrigger_Timer '%s' at (%s) has random >= wait", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	if ( on ) {
		PostEventSec( &EV_Timer, delay );
	}
}

/*
================
idTrigger_Timer::Enable
================
*/
void idTrigger_Timer::Enable( void ) {
	// if off, turn it on
	if ( !on ) {
		on = true;
		PostEventSec( &EV_Timer, delay );
	}
}

/*
================
idTrigger_Timer::Disable
================
*/
void idTrigger_Timer::Disable( void ) {
	// if on, turn it off
	if ( on ) {
		on = false;
		CancelEvents( &EV_Timer );
	}
}

/*
================
idTrigger_Timer::Event_Timer
================
*/
void idTrigger_Timer::Event_Timer( void ) {
	ActivateTargets( this );

	// set time before next firing
	if ( wait >= 0.0f ) {
		PostEventSec( &EV_Timer, wait + gameLocal.random.CRandomFloat() * random );
	}
}

/*
================
idTrigger_Timer::Event_Use
================
*/
void idTrigger_Timer::Event_Use( idEntity *activator ) {
	// if on, turn it off
	if ( on ) {
		if ( offName.Length() && ( !activator || offName.Icmp( activator->GetName() ) ) ) {
			return;
		}
		on = false;
		CancelEvents( &EV_Timer );
	} else {
		// turn it on
		if ( onName.Length() && ( !activator || onName.Icmp( activator->GetName() ) ) ) {
			return;
		}
		on = true;
		PostEventSec( &EV_Timer, delay );
	}
}

/*
===============================================================================

  idTrigger_Count
	
===============================================================================
*/

CLASS_DECLARATION( idTrigger, idTrigger_Count )
	EVENT( EV_Activate,	idTrigger_Count::Event_Trigger )
	EVENT( EV_TriggerAction,	idTrigger_Count::Event_TriggerAction )
END_CLASS

/*
================
idTrigger_Count::idTrigger_Count
================
*/
idTrigger_Count::idTrigger_Count( void ) {
	goal = 0;
	count = 0;
	delay = 0.0f;
}

/*
================
idTrigger_Count::Save
================
*/
void idTrigger_Count::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( goal );
	savefile->WriteInt( count );
	savefile->WriteFloat( delay );
}

/*
================
idTrigger_Count::Restore
================
*/
void idTrigger_Count::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( goal );
	savefile->ReadInt( count );
	savefile->ReadFloat( delay );
}

/*
================
idTrigger_Count::Spawn
================
*/
void idTrigger_Count::Spawn( void ) {
	spawnArgs.GetInt( "count", "1", goal );
	spawnArgs.GetFloat( "delay", "0", delay );
	count = 0;
}

/*
================
idTrigger_Count::Event_Trigger
================
*/
void idTrigger_Count::Event_Trigger( idEntity *activator ) {
	// goal of -1 means trigger has been exhausted
	if (goal >= 0) {
		count++;
		if ( count >= goal ) {
			if (spawnArgs.GetBool("repeat")) {
				count = 0;
			} else {
				goal = -1;
			}
			PostEventSec( &EV_TriggerAction, delay, activator );
		}
	}
}

/*
================
idTrigger_Count::Event_TriggerAction
================
*/
void idTrigger_Count::Event_TriggerAction( idEntity *activator ) {
	ActivateTargets( activator );
	CallScript( activator );
	if ( goal == -1 ) {
		PostEventMS( &EV_Remove, 0 );
	}
}

/*
===============================================================================

  idTrigger_Hurt
	
===============================================================================
*/

CLASS_DECLARATION( idTrigger, idTrigger_Hurt )
	EVENT( EV_Touch,		idTrigger_Hurt::Event_Touch )
	EVENT( EV_Activate,		idTrigger_Hurt::Event_Toggle )
END_CLASS

/*
================
idTrigger_Hurt::idTrigger_Hurt
================
*/
idTrigger_Hurt::idTrigger_Hurt( void ) {
	on = false;
	delay = 0.0f;
	nextTime = 0;
}

/*
================
idTrigger_Hurt::Save
================
*/
void idTrigger_Hurt::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( on );
	savefile->WriteFloat( delay );
	savefile->WriteInt( nextTime );
// RAVEN BEGIN
// bdube: playeronly flag
	savefile->WriteBool ( playerOnly );
// RAVEN END	
}

/*
================
idTrigger_Hurt::Restore
================
*/
void idTrigger_Hurt::Restore( idRestoreGame *savefile ) {
	savefile->ReadBool( on );
	savefile->ReadFloat( delay );
	savefile->ReadInt( nextTime );
// RAVEN BEGIN
// bdube: playeronly flag
	savefile->ReadBool( playerOnly );
// RAVEN END	
}

/*
================
idTrigger_Hurt::Spawn

	Damages activator
	Can be turned on or off by using.
================
*/
void idTrigger_Hurt::Spawn( void ) {
	spawnArgs.GetBool( "on", "1", on );
	spawnArgs.GetFloat( "delay", "1.0", delay );

// RAVEN BEGIN
// kfuller: playeronly flag
	spawnArgs.GetBool( "playerOnly", "0", playerOnly );
// RAVEN END

	nextTime = gameLocal.time;
	if ( spawnArgs.GetBool( "brush_trigger" ) && GetGameTitle( ) != jkx::TITLE_UNSET ) {
		if ( !gameLocal.isMultiplayer && TargetExcludedOnSkill( spawnArgs ) ) {
			Disable( );
			PostEventMS( &EV_Remove, 0 );
			return;
		}
		// In campaign maps delay is F_INT seconds. Missing delay means
		// full damage immediately rather than Q4's one-second interval.
		delay	 = float( spawnArgs.GetInt( "delay" ) );
		on		 = idStr::Icmp( spawnArgs.GetString( "source_class" ), "trigger_space" ) == 0 ||
				   !( spawnArgs.GetInt( "spawnflags" ) & 1 );
		nextTime = 0;
	}
	if ( !on && ( spawnArgs.GetBool( "walkway_hurt" ) || spawnArgs.GetBool( "brush_trigger" ) ) ) {
		Disable( );
	} else {
		Enable( );
	}
}

void idTrigger_Hurt::ThinkMatchPaused( int deltaMsec ) {
	idTrigger::ThinkMatchPaused( deltaMsec );
	if ( on ) {
		mpMatchShiftTimeOrigin( nextTime, deltaMsec );
	}
}

#include "jkx/entity/Hurt.inl"

/*
================
idTrigger_Hurt::Event_Touch
================
*/
void idTrigger_Hurt::Event_Touch( idEntity *other, trace_t *trace ) {
	const char *damage;
	if ( IsUseInactive( ) ) {
		return;
	}
	if ( spawnArgs.GetBool( "brush_trigger" ) && GetGameTitle( ) != jkx::TITLE_UNSET ) {
		if ( !gameLocal.isClient && on && other ) {
			if ( gameLocal.isMultiplayer ) {
				HurtTouchMP( *other );
			} else if ( other->CanTakeDamage( ) ) {
				HurtTouchSP( *other );
			}
		}
		return;
	}
	if ( ( spawnArgs.GetBool( "coolant_hurt" ) || spawnArgs.GetBool( "falling_hurt" ) ) && gameLocal.world != NULL &&
		 !gameLocal.isMultiplayer && gameLocal.gameTitle != jkx::TITLE_UNSET &&
		 ( other == NULL || !other->CanTakeDamage( ) || spawnArgs.GetBool( "inactive" ) ||
		   ( spawnArgs.GetBool( "falling_hurt" ) && other->health <= 0 ) ) ) {
		return;
	}

	if ( !other ) {
		return;
	}

// RAVEN BEGIN
// kfuller: playeronly flag
// jnewquist: Use accessor for static class type 
	if ( playerOnly && !other->IsType( idPlayer::GetClassType() ) ) {
		return;
	}
// RAVEN END

	if ( on && other && gameLocal.time >= nextTime ) {
		if ( spawnArgs.GetBool( "falling_to_death" ) && other->IsType( jkxMultiplayerPlayer::Type ) &&
			 gameLocal.isMultiplayer && GetGameTitle( ) != jkx::TITLE_UNSET ) {
			// Raven hurt_touch clears the trigger timestamp so other players can fall too.
			// Return before advancing nextTime. Only this player's pending event suppresses a repeat.
			static_cast<jkxMultiplayerPlayer *>( other )->StartFallingToDeath( );
			return;
		}
		damage = spawnArgs.GetString( "def_damage", "damage_painTrigger" );
		// Older campaign maps emitted a fixed lethal fall. Ordinary landings
		// and new hurt brushes share a unit-scaled damage definition.
		const bool oldFall =
			!gameLocal.isMultiplayer && GetGameTitle( ) != jkx::TITLE_UNSET && spawnArgs.GetBool( "falling_hurt" );
		other->Damage( this, NULL, vec3_origin, damage, oldFall ? 10000.0f : 1.0f, INVALID_JOINT );
		if ( spawnArgs.GetBool( "falling_hurt" ) && other->health <= 0 && other->IsType( idPlayer::Type ) ) {
			other->StartSoundShader( declManager->FindSound( spawnArgs.GetString( "snd_falling" ) ), SND_CHANNEL_VOICE,
									 SSF_IS_VO, false, NULL );
		}

		ActivateTargets( other );
		CallScript( other );

		// openQ4: "velscale" scales the speed of whatever it hurts, as The
		// Awakening's game code did; its m07 race tracks slow a speeder bike
		// that strays into the rocks this way. No retail map sets it. Campaign
		// only: the multiplayer library never read it.
		const float velScale = gameLocal.isMultiplayer ? 1.0f : spawnArgs.GetFloat( "velscale", "1" );
		if ( velScale != 1.0f && other->GetPhysics() != NULL ) {
			other->GetPhysics()->SetLinearVelocity( other->GetPhysics()->GetLinearVelocity() * velScale );
		}

		nextTime = gameLocal.time + SEC2MS( delay );
	}
}

/*
================
idTrigger_Hurt::Event_Toggle
================
*/
void idTrigger_Hurt::Event_Toggle( idEntity *activator ) {
	if ( IsUseInactive( ) ) {
		return;
	}
	if ( spawnArgs.GetBool( "brush_trigger" ) ) {
		if ( gameLocal.isClient || idStr::Icmp( spawnArgs.GetString( "source_class" ), "trigger_hurt" ) ) {
			return;
		}
		if ( gameLocal.isMultiplayer ) {
			if ( !( spawnArgs.GetInt( "spawnflags" ) & 2 ) ) {
				return;
			}
			spawnArgs.SetInt( "hurt_activator", activator && ( activator->IsType( idPlayer::Type ) ||
															   ( GetGameTitle( ) == jkx::GAME_JK3 &&
																 ( activator->IsType( jkxNPC::Type ) ||
																   activator->IsType( jkxMount::Type ) ) ) )
													? gameLocal.GetSpawnId( activator )
													: 0 );
		} else if ( !spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
			return;
		}
		// Academy hurt_use records the fall-credit activator first. The
		// volume owns BSET_USE and schedules it before changing the link.
		if ( jkx::TargetScriptAuthority( gameLocal.GameVariant( ), gameLocal.isClient ) ) {
			const idStr callback = spawnArgs.GetString( "function" );
			if ( !callback.IsEmpty( ) ) {
				idEntityPtr<idEntity> self( this );
				const function_t	 *function = FindTargetScript( callback, *this );
				if ( function ) {
					RunTargetScript( function, this, callback, *this );
				}
				if ( !self.GetEntity( ) ) {
					return;
				}
			}
		}
	}
	on = !on;
	if ( spawnArgs.GetBool( "walkway_hurt" ) || spawnArgs.GetBool( "brush_trigger" ) ) {
		if ( on ) {
			Enable( );
		} else {
			Disable( );
		}
	}
}


/*
===============================================================================

  idTrigger_Fade

===============================================================================
*/

CLASS_DECLARATION( idTrigger, idTrigger_Fade )
	EVENT( EV_Activate,		idTrigger_Fade::Event_Trigger )
END_CLASS

/*
================
idTrigger_Fade::Event_Trigger
================
*/
void idTrigger_Fade::Event_Trigger( idEntity *activator ) {
	idVec4		fadeColor;
	int			fadeTime;
	idPlayer	*player;

	player = gameLocal.GetLocalPlayer();
	if ( player ) {
		fadeColor = spawnArgs.GetVec4( "fadeColor", "0, 0, 0, 1" );
		fadeTime = SEC2MS( spawnArgs.GetFloat( "fadeTime", "0.5" ) );
		player->playerView.Fade( fadeColor, fadeTime );
		PostEventMS( &EV_ActivateTargets, fadeTime, activator );
	}
}

/*
===============================================================================

  idTrigger_Touch
	
===============================================================================
*/

CLASS_DECLARATION( idTrigger, idTrigger_Touch )
	EVENT( EV_Activate,		idTrigger_Touch::Event_Trigger )
END_CLASS


/*
================
idTrigger_Touch::idTrigger_Touch
================
*/
idTrigger_Touch::idTrigger_Touch( void ) {
	clipModel = NULL;
}


/*
================
idTrigger_Touch::idTrigger_Touch
================
*/
idTrigger_Touch::~idTrigger_Touch( ) {
	if ( clipModel ) {
		delete clipModel;
		clipModel = 0;
	}
}

/*
================
idTrigger_Touch::Spawn
================
*/
void idTrigger_Touch::Spawn( void ) {
	// get the clip model
// RAVEN BEGIN
// mwhitlock: Dynamic memory consolidation
	RV_PUSH_HEAP_MEM(this);
// RAVEN END
	clipModel = new idClipModel( GetPhysics()->GetClipModel() );
// RAVEN BEGIN
// mwhitlock: Dynamic memory consolidation
	RV_POP_HEAP();
// RAVEN END
	// remove the collision model from the physics object
	GetPhysics()->SetClipModel( NULL, 1.0f );

	if ( spawnArgs.GetBool( "start_on" ) ) {
		BecomeActive( TH_THINK );
	}
	filterTeam = -1;
	idStr filterTeamStr = spawnArgs.GetString( "filterTeam" );
	if ( filterTeamStr.Size() )
	{
		if ( !idStr::Icmp( "marine", filterTeamStr.c_str() ) )
		{
			filterTeam = AITEAM_MARINE;
		}
		else if ( !idStr::Icmp( "strogg", filterTeamStr.c_str() ) )
		{
			filterTeam = AITEAM_STROGG;
		}
	}
}

/*
================
idTrigger_Touch::Save
================
*/
void idTrigger_Touch::Save( idSaveGame *savefile ) {
	savefile->WriteClipModel( clipModel );
	savefile->WriteInt( filterTeam );
}

/*
================
idTrigger_Touch::Restore
================
*/
void idTrigger_Touch::Restore( idRestoreGame *savefile ) {
	savefile->ReadClipModel( clipModel );
	savefile->ReadInt( filterTeam );
}

/*
================
idTrigger_Touch::TouchEntities
================
*/
void idTrigger_Touch::TouchEntities( void ) {
	int numClipModels, i;
	idBounds bounds;
	idClipModel *cm, *clipModelList[ MAX_GENTITIES ];

// RAVEN BEGIN
// abahr: now scriptFunction list
	if ( clipModel == NULL || !scriptFunctions.Num() ) {
// RAVEN END
		return;
	}

	bounds.FromTransformedBounds( clipModel->GetBounds(), GetBindMaster()!=NULL?GetPhysics()->GetOrigin():clipModel->GetOrigin(), GetBindMaster()!=NULL?GetPhysics()->GetAxis():clipModel->GetAxis() );
// RAVEN BEGIN
// MCG: filterTeam
	if ( filterTeam != -1 )
	{
		idActor* actor;
		// Iterate through the filter team
		for( actor = aiManager.GetAllyTeam ( (aiTeam_t)filterTeam ); actor; actor = actor->teamNode.Next() ) {
			// Skip hidden actors and actors that can't be targeted
			if( actor->fl.notarget || actor->fl.isDormant || ( actor->IsHidden ( ) && !actor->IsInVehicle() ) ) {
				continue;
			}
			if ( !bounds.IntersectsBounds ( actor->GetPhysics()->GetAbsBounds ( ) ) ) {
				continue;
			}
			cm = actor->GetPhysics()->GetClipModel();
			if ( !cm || !cm->IsTraceModel() ) {
				continue;
			}
			if ( !gameLocal.ContentsModel( this, cm->GetOrigin(), cm, cm->GetAxis(), -1,
				clipModel->GetCollisionModel(), GetBindMaster()!=NULL?GetPhysics()->GetOrigin():clipModel->GetOrigin(), GetBindMaster()!=NULL?GetPhysics()->GetAxis():clipModel->GetAxis() ) ) {
				continue;
			}
			ActivateTargets( (idEntity*)actor );

			CallScript( (idEntity*)actor );
		}
		return;
	}
// ddynerman: multiple clip worlds
	numClipModels = gameLocal.ClipModelsTouchingBounds( this, bounds, -1, clipModelList, MAX_GENTITIES );
// RAVEN END

	for ( i = 0; i < numClipModels; i++ ) {
		cm = clipModelList[ i ];

		if ( !cm->IsTraceModel() ) {
			continue;
		}

		idEntity *entity = cm->GetEntity();

		if ( !entity ) {
			continue;
		}
		
// RAVEN BEGIN
// ddynerman: multiple clip worlds
		if ( !gameLocal.ContentsModel( this, cm->GetOrigin(), cm, cm->GetAxis(), -1,
									clipModel->GetCollisionModel(), clipModel->GetOrigin(), clipModel->GetAxis() ) ) {
// RAVEN END
			continue;
		}

		ActivateTargets( entity );

// RAVEN BEGIN
// abahr: changed to be compatible with new script function utility
		CallScript( entity );
// RAVEN END
	}
}

/*
================
idTrigger_Touch::Think
================
*/
void idTrigger_Touch::Think( void ) {
	if ( thinkFlags & TH_THINK ) {
		TouchEntities();
	}
	idEntity::Think();
}

/*
================
idTrigger_Touch::Event_Trigger
================
*/
void idTrigger_Touch::Event_Trigger( idEntity *activator ) {
	if ( thinkFlags & TH_THINK ) {
		BecomeInactive( TH_THINK );
	} else {
		BecomeActive( TH_THINK );
	}
}

/*
================
idTrigger_Touch::Enable
================
*/
void idTrigger_Touch::Enable( void ) {
	BecomeActive( TH_THINK );
}

/*
================
idTrigger_Touch::Disable
================
*/
void idTrigger_Touch::Disable( void ) {
	BecomeInactive( TH_THINK );
}
