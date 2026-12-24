#include "Teleporter.h"
#include "TargetActions.h"
#include "../ai/NPC.h"
#include "../sp/Score.h"
#include "../sp/camera/Interface.h"
#include "../sp/Inventory.h"
#include "../sp/Commands.h"

namespace jkx {
static void UseMovementTargetSP( const idDict &args, idEntity *actor, bool gravity ) {
	const movementTarget_t effect =
		MovementTargetSP( gravity, args.GetInt( "source_spawnflags" ), actor && actor->IsType( idActor::Type ) );
	if ( effect == movementTarget_t::WORLD ) {
		g_gravity.SetFloat( args.GetFloat( "gravity" ) );
	} else if ( effect == movementTarget_t::ACTOR ) {
		if ( gravity ) {
			// Raven's SVF_CUSTOM_GRAVITY sticks even when the new value equals world gravity.
			const float value = idMath::Floor( args.GetFloat( "gravity" ) );
			actor->spawnArgs.SetFloat( "target_gravity", value );
			actor->GetPhysics( )->SetGravity( idVec3( 0, 0, -value ) );
		} else {
			actor->spawnArgs.SetInt( "target_friction", args.GetInt( "friction" ) );
		}
	}
}

bool CanGiveItemSP( idActor &actor, const idItem &item, int flags ) {
	if ( !PickupActorSP( actor ) ) {
		return false;
	}
	const int now = gameLocal.time;
	const gameTitle_t title = actor.GetGameTitle( );
	const char		 *team	= item.spawnArgs.GetString( "source_team" );
	if ( title == GAME_JK3 && *team ) {
		if ( !idStr::Icmpn( team, "TEAM_", 5 ) ) {
			team += 5;
		}
		const char *expected = actor.team == TEAM_MARINE ? "player" : actor.team == TEAM_STROGG ? "enemy" : "neutral";
		if ( idStr::Icmp( expected, team ) ) {
			return false;
		}
	}
	const campaignControl_t control	  = CampaignControl( GameVariant( title, false ), actor.health, false, now,
														 actor.spawnArgs.GetInt( "force_grip_until" ),
														 actor.spawnArgs.GetInt( "force_drain_grabbed" ) );
	const idAnimBlend	   &legs	  = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const char *clip = legs.AnimFullName( );
	const int remaining = legs.GetEndTime( ) - now;
	// PM_InKnockDown also covers get-ups. Touch_Item deliberately allows those.
	const bool down = !idStr::Icmpn( clip, "BOTH_KNOCKDOWN", 14 ) ||
					  ( title == GAME_JK3 &&
						( !idStr::Icmp( clip, "BOTH_RELEASED" ) ||
						  ( remaining < 550 && !idStr::Icmp( clip, "BOTH_LK_DL_ST_T_SB_1_L" ) ) ||
						  ( remaining < 300 && !idStr::Icmp( clip, "BOTH_PLAYER_PA_3_FLY" ) ) ) );
	if ( !actor.IsType( idPlayer::Type ) ) {
		return !control.held && !down && now >= actor.spawnArgs.GetInt( "damageMoveUntil" ) &&
			   now >= actor.spawnArgs.GetInt( "dodgeMoveUntil" );
	}
	idPlayer			   &client	= static_cast<idPlayer &>( actor );
	const idPhysics_Player *physics = static_cast<idPhysics_Player *>( client.GetPlayerPhysics( ) );
	return TargetGivePlayerSP( title, flags, ( client.usercmd.buttons & BUTTON_USE ) != 0, physics->GetMovementTime( ),
							   control.held, down );
}

static void UseTargetGive( const idStr &target, int instance, idEntity *activator ) {
	idEntityPtr<idEntity> user( activator );
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL && user.GetEntity( ); ++i ) {
		idEntity *other = gameLocal.entities[ i ];
		if ( !other || !other->IsType( idItem::Type ) || other->GetInstance( ) != instance ||
			 idStr::Icmp( target, other->spawnArgs.GetString( "source_targetname" ) ) ) {
			continue;
		}
		idItem *item = static_cast<idItem *>( other );
		idEntityPtr<idItem> pickup( item );
		// Use_Target_Give runs the ordinary pickup even for an unlinked item.
		// Suppress the pickup's timer before it can notify bots of a respawn.
		item->spawnArgs.SetBool( "no_respawn", true );
		bool	  granted = false;
		const int flags = item->spawnArgs.GetInt( "spawnflags", item->spawnArgs.GetString( "source_spawnflags", "0" ) );
		if ( activator->health > 0 && TargetGiveVisible( gameLocal.isMultiplayer, item->IsHidden( ), item->pickedUp ) &&
			 ( gameLocal.isMultiplayer || CanGiveItemSP( *static_cast<idActor *>( activator ), *item, flags ) ) ) {
			if ( activator->IsType( idPlayer::Type ) ) {
				if ( !gameLocal.isMultiplayer ) {
					item->Show( );
				}
				granted = item->Pickup( static_cast<idPlayer *>( activator ) );
			} else if ( !gameLocal.isMultiplayer && activator->IsType( jkxNPC::Type ) ) {
				granted = static_cast<jkxNPC *>( activator )->PickupTargetItem( *item, flags );
			}
		}
		// Raven unlinks the item even if the activator couldn't carry it.
		if ( pickup.GetEntity( ) ) {
			item->CancelEvents( &EV_RespawnItem );
			item->Hide( );
			item->GetPhysics( )->SetContents( 0 );
			if ( granted && !gameLocal.isMultiplayer ) {
				// Raven frees the pickup after its targets run. Retire the name
				// immediately so another use cannot find it before Q4 removes it.
				item->spawnArgs.Delete( "source_targetname" );
				item->PostEventMS( &EV_Remove, 0 );
			}
		}
	}
}

