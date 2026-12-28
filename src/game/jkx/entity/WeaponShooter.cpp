// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../weapon/DeployedCharge.h"
#include "../weapon/WeaponFire.h"
#include "../weapon/WeaponMelee.h"
#include "../ai/NPC.h"
#include "../sp/vehicle/WalkerShot.h"
#include "../weapon/Blaster.h"
#include "../weapon/BoltProjectile.h"
#include "MapShooter.h"
#include "WeaponShooter.h"
#include "WeaponShooterPolicy.h"

static const idEventDef EV_WeaponShooterAim( "<jkxWeaponShooterAim>" );
static const idEventDef EV_WeaponShooterFire( "<jkxWeaponShooterFire>" );

CLASS_DECLARATION( idEntity, jkxWeaponShooter )
EVENT( EV_Activate, jkxWeaponShooter::Event_Use )
EVENT( EV_WeaponShooterAim, jkxWeaponShooter::Event_Aim )
EVENT( EV_WeaponShooterFire, jkxWeaponShooter::Event_Fire )
END_CLASS

void jkxWeaponShooter::Spawn( ) {
	if ( gameLocal.isClient || GetGameTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	if ( *spawnArgs.GetString( "source_target" ) ) {
		PostEventMS( &EV_WeaponShooterAim, 100 );
	} else {
		viewAngles = spawnArgs.GetAngles( "angles" );
	}
}

void jkxWeaponShooter::Save( idSaveGame *savefile ) const {
	// Native events persist the next think, including any jitter already drawn.
	savefile->WriteAngles( viewAngles );
	enemy.Save( savefile );
	savefile->WriteVec3( pos1 );
	savefile->WriteBool( firing );
}

void jkxWeaponShooter::Restore( idRestoreGame *savefile ) {
	savefile->ReadAngles( viewAngles );
	enemy.Restore( savefile );
	savefile->ReadVec3( pos1 );
	savefile->ReadBool( firing );
}

bool jkxWeaponShooter::ArenaShooter( const idEntity *owner ) {
	return gameLocal.isMultiplayer && owner &&
		   jkx::ArenaShooter( jkx::GameVariant( owner->GetGameTitle( ), true ), owner->IsType( jkxMapShooter::Type ),
							  owner->IsType( jkxWeaponShooter::Type ) );
}

bool jkxWeaponShooter::ThermalTarget( const idEntity *&entity, idVec3 &target ) const {
	entity = enemy.GetEntity( );
	target = entity ? entity->GetPhysics( )->GetOrigin( ) : pos1;
	return jkx::ShooterLobTarget( gameLocal.isMultiplayer, *spawnArgs.GetString( "source_target" ) != '\0',
								  entity != NULL, pos1 != vec3_origin );
}

void jkxWeaponShooter::Event_Aim( ) {
	enemy				   = NULL;
	const char *targetName = spawnArgs.GetString( "source_target" );
	int			first	   = 0;
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *other = gameLocal.entities[ i ];
		if ( !other || other->GetInstance( ) != GetInstance( ) ||
			 idStr::Icmp( targetName, other->spawnArgs.GetString( "source_targetname" ) ) ) {
			continue;
		}
		const int slot = other->spawnArgs.GetInt( "q3_source_entity" );
		if ( !enemy.GetEntity( ) || jkx::EarlierShooterTarget( slot, first ) ) {
			first = slot;
			enemy = other;
		}
	}

	// Raven keeps pos1 for thermal lobs after a failed lookup. A static
	// import hint can seed that position but cannot keep an expired
	// info_null alive or restart the aim callback after target loss.
	const idEntity *match = enemy.GetEntity( );
	idVec3			target;
	if ( match ) {
		target = match->GetPhysics( )->GetOrigin( );
		spawnArgs.Delete( "aim_origin" );
	} else if ( !spawnArgs.GetVector( "aim_origin", "0 0 0", target ) ) {
		return;
	}
	pos1				= target;
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idVec3		 direction;
	for ( int i = 0; i < 3; ++i ) {
		direction[ i ] = jkx::WeaponShooterAim( gameLocal.isMultiplayer, origin[ i ], target[ i ] );
	}
	viewAngles = direction.ToAngles( );
	if ( match ) {
		PostEventMS( &EV_WeaponShooterAim, 100 );
	}
}

void jkxWeaponShooter::Event_Use( idEntity *activator ) {
	if ( gameLocal.isClient || GetGameTitle( ) != jkx::GAME_JK3 || IsUseInactive( ) ) {
		return;
	}
	if ( firing ) {
		// In SP the repeat callback is cleared. MP just clears nextthink,
		// so a subsequent use still enters the stop branch.
		CancelEvents( &EV_WeaponShooterFire );
		firing = gameLocal.isMultiplayer;
		return;
	}
	Event_Fire( );
}

