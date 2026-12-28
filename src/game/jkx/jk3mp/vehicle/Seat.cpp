// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../mp/match/MatchDeadline.h"
#include "../../mp/Animation.h"
#include "../../mp/Player.h"
#include "../../entity/GlassPolygon.h"
#include "../../vehicle/Boarding.h"
#include "../../vehicle/Damage.h"
#include "../../vehicle/Hull.h"
#include "../../vehicle/Mount.h"
#include "../../vehicle/Volley.h"
#include "../../vehicle/WalkerPose.h"
#include "Fighter.h"
#include "Ground.h"
#include "Impact.h"
#include "Damage.inl"
#include "Effects.inl"

static bool ArenaWalker( const jkxMount &mount ) {
	return gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && mount.GetGameTitle( ) == jkx::GAME_JK3 &&
		   mount.ConfiguredWalker( );
}

bool jkxMount::ArenaGroundMount( ) const {
	const char *type = spawnArgs.GetString( "veh_type" );
	return gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && GetGameTitle( ) == jkx::GAME_JK3 &&
		   ( !idStr::Icmp( type, "VH_SPEEDER" ) || !idStr::Icmp( type, "VH_ANIMAL" ) );
}

void jkxMount::ThinkMatchPaused( int deltaMsec ) {
	rvVehicleAnimated::ThinkMatchPaused( deltaMsec );
	if ( deltaMsec <= 0 || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || GetGameTitle( ) != jkx::GAME_JK3 ) {
		return;
	}

	// Both server and predicting pilot keep engine time during a timeout.
	// An expired turbo deadline still anchors the recharge interval.
	mpMatchShiftTimeOrigin( turboTime, deltaMsec );
	mpMatchShiftOptionalDeadline( waterJumpUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( serverWaterJumpUntil, deltaMsec );
	for ( int i = 0; i < predictedSpeederImpacts.Num( ); ++i ) {
		mpMatchShiftOptionalDeadline( predictedSpeederImpacts[ i ], deltaMsec );
	}
	if ( riderStrike.Valid( ) ) {
		mpMatchShiftTimeOrigin( riderStrike.start, deltaMsec );
		mpMatchShiftTimeOrigin( riderStrike.end, deltaMsec );
	}
	mpMatchShiftOptionalDeadline( hyperSpaceTime, deltaMsec );
	mpMatchShiftOptionalDeadline( hyperSoundTime, deltaMsec );
	mpMatchShiftOptionalDeadline( turnaroundTime, deltaMsec );
	mpMatchShiftOptionalDeadline( nextVehicleFX, deltaMsec );
	for ( int i = 0; i < burnerPulses.Num( ); ++i ) {
		mpMatchShiftTimeOrigin( burnerPulses[ i ].birth, deltaMsec );
	}
	if ( spawnArgs.FindKey( "vehLastFlyBy" ) ) {
		int last = spawnArgs.GetInt( "vehLastFlyBy" );
		mpMatchShiftTimeOrigin( last, deltaMsec );
		spawnArgs.SetInt( "vehLastFlyBy", last );
	}
	if ( pilotLock.start > 0 ) {
		mpMatchShiftTimeOrigin( pilotLock.start, deltaMsec );
	}
	if ( gameLocal.isServer && spawnArgs.FindKey( "rocketTarget" ) ) {
		int start  = spawnArgs.GetInt( "rocketLockTime" );
		int expiry = spawnArgs.GetInt( "rocketTargetTime" );
		mpMatchShiftOptionalDeadline( start, deltaMsec );
		mpMatchShiftOptionalDeadline( expiry, deltaMsec );
		spawnArgs.SetInt( "rocketLockTime", start );
		spawnArgs.SetInt( "rocketTargetTime", expiry );
	}
	// A paused drop must still occupy the fighter timing slot rather
	// than exposing a strafe command before the drop has finished.
	for ( const char *key :
		  { "electrifyTime", "vehDropUntil", "impactDebounce", "vehKnockbackUntil", "vehOtherKillerTime" } ) {
		int deadline = spawnArgs.GetInt( key );
		if ( deadline > 0 ) {
			mpMatchShiftOptionalDeadline( deadline, deltaMsec );
			spawnArgs.SetInt( key, deadline );
		}
	}
	// Eject keeps the seat unavailable for one second of play. Only the
	// server admits a new driver, even when the previous pilot has left.
	if ( !gameLocal.isClient ) {
		// FireVehicleWeapon and Update keep independent absolute clocks.
		// weaponTimeMP already counts command time and needs no adjustment.
		const int before = gameLocal.time - deltaMsec;
		for ( int i = 1; i <= 12; ++i ) {
			const idStr key	  = va( "gunReady%d", i );
			const int	ready = spawnArgs.GetInt( key );
			if ( jkx::PendingMuzzleJK3MP( before, ready ) ) {
				spawnArgs.SetInt( key, mpMatchAddMillisecondsClamped( ready, deltaMsec ) );
			}
		}
		for ( int bank = 0; bank < 4; ++bank ) {
			const bool turret = bank >= 2;
			const int  slot	  = bank % 2 + 1;
			const int  interval =
				spawnArgs.GetInt( va( turret ? "veh_turret%dAmmoRechargeMS" : "veh_weap%dAmmoRechargeMS", slot ) );
			const idStr key	 = va( turret ? "turretLastAmmoInc%d" : "lastAmmoInc%d", slot );
			const int	last = spawnArgs.GetInt( key );
			// A bank that has never recharged starts at match time zero.
			if ( jkx::PendingAmmoJK3MP( before, last, interval ) ) {
				spawnArgs.SetInt( key, mpMatchAddMillisecondsClamped( last, deltaMsec ) );
			}
		}
		if ( spawnArgs.FindKey( "vehiclePilotCheck" ) ) {
			int lastCheck = spawnArgs.GetInt( "vehiclePilotCheck" );
			mpMatchShiftTimeOrigin( lastCheck, deltaMsec );
			spawnArgs.SetInt( "vehiclePilotCheck", lastCheck );
		}
		int reboardAfter = spawnArgs.GetInt( "reboardAfter" );
		if ( reboardAfter > 0 ) {
			mpMatchShiftOptionalDeadline( reboardAfter, deltaMsec );
			spawnArgs.SetInt( "reboardAfter", reboardAfter );
		}
	}
	int until = spawnArgs.GetInt( "boardingUntil" );
	if ( until > 0 ) {
		mpMatchShiftOptionalDeadline( until, deltaMsec );
		spawnArgs.SetInt( "boardingUntil", until );
		mpMatchShiftTimeOrigin( boardingStart, deltaMsec );
	}
}

bool jkxMount::OwnsSeatMP( const idActor &driver ) const {
	if ( !driver.IsType( jkxMultiplayerPlayer::Type ) ) {
		return false;
	}
	const jkxMultiplayerPlayer &player = static_cast<const jkxMultiplayerPlayer &>( driver );
	return jkx::CanResolveMountMP( pilotSpawnId, pilotLife, gameLocal.GetSpawnId( &driver ), player.MountLifeMP( ),
								   GetInstance( ) == player.GetInstance( ), fl.networkStale || player.fl.networkStale,
								   player.health > 0, player.spectating );
}

int jkxMount::BoundRiderCount( ) const {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || !Fighter( ) ||
		 !spawnArgs.GetBool( "veh_hideRider" ) ) {
		return 0;
	}
	return idMath::ClampInt( 0, maxPassengers, spawnArgs.GetInt( "veh_maxPassengers" ) );
}