static void UseTargetScore( idEntity *activator, int count ) {
	const int score = TargetScore( count );
	if ( !gameLocal.isMultiplayer ) {
		AddScore( activator, score );
		return;
	}
	if ( !activator || !activator->IsType( idPlayer::Type ) || !gameLocal.mpGame.GetGameState( ) ) {
		return;
	}
	const mpGameState_t state = gameLocal.mpGame.GetGameState( )->GetMPGameState( );
	if ( state == WARMUP || state == COUNTDOWN ) {
		return;
	}
	idPlayer *player = static_cast<idPlayer *>( activator );
	if ( gameLocal.IsFlagGameType( ) ) {
		gameLocal.mpGame.AddPlayerTeamScore( player, score );
	} else {
		gameLocal.mpGame.AddPlayerScore( player, score );
	}
	// GT_TEAM is the only mode where AddScore also moves the team total.
	if ( gameLocal.gameType == GAME_TDM ) {
		gameLocal.mpGame.AddTeamScore( player->team, score );
	}
	gameLocal.mpGame.UpdatePlayerRanks( );
}

void UseTargetPrint( idEntity *activator, const char *message, int flags, int instance ) {
	if ( !message[ 0 ] ) {
		return;
	}
	const bool player = activator && activator->IsType( idPlayer::Type );
	if ( !gameLocal.isMultiplayer ) {
		if ( player && activator == gameLocal.GetLocalPlayer( ) && !CenterPrintSP( message ) ) {
			gameLocal.GetLocalPlayer( )->playerView.ShowTargetNotice( common->GetLocalizedString( message ) );
		}
		return;
	}
	// One header byte, a terminator and 37 bits of center-print parameters.
	idStr payload = message;
	payload.CapLength( MAX_GAME_MESSAGE_SIZE - 7 );
	// Academy NPCs have a client record but no network slot. A private
	// print to one of them must not fall through to a team or broadcast.
	const bool npc = gameLocal.GameVariant( ) == gameVariant_t::JK3MP && activator && activator->IsType( jkxNPC::Type );
	const printAudience_t audience = PrintAudience( true, player || npc, flags );
	if ( audience == printAudience_t::PRIVATE ) {
		if ( player && activator->entityNumber >= 0 && activator->entityNumber < gameLocal.numClients &&
			 activator->GetInstance( ) == instance ) {
			gameLocal.mpGame.CenterPrint( activator->entityNumber, payload );
		}
		return;
	}
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( !entity || !entity->IsType( idPlayer::Type ) || entity->GetInstance( ) != instance ) {
			continue;
		}
		const idPlayer	 *recipient = static_cast<const idPlayer *>( entity );
		const printTeam_t team		= recipient->team == TEAM_MARINE   ? printTeam_t::RED
									  : recipient->team == TEAM_STROGG ? printTeam_t::BLUE
																	   : printTeam_t::NONE;
		if ( audience == printAudience_t::ALL ||
			 TeamCommandRecipientMP( flags, team, gameLocal.mpGame.IsInGame( i ), gameLocal.IsTeamGame( ),
									 recipient->wantSpectate ) ) {
			gameLocal.mpGame.CenterPrint( i, payload );
		}
	}
}

