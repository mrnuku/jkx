// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "ArenaRelic.h"
#include "ArenaSpecial.h"
#include "Player.h"
#include "RelicPolicy.h"
#include "HolocronGlow.h"
#include "ObjectTrajectory.h"
#include "../weapon/SaberPulse.h"

CLASS_DECLARATION( idItem, jkxArenaRelic )
END_CLASS

static idCVar g_maxHolocronCarry( "g_maxHolocronCarry", "3", CVAR_GAME | CVAR_INTEGER | CVAR_SERVERINFO | CVAR_MAPLATCH,
								  "Maximum held holocrons (zero for unlimited)", 0, 18 );

jkxArenaRelic::~jkxArenaRelic( ) {
	FreeModelDef( );
}

void jkxArenaRelic::ClearHolocronMP( ) {
	if ( glowHandle >= 0 ) {
		gameRenderWorld->FreeEntityDef( glowHandle );
		glowHandle = -1;
	}
	if ( shellHandle >= 0 ) {
		gameRenderWorld->FreeEntityDef( shellHandle );
		shellHandle = -1;
	}
}

void jkxArenaRelic::FreeModelDef( ) {
	jkx::ClearSaberPulse( masterPulse );
	ClearHolocronMP( );
	idItem::FreeModelDef( );
}

void jkxArenaRelic::Present( ) {
	idItem::Present( );
	if ( !gameLocal.isNewFrame || power >= jkx::forceLoadout_t::Count || IsHidden( ) || modelDefHandle < 0 ||
		 !renderEntity.hModel || gameLocal.localClientNum < 0 ) {
		return;
	}
	if ( power < 0 ) {
		// In Jedi Master the loose weapon always glows. CG_General adds
		// the depth-hacked Sight pass instead of a guiding hand.
		idPlayer *viewer = gameLocal.GetLocalPlayer( );
		if ( !viewer || viewer->GetInstance( ) != GetInstance( ) || !jkx::JediMasterMP( ) ) {
			jkx::ClearSaberPulse( masterPulse );
			return;
		}
		const char *material =
			GetGameTitle( ) == jkx::GAME_JK3 ? "jk3/deployables/sightbubble" : "jk2/deployables/sightbubble";
		jkx::PresentSaberPulse( masterPulse, renderEntity, *viewer, true, NULL,
								declManager->FindMaterial( material, false ) );
		return;
	}
	// CG_General submits the original pickup first. Only the alignment
	// shell grows and moves down, leaving the pickup trigger untouched.
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !viewer || viewer->GetInstance( ) != GetInstance( ) || fl.networkStale || !jkx::HolocronMP( ) ) {
		ClearHolocronMP( );
		return;
	}
	const char *material = GetGameTitle( ) == jkx::GAME_JK3 ? "jk3/items/solidWhite_cull" : "jk2/items/solidWhite_cull";
	renderEntity_t tint	 = renderEntity;
	tint.customShader	 = declManager->FindMaterial( material, false );
	if ( !tint.customShader ) {
		ClearHolocronMP( );
		return;
	}
	tint.noShadow = true;
	tint.origin.z -= 2.0f;
	const int	channels = jkx::OrbitGlowMP( power );
	const float pulse	 = int( ( idMath::Sin( gameLocal.time * 0.005f ) * 0.08f + 0.1f ) * 255.0f ) / 255.0f;
	for ( int i = 0; i < 3; ++i ) {
		tint.axis[ i ] *= 1.1f;
		tint.shaderParms[ SHADERPARM_RED + i ] = ( channels & ( 1 << i ) ) ? pulse : 0.0f;
	}
	if ( shellHandle < 0 ) {
		shellHandle = gameRenderWorld->AddEntityDef( &tint );
	} else {
		gameRenderWorld->UpdateEntityDef( shellHandle, &tint );
	}
	jkx::PresentHolocronGlowMP( glowHandle, power, false, GetGameTitle( ) == jkx::GAME_JK3 ? "jk3" : "jk2", tint,
								viewer->GetRenderView( ) );
}

void jkxArenaRelic::RestoreItemPose( ) {
	BindPickupPose( pose, spawnArgs.GetString( "pose_relic", spawnArgs.GetString( "model" ) ) );
}

