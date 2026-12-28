// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "ArenaTurretHead.h"
#include "ArenaTurret.h"

CLASS_DECLARATION( idEntity, jkxArenaTurretHead )
END_CLASS

void jkxArenaTurretHead::Spawn( ) {
	if ( !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 ) {
		if ( !gameLocal.isClient ) {
			PostEventMS( &EV_Remove, 0 );
		}
		return;
	}
	GetPhysics( )->SetAxis( mat3_identity );
	GetPhysics( )->SetClipBox( idBounds( idVec3( -48, -48, 0 ), idVec3( 48, 48, 16 ) ), 1 );
	GetPhysics( )->SetContents( CONTENTS_BODY );
	// The converter emits the base immediately before the top. Pair their
	// clip models so acquisition traces cannot hit the other half.
	idEntity *base = gameLocal.FindEntity( spawnArgs.GetString( "turret_base" ) );
	if ( base && base->IsType( jkxArenaTurret::Type ) && base->GetInstance( ) == GetInstance( ) ) {
		GetPhysics( )->GetClipModel( )->SetOwner( base );
		health = base->health;
		spawnArgs.SetInt( "teamnodmg", base->spawnArgs.GetInt( "teamnodmg" ) );
		const idVec3 angles = spawnArgs.GetVector( "source_angles" );
		pose.Set( angles.x, angles.y, angles.z );
		UpdateVisuals( );
	}
	fl.takedamage = true;
}

void jkxArenaTurretHead::SetPose( const idAngles &angles, int currentHealth ) {
	if ( fl.takedamage && currentHealth <= 0 ) {
		fl.takedamage = false;
		SetModel( spawnArgs.GetString( "model2" ) );
	}
	health = currentHealth;
	pose   = angles;
	UpdateVisuals( );
	Present( );
}

bool jkxArenaTurretHead::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	origin = vec3_origin;
	axis   = pose.ToMat3( );
	return true;
}

void jkxArenaTurretHead::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
								 float damageScale, int location ) {
	idEntity *base = gameLocal.FindEntity( spawnArgs.GetString( "turret_base" ) );
	if ( base && base->IsType( jkxArenaTurret::Type ) && base->GetInstance( ) == GetInstance( ) ) {
		base->Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	}
}