void jkxWeaponShooter::Event_Fire( ) {
	idEntityPtr<idEntity> self	= this;
	const bool			  fired = FireWeapon( );
	if ( !self.GetEntity( ) ) {
		return;
	}
	// misc_weapon_shooter_fire schedules the next think after FireWeapon,
	// even when the weapon produces no missile. Diagnose once per activation.
	if ( !fired && !firing ) {
		gameLocal.Warning( "misc_weapon_shooter %s cannot fire %s", GetName( ), spawnArgs.GetString( "weapon" ) );
	}
	if ( spawnArgs.GetInt( "source_spawnflags" ) & 2 ) {
		// Both games have a single think slot. Repeating fire replaces
		// the aim callback and holds the last sampled direction.
		CancelEvents( &EV_WeaponShooterAim );
		firing			   = true;
		const float random = spawnArgs.GetFloat( "random" );
		const float draw   = !gameLocal.isMultiplayer && random ? gameLocal.random.RandomFloat( ) : 0.0f;
		const int wait = jkx::WeaponShooterWait( gameLocal.isMultiplayer, spawnArgs.GetFloat( "wait" ), random, draw );
		PostEventMS( &EV_WeaponShooterFire, Max( 1, wait ) );
	}
}

jkx::weapon_t jkxWeaponShooter::ShooterWeapon( const char *name ) {
	using jkx::weapon_t;
	if ( !*name ) {
		return weapon_t::WP_BLASTER;
	}
	if ( gameLocal.isMultiplayer &&
		 ( !idStr::Icmp( name, "WP_BLASTER_PISTOL" ) || !idStr::Icmp( name, "WP_BRYAR_OLD" ) ) ) {
		return weapon_t::WP_BRYAR_PISTOL;
	}

	static const struct {
		const char *name;
		weapon_t	weapon;
	} choices[] = { { "WP_BOT_LASER", weapon_t::WP_BOT_LASER },
					{ "WP_STUN_BATON", weapon_t::WP_STUN_BATON },
					{ "WP_MELEE", weapon_t::WP_MELEE },
					{ "WP_JAWA", weapon_t::WP_JAWA },
					{ "WP_TUSKEN_RIFLE", weapon_t::WP_TUSKEN_RIFLE },
					{ "WP_TUSKEN_STAFF", weapon_t::WP_TUSKEN_STAFF },
					{ "WP_NOGHRI_STICK", weapon_t::WP_NOGHRI_STICK },
					{ "WP_SCEPTER", weapon_t::WP_SCEPTER },
					{ "WP_BRYAR_PISTOL", weapon_t::WP_BRYAR_PISTOL },
					{ "WP_BLASTER_PISTOL", weapon_t::WP_BLASTER_PISTOL },
					{ "WP_BLASTER", weapon_t::WP_BLASTER },
					{ "WP_DISRUPTOR", weapon_t::WP_DISRUPTOR },
					{ "WP_BOWCASTER", weapon_t::WP_BOWCASTER },
					{ "WP_REPEATER", weapon_t::WP_REPEATER },
					{ "WP_DEMP2", weapon_t::WP_DEMP2 },
					{ "WP_FLECHETTE", weapon_t::WP_FLECHETTE },
					{ "WP_ROCKET_LAUNCHER", weapon_t::WP_ROCKET_LAUNCHER },
					{ "WP_THERMAL", weapon_t::WP_THERMAL },
					{ "WP_TRIP_MINE", weapon_t::WP_TRIP_MINE },
					{ "WP_DET_PACK", weapon_t::WP_DET_PACK },
					{ "WP_CONCUSSION", weapon_t::WP_CONCUSSION } };

	for ( int i = 0; i < int( sizeof( choices ) / sizeof( choices[ 0 ] ) ); ++i ) {
		if ( !idStr::Icmp( name, choices[ i ].name ) ) {
			const weapon_t weapon = choices[ i ].weapon;
			return gameLocal.isMultiplayer &&
						   ( weapon == weapon_t::WP_BOT_LASER || jkx::AcademySpecialistWeapon( weapon ) )
					   ? weapon_t::WP_NONE
					   : weapon;
		}
	}
	return weapon_t::WP_NONE;
}

