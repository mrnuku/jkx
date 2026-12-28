// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../GameTitle.h"
#include "Rack.h"

static const idEventDef EV_RackGoods( "<spawnRackGoods>", NULL );

CLASS_DECLARATION( idEntity, jkxRack )
EVENT( EV_RackGoods, jkxRack::SpawnRackGoods )
END_CLASS

void jkxRack::Spawn( ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	if ( spawnArgs.GetBool( "gun_rack" ) ) {
		GetPhysics( )->SetContents( CONTENTS_SOLID );
		SpawnRackGoods( );
	} else {
		// Raven keeps the ammo shelf out of use traces so the player can reach through it.
		GetPhysics( )->SetContents( CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP | CONTENTS_LARGESHOTCLIP );
		PostEventMS( &EV_RackGoods, 100 );
	}
}

void jkxRack::SpawnRackGoods( ) {
	float side = 0;
	for ( int i = 0; i < 6; ++i ) {
		const char *type = spawnArgs.GetString( va( "def_goods%d", i ) );
		if ( !*type ) {
			break;
		}
		const idVec3 pose	= spawnArgs.GetVector( va( "rack_pose%d", i ) );
		float		 offset = pose.x;
		if ( spawnArgs.GetBool( "gun_rack" ) ) {
			offset += gameLocal.random.CRandomFloat( ) * 2;
		} else if ( pose.z ) {
			// The medpac goes opposite the gun when both occupy the upper shelf.
			if ( !side ) {
				side = gameLocal.random.RandomFloat( ) > 0.5f ? -1.0f : 1.0f;
			}
			offset = side * ( 4 + gameLocal.random.RandomFloat( ) * ( pose.z == 1 ? 6 : 4 ) );
			side   = -side;
		}
		GunRackAddItem( i, type, pose, offset );
	}
}

void jkxRack::GunRackAddItem( int slot, const char *type, const idVec3 &pose, float side ) {
	const idDict *definition = gameLocal.FindEntityDefDict( type, false );
	if ( !definition || !*definition->GetString( "rack_stat" ) ) {
		gameLocal.Warning( "Missing rack goods definition %s on %s", type, name.c_str( ) );
		return;
	}
	const bool	 weapon = pose.z == 1;
	const idVec3 source = spawnArgs.GetVector( "rack_angles" );
	idAngles	 angles( source.x, source.y, source.z );
	const idMat3 axis	 = angles.ToMat3( );
	const float	 forward = gameLocal.random.CRandomFloat( ) * ( weapon ? 2 : 0.5f );
	idVec3		 origin	 = GetPhysics( )->GetOrigin( ) + axis[ 0 ] * forward - axis[ 1 ] * side;
	origin.z += pose.y;
	if ( weapon ) {
		angles.pitch += -75 + gameLocal.random.CRandomFloat( ) * 4;
		angles.yaw += 180 + gameLocal.random.CRandomFloat( ) * 14;
		angles.roll += gameLocal.random.CRandomFloat( ) * 4;
	} else {
		angles.yaw += 90 + gameLocal.random.CRandomFloat( ) * 4;
	}
	idDict args;
	args.Set( "classname", type );
	args.Set( "title", jkx::GameTitleName( GetGameTitle( ) ) );
	args.Set( "name", va( "q3_rack_item_%d_%d", spawnArgs.GetInt( "q3_source_entity" ), slot ) );
	args.SetInt( "rack_parent", spawnArgs.GetInt( "q3_source_entity" ) );
	args.SetVector( "origin", origin );
	args.SetMatrix( "rotation", angles.ToMat3( ) );
	const idVec3 amounts = definition->GetVector( "rack_amounts" );
	args.SetInt( definition->GetString( "rack_stat" ),
				 int( amounts[ idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) ] ) );
	if ( !gameLocal.SpawnEntityDef( args ) ) {
		gameLocal.Warning( "Failed to spawn %s on %s", type, name.c_str( ) );
	}
}
