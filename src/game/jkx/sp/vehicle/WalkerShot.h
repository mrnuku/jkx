// Copyright (C) 2026 JKX
#pragma once
#include "../WeaponData.h"
#include "WalkerDriver.h"

namespace jkx {
inline void ResetWalkerWeaponSP( idDict &args ) {
	// G_DriveATST requests the front guns through CG_ChangeWeapon.
	// Keep the driver's weaponTime independent of the NPC's atkDelay.
	weaponSwitch_t change;
	change.Begin( gameLocal.time, 0, false );
	args.SetBool( "sideGuns", false );
	args.SetBool( "walkerSideActive", false );
	args.SetInt( "walkerShotUntil", 0 );
	args.SetInt( "walkerSwitchPhase", static_cast<int>( change.phase ) );
	args.SetInt( "walkerSwitchUntil", change.deadline );
}

// A point shooter and an NPC-driven walker are both nonzero SP entities.
// WP_ATSTSideFire and WP_ATSTSideAltFire scale their shots by game skill.
inline idStr WalkerShotSP( int index, bool npc ) {
	const int skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	idStr	  name	= index < 3 ? "legacy_shot_main" : index == 3 ? "legacy_shot_side" : "legacy_shot_rocket";
	if ( npc ) {
		name += "_ai";
		if ( index >= 3 ) {
			name += va( "%d", skill );
		}
	}
	return name;
}

inline void BindWalkerShotSP( idProjectile &shot, gameTitle_t title, int index ) {
	if ( index < 3 ) {
		shot.spawnArgs.Set( "title", jkx::GameTitleName( title ) );
		shot.spawnArgs.Set( "def_bolt", title == jkx::GAME_JK3 ? "academy_atst_bolt" : "atst_bolt" );
	} else if ( index == WalkerBarrelSP( true, false ) && !gameLocal.isMultiplayer ) {
		// FX_ATSTSideMainProjectileThink belongs to the walker. Create inherits
		// the pilot's title later, so resolve the effect before that handoff.
		shot.spawnArgs.Set( "fx_side_shot", title == jkx::GAME_JK3 ? "effects/jk3/atst/side_main_shot"
																   : "effects/jk2/atst/side_main_shot" );
		// CG_MissileHitWall and CG_MissileHitPlayer both use the same normal
		// and graph. The native vehicle impact path bypasses generic bolts.
		shot.spawnArgs.Set( "fx_vehicle_impact", title == jkx::GAME_JK3 ? "effects/jk3/atst/side_main_impact"
																		: "effects/jk2/atst/side_main_impact" );
	} else if ( index == WalkerBarrelSP( true, true ) && !gameLocal.isMultiplayer ) {
		// CG_MissileHitWall and CG_MissileHitPlayer both run the same
		// uncapped flash pair. Configurable weapons carry their own graph.
		shot.spawnArgs.Set( "impact_flash", "effects/atst/side_alt_explosion.efx" );
		// CG_Missile draws the launcher model only on WP_ATST_SIDE's alternate
		// shot. The walker owns this presentation even with a mixed-title pilot.
		const jkx::gameVariant_t variant = jkx::GameVariant( title, false );
		const idDict			*side	 = jkx::ArsenalDataSP( variant, "wp_atst_side" );
		if ( side &&
			 !idStr::Icmp( side->GetString( "source_altmissilemodel" ), "models/weapons2/merr_sonn/projectile.md3" ) ) {
			const char *model = variant == jkx::gameVariant_t::JK3SP ? "models/jk3/weapons2/merr_sonn/projectile.lwo"
																	 : "models/jk2/rocket_projectile.lwo";
			if ( renderModelManager->CheckModel( model ) ) {
				shot.SetModel( model );
			}
		}
	}
}
} // namespace jkx