void jkxArenaRelic::Spawn( ) {
	power = spawnArgs.GetInt( "arena_power", "-1" );
	CancelEvents( &EV_SetGravity );
	RestoreItemPose( );
	spin = power >= 0;
	home = GetPhysics( )->GetOrigin( );
	GetPhysics( )->SetGravity( jkx::TrajectoryGravity( gameLocal.GameVariant( ), gameLocal.GetGravity( ) ) );
	static_cast<rvPhysics_Particle *>( GetPhysics( ) )->SetBouncyness( 0.5f, true );
	if ( power >= 0 ) {
		idBounds bounds( vec3_origin );
		bounds.ExpandSelf( 8.0f );
		// SP_misc_holocron leaves the top of the trace at the authored height.
		bounds[ 1 ].z -= 0.1f;
		home.z += 0.1f;
		trace_t trace;
		gameLocal.TraceBounds( this, trace, home, home - idVec3( 0, 0, 4096 ), bounds, MASK_SOLID, this );
		if ( trace.fraction == 0.0f &&
			 gameLocal.Contents( this, home, GetPhysics( )->GetClipModel( ), mat3_identity, MASK_SOLID, this ) ) {
			gameLocal.Warning( "Holocron %s starts in solid at %s", name.c_str( ), home.ToString( ) );
			Hide( );
			if ( gameLocal.isServer ) {
				PostEventMS( &EV_Remove, 0 );
			}
			return;
		}
		home = trace.endpos;
	}
	ResetRelic( );
}

void jkxArenaRelic::ResetRelic( ) {
	carrier	   = NULL;
	held	   = false;
	returnTime = 0;
	SetOrigin( home );
	GetPhysics( )->SetLinearVelocity( vec3_origin );
	if ( power >= 0 ) {
		GetPhysics( )->PutToRest( );
	}
	Show( );
	UpdateTrigger( );
	BecomeActive( TH_THINK );
}

static float HolocronKickMP( ) {
	const bool positive = gameLocal.random.RandomInt( 10 ) < 4;
	const int  speed	= 151 + gameLocal.random.RandomInt( 100 );
	return positive ? speed : -speed;
}

void jkxArenaRelic::DropRelic( idPlayer &player, idPlayer *killer, bool death ) {
	if ( power < 0 && ( !killer || killer == &player ) ) {
		ResetRelic( );
		return;
	}
	idVec3 start = player.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	idVec3 velocity;
	if ( power < 0 ) {
		const jkx::saberFlight_t &flight = static_cast<jkxMultiplayerPlayer &>( player ).SaberFlight( );
		if ( flight.rank ) {
			start	 = flight.position;
			velocity = flight.velocity;
		} else {
			velocity = killer->GetPhysics( )->GetOrigin( ) - player.GetPhysics( )->GetOrigin( );
			velocity.Normalize( );
			velocity *= 256;
			velocity.z = 256;
		}
	} else {
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_RELIC event=drop slot=%d power=%d\n", player.entityNumber, power );
		}
		velocity.x = HolocronKickMP( );
		velocity.y = HolocronKickMP( );
		velocity.z = 151 + gameLocal.random.RandomInt( 100 );
		if ( !death ) {
			static_cast<jkxMultiplayerPlayer &>( player ).HolocronTouchMP( ).Replaced( gameLocal.GetSpawnId( this ),
																					   gameLocal.time );
		}
	}
	carrier	   = NULL;
	held	   = false;
	returnTime = jkx::RelicReturnTimeMP( power, gameLocal.time );
	SetOrigin( start );
	GetPhysics( )->SetLinearVelocity( velocity );
	Show( );
	UpdateTrigger( );
	BecomeActive( TH_THINK );
}