int jkxMount::ReplicaSeatMP( const idActor &driver ) const {
	if ( fl.networkStale || driver.fl.networkStale || driver.GetBindMaster( ) != this ) {
		return -1;
	}
	if ( OwnsSeatMP( driver ) ) {
		return 0;
	}
	if ( !pilotSpawnId || gameLocal.GetSpawnId( &driver ) == pilotSpawnId ||
		 !driver.IsType( jkxMultiplayerPlayer::Type ) || driver.GetInstance( ) != GetInstance( ) ||
		 driver.health <= 0 || static_cast<const jkxMultiplayerPlayer &>( driver ).spectating ) {
		return -1;
	}
	// Hidden passengers share the same attachment and have no turret.
	// Only the server needs their order. Never infer pilot authority from a bind.
	int empty = -1;
	for ( int i = 1; i < GetNumPositions( ); ++i ) {
		const rvVehiclePosition *seat = GetPosition( i );
		if ( seat->GetDriver( ) == &driver ) {
			return i;
		}
		if ( empty < 0 && !seat->IsOccupied( ) ) {
			empty = i;
		}
	}
	return empty;
}

int jkxMount::BoardPassengerMP( idActor &driver ) {
	if ( gameLocal.time < spawnArgs.GetInt( "boardingUntil" ) ) {
		return -1;
	}
	for ( int i = 1; i < GetNumPositions( ); ++i ) {
		rvVehiclePosition *seat = GetPosition( i );
		if ( !seat->mDriver.GetSpawnId( ) && seat->SetDriver( &driver ) ) {
			UpdateDrivers( 1 );
			// FighterNPC::Board holds the craft for every successful boarding,
			// including passengers. The same Use press must not eject them.
			spawnArgs.SetInt( "boardingUntil", gameLocal.time + 1500 );
			passengerLife[ i - 1 ] = static_cast<jkxMultiplayerPlayer &>( driver ).MountLifeMP( );
			StartSound( "snd_soundOn", SND_CHANNEL_ANY, 0, true, NULL );
			if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
				gameLocal.Printf( "passenger %d %s driver %s seat=%d\n", gameLocal.time, GetName( ), driver.GetName( ),
								  i );
			}
			return i;
		}
	}
	return -1;
}

