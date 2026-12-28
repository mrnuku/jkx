// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Weapon.h"
#include "WeaponConcussion.h"
#include "../../mp/Player.h"

CLASS_DECLARATION( jkxWeapon, jkxWeaponConcussion )
END_CLASS

void jkxWeaponConcussion::ProcessTrigger( bool altFire ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( owner->GetGameTitle( ), gameLocal.isMultiplayer );
	const bool				 arena	 = variant == jkx::gameVariant_t::JK3MP;
	if ( !arena && variant != jkx::gameVariant_t::JK3SP ) {
		return;
	}
	const int previous = nextAttackTime;
	jkxWeapon::ProcessTrigger( altFire );
	if ( nextAttackTime == previous ||
		 ( arena && ( !altFire || ( gameLocal.isClient && !owner->IsLocalClient( ) ) ) ) ) {
		return;
	}
	if ( arena && owner->IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer *>( owner )->ConcussionImpulseJK3MP( );
	} else if ( !arena ) {
		idPhysics_Player *physics = static_cast<idPhysics_Player *>( owner->GetPlayerPhysics( ) );
		if ( altFire ) {
			physics->SetLinearVelocity( physics->GetLinearVelocity( ) - owner->viewAngles.ToForward( ) * 200.0f );
		}
		physics->SetKnockBack( altFire ? ( owner->IsCrouching( ) ? 100 : 250 ) : 300, true );
	}
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "CONCUSSION alt=%d ammo=%d delay=%d\n", int( altFire ), AmmoAvailable( ),
						  nextAttackTime - gameLocal.time );
	}
}
