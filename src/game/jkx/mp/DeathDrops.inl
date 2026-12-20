#include "../OutcastRandom.h"
#include "../jk3mp/Siege.h"
#include "DeathDrops.h"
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

static void DropDeathItem( jkxMultiplayerPlayer &player, const char *pickup, int slot, int quantity, float angle ) {
	idAngles angles( 0, player.viewAngles.yaw + angle, 0 );
	idVec3 velocity = angles.ToForward( ) * 150.0f;
	velocity.z += 200.0f + ( player.GetGameTitle( ) == jkx::GAME_JK3 ? jk2::RandomFloat( gameLocal.random, -1.0f, 1.0f )
																 : gameLocal.random.CRandomFloat( ) ) * 50.0f;
	if ( slot == 10 || slot == 11 ) {
		angles.pitch = -90.0f;
	}
	if ( slot != 4 && slot != 11 && slot != 9 ) {
		angles.roll = -90.0f;
	}
	idDict args;
	args.SetInt( "instance", player.GetInstance( ) );
	args.SetMatrix( "rotation", angles.ToMat3( ) );
	args.SetInt( slot ? "tossCount" : "count", quantity );
	idEntity *item = player.DropItem( pickup, args, velocity );
	if ( item ) {
		item->PostEventMS( &EV_Remove, 30000 );
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_DEATH_DROP slot=%d item=%d weapon=%d count=%d time=%d\n", player.entityNumber,
							  item->entityNumber, slot, quantity, gameLocal.time );
		}
	}
}

void jkxMultiplayerPlayer::TossClientItems( ) {
	if ( !gameLocal.isServer || spectating || noCorpse || EventIsPosted( &EV_FallingToDeath ) || jkx::SiegeJK3MP( ) ) {
		return;
	}
	const int slot = jkx::DeathDropSlot( GetCurrentWeapon( ), GetIdealWeapon( ), weapon && weapon->IsLowering( ),
										inventory.weapons );
	if ( slot && WeaponReserve( slot ) > 0 ) {
		const char *pickup = spawnArgs.GetString( va( "def_toss%d", slot ) );
		if ( *pickup ) {
			// Unlike Force Pull, death drops use the full item quantity,
			// even if the victim had just one shot left.
			DropDeathItem( *this, pickup, slot, jkx::ArenaPickupQuantity( slot ), 0.0f );
		}
	}
	// The native CTF owner already returns or drops flags. Boon is the
	// remaining timed arena pickup. Its count is in whole seconds.
	const int seconds = jkx::DeathPowerupSeconds( boonUntil, gameLocal.time, gameLocal.gameType == GAME_TDM );
	if ( seconds ) {
		DropDeathItem( *this, "toss_force_boon", 0, seconds, 45.0f );
	}
}