bool jkxMount::PromotePassengerMP( ) {
	// Academy Eject clears the old pilot command and promotes the first
	// remaining passenger. Identical binds can move without an exit/entry.
	int next = 0;
	for ( int i = 1; i < GetNumPositions( ); ++i ) {
		rvVehiclePosition	 *from	 = GetPosition( i );
		jkxMultiplayerPlayer *driver = static_cast<jkxMultiplayerPlayer *>( from->GetDriver( ) );
		if ( !driver || driver->MountLifeMP( ) != passengerLife[ i - 1 ] || driver->health <= 0 || driver->spectating ||
			 driver->fl.networkStale || driver->GetInstance( ) != GetInstance( ) ||
			 driver->GetVehicleController( ).GetVehicle( ) != this ||
			 driver->GetVehicleController( ).GetPosition( ) != i || driver->GetBindMaster( ) != this ) {
			continue;
		}
		while ( next < i && GetPosition( next )->mDriver.GetSpawnId( ) ) {
			++next;
		}
		if ( next == i ) {
			++next;
			continue;
		}
		rvVehiclePosition *seat = GetPosition( next );
		from->mDriver			= NULL;
		from->fl.inputValid		= false;
		passengerLife[ i - 1 ]	= 0;
		seat->mDriver			= driver;
		seat->mInputCmd			= usercmd_t( );
		seat->mOldInputCmd		= usercmd_t( );
		seat->mInputAngles.Zero( );
		seat->mOldInputAngles.Zero( );
		seat->mOldInputFlags					  = 0;
		seat->fl.inputValid						  = false;
		driver->GetVehicleController( ).mPosition = next;
		if ( !next ) {
			pilotSpawnId = gameLocal.GetSpawnId( driver );
			pilotLife	 = driver->MountLifeMP( );
			team		 = driver->team;
			spawnArgs.Delete( "boardingUntil" );
			spawnArgs.Delete( "rocketTarget" );
			spawnArgs.Delete( "chargingBank" );
			weaponTimeMP = 0;
			if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
				gameLocal.Printf( "promote %d %s driver %s seat=0\n", gameLocal.time, GetName( ), driver->GetName( ) );
			}
		} else {
			passengerLife[ next - 1 ] = driver->MountLifeMP( );
		}
		++next;
	}
	return pilotSpawnId != 0;
}

void jkxMount::CheckPilotMP( ) {
	for ( int i = GetNumPositions( ) - 1; i > 0; --i ) {
		rvVehiclePosition	 *seat	= GetPosition( i );
		jkxMultiplayerPlayer *rider = static_cast<jkxMultiplayerPlayer *>( seat->GetDriver( ) );
		// Life zero is valid. The stale native reference still carries its spawn ID.
		if ( !rider && seat->mDriver.GetSpawnId( ) ) {
			seat->mDriver		   = NULL;
			passengerLife[ i - 1 ] = 0;
			seat->fl.inputValid	   = false;
			UpdateDrivers( -1 );
		} else if ( rider ) {
			if ( rider->GetVehicleController( ).GetVehicle( ) != this ) {
				RemoveDriver( i, true );
			} else if ( passengerLife[ i - 1 ] != rider->MountLifeMP( ) || rider->health <= 0 || rider->spectating ||
						rider->GetInstance( ) != GetInstance( ) || rider->fl.networkStale ) {
				rider->ProcessEvent( &AI_PostExitVehicle, true );
			}
		}
	}
	if ( !pilotSpawnId || GetNumPositions( ) < 1 ) {
		return;
	}
	idActor *driver = GetPosition( 0 )->GetDriver( );
	if ( !driver ) {
		// A disconnected client may have been freed before the vehicle ticks.
		pilotSpawnId					= 0;
		pilotLife						= 0;
		boardingPose					= 0;
		GetPosition( 0 )->mDriver		= NULL;
		GetPosition( 0 )->fl.inputValid = false;
		GetPosition( 0 )->mInputCmd		= usercmd_t( );
		GetPosition( 0 )->mOldInputCmd	= usercmd_t( );
		weaponTimeMP					= 0;
		spawnArgs.Delete( "chargingBank" );
		spawnArgs.Delete( "rocketTarget" );
		spawnArgs.SetInt( "reboardAfter", gameLocal.time + 1000 );
		if ( drivers ) {
			UpdateDrivers( -1 );
		}
		if ( health > 0 ) {
			PromotePassengerMP( );
		}
		if ( !pilotSpawnId && spawnArgs.FindKey( "snd_soundLoop" ) ) {
			StopSound( SND_CHANNEL_AMBIENT, false );
		}
		return;
	}
	if ( driver->GetVehicleController( ).GetVehicle( ) != this ) {
		RemoveDriver( 0, true );
	} else if ( !OwnsSeatMP( *driver ) ) {
		driver->ProcessEvent( &AI_PostExitVehicle, true );
	}
}

// BG_SetAnimFinal discards the movement request's blend. G_UpdateClientAnims
// and CG_SetLerpFrameAnimation choose the transition independently.
int jkxMount::RiderBlendJK3MP( idAnimator &body, const char *pose ) {
	const char *from = body.CurrentAnim( ANIMCHANNEL_ALL )->AnimFullName( );
	return jkx::BodyBlendMP( from ? from : "", pose, true, gameLocal.isServer,
							 cvarSystem->GetCVarBool( "cg_animBlend" ) );
}

