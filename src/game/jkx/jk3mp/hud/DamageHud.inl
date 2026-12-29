// Copyright (C) 2026 JKX
#include "Radar.h"
#include "../../jk3/vehicle/Damage.h"

static void BindDamagePanelJK3MP( idUserInterface &status, const jkxMount &mount, bool enemy, float alpha ) {
	const char *panel	  = enemy ? "target" : "pilot";
	const int	remaining = mount.ShieldDeadlineJK3MP( ) - gameLocal.time;
	status.SetStateFloat( va( "%s.recovery", panel ), idMath::ClampFloat( 0, 1, 1.0f - remaining / 2000.0f ) );
	const int charge   = mount.spawnArgs.GetInt( "vehShields" );
	const int capacity = mount.spawnArgs.GetInt( "veh_shields" );
	// Only the target has its shields quantized to tenths over the network.
	const float shields =
		enemy ? jkx::ShieldTenthsJK3( charge, capacity ) / 10.0f : float( charge ) / Max( 1, capacity );
	status.SetStateFloat( va( "%s.shields", panel ), shields );
	status.SetStateFloat( va( "%s.alpha", panel ), alpha );
	const int		  flags	  = mount.spawnArgs.GetInt( "vehDamageFlags" );
	const char *const parts[] = { "front", "back", "right", "left" };
	for ( int region = 0; region < 4; ++region ) {
		status.SetStateInt( va( "%s.%sDamage", panel, parts[ region ] ),
							jkx::VehicleRegionDamageJK3MP( flags, region ) );
	}

	// All layers are optional, and the next target may have a different rig.
	const char *const keys[] = { "veh_dmgIndicBackground", "veh_dmgIndicFrame", "veh_dmgIndicShield", "veh_icon_front",
								 "veh_icon_back",		   "veh_icon_left",		"veh_icon_right" };
	for ( const char *key : keys ) {
		const char *image = mount.spawnArgs.GetString( key );
		const char *material =
			*image && declManager->FindMaterial( va( "jk3/%s", image ), false ) ? va( "q4-decl/jk3/%s", image ) : "";
		status.SetStateString( va( "%s.%s", panel, key ), material );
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

static const jkxMount *DamageTargetJK3MP( const idPlayer &player, const jkxMount &mount, float &alpha ) {
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !viewer ) {
		return NULL;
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
		alpha = 1.0f;
	} else if ( hud.GetInt( "targetVehicleViewer", "-1" ) == view &&
				hud.GetInt( "targetVehicleRide", "-1" ) == vehicle ) {
		// Released CG_CheckTargetVehicle keeps the last fighter for one
		// second, then fades for two. Never follow a recycled entity slot.
		alpha = jkx::TargetVehicleAlphaJK3MP( gameLocal.time - hud.GetInt( "targetVehicleTime" ) );
		if ( alpha > 0 ) {
			target = TargetFighterJK3MP( mount, hud.GetInt( "targetVehicle", "-1" ) );
		}
	}
	return target;
}

static void DrawVehicleDamageMP( const idPlayer &player, const jkxMount &mount ) {
	float			alpha  = 0;
	const jkxMount *target = DamageTargetJK3MP( player, mount, alpha );
	if ( idUserInterface *status = jkx::StatusDocument( jkx::STATUS_DAMAGE ) ) {
		BindDamagePanelJK3MP( *status, mount, false, 1.0f );
		status->SetStateBool( "targetVisible", target != NULL );
		if ( target ) {
			BindDamagePanelJK3MP( *status, *target, true, alpha );
		}
		jkxClassicHud::PaintVehicleStatus( *status );
	}
}
