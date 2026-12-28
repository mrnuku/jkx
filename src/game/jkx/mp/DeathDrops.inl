// Copyright (C) 2026 JKX
#include "../OutcastRandom.h"
#include "../jk3mp/Siege.h"
#include "DeathDrops.h"
#include "../jk3mp/ai/Recovery.h"
#include "../../Item.h"

void jkxMultiplayerPlayer::ReturnCarriedFlag( bool suicide, bool noDrop ) {
	const bool falling = noCorpse || EventIsPosted( &EV_FallingToDeath );
	if ( !gameLocal.isServer || gameLocal.gameType != GAME_CTF ||
		 !jkx::ReturnFlagOnDeath( gameLocal.GameVariant( ), suicide, falling, noDrop ) ) {
		return;
	}
	if ( PowerUpActive( POWERUP_CTF_MARINEFLAG ) ) {
		rvItemCTFFlag::ResetFlag( POWERUP_CTF_MARINEFLAG );
	} else if ( PowerUpActive( POWERUP_CTF_STROGGFLAG ) ) {
		rvItemCTFFlag::ResetFlag( POWERUP_CTF_STROGGFLAG );
	}
}

static idEntity *LaunchItem( idPlayer &player, const char *pickup, int slot, int quantity, const idVec3 &velocity,
							 bool disarmed, idActor *victim = NULL ) {
	idActor		  &source  = victim ? *victim : player;
	const bool academy = player.GetGameTitle( ) == jkx::GAME_JK3;
	const idAngles angles( jkx::LaunchPitch( slot, academy ), velocity.ToYaw( ), jkx::LaunchRoll( slot, academy ) );
	idDict args;
	args.SetVector( "origin", jkx::OutcastActorOrigin( source ) );
	args.SetInt( "instance", source.GetInstance( ) );
	args.SetMatrix( "rotation", angles.ToMat3( ) );
	args.SetInt( slot ? "tossCount" : "count", quantity );
	if ( disarmed ) {
		args.SetInt( "tossOwner", gameLocal.GetSpawnId( &source ) );
		args.SetInt( "tossUntil", gameLocal.time + 1500 );
	}
	idEntity *item = player.DropItem( pickup, args, velocity );
	if ( item ) {
		item->PostEventMS( &EV_Remove, 30000 );
		if ( d_predictionLog.GetBool( ) ) {
			const idVec3 offset = item->GetPhysics( )->GetOrigin( ) - source.GetPhysics( )->GetOrigin( );
			gameLocal.Printf( "JKX_LAUNCH_ITEM slot=%d item=%d weapon=%d offset=%.2f speed=%.2f pitch=%.0f roll=%.0f "
							  "until=%d time=%d\n",
							  source.entityNumber, item->entityNumber, slot, offset.z,
							  item->GetPhysics( )->GetLinearVelocity( ).Length( ), angles.pitch, angles.roll,
							  item->spawnArgs.GetInt( "tossUntil" ), gameLocal.time );
		}
	}
	return item;
}

bool jkx::LaunchNPCWeaponJK3MP( idPlayer &caster, idActor &owner, int slot, int count, const idVec3 &velocity ) {
	// The player declaration owns the converted weapon drops. The NPC
	// supplies the actual launch origin, pickup lock and instance.
	const char *pickup = caster.spawnArgs.GetString( va( "def_toss%d", slot ) );
	return *pickup && LaunchItem( caster, pickup, slot, count, velocity, true, &owner );
}

static void DropDeathItem( jkxMultiplayerPlayer &player, const char *pickup, int slot, int quantity, float angle ) {
	const idAngles angles( 0, player.viewAngles.yaw + angle, 0 );
	idVec3 velocity = angles.ToForward( ) * 150.0f;
	velocity.z += 200.0f + ( player.GetGameTitle( ) == jkx::GAME_JK3 ? jk2::RandomFloat( gameLocal.random, -1.0f, 1.0f )
																 : gameLocal.random.CRandomFloat( ) ) * 50.0f;
	idEntity *item = LaunchItem( player, pickup, slot, quantity, velocity, false );
	if ( item && d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_DEATH_DROP slot=%d item=%d weapon=%d count=%d time=%d\n", player.entityNumber,
						  item->entityNumber, slot, quantity, gameLocal.time );
	}
}

void jkxMultiplayerPlayer::TossClientItems( ) {
	if ( !gameLocal.isServer || spectating || noCorpse || EventIsPosted( &EV_FallingToDeath ) || jkx::SiegeJK3MP( ) ) {
		return;
	}
	const int slot = jkx::DeathDropSlot( GetCurrentWeapon( ), GetIdealWeapon( ), weapon && weapon->IsLowering( ),
										inventory.weapons, GetGameTitle( ) == jkx::GAME_JK3 );
	if ( slot && WeaponReserve( slot ) > 0 ) {
		const char *pickup = spawnArgs.GetString( va( "def_toss%d", slot ) );
		if ( *pickup ) {
			// Unlike Force Pull, death drops use the full item quantity,
			// even if the victim had just one shot left.
			DropDeathItem( *this, pickup, slot, jkx::ArenaPickupQuantity( slot, GetGameTitle( ) == jkx::GAME_JK3 ), 0.0f );
		}
	}
	// The native CTF owner handles flags. Drop timed pickups in tag order.
	const int timers[] = { lightUntil, darkUntil, boonUntil, ysalamiriUntil };
	float	  angle	   = 45.0f;
	for ( int i = 0; i < 4; ++i ) {
		const int seconds = jkx::DeathPowerupSeconds( timers[ i ], gameLocal.time, gameLocal.gameType == GAME_TDM );
		if ( seconds ) {
			const char *pickup =
				spawnArgs.GetString( va( "toss_powerup_%d", i + 12 ), i == 2 ? "toss_force_boon" : "" );
			if ( *pickup ) {
				DropDeathItem( *this, pickup, 0, seconds, angle );
				angle += 45.0f;
			}
		}
	}
}