void jkxMount::RecordRiderStrikeJK3MP( const idAnimBlend &animation, int pose ) {
	if ( !gameLocal.isServer || animation.GetStartTime( ) != gameLocal.time ||
		 ( riderStrike.Active( pilotSpawnId, pilotLife, gameLocal.time ) && riderStrike.start == gameLocal.time ) ) {
		return;
	}
	const bool	animal = !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" );
	const char *name   = jkx::RiderStrikeNameJK3MP( animal, pose );
	if ( !name || idStr::Icmp( animation.AnimFullName( ), name ) || animation.GetEndTime( ) <= gameLocal.time ) {
		return;
	}
	riderStrike = { pilotSpawnId, pilotLife, gameLocal.time, animation.GetEndTime( ), pose };
	SendRiderStrikeJK3MP( -1 );
}

void jkxMount::SendRiderStrikeJK3MP( int clientNum ) {
	static_assert( EVENT_RIDER_STRIKE < 256 );
	byte	 data[ 17 ];
	idBitMsg msg;
	msg.Init( data, sizeof( data ) );
	msg.BeginWriting( );
	msg.WriteLong( riderStrike.pilot );
	msg.WriteLong( riderStrike.life );
	msg.WriteLong( riderStrike.start );
	msg.WriteLong( riderStrike.end );
	msg.WriteByte( riderStrike.pose );
	SendInstrumentJK3MP( clientNum, EVENT_RIDER_STRIKE, msg );
}

bool jkxMount::ReplayRiderStrikeJK3MP( idAnimator &rider, bool saber ) {
	if ( !gameLocal.isClient || !riderStrike.Active( pilotSpawnId, pilotLife, gameLocal.time ) ||
		 ( riderStrike.pose >= 4 ) != saber || riderStrike.start < boardingStart ) {
		return false;
	}
	const bool animal = !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" );
	const int  clip	  = rider.GetAnim( jkx::RiderStrikeNameJK3MP( animal, riderStrike.pose ) );
	if ( !clip ) {
		return false;
	}
	// Match the server's full-body blaster and layered saber playback. A
	// correction or first visible snapshot catches up instead of restarting.
	const int channels[] = { ANIMCHANNEL_ALL, ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS };
	for ( int i = 0; i < ( saber ? 3 : 1 ); ++i ) {
		const idAnimBlend *current = rider.CurrentAnim( channels[ i ] );
		if ( current->AnimNum( ) != clip || current->GetStartTime( ) != riderStrike.start ) {
			rider.PlayAnim( channels[ i ], clip, riderStrike.start, saber ? 100 : 200 );
		}
	}
	return true;
}

