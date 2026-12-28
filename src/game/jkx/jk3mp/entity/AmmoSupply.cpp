// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../mp/Player.h"
#include "../Dispenser.h"
#include "../ExPhysics.h"
#include "AmmoSupply.h"
#include "../../mp/ai/BotHearing.h"
#include "../../mp/ItemDefinitions.h"
#include "../../vehicle/Mount.h"

CLASS_DECLARATION( idEntity, jkxAmmoSupply )
END_CLASS

void jkxAmmoSupply::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
	if ( gameLocal.isServer ) {
		ownerSlot = spawnArgs.GetInt( "supplier", "-1" );
		if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || ownerSlot < 0 || ownerSlot >= MAX_CLIENTS ) {
			PostEventMS( &EV_Remove, 0 );
			return;
		}
		velocity = spawnArgs.GetVector( "supply_velocity" );
		launched = gameLocal.time;
		nextStep = launched + jkx::EX_PHYS_STEP_MSEC;
	}
	BecomeActive( TH_THINK );
}

void jkxAmmoSupply::SpecialItemThink( ) {
	constexpr jkx::exPhysics_t pack = { 0.09f, 1.1f };
	const idBounds			   bounds( idVec3( -8, -8, 0 ), idVec3( 8, 8, 16 ) );
	const idVec3			   start = GetPhysics( )->GetOrigin( );
	trace_t					   hit;
	gameLocal.TraceBounds( this, hit, start, start, bounds, MASK_SOLID, this );
	const bool embedded = hit.fraction < 1;
	gameLocal.TraceBounds( this, hit, start, start - idVec3( 0, 0, 0.1f ), bounds, MASK_SOLID, this );
	const bool grounded = embedded || hit.fraction < 1;
	gravityPull			= jkx::GravityJK3MP( gravityPull, grounded );
	velocity.z -= gravityPull;
	if ( velocity == vec3_origin ) {
		return;
	}
	const idVec3 end = start + velocity * 0.1f;
	velocity *= 1.0f - pack.mass;
	if ( grounded && velocity.LengthSqr( ) < 1.0f ) {
		velocity.Zero( );
		return;
	}
	// Unlike severed parts, a dispenser uses G_RunExPhys without autoKill.
	if ( embedded ) {
		return;
	}
	gameLocal.TraceBounds( this, hit, start, end, bounds, MASK_SOLID, this );
	SetOrigin( hit.endpos );
	if ( hit.fraction < 1 ) {
		jkx::ImpactJK3MP( pack, hit.c.normal, velocity, gravityPull );
	}
}

bool jkxAmmoSupply::TouchItem( ) {
	// The pack is server-only for pickup. Touch_Item exempts the owner
	// briefly but does not check team membership.
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( !entity || entity->GetInstance( ) != GetInstance( ) || !entity->IsType( jkxMultiplayerPlayer::Type ) ) {
			continue;
		}
		jkxMultiplayerPlayer &player = *static_cast<jkxMultiplayerPlayer *>( entity );
		const idVec3 delta = player.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 ) - GetPhysics( )->GetOrigin( );
		if ( player.noclip ||
			 !jkx::TouchSupplyJK3MP( i == ownerSlot, gameLocal.time - launched, delta.x, delta.y, delta.z ) ||
			 !player.PickupArenaItem( spawnArgs ) ) {
			continue;
		}
		jkx::BotPickupSoundMP( i, jkx::arenaItemType_t::AMMO );
		const char *sound = spawnArgs.GetString( "snd_acquire" );
		if ( *sound ) {
			player.StartSoundShader( declManager->FindSound( sound, false ), SND_CHANNEL_ITEM, 0, true, NULL );
		}
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_AMMO_SUPPLY slot=%d owner=%d age=%d\n", i, ownerSlot, gameLocal.time - launched );
		}
		return true;
	}
	// Vehicle entities follow player slots. Use the same asymmetric item reach
	// at the mount origin, even when the walker hull extends far beyond it.
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idEntity	*nearby[ MAX_GENTITIES ];
	const int	 count =
		gameLocal.EntitiesTouchingBounds( this, idBounds( origin ).Expand( 50 ), MASK_ALL, nearby, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		if ( !nearby[ i ]->IsType( jkxMount::Type ) || nearby[ i ]->GetInstance( ) != GetInstance( ) ) {
			continue;
		}
		jkxMount &mount = *static_cast<jkxMount *>( nearby[ i ] );
		if ( mount.GetGameTitle( ) != jkx::GAME_JK3 || !mount.ConfiguredWalker( ) ) {
			continue;
		}
		const idVec3 delta = mount.GetPhysics( )->GetOrigin( ) - origin;
		const int	 gain  = jkx::WalkerSupplyGainJK3MP( mount.health, mount.MaxHealth( ) );
		if ( gain && jkx::TouchSupplyJK3MP( false, gameLocal.time - launched, delta.x, delta.y, delta.z ) ) {
			mount.health += gain;
			return true;
		}
	}
	return false;
}

void jkxAmmoSupply::Think( ) {
	if ( !gameLocal.isServer ) {
		return;
	}
	if ( gameLocal.time >= nextStep ) {
		if ( gameLocal.time - launched > jkx::TOSSED_ITEM_STAY_PERIOD ) {
			PostEventMS( &EV_Remove, 0 );
			return;
		}
		nextStep = gameLocal.time + jkx::EX_PHYS_STEP_MSEC;
		SpecialItemThink( );
	}
	if ( TouchItem( ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	Present( );
}

void jkxAmmoSupply::WriteToSnapshot( idBitMsgDelta &msg ) const {
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( GetPhysics( )->GetOrigin( )[ i ] );
	}
}

void jkxAmmoSupply::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	idVec3 position;
	for ( int i = 0; i < 3; ++i ) {
		position[ i ] = msg.ReadFloat( );
	}
	if ( !msg.IsReadOverflowed( ) ) {
		// ET_ITEM goes through CG_Item. The EF_CLIENTSMOOTH branch in
		// CG_General does not apply to a thrown ammo pack.
		SetOrigin( position );
	}
}

void jkxAmmoSupply::ClientPredictionThink( ) {
	Present( );
}