bool jkxWeaponShooter::FireMountedSP( int walker, const idVec3 &start, idVec3 direction ) {
	idStr key;
	if ( walker ) {
		key = jkx::WalkerShotSP( walker, true );
		// With no enemy the AT-ST uses the last muzzle direction. With a
		// live one FireWeapon recomputes SPOT_HEAD on each repeating shot.
		idEntity *target = enemy.GetEntity( );
		if ( target ) {
			const idVec3 head = target->IsType( idActor::Type )
									? jk2::ActorHeadSpot( *static_cast<idActor *>( target ) )
									: target->GetPhysics( )->GetOrigin( );
			direction		  = head - start;
			if ( direction.Normalize( ) == 0.0f ) {
				return false;
			}
		}
	} else {
		// The dummy has a client, but neither an NPC record nor a gun
		// owner. WP_EmplacedFire uses the full-speed, full-damage shot.
		key = spawnArgs.GetString( "def_emplaced_projectile", "emplaced_round" );
	}
	idDict args;
	args.SetInt( "instance", GetInstance( ) );
	idEntity *entity = gameLocal.SpawnEntityDef( key, &args );
	if ( !entity || !entity->IsType( idProjectile::Type ) ) {
		if ( entity ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		return false;
	}
	idProjectile &shot = *static_cast<idProjectile *>( entity );
	if ( walker ) {
		jkx::BindWalkerShotSP( shot, GetGameTitle( ), walker );
	}
	shot.Create( this, start, direction );
	shot.Launch( start, direction, vec3_origin );
	return true;
}

bool jkxWeaponShooter::FireWeapon( ) {
	using jkx::weapon_t;
	const char	*name	   = spawnArgs.GetString( "weapon" );
	const bool	 alternate = ( spawnArgs.GetInt( "source_spawnflags" ) & 1 ) != 0;
	const idMat3 aim	   = viewAngles.ToMat3( );
	idVec3		 start	   = GetPhysics( )->GetOrigin( );
	weapon_t	 weapon	   = ShooterWeapon( name );
	if ( !gameLocal.isMultiplayer ) {
		const bool side = !idStr::Icmp( name, "WP_ATST_SIDE" );
		if ( side || !idStr::Icmp( name, "WP_ATST_MAIN" ) ) {
			return FireMountedSP( jkx::WalkerShooterIndex( side, alternate ), start, aim[ 0 ] );
		}
		const bool rapid = !idStr::Icmp( name, "WP_RAPID_FIRE_CONC" );
		if ( ( rapid && !alternate ) || !idStr::Icmp( name, "WP_EMPLACED_GUN" ) ||
			 !idStr::Icmp( name, "WP_TIE_FIGHTER" ) ) {
			return FireMountedSP( 0, start, aim[ 0 ] );
		}
		if ( rapid ) {
			weapon = weapon_t::WP_REPEATER;
		}
	} else if ( !idStr::Icmp( name, "WP_EMPLACED_GUN" ) ) {
		// OpenJK's zeroed client has no emplacedIndex. WP_FireEmplaced
		// returns before spawning a missile, leaving repeat timing intact.
		return true;
	}
	const jkx::npcAttack_t request = jkx::ShooterAttackJK3( gameLocal.isMultiplayer, weapon, alternate );
	if ( weapon == weapon_t::WP_NONE &&
		 jkx::SilentShooterJK3SP( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ), name ) ) {
		if ( g_debugWeapon.GetBool( ) ) {
			gameLocal.Printf( "WEAPON_SHOOTER_NO_SHOT time=%d source=%s weapon=%s\n", gameLocal.time, GetName( ),
							  name );
		}
		return true;
	}
	if ( request == jkx::npcAttack_t::Animation ) {
		return true;
	}
	if ( request == jkx::npcAttack_t::Melee || weapon == weapon_t::WP_STUN_BATON ) {
		// MP's melee code bypasses CalcMuzzlePoint. G_ClientForShooter
		// initializes neither ps.origin nor viewheight nor a right hook.
		if ( gameLocal.isMultiplayer ) {
			if ( weapon == weapon_t::WP_MELEE ) {
				jkxWeaponMelee::PunchJK3MP( *this, vec3_origin, aim, 1 );
			} else {
				jkxWeaponFire::FireStunBatonMP( *this, vec3_origin, aim, aim[ 0 ] );
			}
		} else if ( request == jkx::npcAttack_t::Melee ) {
			jkxWeaponMelee::Melee( *this, start, aim[ 0 ], alternate );
		} else {
			StartSoundShader( declManager->FindSound( "baton_fire", false ), SND_CHANNEL_WEAPON, 0, false, NULL );
			jkxWeaponFire::FireStunBaton( *this, start, aim[ 0 ] );
		}
		// A miss is still a valid shot and may schedule another attack.
		return true;
	}
	if ( weapon == weapon_t::WP_NOGHRI_STICK ) {
		// Both SP sources dereference NPC->currentAim unconditionally here.
		// A point shooter has no NPC. Let the caller diagnose this profile.
		return false;
	}
	const idDict *definition = jkxWeaponFire::Definition( weapon );
	if ( !definition ) {
		return false;
	}
	const bool alt = request == jkx::npcAttack_t::Secondary;
	if ( weapon == weapon_t::WP_DET_PACK && alt ) {
		jkxDeployedCharge::DetonateDetPacks( this );
		return true;
	}
	const char *key =
		gameLocal.isMultiplayer ? "" : definition->GetString( alt ? "def_npcaltprojectile" : "def_npcprojectile" );
	if ( !*key ) {
		key = definition->GetString( alt ? "def_altprojectile" : "def_projectile" );
	}
	const bool hitscan = !*key;
	if ( hitscan ) {
		key = definition->GetString( alt ? "def_althitscan" : "def_hitscan" );
	}
	if ( !*key ) {
		return false;
	}

	// SP keeps the authored muzzle current indefinitely. MP computes its
	// weapon offset from the dummy client's zero viewheight instead.
	if ( gameLocal.isMultiplayer ) {
		start = jkxWeaponFire::CalcMuzzlePointMP( weapon, true, start, aim );
	}
	start = jkxBoltProjectile::TraceSetStart( *this, start, weapon, alt );

	// The shooter has no charge command. Raven's zero-initialized client
	// measures held time from the beginning of the level.
	const jkx::weaponFireProfile_t profile = jkxWeaponFire::Profile( *this, weapon, alt, gameLocal.time );
	if ( gameLocal.isMultiplayer && alt && jkx::BryarPistol( weapon ) &&
		 !idStr::Icmp( key, "bryar_player_projectile_alt" ) ) {
		key = jkx::BryarProjectileMP( profile.charge );
	}
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "WEAPON_SHOOTER time=%d source=%s weapon=%s alt=%d muzzle=%s direction=%s\n", gameLocal.time,
						  GetName( ), spawnArgs.GetString( "weapon" ), alt, start.ToString( ), aim[ 0 ].ToString( ) );
	}
	if ( hitscan ) {
		const idDict *data = gameLocal.FindEntityDefDict( key, false );
		if ( !data ) {
			return false;
		}
		idDict attack = *data;
		jkxWeaponFire::PrepareHitscan( attack, weapon, alt, profile.charge );
		gameLocal.HitScan( attack, start, aim[ 0 ], start, this, false, profile.power );
		return true;
	}
	idDict args;
	args.SetInt( "instance", GetInstance( ) );
	if ( weapon == weapon_t::WP_THERMAL && !gameLocal.isMultiplayer && spawnArgs.GetInt( "delay" ) ) {
		// WP_FireThermalDetonator interprets the shooter's delay as speed.
		args.SetFloat( "speed", spawnArgs.GetFloat( "delay" ) );
	}
	for ( int i = 0; i < profile.numProjectiles; ++i ) {
		float  bowSpeed = 0.0f;
		idVec3 dir = aim[ 0 ];
		if ( weapon == weapon_t::WP_BOWCASTER ) {
			dir = jkxWeaponFire::BowcasterShot( *this, aim, alt, i, profile.numProjectiles, 0.0f, bowSpeed );
		} else if ( weapon == weapon_t::WP_BLASTER ) {
			dir = jk2::BlasterDirection( aim, profile.spread );
		} else if ( weapon == weapon_t::WP_FLECHETTE ) {
			dir = jkxWeaponFire::Direction( aim, profile.spread, true, alt, i );
		} else if ( profile.spread ) {
			idAngles shot = viewAngles;
			shot.pitch += gameLocal.random.CRandomFloat( ) * profile.spread;
			shot.yaw += gameLocal.random.CRandomFloat( ) * profile.spread;
			dir = shot.ToForward( );
		}

		idEntity *entity = gameLocal.SpawnEntityDef( key, &args );
		if ( !entity || !entity->IsType( idProjectile::Type ) ) {
			if ( entity ) {
				entity->PostEventMS( &EV_Remove, 0 );
			}
			return false;
		}
		idProjectile *projectile = static_cast<idProjectile *>( entity );
		projectile->Create( this, start, dir );
		if ( !gameLocal.isMultiplayer ) {
			jkxWeaponFire::PrepareProjectile( *projectile, weapon, profile.impactCharge, alt );
		}
		if ( bowSpeed > 0.0f ) {
			projectile->spawnArgs.SetFloat( "speed", bowSpeed );
		}
		projectile->Launch( start, dir, vec3_origin, 0.0f, profile.power );
		// OpenJK's arena shooter starts with a zeroed weaponChargeTime.
		jkxWeaponFire::FinishProjectile( *projectile, weapon, gameLocal.time );
	}
	return true;
}