void jkxMount::SendGaugesJK3MP( int clientNum ) {
	// This timer belongs to the hull, even while the seat is empty.
	// Publish only an authoritative transition or an active PVS replay.
	if ( gameLocal.isServer && ( waterJumpUntil || serverWaterJumpUntil ) && ArenaGroundMount( ) ) {
		const int deadline = health > 0 && gameLocal.time < waterJumpUntil ? waterJumpUntil : 0;
		if ( clientNum >= 0 ? deadline != 0 : deadline != serverWaterJumpUntil ) {
			byte	 data[ 4 ];
			idBitMsg jump;
			jump.Init( data, sizeof( data ) );
			jump.BeginWriting( );
			jump.WriteLong( deadline );
			SendInstrumentJK3MP( clientNum, EVENT_HULL_WATERJUMP, jump );
			if ( clientNum < 0 ) {
				serverWaterJumpUntil = deadline;
			}
		}
	}
	if ( clientNum >= 0 && GetGameTitle( ) == jkx::GAME_JK3 ) {
		const bool show = spawnArgs.GetInt( "showhealth" ) != 0;
		const int  side = spawnArgs.GetInt( "teamowner" );
		if ( jkx::ReplayHullReticleJK3MP( clientNum, show, side ) ) {
			// NPC_Spawn_Do transfers these two fields before NPC_Begin.
			// Armor comes from the same vehicle profile on both peers.
			byte	 data[ 2 ];
			idBitMsg reticle;
			reticle.Init( data, sizeof( data ) );
			reticle.BeginWriting( );
			reticle.WriteByte( side & 255 );
			reticle.WriteByte( int( show ) );
			SendInstrumentJK3MP( clientNum, EVENT_HULL_RETICLE, reticle );
		}
	}
	if ( !pilotSpawnId || health <= 0 ) {
		riderStrike = { };
		gauges	  = { };
		pilotLock = { };
		return;
	}
	if ( clientNum >= 0 && riderStrike.Active( pilotSpawnId, pilotLife, gameLocal.time ) ) {
		SendRiderStrikeJK3MP( clientNum );
	}
	if ( !*spawnArgs.GetString( "veh_weap1" ) || ( clientNum < 0 && !gameLocal.isNewFrame ) ) {
		return;
	}
	jkx::vehicleGaugeMP_t state{ pilotSpawnId,
								 pilotLife,
								 spawnArgs.GetInt( "rounds1", spawnArgs.GetString( "veh_weap1AmmoMax", "0" ) ),
								 spawnArgs.GetInt( "rounds2", spawnArgs.GetString( "veh_weap2AmmoMax", "0" ) ),
								 spawnArgs.GetInt( "rocketTarget", "-1" ),
								 ( spawnArgs.GetBool( "weaponLinked1" ) ? 1 : 0 ) |
									 ( spawnArgs.GetBool( "weaponLinked2" ) ? 2 : 0 ) };
	if ( spawnArgs.GetInt( "ammoWarningPilot" ) == pilotSpawnId &&
		 spawnArgs.GetInt( "ammoWarningLife" ) == pilotLife ) {
		state.warning	   = spawnArgs.GetInt( "ammoWarning" );
		state.warningUntil = spawnArgs.GetInt( "ammoWarningUntil" );
	}
	jkx::vehicleLockMP_t lock;
	if ( state.lock != -1 ) {
		lock = { pilotSpawnId,
				 pilotLife,
				 state.lock,
				 spawnArgs.GetInt( "rocketLockTime" ),
				 jkx::VehicleLockBankJK3MP( state.lock, spawnArgs.GetInt( "chargingBank" ) ),
				 spawnArgs.GetBool( "rocketLockFrozen" ) };
	}
	if ( clientNum >= 0 ? lock.MatchesGauges( state ) : lock.Changed( pilotLock ) ) {
		byte	 data[ 18 ];
		idBitMsg timing;
		timing.Init( data, sizeof( data ) );
		timing.BeginWriting( );
		timing.WriteLong( lock.pilot );
		timing.WriteLong( lock.life );
		timing.WriteLong( lock.target );
		timing.WriteLong( lock.start );
		timing.WriteByte( lock.bank );
		timing.WriteByte( lock.frozen );
		SendInstrumentJK3MP( clientNum, EVENT_HULL_LOCK, timing );
		if ( clientNum < 0 ) {
			pilotLock = lock;
		}
	}
	if ( clientNum < 0 && !state.Publish( gauges, gameLocal.time, nextGaugeUpdate ) ) {
		return;
	}
	byte	 buffer[ MAX_EVENT_PARAM_SIZE ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( state.pilot );
	msg.WriteLong( state.life );
	msg.WriteLong( state.primary );
	msg.WriteLong( state.secondary );
	msg.WriteLong( state.lock );
	msg.WriteByte( state.links | ( state.warning << 2 ) );
	msg.WriteLong( state.warningUntil );
	if ( clientNum < 0 ) {
		// Coalesce automatic fire and recharge. Link, lock and ownership
		// transitions must reach the display without waiting for this timer.
		gauges			= state;
		nextGaugeUpdate = gameLocal.time + 150;
	}
	SendInstrumentJK3MP( clientNum, EVENT_HULL_GAUGES, msg );
}

void jkxMount::SendInstrumentJK3MP( int clientNum, int event, const idBitMsg &msg ) {
	if ( clientNum < 0 ) {
		ServerSendInstanceEvent( event, &msg, false, -1 );
		return;
	}
	byte	 packet[ MAX_EVENT_PARAM_SIZE + 16 ];
	idBitMsg initial;
	initial.Init( packet, sizeof( packet ) );
	initial.BeginWriting( );
	initial.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	initial.WriteLong( gameLocal.GetSpawnId( this ) );
	initial.WriteByte( event );
	initial.WriteLong( gameLocal.time );
	initial.WriteBits( msg.GetSize( ), idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	initial.WriteData( msg.GetData( ), msg.GetSize( ) );
	networkSystem->ServerSendReliableMessage( clientNum, initial );
}

bool jkxMount::DisplayLockJK3MP( int &bank, int &start, bool &frozen ) const {
	if ( health <= 0 ) {
		return false;
	}
	if ( gameLocal.isServer ) {
		bank =
			jkx::VehicleLockBankJK3MP( spawnArgs.GetInt( "rocketTarget", "-1" ), spawnArgs.GetInt( "chargingBank" ) );
		start  = spawnArgs.GetInt( "rocketLockTime" );
		frozen = spawnArgs.GetBool( "rocketLockFrozen" );
		return bank == 1 || bank == 2;
	}
	if ( !GaugesReadyJK3MP( ) || !pilotLock.MatchesGauges( gauges ) ) {
		return false;
	}
	bank   = pilotLock.bank;
	start  = pilotLock.start;
	frozen = pilotLock.frozen;
	return true;
}

bool jkxMount::GaugesReadyJK3MP( ) const {
	return gameLocal.isServer || gauges.Matches( pilotSpawnId, pilotLife );
}

void jkxMount::ApplyGaugesJK3MP( ) {
	// A promotion event may precede the snapshot that installs its pilot.
	// Keep it pending but remove the old lock before another rider can see it.
	spawnArgs.Delete( "rocketTarget" );
	if ( !gauges.Matches( pilotSpawnId, pilotLife ) ) {
		return;
	}
	spawnArgs.SetInt( "rounds1", gauges.primary );
	spawnArgs.SetInt( "rounds2", gauges.secondary );
	spawnArgs.SetBool( "weaponLinked1", ( gauges.links & 1 ) != 0 );
	spawnArgs.SetBool( "weaponLinked2", ( gauges.links & 2 ) != 0 );
	if ( gauges.lock != -1 ) {
		spawnArgs.SetInt( "rocketTarget", gauges.lock );
	}
}

void jkxMount::ReleaseReplicaMP( ) {
	for ( int i = GetNumPositions( ) - 1; gameLocal.isClient && i >= 0; --i ) {
		if ( i <= maxPassengers ) {
			seatCamera[ i ].time = -1;
		}
		idActor *driver = GetPosition( i )->GetDriver( );
		if ( driver ) {
			driver->ReleaseMountMP( this );
		}
	}
}

static void StopReplicaLoopJK3MP( jkxMount &mount ) {
	// A stale snapshot can arrive outside a new prediction frame or
	// after an instance change. Stop only our existing local channel.
	if ( mount.spawnArgs.GetBool( "vehReplicaLoop" ) ) {
		idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, mount.GetSoundEmitter( ) );
		if ( emitter ) {
			emitter->StopSound( SND_CHANNEL_AMBIENT );
		}
		mount.spawnArgs.Delete( "vehReplicaLoop" );
	}
}

bool jkxMount::ClientStale( ) {
	waterJumpUntil = serverWaterJumpUntil = 0;
	StopReplicaLoopJK3MP( *this );
	spawnArgs.Delete( "vehEngineStopped" );
	spawnArgs.Delete( "vehEngineStartPending" );
	pilotLock = { };
	StopExhaust( );
	nextVehicleFX = 0;
	ReleaseReplicaMP( );
	return rvVehicleAnimated::ClientStale( );
}

// Q4's position snapshot contains only the weapon index. The player bind
// identifies a joint but can outlive a pilot's life, so require both records.
void jkxMount::WriteToSnapshot( idBitMsgDelta &msg ) const {
	if ( !jkx::MountModelJK3MP( modelChoice ) || spawnArgs.FindKey( "vehicleModel_254" ) ) {
		gameLocal.Error( "Too many mount models on %s", GetName( ) );
		return;
	}
	rvVehicleAnimated::WriteToSnapshot( msg );
	msg.WriteLong( pilotSpawnId );
	msg.WriteLong( pilotLife );
	msg.WriteByte( jkx::mountDamageVersionJK3MP );
	msg.WriteByte( modelChoice + 1 );
	msg.WriteLong( health );
	msg.WriteFloat( speed );
	msg.WriteLong( turboTime );
	if ( Fighter( ) ) {
		msg.WriteByte( jkx::fighterVersionJK3MP );
		msg.WriteFloat( fighterImpact.pitch );
		msg.WriteFloat( fighterImpact.roll );
		msg.WriteLong( spawnArgs.GetInt( "impactDebounce" ) );
		WriteHyperspaceJK3MP( msg );
		const jkx::fighterTimingMP_t timing = jkx::FighterTimingJK3MP(
			gameLocal.time, spawnArgs.GetInt( "vehDropUntil" ), spawnArgs.GetInt( "fighterStrafe" ) );
		msg.WriteBits( spawnArgs.GetInt( "fighterPose" ), 2 );
		msg.WriteLong( timing.value );
		msg.WriteLong( spawnArgs.GetInt( "boardingUntil" ) );
		msg.WriteBits( timing.dropping, 1 );
	} else {
		// Mount animations and drive poses never overlap. A zero boarding
		// deadline selects the driving form of the existing two pose bits.
		const int  until   = spawnArgs.GetInt( "boardingUntil" );
		const bool driving = ArenaGroundMount( ) && gameLocal.time >= until;
		const int  pose	   = driving ? ( spawnArgs.GetBool( "slideBraking" ) ? 1 : 0 ) : boardingPose;
		msg.WriteBits( pose, 2 );
		msg.WriteLong( boardingStart );
		msg.WriteLong( driving ? 0 : until );
		msg.WriteBits( spawnArgs.GetBool( "vehFlying" ), 1 );
	}
	const jkx::shipStatusMP_t status = { spawnArgs.GetInt( "vehShields" ), spawnArgs.GetInt( "vehDamageFlags" ),
										 spawnArgs.GetInt( "vehRemovedSurfaces" ) };
	msg.WriteLong( status.Packed( ) );
	msg.WriteLong( spawnArgs.GetInt( "electrifyTime" ) );
}

void jkxMount::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	rvVehicleAnimated::ReadFromSnapshot( msg );
	// Rewind speculative ledge contacts with the snapshot velocity.
	waterJumpUntil	   = jkx::WaterJumpActiveJK3MP( gameLocal.time, serverWaterJumpUntil ) ? serverWaterJumpUntil : 0;
	const int incoming = msg.ReadLong( );
	const int life	   = msg.ReadLong( );
	if ( msg.ReadByte( ) != jkx::mountDamageVersionJK3MP || spawnArgs.FindKey( "vehicleModel_254" ) ) {
		gameLocal.Error( "Incompatible Academy mount snapshot on %s", GetName( ) );
		return;
	}
	const int choice = msg.ReadByte( ) - 1;
	if ( !jkx::MountModelJK3MP( choice ) ) {
		gameLocal.Error( "Invalid mount model index %d on %s", choice, GetName( ) );
		return;
	}
	const bool changedPilot = incoming != pilotSpawnId || life != pilotLife;
	if ( changedPilot ) {
		ReleaseReplicaMP( );
		pilotSpawnId = incoming;
		pilotLife	 = life;
		ApplyGaugesJK3MP( );
	}
	const bool changeModel = choice >= 0 && choice != modelChoice;
	if ( changeModel ) {
		const char *model = spawnArgs.GetString( va( "vehicleModel_%d", choice ) );
		if ( *model ) {
			modelChoice = choice;
			SetModel( model );
			spawnArgs.Set( "model", model );
		}
	}
	health	  = msg.ReadLong( );
	speed	  = msg.ReadFloat( );
	SampleEngineJK3MP( spawnArgs, speed );
	turboTime = msg.ReadLong( );
	if ( Fighter( ) ) {
		if ( msg.ReadByte( ) != jkx::fighterVersionJK3MP ) {
			gameLocal.Error( "Incompatible Academy fighter snapshot on %s", GetName( ) );
			return;
		}
		fighterImpact.pitch = msg.ReadFloat( );
		fighterImpact.roll	= msg.ReadFloat( );
		spawnArgs.SetInt( "impactDebounce", msg.ReadLong( ) );
		ReadHyperspaceJK3MP( msg );
	} else if ( predictedSpeederImpacts.Num( ) ) {
		// Unlike fighter state, the speeder timer is client-local. Discard
		// future contacts before resimulating from the received hull speed.
		// The strict 200 ms gate permits at most one overlapping deadline.
		int retained = 0;
		for ( int i = 0; i < predictedSpeederImpacts.Num( ); ++i ) {
			const int deadline = predictedSpeederImpacts[ i ];
			if ( jkx::RetainSpeederImpactJK3MP( deadline, gameLocal.time, changedPilot ) ) {
				retained = deadline;
				break;
			}
		}
		predictedSpeederImpacts.SetNum( retained ? 1 : 0 );
		if ( retained ) {
			predictedSpeederImpacts[ 0 ] = retained;
		}
		spawnArgs.SetInt( "impactDebounce", retained );
	}
	const int pose	= msg.ReadBits( 2 );
	const int start = msg.ReadLong( );
	spawnArgs.SetInt( "boardingUntil", msg.ReadLong( ) );
	const bool				  flying = msg.ReadBits( 1 ) != 0;
	const jkx::shipStatusMP_t status = jkx::ShipStatusJK3MP( msg.ReadLong( ) );
	spawnArgs.SetInt( "vehShields", status.shields );
	spawnArgs.SetInt( "vehShieldTenths", jkx::ShieldTenthsJK3( status.shields, spawnArgs.GetInt( "veh_shields" ) ) );
	spawnArgs.SetInt( "vehDamageFlags", status.flags );
	spawnArgs.SetInt( "electrifyTime", msg.ReadLong( ) );
	const int previous = spawnArgs.GetInt( "vehRemovedSurfaces" );
	if ( previous != status.removed || changeModel ) {
		// Rewind and demo seeks can reattach components. Leave the other
		// native surface suppression bits alone, including the walker hatch.
		renderEntity.suppressSurfaceMask &= ~jkx::ShipSurfaceMaskJK3MP( spawnArgs, previous );
		renderEntity.suppressSurfaceMask |= jkx::ShipSurfaceMaskJK3MP( spawnArgs, status.removed );
		spawnArgs.SetInt( "vehRemovedSurfaces", status.removed );
	}
	if ( Fighter( ) ) {
		boardingPose						= 0;
		boardingStart						= 0;
		const jkx::fighterTimingMP_t timing = { start, flying };
		spawnArgs.SetInt( "vehDropUntil", timing.DropUntil( ) );
		spawnArgs.SetInt( "fighterStrafe", timing.Strafe( ) );
		viewAxis = viewAngles.ToMat3( );
		// The driver's bind can resolve later in this snapshot. Only remote
		// hulls skip the local Pmove obstruction test.
		idPlayer  *local  = gameLocal.GetLocalPlayer( );
		const bool remote = !local || !OwnsSeatMP( *local );
		jkx::ApplyFighterHullJK3MP( *this, physicsObj, viewAngles, remote );
		if ( health > 0 ) {
			SetFlightPose( pose );
		}
		UpdateVisuals( );
		return;
	}
	boardingPose  = pose;
	boardingStart = start;
	spawnArgs.SetBool( "vehFlying", flying );
	if ( ArenaGroundMount( ) ) {
		const bool driving = !spawnArgs.GetInt( "boardingUntil" );
		spawnArgs.SetBool( "slideBraking", driving && boardingPose == 1 );
		if ( driving ) {
			boardingPose = 0;
			if ( health > 0 && !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) ) {
				jkx::AnimalGaitJK3( animator, speed, spawnArgs.GetFloat( "veh_speedMax" ), false,
									gameLocal.time < turboTime );
			}
		}
	}
	if ( ArenaWalker( *this ) ) {
		viewAxis = jkx::WalkerPoseJK3( animator, viewAngles );
		if ( health > 0 ) {
			// A remote pilot's walk button isn't in the mount snapshot.
			const float maximum = spawnArgs.GetFloat( "veh_speedMax" );
			jkx::WalkerGaitJK3( animator, speed, maximum, speed <= maximum * 0.275f, pilotSpawnId != 0 );
		}
	} else {
		viewAxis = viewAngles.ToMat3( );
	}
	UpdateVisuals( );
}

