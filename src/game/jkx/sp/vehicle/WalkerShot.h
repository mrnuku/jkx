#pragma once
#include "../WeaponData.h"

namespace jkx {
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
	} else if ( index == 4 && !gameLocal.isMultiplayer ) {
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
