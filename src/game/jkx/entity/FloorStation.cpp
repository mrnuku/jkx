// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../mp/match/MatchDeadline.h"
#include "../jk3mp/Siege.h"
#include "../mp/Pickup.h"
#include "../weapon/ArsenalPickupPolicy.h"
#include "../weapon/WeaponFire.h"
#include "FloorStation.h"
#include "StationPolicy.h"

static const idEventDef EV_FloorStationStop( "<jkxFloorStationStop>" );

CLASS_DECLARATION( idEntity, jkxFloorStation )
EVENT( EV_Activate, jkxFloorStation::Event_Use )
EVENT( EV_FloorStationStop, jkxFloorStation::Event_Stop )
END_CLASS

static jkx::station_t StationType( const idDict &args, bool &floorUnit ) {
	const char *source = args.GetString( "source_class" );
	const bool	shield = !idStr::Icmp( source, "misc_shield_floor_unit" );
	const bool	ammo   = !idStr::Icmp( source, "misc_ammo_floor_unit" );
	floorUnit		   = shield || ammo;
	if ( shield || !idStr::Icmp( source, "misc_model_shield_power_converter" ) ) {
		return jkx::station_t::SHIELD;
	}
	if ( ammo || !idStr::Icmp( source, "misc_model_ammo_power_converter" ) ) {
		return jkx::station_t::AMMO;
	}
	return !idStr::Icmp( source, "misc_model_health_power_converter" ) ? jkx::station_t::HEALTH
																	   : jkx::station_t::INVALID;
}