static void TargetKillUse( idEntity *activator, int flags ) {
	if ( !activator ) {
		return;
	}
	const targetKill_t kill = TargetKill( gameLocal.isMultiplayer, flags );
	const char *damage = "damage_target_kill";
	if ( kill == targetKill_t::TELEFRAG ) {
		damage = "damage_target_telefrag";
	} else if ( kill == targetKill_t::FALL ) {
		damage = "damage_target_fall";
	} else if ( kill == targetKill_t::SHOCK ) {
		damage = "damage_target_electrocute";
	}
	idEntityPtr<idEntity> victim( activator );
	activator->Damage( NULL, NULL, vec3_origin, damage, 1.0f, INVALID_JOINT );
	if ( !victim.GetEntity( ) ) {
		return;
	}
	if ( kill == targetKill_t::FALL && activator == gameLocal.GetLocalPlayer( ) && activator->health <= 0 ) {
		gameLocal.GetLocalPlayer( )->playerView.Fade( colorBlack, 10000 );
	} else if ( kill == targetKill_t::SHOCK && activator->IsType( idActor::Type ) ) {
		activator->spawnArgs.SetInt( "shockedUntil", gameLocal.time + 4000 );
	}
}
} // namespace jkx

void jkxWorldTarget::UseAction( const char *type, idEntity *activator ) {
	idEntityPtr<idEntity> user( activator );
	if ( !gameLocal.isMultiplayer &&
		 ( !idStr::Icmp( type, "target_gravity_change" ) || !idStr::Icmp( type, "target_friction_change" ) ) ) {
		if ( UseBehavior( ) ) {
			jkx::UseMovementTargetSP( spawnArgs, user.GetEntity( ), !idStr::Icmp( type, "target_gravity_change" ) );
		}
	} else if ( !idStr::Icmp( type, "target_teleporter" ) ) {
		if ( activator && activator->IsType( idActor::Type ) && UseBehavior( ) ) {
			jkxTeleporter::Use( *this, user.GetEntity( ) );
		}
	} else if ( !idStr::Icmp( type, "target_give" ) ) {
		if ( activator && activator->IsType( idActor::Type ) && spawnArgs.GetString( "source_target" )[ 0 ] &&
			 ( gameLocal.isMultiplayer || UseBehavior( ) ) ) {
			const idStr target = spawnArgs.GetString( "source_target" );
			jkx::UseTargetGive( target, GetInstance( ), user.GetEntity( ) );
		}
	} else if ( !idStr::Icmp( type, "target_score" ) ) {
		if ( gameLocal.isMultiplayer || UseBehavior( ) ) {
			jkx::UseTargetScore( user.GetEntity( ), spawnArgs.GetInt( "count" ) );
		}
	} else if ( !idStr::Icmp( type, "target_print" ) ) {
		int deadline = spawnArgs.GetInt( "print_deadline" );
		const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
		if ( !jkx::TargetPrintDue( variant, gameLocal.time, spawnArgs.GetFloat( "wait" ), deadline ) ) {
			return;
		}
		spawnArgs.SetInt( "print_deadline", deadline );
		if ( UseBehavior( ) ) {
			const char *message = spawnArgs.GetString( "message" );
			if ( jkx::TargetPrintPackage( variant, message ) ) {
				// Send the native string ID, never the server's translation.
				const idDict *table = gameLocal.FindEntityDefDict( "jk3/hud/server", false );
				if ( table ) {
					message = table->GetString( message + 1, message );
				}
			}
			jkx::UseTargetPrint( user.GetEntity( ), message, spawnArgs.GetInt( "source_spawnflags" ), GetInstance( ) );
		}
	} else if ( !idStr::Icmp( type, "target_kill" ) && UseBehavior( ) ) {
		jkx::TargetKillUse( user.GetEntity( ), spawnArgs.GetInt( "source_spawnflags" ) );
	}
}