// Only the local player's SetInput path steps the mount. Snapshot entities
// can tick in either order, and a corrected command must be replayed again.
void jkxMount::PredictMountJK3MP( ) {
	const bool walker  = ArenaWalker( *this );
	const bool fighter = Fighter( );
	if ( !gameLocal.isClient || ( !walker && !fighter && !ArenaGroundMount( ) ) || GetNumPositions( ) < 1 ||
		 health <= 0 || IsFrozen( ) || !IsMovementEnabled( ) || vfl.scripted ||
		 gameLocal.time < spawnArgs.GetInt( "boardingUntil" ) ) {
		return;
	}
	const rvVehiclePosition &seat  = *GetPosition( 0 );
	idActor					*pilot = seat.GetDriver( );
	if ( !pilot || pilot != gameLocal.GetLocalPlayer( ) || pilot->GetVehicleController( ).GetVehicle( ) != this ||
		 !jkx::PilotCommandJK3MP( OwnsSeatMP( *pilot ), pilot->GetVehicleController( ).GetPosition( ),
								  pilot->GetBindMaster( ) == this, seat.fl.inputValid ) ) {
		return;
	}
	if ( fighter ) {
		FlyFighter( seat );
	} else if ( walker ) {
		ProcessWalkerJK3MP( seat );
	} else {
		ProcessGroundJK3MP( seat );
	}
	RunPhysics( );
	if ( !fighter ) {
		FinishHoverJK3MP( );
	}
	// The separate CG_Player replica debug path is commented out in Raven.
	if ( gameLocal.isNewFrame ) {
		jkx::VehicleBoundsJK3MP( physicsObj.GetBounds( ) + physicsObj.GetOrigin( ) );
	}
	AttachRiders( );
	UpdateVisuals( );
}