void jkxFloorStation::Spawn( ) {
	bool				 floorUnit;
	const jkx::station_t type		 = StationType( spawnArgs, floorUnit );
	const bool			 shield		 = type == jkx::station_t::SHIELD;
	const bool			 multiplayer = gameLocal.isMultiplayer;
	const bool			 academy	 = GetGameTitle( ) == jkx::GAME_JK3;
	const int			 flags		 = spawnArgs.GetInt( "spawnflags" );
	int					 count;
	const bool specified = spawnArgs.GetInt( "station_count", "0", count ) || spawnArgs.GetInt( "count", "0", count );
	if ( !gameLocal.world || GetGameTitle( ) == jkx::TITLE_UNSET || type == jkx::station_t::INVALID ||
		 ( !multiplayer && type == jkx::station_t::HEALTH ) || count < 0 || count > 1000000 ) {
		gameLocal.Warning( "JKX: invalid floor station '%s'", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int difficulty = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	if ( ( !multiplayer && ( flags & ( 256 << difficulty ) ) ) ||
		 ( multiplayer && floorUnit &&
		   ( shield ? gameLocal.gameType != GAME_CTF && !jkx::SiegeJK3MP( ) : !academy ) ) ) {
		Hide( );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int capacity = jkx::StationCapacity( type, multiplayer, academy, difficulty, count, specified );
	spawnArgs.SetInt( "station_remaining", capacity );
	spawnArgs.SetInt( "station_capacity", capacity );
	publishReserve = capacity > 0 &&
					 jkx::StationBarJK3MP( academy && multiplayer, shield && !floorUnit,
										   floorUnit || type == jkx::station_t::AMMO, spawnArgs.GetBool( "nodrain" ) );
	if ( publishReserve ) {
		fl.networkSync = true;
		reserveKnown   = gameLocal.isServer;
	}
	spawnArgs.SetBool( "floor_station", true );
	spawnArgs.SetBool( "station_shield", shield );
	fl.usable	  = true;
	fl.takedamage = false;
	idBounds bounds( idVec3( -16, -16, -16 ), idVec3( 16, 16, 16 ) );
	if ( floorUnit ) {
		bounds[ 0 ].z = 0;
		bounds[ 1 ].z = multiplayer ? 40 : 32;
		if ( multiplayer ) {
			// Leave the top in place while lifting the base off its support.
			idVec3 start = GetPhysics( )->GetOrigin( );
			start.z += 0.1f;
			bounds[ 1 ].z -= 0.1f;
			trace_t floor;
			// A sweep can return zero for valid contact within clip epsilon.
			// Test actual overlap independently before tracing the floor.
			gameLocal.TraceBounds( this, floor, start, start, bounds, MASK_SOLID, this );
			if ( floor.fraction < 1 ) {
				gameLocal.Warning( "JKX station '%s' starts in solid at %s", GetName( ), start.ToString( ) );
				PostEventMS( &EV_Remove, 0 );
				return;
			}
			gameLocal.TraceBounds( this, floor, start, start - idVec3( 0, 0, 4096 ), bounds, MASK_SOLID, this );
			SetOrigin( floor.endpos );
			bounds[ 1 ].z = 40;
		} else {
			SetShaderParm( 8, 1.0f );
			SetShaderParm( 9, 0.0f );
		}
	} else if ( !multiplayer ) {
		bounds[ 0 ] = spawnArgs.GetVector( "mins", "-16 -16 -16" );
		bounds[ 1 ] = spawnArgs.GetVector( "maxs", "16 16 16" );
	}
	GetPhysics( )->SetClipBox( bounds, 1 );
	GetPhysics( )->SetContents( CONTENTS_SOLID | CONTENTS_RENDERMODEL );
	if ( multiplayer && !gameLocal.isClient ) {
		const int rate = jkx::StationRateMP( type, floorUnit, academy, spawnArgs.GetInt( "chargerate" ) );
		spawnArgs.SetInt( "station_rate", rate );
		spawnArgs.SetInt( "station_charge_start", gameLocal.time + ( academy ? 200 : 3000 ) );
		BecomeActive( TH_THINK );
	}
}

// check_recharge can advance every frame. Delta the count on this
// map entity instead of enqueueing reliable events for every increment.
// Both peers derive the fixed capacity from the same station definition.
void jkxFloorStation::WriteToSnapshot( idBitMsgDelta &msg ) const {
	if ( publishReserve ) {
		msg.WriteLong( spawnArgs.GetInt( "station_remaining" ) );
	}
}

void jkxFloorStation::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	if ( publishReserve ) {
		const int charge = jkx::StationReserveJK3MP( msg.ReadLong( ), spawnArgs.GetInt( "station_capacity" ) );
		spawnArgs.SetInt( "station_remaining", charge );
		reserveKnown = true;
	}
}

bool jkxFloorStation::ClientStale( ) {
	reserveKnown = false;
	return idEntity::ClientStale( );
}

void jkxFloorStation::BeginLoop( ) {
	if ( !spawnArgs.GetBool( "station_running" ) ) {
		if ( *spawnArgs.GetString( "snd_station_run" ) ) {
			StartSound( "snd_station_run", SND_CHANNEL_BODY, 0, gameLocal.isMultiplayer, NULL );
		}
		spawnArgs.SetBool( "station_running", true );
	}
}

void jkxFloorStation::Event_Stop( ) {
	if ( spawnArgs.GetBool( "station_running" ) ) {
		StopSound( SND_CHANNEL_BODY, gameLocal.isMultiplayer );
		spawnArgs.SetBool( "station_running", false );
	}
}

void jkxFloorStation::PlayCue( const char *key ) {
	if ( *spawnArgs.GetString( key ) ) {
		StartSound( key, SND_CHANNEL_ITEM, 0, gameLocal.isMultiplayer, NULL );
	}
}

void jkxFloorStation::Event_Use( idEntity *activator ) {
	if ( gameLocal.isClient || !activator || !activator->IsType( idPlayer::Type ) || IsHidden( ) || IsUseInactive( ) ||
		 !spawnArgs.GetBool( "floor_station" ) ) {
		return;
	}
	idPlayer *player = static_cast<idPlayer *>( activator );
	if ( gameLocal.isMultiplayer ) {
		UseArena( *player );
	} else if ( player == gameLocal.GetLocalPlayer( ) && player->health > 0 ) {
		idEntityPtr<idEntity> self( this );
		idEntityPtr<idPlayer> user( player );
		const char			 *callback = spawnArgs.GetString( "function" );
		if ( *callback ) {
			const function_t *function = FindTargetScript( callback, *this );
			if ( function ) {
				RunTargetScript( function, this, callback, *this );
			}
		}
		if ( self.GetEntity( ) && user.GetEntity( ) ) {
			UseCampaign( player );
		}
	}
}

void jkxFloorStation::UseCampaign( idPlayer *player ) {
	if ( jkx::StationReady( gameLocal.time, spawnArgs.GetInt( "station_next_ms" ) ) ) {
		int		   charge = spawnArgs.GetInt( "station_remaining" );
		const int  packet = jkx::StationPacket( charge );
		const bool shield = spawnArgs.GetBool( "station_shield" );
		bool	   full;
		if ( shield ) {
			const int previousArmor = player->inventory.armor;
			const int capacity		= Min( 100, player->inventory.maxarmor );
			const int amount		= jkx::StationPacket( charge, capacity - previousArmor );
			if ( amount > 0 ) {
				player->Give( "armor", va( "%d", amount ), false, true );
				charge -= player->inventory.armor - previousArmor;
			}
			full = player->inventory.armor >= capacity;
		} else {
			const int blasterMax   = jkxWeaponFire::AmmoMaximumSP( *player, "ammo_blaster", 300 );
			const int powercellMax = jkxWeaponFire::AmmoMaximumSP( *player, "ammo_powercell", 300 );
			const int boltsMax	   = jkxWeaponFire::AmmoMaximumSP( *player, "ammo_metal_bolts", 400 );
			const int index		= rvWeapon::GetAmmoIndexForName( "ammo_blaster" );
			int		 &blaster	= player->inventory.ammo[ index ];
			int		  powercell	   = idMath::ClampInt( 0, powercellMax, player->spawnArgs.GetInt( "ammo_powercell" ) );
			int		  bolts		   = idMath::ClampInt( 0, boltsMax, player->spawnArgs.GetInt( "ammo_metal_bolts" ) );
			if ( packet > 0 &&
				 ( ( blaster >= 0 && blaster < blasterMax ) || powercell < powercellMax || bolts < boltsMax ) ) {
				// Source consumes one packet regardless of the number of receiving pools.
				charge -= packet;
				if ( blaster >= 0 && blaster < blasterMax ) {
					blaster = jkx::GrantAmmo( player->spawnArgs, "ammo_blaster", blaster, packet,
											  Min( blasterMax, blaster + packet ) );
				}
				powercell = jkx::GrantAmmo( player->spawnArgs, "ammo_powercell", powercell, packet,
											Min( powercellMax, powercell + packet ) );
				bolts	  = jkx::GrantAmmo( player->spawnArgs, "ammo_metal_bolts", bolts, packet,
											Min( boltsMax, bolts + packet ) );
				player->spawnArgs.SetInt( "ammo_powercell", powercell );
				player->spawnArgs.SetInt( "ammo_metal_bolts", bolts );
				if ( player->GetHud( ) != NULL ) {
					player->GetHud( )->HandleNamedEvent( "ammoPulse" );
				}
			}
			full = ( blaster < 0 || blaster >= blasterMax ) && powercell == powercellMax && bolts == boltsMax;
		}

		const bool running = charge > 0 && !full;
		spawnArgs.SetInt( "station_remaining", charge );
		spawnArgs.SetInt( "station_next_ms", jkx::StationDeadline( gameLocal.time, running ) );
		if ( running ) {
			BeginLoop( );
		} else {
			Event_Stop( );
			PlayCue( charge == 0 ? "snd_station_empty" : "snd_station_done" );
			if ( charge == 0 && renderEntity.shaderParms[ 8 ] ) {
				SetShaderParm( 9, 1.0f );
			}
		}
	}
	// Raven's shield and ammo converters delay reuse after full or empty feedback to avoid overlapping sounds.
	// Keep the poll_converter reset outside the packet check. A held use between packets
	// still postpones the stop, and releasing use may give us no further callbacks.
	CancelEvents( &EV_FloorStationStop );
	if ( spawnArgs.GetBool( "station_running" ) ) {
		PostEventMS( &EV_FloorStationStop, jkx::StationLoopDelay( false, GetGameTitle( ) == jkx::GAME_JK3 ) );
	}
}

void jkxFloorStation::Think( ) {
	idEntity::Think( );
	if ( gameLocal.isMultiplayer && !gameLocal.isClient &&
		 gameLocal.time >= spawnArgs.GetInt( "station_charge_start" ) ) {
		CheckRecharge( );
	}
}

void jkxFloorStation::ThinkMatchPaused( int deltaMsec ) {
	idEntity::ThinkMatchPaused( deltaMsec );
	if ( !gameLocal.isServer || deltaMsec <= 0 ) {
		return;
	}
	// Match time freezes while the engine clock advances. Keep independent
	// packet, loop, first poll and recharge deadlines on the same gameplay tick.
	const char *const keys[] = { "station_next_ms", "station_loop_until", "station_charge_start",
								 "station_charge_next" };
	for ( const char *key : keys ) {
		int deadline = spawnArgs.GetInt( key );
		if ( deadline > 0 ) {
			mpMatchShiftOptionalDeadline( deadline, deltaMsec );
			spawnArgs.SetInt( key, deadline );
		}
	}
}

void jkxFloorStation::CheckRecharge( ) {
	const int			  now	  = gameLocal.time;
	const bool			  academy = GetGameTitle( ) == jkx::GAME_JK3;
	idEntityPtr<idPlayer> user;
	user.SetSpawnId( spawnArgs.GetInt( "station_user" ) );
	idPlayer *player = user.GetEntity( );
	const bool held	  = player && ( player->usercmd.buttons & BUTTON_USE );
	if ( jkx::StationStopsMP( academy, now, spawnArgs.GetInt( "station_loop_until" ), player != NULL, held ) ) {
		if ( academy && player ) {
			PlayCue( "snd_station_done" );
		}
		Event_Stop( );
		// Academy releases ownership before checking for a recharge on this tick.
		// Outcast leaves its sound deadline alone and never stores a user.
		if ( academy ) {
			spawnArgs.SetInt( "station_user", 0 );
			spawnArgs.SetInt( "station_loop_until", 0 );
		}
		player = NULL;
	}
	if ( jkx::StationRecharges( academy, player != NULL, now, spawnArgs.GetInt( "station_charge_next" ) ) ) {
		const int charge = spawnArgs.GetInt( "station_remaining" );
		if ( charge < spawnArgs.GetInt( "station_capacity" ) ) {
			spawnArgs.SetInt( "station_remaining", charge + 1 );
		}
		// Academy polls release each frame. Outcast only polls on recharge
		// ticks, including a zero-rate model's once-per-frame think.
		spawnArgs.SetInt( academy ? "station_charge_next" : "station_charge_start",
						  now + spawnArgs.GetInt( "station_rate" ) );
	}
}

static void GiveStationAmmoJK2MP( idPlayer &player, int packet ) {
	// Native blaster ammo reserves the all-ones value for infinite ammo.
	// The two nine-bit JKX snapshot reserves have no sentinel.
	const int index	  = rvWeapon::GetAmmoIndexForName( "ammo_blaster" );
	int		 &blaster = player.inventory.ammo[ index ];
	blaster = jkx::GrantAmmo( player.spawnArgs, "ammo_blaster", blaster, packet,
							  jkx::StationAmmoJK2MP( blaster, packet, ( 1 << ASYNC_PLAYER_INV_AMMO_BITS ) - 2 ) );
	const char *const keys[] = { "ammo_powercell", "ammo_metal_bolts" };
	for ( const char *key : keys ) {
		const int reserve = player.spawnArgs.GetInt( key );
		player.spawnArgs.SetInt( key, jkx::GrantAmmo( player.spawnArgs, key, reserve, packet,
													  jkx::StationAmmoJK2MP( reserve, packet, 511 ) ) );
	}
}

static void GiveStationAmmoJK3MP( idPlayer &player, jkx::stationAmmo_t &state, bool floorUnit, bool noDrain ) {
	// Follow ammoData order, including AMMO_EMPLACED. Its reserve still
	// affects converter drain even when no mounted weapon is equipped.
	const bool siege  = jkx::SiegeJK3MP( );
	state.doubleAmmo  = siege && player.spawnArgs.GetBool( "siege_double_ammo" );
	const int slots[] = { 1, 3, 5, 8, 0, 9, 10, 11 };
	for ( int slot : slots ) {
		const bool	native	= slot == 1 || slot == 8;
		const char *key		= slot == 1	  ? "ammo_blaster"
							  : slot == 8 ? "ammo_rocketlauncher"
							  : slot == 0 ? "ammo_emplaced"
										  : ArsenalPickupPolicy( slot )->ammoKey;
		const int	index	= native ? rvWeapon::GetAmmoIndexForName( key ) : 0;
		const int	current = native ? player.inventory.ammo[ index ] : player.spawnArgs.GetInt( key );
		const int	maximum = slot == 0	  ? 800
							  : slot == 1 ? 300
										  : jkx::ArenaAmmoLimit( slot, ArsenalPickupPolicy( slot )->maximum );
		const int	after	= jkx::StationAmmoJK3MP( state, current, maximum, floorUnit, noDrain, slot == 8 && siege );
		const int	amount	= jkx::GrantAmmo( player.spawnArgs, key, current, Max( 0, after - current ), after );
		if ( native ) {
			player.inventory.ammo[ index ] = amount;
		} else {
			player.spawnArgs.SetInt( key, amount );
		}
		if ( floorUnit && state.charge <= 0 && !noDrain && state.gaveSome ) {
			break;
		}
	}
	if ( !floorUnit ) {
		// The wall model deducts the last iteration's add (one detpack),
		// even if every pool was full. The floor model pays per iteration.
		if ( !noDrain ) {
			--state.charge;
		}
		state.stop = false;
	}
}

void jkxFloorStation::UseArena( idPlayer &player ) {
	bool				 floorUnit;
	const jkx::station_t type	 = StationType( spawnArgs, floorUnit );
	const bool			 shield	 = type == jkx::station_t::SHIELD;
	const bool			 ammo	 = type == jkx::station_t::AMMO;
	const bool			 academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool			 generic = ammo && floorUnit;
	const bool			 noDrain = academy && ( floorUnit || ammo ) && spawnArgs.GetBool( "nodrain" );
	const int			 now	 = gameLocal.time;
	int					 next	 = spawnArgs.GetInt( "station_next_ms" );
	int					 charge	 = spawnArgs.GetInt( "station_remaining" );
	bool				 stop	 = true;
	const int			 siegeClass =
		shield && academy && jkx::SiegeJK3MP( ) ? player.spawnArgs.GetInt( "siege_class_index", "-1" ) : -1;
	const jkx::stationLimit_t limit =
		jkx::StationLimitMP( shield, siegeClass, player.inventory.maxHealth, player.inventory.maxarmor );
	if ( limit.denied ) {
		PlayCue( "snd_station_empty" );
		return;
	}
	if ( jkx::StationReady( now, next ) ) {
		BeginLoop( );
		// Academy's generic floor unit leaves the ordinary 100 ms setTime
		// assignment disabled. TryUse remains the player's own rate limiter.
		if ( !generic ) {
			next = now + 100;
		}
		bool usingStation = false;
		if ( ammo ) {
			if ( academy && ( generic || charge ) ) {
				jkx::stationAmmo_t state{ charge };
				GiveStationAmmoJK3MP( player, state, generic, noDrain );
				charge		 = state.charge;
				stop		 = state.stop;
				usingStation = true;
			} else if ( !academy && charge ) {
				const int packet = jkx::StationPacket( charge, 2, 2 );
				GiveStationAmmoJK2MP( player, packet );
				charge -= packet;
				stop		 = false;
				usingStation = true;
			}
		} else {
			int		 &reserve = shield ? player.inventory.armor : player.health;
			const int deficit = limit.maximum - reserve;
			if ( deficit > 0 ) {
				reserve += jkx::StationVitalMP( charge, deficit, academy, shield, noDrain );
				if ( shield && charge <= 0 ) {
					next = 0;
				}
				stop		 = false;
				usingStation = true;
			}
		}
		if ( usingStation ) {
			spawnArgs.SetInt( "station_loop_until", now + jkx::StationLoopDelay( true, academy ) );
			if ( academy ) {
				spawnArgs.SetInt( "station_user", gameLocal.GetSpawnId( &player ) );
			}
		}
		spawnArgs.SetInt( "station_remaining", charge );
	}
	if ( stop || ( ( shield || generic ) && charge <= 0 ) ) {
		if ( ( shield || generic ) && jkx::StationReady( now, next ) ) {
			if ( spawnArgs.GetBool( "station_running" ) ) {
				PlayCue( academy && charge <= 0 ? "snd_station_empty" : "snd_station_done" );
			}
			next = now + spawnArgs.GetInt( "station_rate" ) + 100;
		}
		Event_Stop( );
	}
	spawnArgs.SetInt( "station_next_ms", next );
}
