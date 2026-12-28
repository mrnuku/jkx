// Copyright (C) 2026 JKX
#include "Radar.h"
#include "../../jk3/vehicle/Damage.h"

static void DamageLayerJK3MP( const jkxMount &mount, const char *key, float x, const idVec4 &color ) {
	const char *image = mount.spawnArgs.GetString( key );
	if ( !*image ) {
		return;
	}
	const idMaterial *material = declManager->FindMaterial( va( "jk3/%s", image ), false );
	if ( material ) {
		renderSystem->SetColor( color );
		renderSystem->DrawStretchPic( x, 378, 100, 100, 0, 0, 1, 1, material );
	}
}

static void DrawDamagePanelJK3MP( const jkxMount &mount, bool enemy, float alpha ) {
	// ui/hud.menu offsets both sets of 100x100 layers by (5,10).
	const float x		  = enemy ? 535.0f : 5.0f;
	const int	remaining = mount.ShieldDeadlineJK3MP( ) - gameLocal.time;
	const float fade	  = idMath::ClampFloat( 0, 1, 1.0f - remaining / 2000.0f );
	DamageLayerJK3MP( mount, "veh_dmgIndicBackground", x, idVec4( 1, fade, fade, 1 ) );
	DamageLayerJK3MP( mount, "veh_dmgIndicFrame", x, colorWhite );
	const int	charge	 = mount.spawnArgs.GetInt( "vehShields" );
	const int	capacity = mount.spawnArgs.GetInt( "veh_shields" );
	const float shields =
		enemy ? jkx::ShieldTenthsJK3( charge, capacity ) / 10.0f : float( charge ) / Max( 1, capacity );
	DamageLayerJK3MP( mount, "veh_dmgIndicShield", x, idVec4( 0, .613f, .097f, shields ) );
	// CG_DrawVehicleDamage fades only the hull icons. Both damage bits
	// together mean the part is gone, not another level of red.
	const int		  flags	   = mount.spawnArgs.GetInt( "vehDamageFlags" );
	const idVec4	  colors[] = { colorGreen, colorYellow, colorRed, idVec4( .25f, .25f, .25f, 1 ) };
	const char *const keys[]   = { "veh_icon_front", "veh_icon_back", "veh_icon_right", "veh_icon_left" };
	const int		  order[]  = { 0, 1, 3, 2 };
	for ( int region : order ) {
		idVec4 tint = colors[ jkx::VehicleRegionDamageJK3MP( flags, region ) ];
		tint.w		= alpha;
		DamageLayerJK3MP( mount, keys[ region ], x, tint );
	}
}

static const jkxMount *TargetFighterJK3MP( const jkxMount &ride, int spawnId ) {
	idEntityPtr<idEntity> ref;
	if ( spawnId == -1 || !ref.SetSpawnId( spawnId ) ) {
		return NULL;
	}
	idEntity *entity = ref.GetEntity( );
	if ( entity && entity->IsType( idPlayer::Type ) ) {
		entity = static_cast<idPlayer *>( entity )->GetVehicleController( ).GetVehicle( );
	}
	if ( !entity || entity == &ride || entity->fl.networkStale || entity->IsHidden( ) ||
		 entity->GetInstance( ) != ride.GetInstance( ) || !entity->IsType( jkxMount::Type ) ) {
		return NULL;
	}
	const jkxMount *target = static_cast<const jkxMount *>( entity );
	return target->Fighter( ) ? target : NULL;
}

static void DrawVehicleDamageMP( const idPlayer &player, const jkxMount &mount ) {
	DrawDamagePanelJK3MP( mount, false, 1.0f );
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !viewer ) {
		return;
	}
	idDict	 &hud		= viewer->spawnArgs;
	const int view		= gameLocal.GetSpawnId( &player );
	const int vehicle	= gameLocal.GetSpawnId( &mount );
	int		  candidate = mount.spawnArgs.GetInt( "rocketTarget", "-1" );
	if ( candidate == -1 && hud.GetInt( "arenaAimView", "-1" ) == view &&
		 hud.GetInt( "arenaAimTime", "-1" ) >= gameLocal.time - gameLocal.msec ) {
		candidate = hud.GetInt( "arenaAim", "-1" );
	}
	const jkxMount *target = TargetFighterJK3MP( mount, candidate );
	if ( target ) {
		hud.SetInt( "targetVehicle", gameLocal.GetSpawnId( target ) );
		hud.SetInt( "targetVehicleViewer", view );
		hud.SetInt( "targetVehicleRide", vehicle );
		hud.SetInt( "targetVehicleTime", gameLocal.time );
		DrawDamagePanelJK3MP( *target, true, 1.0f );
	} else if ( hud.GetInt( "targetVehicleViewer", "-1" ) == view &&
				hud.GetInt( "targetVehicleRide", "-1" ) == vehicle ) {
		// Released CG_CheckTargetVehicle keeps the last fighter for one
		// second, then fades for two. Never follow a recycled entity slot.
		const float alpha = jkx::TargetVehicleAlphaJK3MP( gameLocal.time - hud.GetInt( "targetVehicleTime" ) );
		if ( alpha > 0 ) {
			target = TargetFighterJK3MP( mount, hud.GetInt( "targetVehicle", "-1" ) );
			if ( target ) {
				DrawDamagePanelJK3MP( *target, true, alpha );
			}
		}
	}
}