void jkxMount::ClientPredictionThink( ) {
	// rvVehicleAnimated normally calls Think on clients. Never replay
	// pilot orders, projectile creation or collision damage on a replica.
	if ( GetNumPositions( ) < 1 || fl.networkStale ) {
		return;
	}
	if ( gameLocal.isNewFrame && spawnArgs.FindKey( "snd_soundLoop" ) ) {
		// Academy keeps loopSound through promotion. Use the actual pilot
		// identity even before that rider's separate bind reaches the PVS.
		const idPlayer *viewer = gameLocal.GetLocalPlayer( );
		const bool		loop   = jkx::EngineLoopJK3MP( pilotSpawnId, !IsHidden( ), vfl.dead,
													   viewer && viewer->GetInstance( ) == GetInstance( ) );
		if ( loop != spawnArgs.GetBool( "vehReplicaLoop" ) ) {
			if ( loop ) {
				StartSound( "snd_soundLoop", SND_CHANNEL_AMBIENT, 0, false, NULL );
				spawnArgs.SetBool( "vehReplicaLoop", true );
			} else {
				StopReplicaLoopJK3MP( *this );
			}
		}
	}
	idActor *previous = GetPosition( 0 )->GetDriver( );
	if ( previous ) {
		previous->ResolveMountMP( );
	}
	idEntityPtr<idEntity> ref;
	if ( pilotSpawnId && ref.SetSpawnId( pilotSpawnId ) ) {
		idEntity *candidate = ref.GetEntity( );
		if ( candidate && candidate != previous && candidate->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<idActor *>( candidate )->ResolveMountMP( );
		}
	}
	idActor *pilot = GetPosition( 0 )->GetDriver( );
	if ( pilot && boardingPose && gameLocal.time < spawnArgs.GetInt( "boardingUntil" ) ) {
		const bool	animal = !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" );
		const char *pose  = jkx::BoardingAnimJK3( animal, boardingPose == 1 ? 1.0f : boardingPose == 2 ? -1.0f : 0.0f );
		idAnimator *rider = pilot->GetAnimator( );
		const int	clip  = rider->GetAnim( pose );
		if ( clip && ( rider->CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) != clip ||
					   rider->CurrentAnim( ANIMCHANNEL_ALL )->GetStartTime( ) != boardingStart ) ) {
			const int blend = RiderBlendJK3MP( *rider, pose );
			rider->ClearAllAnims( boardingStart, blend );
			rider->PlayAnim( ANIMCHANNEL_ALL, clip, boardingStart, blend );
		}
		// A late join sees the animal and pilot at the same point in
		// the original mounting cycle, including across a pause.
		if ( animal ) {
			const int	 mountClip = animator.GetAnim( pose );
			idAnimBlend *current   = animator.CurrentAnim( ANIMCHANNEL_ALL );
			if ( mountClip && ( current->AnimNum( ) != mountClip || current->GetStartTime( ) != boardingStart ) ) {
				animator.PlayAnim( ANIMCHANNEL_ALL, mountClip, boardingStart, RiderBlendJK3MP( animator, pose ) );
			}
		}
	}
	// Local presentation needs the command just installed by SetInput.
	if ( !pilot || pilot != gameLocal.GetLocalPlayer( ) ) {
		AttachRiders( );
	}
	UpdateAnimation( );
	Present( );
	UpdateExhaust( );
}
