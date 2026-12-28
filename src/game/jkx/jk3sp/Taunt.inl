// Copyright (C) 2026 JKX
#include "../jk3/gamesys/Taunt.h"
#include "../weapon/HiltAnimation.h"
#include "weapon/SaberCombat.h"

void idPlayer::SetTauntAnimJK3( jkx::taunt_t taunt ) {
	if ( gameLocal.inCinematic || health <= 0 || IsInVehicle( ) || spectating || !spawnArgs.GetBool( "player_body" ) ||
		 !animator.ModelDef( ) || jkxSaberMoveController::IsPaired( this ) ) {
		return;
	}
	const int now = gameLocal.time;
	if ( !jkx::ReadAnimationHold( spawnArgs ).Pending( now ).Done( ) || now < spawnArgs.GetInt( "roll_until" ) ||
		 now < spawnArgs.GetInt( "force_weapon_until" ) || *spawnArgs.GetString( "force_pose_active" ) ||
		 ( weapon && ( weapon->nextAttackTime > now || weapon->IsReloading( ) ) ) ) {
		return;
	}
	jkxWeaponSaber *saber = weaponEnabled && !hiddenWeapon && weapon && weapon->IsType( jkxWeaponSaber::Type )
								? static_cast<jkxWeaponSaber *>( weapon )
								: NULL;
	if ( saber && saber->HeldMoves( ).Committed( ) ) {
		return;
	}
	const jkx::tauntAnim_t pose = jkx::PlayerHiltGesture(
		*this, taunt, saber != NULL, jkx::TauntAnimJK3( taunt, saber != NULL, jkx::SaberStyleJK3( *this ) ) );
	if ( !pose.clip || !animator.GetAnim( pose.clip ) ) {
		return;
	}
	// G_SetTauntAnim changes blade state before checking the ground. A
	// gesture is not a request to equip a saber in place of a firearm.
	if ( saber && pose.blades && !saber->SetSaberActive( pose.blades > 0 ) ) {
		return;
	}
	if ( physicsObj.HasWalkableSupport( ) ) {
		const bool both = idStr::Cmp( pose.clip, "BOTH_ENGAGETAUNT" ) != 0;
		if ( PlayScriptAnimation( pose.clip, true, both ) && both ) {
			physicsObj.SetLinearVelocity( vec3_origin );
			if ( !idStr::Icmp( pose.clip, "BOTH_MEDITATE" ) ) {
				// Raven renews this pose until an explicit interruption.
				SetScriptAnimHold( true, true, -1 );
			}
		}
	}
	// Only the pose needs ground support. An airborne request still speaks.
	jkx::TauntSoundJK3( *this, taunt, refSound.diversity );
}

// Academy g_active only locks input when both parts are taunting.
// ENGAGETAUNT owns the torso alone and does not interrupt locomotion.
void idPlayer::UpdateTauntJK3( ) {
	const char *clip   = spawnArgs.GetString( "anim_hold_legs_clip" );
	const bool	ending = !idStr::Icmp( clip, "BOTH_MEDITATE_END" );
	if ( !ending ) {
		if ( idStr::Icmp( clip, spawnArgs.GetString( "anim_hold_torso_clip" ) ) ) {
			return;
		}
		const bool meditate = !idStr::Icmp( clip, "BOTH_MEDITATE" );
		if ( !meditate && idStr::Icmp( clip, "BOTH_GESTURE1" ) && idStr::Icmp( clip, "BOTH_BOW" ) &&
			 idStr::Icmp( clip, "BOTH_DUAL_TAUNT" ) && idStr::Icmp( clip, "BOTH_STAFF_TAUNT" ) &&
			 idStr::Icmpn( clip, "BOTH_SHOWOFF_", 13 ) && idStr::Icmpn( clip, "BOTH_VICTORY_", 13 ) ) {
			return;
		}
		if ( usercmd.upmove || ( usercmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM | BUTTON_FORCE | BUTTON_FORCE_GRIP |
													 BUTTON_FORCE_LIGHTNING ) ) ) {
			if ( !meditate || !PlayScriptAnimation( "BOTH_MEDITATE_END", true, true ) ) {
				SetScriptAnimHold( true, true, 0 );
			}
			return;
		}
	}
	usercmd.rightmove	= 0;
	usercmd.forwardmove = 0;
	usercmd.upmove		= 0;
	usercmd.buttons		= 0;
	SetViewAngles( viewAngles );
}
