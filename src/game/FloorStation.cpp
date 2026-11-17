#include "Game_local.h"
#include "ai/AI.h"
#include "FloorStation.h"

static const idEventDef EV_JKXFloorStationStop( "<jkxFloorStationStop>" );


CLASS_DECLARATION( idEntity, idJKXFloorStation )
EVENT( EV_Activate, idJKXFloorStation::Event_Use )
EVENT( EV_JKXFloorStationStop, idJKXFloorStation::Event_Stop )
END_CLASS

void idJKXFloorStation::Spawn( ) {
	const char *source = spawnArgs.GetString( "jkx_source_class" );
	const bool	shield = idStr::Cmp( source, "misc_shield_floor_unit" ) == 0;
	const bool	ammo   = idStr::Cmp( source, "misc_ammo_floor_unit" ) == 0;
	const int	flags  = spawnArgs.GetInt( "jkx_spawnflags" );
	const int	count  = spawnArgs.GetInt( "jkx_station_count" );
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 || ( !shield && !ammo ) ||
		 ( flags & ~( 8 | 256 | 512 | 1024 ) ) != 0 || count < 0 || count > 1000000 ) {
		gameLocal.Warning( "JKX: invalid floor station '%s'", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int difficulty = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	if ( ( flags & ( 256 << difficulty ) ) != 0 ) {
		Hide( );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int defaultCharge[] = { 100, 75, 50 };
	spawnArgs.SetInt( "jkx_station_remaining", count > 0 ? count : defaultCharge[ difficulty ] );
	spawnArgs.SetBool( "jkx_floor_station", true );
	spawnArgs.SetBool( "jkx_station_shield", shield );
	fl.usable	  = true;
	fl.takedamage = false;
	GetPhysics( )->SetClipBox( idBounds( idVec3( -16, -16, 0 ), idVec3( 16, 16, 32 ) ), 1 );
	GetPhysics( )->SetContents( CONTENTS_SOLID | CONTENTS_RENDERMODEL );
	SetShaderParm( 8, 1.0f );
	SetShaderParm( 9, 0.0f );
}

void idJKXFloorStation::Event_Stop( ) {
	StopSound( SND_CHANNEL_BODY, false );
	spawnArgs.SetBool( "jkx_station_running", false );
}

void idJKXFloorStation::Event_Use( idEntity *activator ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player == NULL || activator != player || player->health <= 0 || IsHidden( ) ||
		 spawnArgs.GetBool( "jkx_inactive" ) || !spawnArgs.GetBool( "jkx_floor_station" ) ) {
		return;
	}
	if ( gameLocal.time >= spawnArgs.GetInt( "jkx_station_next_ms" ) ) {
		int		   charge = spawnArgs.GetInt( "jkx_station_remaining" );
		const int  packet = Min( 4, charge );
		const bool shield = spawnArgs.GetBool( "jkx_station_shield" );
		bool	   full;
		if ( shield ) {
			const int previousArmor = player->inventory.armor;
			const int capacity		= Min( 100, player->inventory.maxarmor );
			const int amount		= Min( packet, Max( 0, capacity - previousArmor ) );
			if ( amount > 0 ) {
				player->Give( "armor", va( "%d", amount ), false, true );
				charge -= player->inventory.armor - previousArmor;
			}
			full = player->inventory.armor >= capacity;
		} else {
			const int index		= rvWeapon::GetAmmoIndexForName( "ammo_blaster" );
			int		 &blaster	= player->inventory.ammo[ index ];
			int		  powercell = idMath::ClampInt( 0, 300, player->spawnArgs.GetInt( "jkx_ammo_powercell" ) );
			int		  bolts		= idMath::ClampInt( 0, 400, player->spawnArgs.GetInt( "jkx_ammo_metal_bolts" ) );
			if ( packet > 0 && ( ( blaster >= 0 && blaster < 300 ) || powercell < 300 || bolts < 400 ) ) {
				// Source consumes one packet regardless of the number of receiving pools.
				charge -= packet;
				if ( blaster >= 0 && blaster < 300 ) {
					blaster = Min( 300, blaster + packet );
				}
				powercell = Min( 300, powercell + packet );
				bolts	  = Min( 400, bolts + packet );
				player->spawnArgs.SetInt( "jkx_ammo_powercell", powercell );
				player->spawnArgs.SetInt( "jkx_ammo_metal_bolts", bolts );
				if ( player->GetHud( ) != NULL ) {
					player->GetHud( )->HandleNamedEvent( "ammoPulse" );
				}
			}
			full = ( blaster < 0 || blaster >= 300 ) && powercell == 300 && bolts == 400;
		}

		const bool running = charge > 0 && !full;
		spawnArgs.SetInt( "jkx_station_remaining", charge );
		spawnArgs.SetInt( "jkx_station_next_ms", gameLocal.time + ( running ? 100 : 1000 ) );
		if ( running ) {
			if ( !spawnArgs.GetBool( "jkx_station_running" ) ) {
				StartSound( "snd_station_run", SND_CHANNEL_BODY, 0, false, NULL );
				spawnArgs.SetBool( "jkx_station_running", true );
			}
		} else {
			Event_Stop( );
			StartSound( charge == 0 ? "snd_station_empty" : "snd_station_done", SND_CHANNEL_ITEM, 0, false, NULL );
			if ( charge == 0 ) {
				SetShaderParm( 9, 1.0f );
			}
		}
	}
	CancelEvents( &EV_JKXFloorStationStop );
	if ( spawnArgs.GetBool( "jkx_station_running" ) ) {
		PostEventMS( &EV_JKXFloorStationStop, 500 );
	}
}