bool jkxArenaRelic::Pickup( idPlayer *player ) {
	if ( !gameLocal.isServer || held || IsHidden( ) || !player || !player->IsType( jkxMultiplayerPlayer::Type ) ||
		 player->health <= 0 || player->spectating || player->wantSpectate ||
		 player->GetInstance( ) != GetInstance( ) ) {
		return false;
	}
	jkxMultiplayerPlayer &owner = *static_cast<jkxMultiplayerPlayer *>( player );
	if ( power < 0 ) {
		if ( !jkx::JediMasterMP( ) || !owner.TakeMasterSaberMP( ) ) {
			return false;
		}
	} else {
		const jkx::holocronTouchMP_t &touch = owner.HolocronTouchMP( );
		int mask = owner.HolocronsMP( );
		if ( !jkx::HolocronMP( ) || !jkx::CanTakeHolocronMP( mask, power, touch.spawnId == gameLocal.GetSpawnId( this ),
															 touch.until, gameLocal.time ) ) {
			return false;
		}
		// The cvar holds the operator's next-map request. HolocronTouch
		// must see the same published cap as current Force regeneration.
		const int limit = gameLocal.serverInfo.GetInt( "g_maxHolocronCarry", "3" );
		if ( jkx::ReplaceHolocronMP( mask, limit ) ) {
			jkxArenaRelic *first = NULL;
			for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
				if ( !ent->IsType( Type ) ) {
					continue;
				}
				jkxArenaRelic *item = static_cast<jkxArenaRelic *>( ent );
				if ( item->power >= 0 && item->carrier.GetEntity( ) == player &&
					 ( !first ||
					   jkx::OlderHolocronMP( item->acquired, item->power, first->acquired, first->power ) ) ) {
					first = item;
				}
			}
			if ( !first ) {
				return false;
			}
			mask &= ~( 1 << first->power );
			first->DropRelic( owner, NULL, false );
		}
		owner.SetHolocronsMP( mask | ( 1 << power ), power );
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_RELIC event=take slot=%d power=%d\n", player->entityNumber, power );
		}
	}
	held	   = true;
	acquired   = gameLocal.time;
	carrier	   = player;
	returnTime = 0;
	GetPhysics( )->PutToRest( );
	StartSound( "snd_acquire", SND_CHANNEL_ITEM, 0, true, NULL );
	Hide( );
	BecomeActive( TH_THINK );
	return true;
}

void jkxArenaRelic::Release( idPlayer &player, idPlayer *killer, bool death ) {
	if ( !gameLocal.isServer || !player.IsType( jkxMultiplayerPlayer::Type ) ||
		 ( !jkx::HolocronMP( ) && !jkx::JediMasterMP( ) ) ) {
		return;
	}
	jkxMultiplayerPlayer &owner = static_cast<jkxMultiplayerPlayer &>( player );
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent->IsType( Type ) ) {
			jkxArenaRelic *item = static_cast<jkxArenaRelic *>( ent );
			if ( item->carrier.GetEntity( ) == &owner ) {
				if ( death ) {
					item->DropRelic( player, killer, true );
				} else {
					item->ResetRelic( );
				}
			}
		}
	}
	if ( owner.IsJediMasterMP( ) ) {
		owner.ReleaseMasterSaberMP( death );
	}
	if ( owner.HolocronsMP( ) ) {
		owner.SetHolocronsMP( 0 );
	}
}

void jkxArenaRelic::Think( ) {
	if ( gameLocal.isServer && held ) {
		idPlayer *owner = carrier.GetEntity( );
		if ( !owner ) {
			ResetRelic( );
		} else if ( jkx::ReturnHolocronMP( power, static_cast<jkxMultiplayerPlayer *>( owner )->FallingToDeath( ),
										   owner->health > 0 ) ) {
			// A living carrier entering the death fade returns the items home.
			// Waiting for the kill would throw them into the pit instead.
			Release( *owner, NULL, false );
		} else if ( owner->spectating || owner->wantSpectate || owner->health <= 0 ) {
			Release( *owner, NULL, owner->health <= 0 );
		}
	}
	if ( gameLocal.isServer && returnTime && gameLocal.time > returnTime ) {
		ResetRelic( );
	}
	if ( !IsHidden( ) ) {
		RunPhysics( );
		UpdateTrigger( );
		Present( );
	}
}

void jkxArenaRelic::ThinkMatchPaused( int deltaMsec ) {
	idItem::ThinkMatchPaused( deltaMsec );
	if ( returnTime ) {
		returnTime += deltaMsec;
	}
}

void jkxArenaRelic::EnsureMasterSaber( int instance ) {
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || !jkx::JediMasterMP( ) ) {
		return;
	}
	// OpenJK G_InitGame supplies the missing start on Academy FFA maps.
	idList<idEntity *> starts;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent->GetInstance( ) != instance ) {
			continue;
		}
		if ( ent->IsType( Type ) && static_cast<jkxArenaRelic *>( ent )->power < 0 ) {
			return;
		}
		if ( ent->IsType( idPlayerStart::Type ) &&
			 !idStr::Icmp( ent->GetEntityDefName( ), "info_player_deathmatch" ) ) {
			starts.Append( ent );
		}
	}
	if ( !starts.Num( ) ) {
		gameLocal.Warning( "No deathmatch start for master saber" );
		return;
	}
	idDict args;
	args.SetVector( "origin", starts[ gameLocal.random.RandomInt( starts.Num( ) ) ]->GetPhysics( )->GetOrigin( ) );
	args.SetInt( "instance", instance );
	gameLocal.SpawnEntityDef( "arena_master_jk3", &args );
}
