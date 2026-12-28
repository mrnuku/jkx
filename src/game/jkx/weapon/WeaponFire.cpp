// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Projectile.h"
#include "../common/weapon/MissileBounce.h"
#include "ImpactMark.h"
#include "WeaponFire.h"
#include "../common/weapon/PickupSelection.h"
#include "Bryar.h"
#include "Bowcaster.h"
#include "BoltProjectile.h"
#include "ProjectileLaunch.h"
#include "SaberBlade.h"
#include "Strike.h"
#include "../OutcastRandom.h"
#include "../entity/WeaponShooter.h"
#include "../entity/WeaponShooterPolicy.h"
#include "../force/Powers.h"
#include "../sp/WeaponData.h"
#include "../sp/weapon/LastCharge.h"
#include "../sp/weapon/Lob.h"
#include "../sp/WeaponSelection.h"
#include "../vehicle/Mount.h"
#include "../ai/NPC.h"
#include "../mp/Player.h"
#include "../mp/DuelContact.h"
#include "../mp/DamageContact.h"
#include "../mp/Pickup.h"
#include "../jk3mp/Siege.h"
#include "../mp/Charge.h"
#include "ArsenalPickupPolicy.h"

static idCVar cg_autoswitch( "cg_autoswitch", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER | CVAR_USERINFO,
							 "Weapon pickup selection. 0 off, 1 safe, 2 best. 1 also skips explosives on empty." );

// Shared player and NPC firing. Keep definition identities separate from inventory order.
namespace {
constexpr int WEAPON_COUNT = int( jkx::weapon_t::WP_BOT_LASER ) + 1;

struct weaponIdentity_t {
	const char *attack;
	const char *weaponClass;
};

const weaponIdentity_t weapons[ WEAPON_COUNT ] = { { "", "" },
												   { "saber", "jkxWeaponSaber" },
												   { "bryar", "jkxWeaponBryar" },
												   { "e11", "jkxWeaponE11" },
												   { "disruptor", "jkxWeaponDisruptor" },
												   { "bowcaster", "jkxWeaponBowcaster" },
												   { "repeater", "jkxWeaponRepeater" },
												   { "demp2", "jkxWeaponDEMP2" },
												   { "flechette", "jkxWeaponFlechette" },
												   { "rocket", "jkxWeaponRocket" },
												   { "thermal", "jkxWeaponThermal" },
												   { "tripmine", "jkxWeaponTripMine" },
												   { "detpack", "jkxWeaponDetPack" },
												   { "baton", "jkxWeaponBaton" },
												   { "blaster_pistol", "jkxWeaponBryar" },
												   { "concussion", "jkxWeaponConcussion" },
												   { "melee", "jkxWeaponMelee" },
												   { "jawa", NULL },
												   { "tusken_rifle", NULL },
												   { "tusken_staff", NULL },
												   { "scepter", NULL },
												   { "noghri_stick", NULL },
												   { "bot_laser", NULL } };
}

jkx::weapon_t jkxWeaponFire::FromClass( const char *name ) {
	for ( int i = 1; i < WEAPON_COUNT; ++i ) {
		if ( weapons[ i ].weaponClass && idStr::Icmp( name, weapons[ i ].weaponClass ) == 0 ) {
			return static_cast<jkx::weapon_t>( i );
		}
	}
	return jkx::weapon_t::WP_NONE;
}

jkx::weapon_t jkxWeaponFire::Equipped( const idEntity &target ) {
	jkx::weapon_t weapon = jkx::weapon_t::WP_NONE;
	if ( target.IsType( idPlayer::Type ) ) {
		const int slot = static_cast<const idPlayer &>( target ).GetCurrentWeapon( );
		weapon		   = jkxWeaponFire::FromDefinition( target.spawnArgs.GetString( va( "def_weapon%d", slot ) ) );
	} else if ( target.spawnArgs.GetBool( "saber_equipped" ) ) {
		weapon = jkx::weapon_t::WP_SABER;
	} else if ( !target.spawnArgs.GetBool( "weapon_none" ) ) {
		const char *attack = target.spawnArgs.GetString( "weapon_attack" );
		if ( attack[ 0 ] ) {
			weapon = FromAttack( attack );
		} else if ( target.spawnArgs.GetString( "def_attack_bryar" )[ 0 ] ) {
			weapon = jkx::weapon_t::WP_BRYAR_PISTOL;
		} else if ( target.spawnArgs.FindKey( "def_attack_e11" ) != NULL ) {
			weapon = jkx::weapon_t::WP_BLASTER;
		}
	}
	return weapon;
}

jkx::weapon_t jkxWeaponFire::FromDefinition( const char *name ) {
	for ( int i = 1; i < WEAPON_COUNT; ++i ) {
		if ( jkx::GiveWeaponName( i ) && idStr::Icmp( name, jkx::GiveWeaponName( i ) ) == 0 ) {
			return static_cast<jkx::weapon_t>( i );
		}
	}
	return jkx::weapon_t::WP_NONE;
}

const char *jkxWeaponFire::AttackName( jkx::weapon_t weapon ) {
	const int index = static_cast<int>( weapon );
	return index >= 0 && index < WEAPON_COUNT ? weapons[ index ].attack : "";
}

jkx::weapon_t jkxWeaponFire::FromAttack( const char *name ) {
	for ( int i = 1; i < WEAPON_COUNT; ++i ) {
		if ( idStr::Icmp( name, weapons[ i ].attack ) == 0 ) {
			return static_cast<jkx::weapon_t>( i );
		}
	}
	return jkx::weapon_t::WP_NONE;
}

const char *jkxWeaponFire::DefinitionName( jkx::weapon_t weapon ) {
	// Attack definitions are distinct from grantable player inventory.
	if ( jkx::AcademySpecialistWeapon( weapon ) || weapon == jkx::weapon_t::WP_BOT_LASER ) {
		return va( "npc_weapon_%s", AttackName( weapon ) );
	}
	const char *name = jkx::GiveWeaponName( int( weapon ) );
	return name != NULL ? name : "";
}

const idDict *jkxWeaponFire::Definition( jkx::weapon_t weapon ) {
	const char *name = DefinitionName( weapon );
	return name[ 0 ] != '\0' ? gameLocal.FindEntityDefDict( name, false ) : NULL;
}

int jkxWeaponFire::AmmoMaximumSP( const idEntity &owner, const char *reserve, int fallback ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( owner.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( ( variant != jkx::gameVariant_t::JK2SP && variant != jkx::gameVariant_t::JK3SP ) || !reserve || !*reserve ) {
		return fallback;
	}
	// The native rocket inventory uses a different name from AMMO_ROCKETS.
	const char		 *key	  = !idStr::Icmp( reserve, "ammo_rocketlauncher" ) ? "ammo_rockets" : reserve;
	const char *const pools[] = { "ammo_force",		"ammo_emplaced",	"ammo_blaster",
								  "ammo_powercell", "ammo_metal_bolts", "ammo_rockets",
								  "ammo_thermal",	"ammo_tripmine",	"ammo_detpack" };
	for ( const char *pool : pools ) {
		if ( !idStr::Icmp( pool, key ) ) {
			const idDict *data	  = jkx::ArsenalDataSP( variant, pool );
			const int	  maximum = data ? data->GetInt( "source_ammomax", "-1" ) : -1;
			// WPN_AmmoMax permits an explicit zero capacity.
			return jkx::AmmoParameterSP( maximum, fallback );
		}
	}
	return fallback;
}

bool jkxWeaponFire::HoldCharge( idPlayer &player, int start ) {
	return !player.IsType( jkxMultiplayerPlayer::Type ) ||
		   static_cast<jkxMultiplayerPlayer &>( player ).HoldCharge( start );
}

bool jkxWeaponFire::Charges( jkx::weapon_t weapon, bool altFire ) {
	return ( altFire && ( weapon == jkx::weapon_t::WP_BLASTER_PISTOL || weapon == jkx::weapon_t::WP_BRYAR_PISTOL ||
						  weapon == jkx::weapon_t::WP_DEMP2 || weapon == jkx::weapon_t::WP_DISRUPTOR ) ) ||
		   ( !altFire && weapon == jkx::weapon_t::WP_BOWCASTER ) || weapon == jkx::weapon_t::WP_THERMAL;
}

jkx::weaponFireProfile_t jkxWeaponFire::Profile( const idEntity &wielder, jkx::weapon_t weapon, bool altFire,
												 int heldMsec, int availableAmmo ) {
	using namespace jkx;
	weaponFireProfile_t result = { 0.0f, 400, 1 };
	const int			held   = Max( 0, heldMsec );
	const gameVariant_t variant	  = GameVariant( wielder.GetGameTitle( ), gameLocal.isMultiplayer );
	const idDict	   *data	  = WeaponDataSP( variant, weapon );
	const char		   *energyKey = altFire ? "source_altenergypershot" : "source_energypershot";
	const char		   *timeKey	  = altFire ? "source_altfiretime" : "source_firetime";
	// WP_LoadWeaponParms zeroes each weapon before parsing. An absent
	// alternate cost or interval in a loaded row (e.g. melee) stays zero.
	// Only missing tables use the built-in profile.
	int cost = -1;
	int delay = -1;
	if ( data ) {
		cost			= AmmoParameterSP( data->GetInt( energyKey ), 0 );
		const int value = data->GetInt( timeKey );
		delay			= value >= 0 && value <= 10000 ? value : 0;
	} else if ( variant == gameVariant_t::JK2SP ) {
		if ( weapon == weapon_t::WP_BLASTER_PISTOL ) {
			// Outcast's enemy pistol costs twice as much as the player's Bryar.
			cost = 2;
		} else if ( weapon == weapon_t::WP_MELEE ) {
			result.energyPerShot = 0;
		}
	}
	switch ( weapon ) {
		case weapon_t::WP_BOT_LASER:
			result.fireTime		 = 1600;
			result.energyPerShot = 2;
			result.power =
				BotLaserDamageSP( variant == gameVariant_t::JK3SP, data ? data->GetInt( "source_damage", "14" ) : 14 ) /
				14.0f;
			break;
		case jkx::weapon_t::WP_BLASTER:
			result.spread		 = BlasterSpread( variant, altFire, wielder.IsType( rvVehicle::Type ),
												  ActiveRank( wielder, campaignPower_t::Sight ) );
			result.fireTime		 = altFire ? 150 : 350;
			result.energyPerShot = altFire ? 2 : 1;
			break;
		case jkx::weapon_t::WP_REPEATER:
			result = altFire ? weaponFireProfile_t{ 0.0f, 800, 8 } : weaponFireProfile_t{ 1.4f, 50, 1 };
			break;
		case jkx::weapon_t::WP_FLECHETTE:
			result = altFire ? weaponFireProfile_t{ 0.0f, 400, 8, 2 } : weaponFireProfile_t{ 0.0f, 550, 8, 6 };
			break;
		case jkx::weapon_t::WP_ROCKET_LAUNCHER:
			result = { 0.0f, altFire ? 1000 : 600, 1 };
			break;
		case jkx::weapon_t::WP_THERMAL:
			result		  = { 0.0f, altFire ? 400 : 800, 1 };

			break;
		case jkx::weapon_t::WP_TRIP_MINE:
		case jkx::weapon_t::WP_DET_PACK:
			result = { 0.0f, altFire ? 400 : 800, weapon == weapon_t::WP_DET_PACK && altFire ? 0 : 1 };
			break;
		case jkx::weapon_t::WP_CONCUSSION:
			result = altFire ? weaponFireProfile_t{ 0.0f, 1200, 50 } : weaponFireProfile_t{ 0.0f, 800, 40 };
			break;
		case jkx::weapon_t::WP_BLASTER_PISTOL:
		case jkx::weapon_t::WP_BRYAR_PISTOL:
			result.charge		 = altFire ? idMath::ClampInt( 1, 5, held / 200 ) : 1;
			result.energyPerShot = ( cost >= 0 ? cost : 1 ) * result.charge;
			result.power		= float( result.charge );
			result.impactCharge	 = altFire ? idMath::ClampFloat( 0.0f, 1.0f, held / 1000.0f ) : 0.0f;
			break;
		case jkx::weapon_t::WP_BOWCASTER: {
			const int unit	= cost >= 0 ? cost : 5;
			int		  count = altFire ? 1 : idMath::ClampInt( 1, 5, held / 200 );
			// Raven's WP_BowcasterMainFire rounds an even volley down so one
			// bolt stays on the aim yaw. An ammo cap can make the count even again.
			count -= ( count + 1 ) % 2;
			if ( availableAmmo >= 0 && unit > 0 ) {
				count = Min( count, Max( 1, availableAmmo / unit ) );
			}
			result.numProjectiles = count - ( count + 1 ) % 2;
			if ( gameLocal.isMultiplayer ) {
				result.power = float( BowcasterDamageMP( result.numProjectiles ) ) / 45.0f;
			} else if ( data && wielder.IsType( idPlayer::Type ) ) {
				result.power = data->GetInt( altFire ? "source_altdamage" : "source_damage", "45" ) / 45.0f;
			}
			result.energyPerShot  = unit * count;
			result.fireTime		  = delay >= 0 ? delay : ( altFire ? 400 : 750 );
			if ( !altFire && count < 3 ) {
				result.fireTime = result.fireTime * 35 / 100;
			}
			break;
		}
		case jkx::weapon_t::WP_DEMP2:
			result		  = altFire ? weaponFireProfile_t{ 0.0f, 1200, 10 } : weaponFireProfile_t{ 0.0f, 450, 8 };
			if ( cost >= 0 ) {
				result.energyPerShot = cost;
			}
			result.charge = altFire ? idMath::ClampInt( 1, 3, held / 500 ) : 1;
			if ( availableAmmo >= 0 && altFire && result.energyPerShot > 0 ) {
				result.charge = Min( result.charge, Max( 1, availableAmmo / result.energyPerShot ) );
			}
			result.energyPerShot *= result.charge;
			result.power = float( 1 + result.charge * ( result.charge - 1 ) );
			break;
		case jkx::weapon_t::WP_DISRUPTOR: {
			result = { 0.0f, altFire ? 1300 : 600, 3 };
			if ( altFire ) {
				const int unit		 = cost >= 0 ? cost : 3;
				int		  count		 = idMath::ClampInt( 1, 10, held / 150 );
				int chargeTime = held;
				if ( availableAmmo >= 0 && unit > 0 && availableAmmo < count * unit ) {
					count	   = Max( 1, availableAmmo / unit );
					chargeTime = count * 150;
				}
				result.energyPerShot = LastChargeCostSP( availableAmmo, count * unit );
				result.charge		 = idMath::ClampInt( 1, 10, ( chargeTime - 50 ) / 150 );
				result.power		 = ( 12 * result.charge + 7 ) / 12.0f;
			}
			break;
		}
		case jkx::weapon_t::WP_STUN_BATON:
			result.energyPerShot = 0;
			break;
		default:
			break;
	}
	if ( data ) {
		if ( weapon != weapon_t::WP_BOWCASTER ) {
			result.fireTime = delay;
		}
		if ( cost >= 0 && weapon != weapon_t::WP_BOWCASTER && weapon != weapon_t::WP_DEMP2 &&
			 weapon != weapon_t::WP_BLASTER_PISTOL && weapon != weapon_t::WP_BRYAR_PISTOL &&
			 !( weapon == weapon_t::WP_DISRUPTOR && altFire ) ) {
			result.energyPerShot = cost;
		}
	}
	if ( altFire && weapon == weapon_t::WP_DEMP2 &&
		 ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP ) ) {
		result.energyPerShot = LastChargeCostSP( availableAmmo, result.energyPerShot );
	}
	if ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) {
		const bool			  academy = variant == gameVariant_t::JK3MP;
		const jkx::fireRule_t rule	  = jkx::FireRule( weapon, altFire, academy, academy && jkx::SiegeJK3MP( ) );
		if ( rule.fireTime ) {
			result.energyPerShot  = rule.energyPerShot;
			result.fireTime		  = rule.fireTime;
			result.numProjectiles = rule.numProjectiles;
		} else if ( Charges( weapon, altFire ) ) {
			// PM_DoChargedWeapons already paid the intervening ticks. Apply
			// the release cost and delay before any firing-time modifier.
			const chargeRule_t charge = ChargeRule( weapon, academy );
			result.energyPerShot	  = charge.energyPerShot;
			result.fireTime			  = charge.fireTime;
			if ( weapon == weapon_t::WP_DISRUPTOR ) {
				result.charge = DisruptorChargeMP( held, academy && SiegeJK3MP( ) );
			} else if ( weapon == weapon_t::WP_DEMP2 ) {
				result.charge = DempChargeMP( held );
				// MP traces a pulse with its own damage, not the SP projectile multiplier.
				result.power = 1.0f;
			}
		}
	}
	if ( gameLocal.isMultiplayer && wielder.IsType( jkxMultiplayerPlayer::Type ) ) {
		result.fireTime = static_cast<const jkxMultiplayerPlayer &>( wielder ).RageFireTimeMP( result.fireTime );
		return result;
	}
	result.fireTime = jkx::RageFireTime( result.fireTime, jkx::ActiveRank( wielder, jkx::campaignPower_t::Rage ),
										 jkx::RageRecoveryActive( wielder ) );
	return result;
}

idVec3 jkxWeaponFire::CalcMuzzlePointMP( jkx::weapon_t weapon, bool academy, const idVec3 &eye, const idMat3 &aim ) {
	// CalcMuzzlePoint offsets height along world Z even when looking up.
	// Q4 axis 1 points left. Raven's WP_MuzzlePoint stores positive right.
	const jkx::shooterMuzzle_t offset = jkx::WeaponShooterMuzzleMP( weapon, academy );
	idVec3					   point  = eye + aim[ 0 ] * offset.forward - aim[ 1 ] * offset.right;
	point.z += offset.up;
	point.SnapInt( );
	return point;
}

idVec3 jkxWeaponFire::BowcasterShot( const idEntity &shooter, const idMat3 &aim, bool altFire, int bolt, int count,
									 float npcSpread, float &speed ) {
	// Raven varies velocity before drawing the pitch and any NPC offsets.
	speed							 = jkx::BowcasterSpeed( altFire ? 0.0f : gameLocal.random.CRandomFloat( ) );
	const jkx::gameVariant_t variant = jkx::GameVariant( shooter.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( altFire || jkx::BowcasterPerfectAim( variant, jkx::ActiveRank( shooter, jkx::campaignPower_t::Sight ) ) ) {
		// Academy Sight also suppresses the horizontal fan on charged shots.
		return aim[ 0 ];
	}
	return BowcasterDirection( aim, false, bolt, count, npcSpread );
}

idVec3 jkxWeaponFire::BowcasterDirection( const idMat3 &aim, bool altFire, int bolt, int count, float npcSpread,
										  bool predictFan ) {
	if ( altFire ) {
		return aim[ 0 ];
	}
	idAngles angles = aim[ 0 ].ToAngles( );
	if ( !predictFan ) {
		angles.pitch += gameLocal.random.CRandomFloat( );
	}
	angles.yaw += 5.0f * ( bolt - ( count - 1 ) * 0.5f );
	if ( !predictFan && npcSpread > 0.0f ) {
		angles.pitch += gameLocal.random.CRandomFloat( ) * npcSpread;
		angles.yaw += gameLocal.random.CRandomFloat( ) * npcSpread;
	}
	return angles.ToForward( );
}

idVec3 jkxWeaponFire::Direction( const idMat3 &aim, float spread, bool flechette, bool grenade, int pellet ) {
	const float angle = idMath::Sin( DEG2RAD( spread ) * gameLocal.random.RandomFloat( ) );
	const float spin  = DEG2RAD( 360.0f ) * gameLocal.random.RandomFloat( );
	idVec3		direction =
		aim[ 0 ] + aim[ 2 ] * ( angle * idMath::Sin( spin ) ) - aim[ 1 ] * ( angle * idMath::Cos( spin ) );
	direction.Normalize( );
	if ( flechette ) {
		idAngles angles = aim[ 0 ].ToAngles( );
		if ( grenade ) {
			angles.pitch -= 8.0f + gameLocal.random.RandomFloat( ) * 4.0f;
			angles.yaw += gameLocal.random.CRandomFloat( ) * 2.0f;
		} else if ( pellet != 0 ) {
			// Raven keeps the first flechette on the crosshair. Only later pellets scatter.
			angles.pitch += gameLocal.random.CRandomFloat( ) * 4.0f;
			angles.yaw += gameLocal.random.CRandomFloat( ) * 4.0f;
		}
		direction = angles.ToForward( );
	}
	return direction;
}

void jkxWeaponFire::PrepareProjectile( idProjectile &projectile, jkx::weapon_t weapon, float impactCharge,
									   bool alternate ) {
	if ( !gameLocal.isMultiplayer && projectile.IsType( jkxBoltProjectile::Type ) ) {
		static_cast<jkxBoltProjectile &>( projectile ).BindMissileTrail( weapon, alternate );
	}
	const bool		flechette = weapon == jkx::weapon_t::WP_FLECHETTE;
	const idEntity *shooter	  = projectile.GetOwner( );
	if ( shooter != NULL && !shooter->IsType( idPlayer::Type ) ) {
		const char *base = NULL;
		switch ( weapon ) {
			case jkx::weapon_t::WP_TUSKEN_RIFLE:
				base = "tusken_damage";
				break;
			case jkx::weapon_t::WP_NOGHRI_STICK:
				base = "noghri_damage";
				break;
			case jkx::weapon_t::WP_BOWCASTER:
				base = "bowcaster_damage";
				break;
			case jkx::weapon_t::WP_ROCKET_LAUNCHER:
				base = "rocket_damage";
				break;
			case jkx::weapon_t::WP_REPEATER:
				base =
					projectile.spawnArgs.GetBool( "repeater_alt" ) ? "repeater_alt_damage" : "repeater_primary_damage";
				break;
			case jkx::weapon_t::WP_FLECHETTE:
				if ( !projectile.spawnArgs.GetBool( "flechette_grenade" ) ) {
					projectile.spawnArgs.SetInt( "speed", 1750 );
					projectile.spawnArgs.Set( "def_damage", "flechette_npc_pellet_damage" );
				}
				break;
			default:
				break;
		}
		if ( base != NULL ) {
			const char *skills[ 3 ] = { "easy", "normal", "hard" };
			projectile.spawnArgs.Set(
				"def_damage", va( "%s_npc_%s", base, skills[ idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) ] ) );
		}
	}
	if ( flechette && projectile.spawnArgs.GetBool( "flechette_grenade" ) ) {
		projectile.spawnArgs.SetFloat( "speed", ( gameLocal.isMultiplayer ? 700.0f : 950.0f ) +
													gameLocal.random.RandomFloat( ) * 700.0f );
	} else if ( flechette ) {
		projectile.spawnArgs.SetInt(
			"bounce_count", jkx::ShrapnelBounces( gameLocal.isMultiplayer,
												  gameLocal.random.RandomInt( gameLocal.isMultiplayer ? 4 : 2 ) ) );
	}
	if ( impactCharge > 0.0f ) {
		projectile.spawnArgs.SetFloat( "impact_charge", impactCharge );
	}
}

// WP_LobFire tests the ideal speed first, then searches slower and faster arcs.
static void AimThermalAtEnemy( const idEntity &owner, idProjectile &projectile, idVec3 &velocity ) {
	const idEntity *enemy = NULL;
	idVec3			target;
	const bool		npc = owner.IsType( idAI::Type );
	if ( npc ) {
		enemy = static_cast<const idAI &>( owner ).GetEnemy( );
		if ( !enemy ) {
			return;
		}
	} else if ( !owner.IsType( jkxWeaponShooter::Type ) ||
				!static_cast<const jkxWeaponShooter &>( owner ).ThermalTarget( enemy, target ) ) {
		return;
	}
	idPhysics	   *physics = projectile.GetPhysics( );
	if ( physics->GetClipModel( ) == NULL ) {
		return;
	}
	const idVec3 origin = physics->GetOrigin( );
	if ( enemy ) {
		target = enemy->IsType( idActor::Type ) ? jkx::OutcastActorOrigin( *static_cast<const idActor *>( enemy ) )
												: enemy->GetPhysics( )->GetOrigin( );
		// Throw a little short at actors below us. Raven also enters this
		// branch for point shooters, which have a client but no NPC aim stat.
		if ( target.z <= origin.z ) {
			idVec3 direction = target - origin;
			direction.Normalize( );
			target += direction * jk2::RandomFloat( gameLocal.random, 0.0f, -32.0f );
		}
		const int aim = owner.spawnArgs.GetInt( "currentAim" );
		for ( int axis = 0; axis < 3; ++axis ) {
			float offset = jk2::RandomFloat( gameLocal.random, -5.0f, 5.0f );
			if ( npc ) {
				offset += jkx::LobAimError( jk2::RandomInteger( gameLocal.random, 32768 ), aim );
			}
			target[ axis ] += offset;
		}
	}
	idVec3		direction = target - origin;
	const float distance  = direction.Normalize( );
	jkx::lobFallback_t fallback;
	const idClipModel *hull		  = physics->GetClipModel( );
	const int		   mask		  = physics->GetClipMask( );
	const bool		   startSolid = gameLocal.Contents( &projectile, origin, hull, mat3_identity, mask, &owner ) != 0;
	for ( int attempt = 0; attempt < jkx::LOB_ATTEMPTS; ++attempt ) {
		const float	 speed		= jkx::LobSpeed( attempt );
		const float	 travelTime = distance / speed;
		const idVec3 launch		= direction * speed - physics->GetGravity( ) * ( 0.5f * travelTime );
		if ( attempt == 0 ) {
			// Both thermal callers keep the ideal throw if every arc starts solid.
			velocity = launch;
		}
		if ( startSolid ) {
			break;
		}
		bool   blocked	= false;
		idVec3 previous = origin;
		const int duration = static_cast<int>( travelTime * 1000.0f );
		int		  elapsed  = 0;
		while ( elapsed < duration ) {
			// Raven rejects startsolid before checking an enemy or the floor.
			// A native translation reports the fraction but not initial overlap.
			if ( elapsed && gameLocal.Contents( &projectile, previous, hull, mat3_identity, mask, &owner ) ) {
				blocked = true;
				break;
			}
			elapsed			   = jkx::LobNextSample( elapsed, duration );
			const float	 time  = MS2SEC( elapsed );
			const idVec3 point = origin + launch * time + physics->GetGravity( ) * ( 0.5f * time * time );
			trace_t		 trace;
			gameLocal.Translation( &projectile, trace, previous, point, hull, mat3_identity, mask, &owner );
			if ( trace.fraction < 1.0f ) {
				const idEntity *hit			   = gameLocal.GetTraceEntity( trace );
				const float		impactDistance = ( trace.endpos - target ).LengthSqr( );
				blocked = !jkx::LobAccepted( enemy && hit == enemy, trace.c.normal.z, impactDistance );
				if ( blocked ) {
					const bool damageable = hit && hit->entityNumber < ENTITYNUM_WORLD && hit->fl.takedamage;
					const bool ally =
						npc && hit && hit->IsType( idActor::Type ) &&
						static_cast<const idActor *>( hit )->team == static_cast<const idAI &>( owner ).team;
					if ( fallback.Replace( impactDistance, damageable, ally ) ) {
						velocity = launch;
					}
				}
				if ( g_debugWeapon.GetBool( ) ) {
					gameLocal.Printf( "THERMAL_ARC speed=%.0f blocked=%d miss2=%.2f hit=%s velocity=(%s)\n", speed,
									  blocked, impactDistance, hit ? hit->GetName( ) : "", launch.ToString( 5 ) );
				}
				break;
			}
			previous = point;
		}
		if ( !blocked ) {
			velocity = launch;
			break;
		}
	}
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "THERMAL_LOB solid=%d velocity=(%s)\n", startSolid, velocity.ToString( 5 ) );
	}
}

void jkxWeaponFire::FinishProjectile( idProjectile &projectile, jkx::weapon_t weapon, int heldMsec ) {
	idVec3 velocity = projectile.GetPhysics( )->GetLinearVelocity( );
	if ( weapon == jkx::weapon_t::WP_THERMAL ) {
		const idEntity *owner = projectile.GetOwner( );
		const jkx::gameVariant_t variant = gameLocal.GameVariant( );
		if ( variant == jkx::gameVariant_t::JK2MP || variant == jkx::gameVariant_t::JK3MP ) {
			// WP_FireThermalDetonator snaps only after adding lift, including
			// for a zero-health shooter. The launch axis retains the shot direction.
			velocity = projectile.GetPhysics( )->GetAxis( )[ 0 ] * jkx::ThermalSpeedMP( heldMsec );
			if ( owner != NULL ) {
				velocity.z += jkx::ThermalLiftMP( owner->health );
			}
			velocity.SnapInt( );
		} else {
			velocity *= idMath::ClampFloat( 0.15f, 1.0f, heldMsec / 900.0f );
			if ( owner != NULL && owner->health > 0 ) {
				velocity.z += 120.0f;
				AimThermalAtEnemy( *owner, projectile, velocity );
			}
		}
	} else if ( projectile.spawnArgs.GetBool( "repeater_alt" ) ) {
		velocity.z += 40.0f;
	} else {
		return;
	}
	projectile.GetPhysics( )->SetLinearVelocity( velocity );
}

void jkxWeaponFire::PrepareHitscan( idDict &attack, jkx::weapon_t weapon, bool altFire, int charge ) {
	if ( weapon != jkx::weapon_t::WP_DISRUPTOR || !altFire ) {
		return;
	}
	const bool full = gameLocal.isMultiplayer ? charge == jkx::DisruptorMaximumMP( jkx::SiegeJK3MP( ) ) : charge == 10;
	const int  traces = gameLocal.isMultiplayer ? jkx::DisruptorTracesMP( charge )
												: ( charge < 3	 ? 1
													: charge < 6 ? 2
																 : 3 );
	attack.SetFloat( "penetrate", traces > 1 ? 1.0f : 0.0f );
	attack.SetBool( "penetrate_damageable", traces > 1 );
	attack.SetInt( "penetrate_max_hits", traces );
	attack.SetBool( "hide_killed", full );
	if ( gameLocal.isMultiplayer ) {
		attack.SetInt( "disruptor_charge", charge );
	}
}

void jkxWeaponFire::ConcussionImpactJK3MP( idEntity &owner, idEntity &victim, const idVec3 &direction ) {
	if ( gameLocal.isClient || &owner == &victim || victim.health <= 0 ||
		 !victim.IsType( jkxMultiplayerPlayer::Type ) ) {
		return;
	}
	jkxMultiplayerPlayer &target = static_cast<jkxMultiplayerPlayer &>( victim );
	if ( target.IsInVehicle( ) || target.OperatingGun( ) || target.KnockedDown( ) ) {
		return;
	}
	// WP_FireConcussionAlt applies its own push to a surviving player
	// after G_Damage, even when friendly fire rejected the damage.
	const float distance = ( target.GetPhysics( )->GetOrigin( ) - owner.GetPhysics( )->GetOrigin( ) ).Length( );
	const float strength = jkx::ConcussionPushJK3MP( distance );
	if ( strength > 200.0f ) {
		target.KnockDown( );
	}
	target.RememberPusher( &owner );
	idVec3 velocity = target.GetPhysics( )->GetLinearVelocity( ) + direction * strength;
	velocity.z		= strength;
	target.GetPhysics( )->SetLinearVelocity( velocity );
}

idEntity *jkxWeaponFire::TraceMeleeMP( idEntity &owner, const idVec3 &eye, const idMat3 &axis, trace_t &trace ) {
	const jkx::batonStrike_t strike = jkx::BatonStrike( gameLocal.GameVariant( ) );
	const idVec3			 muzzle = eye - idVec3( 0, 0, 6 ) + 20.0f * axis[ 0 ] - 4.0f * axis[ 1 ];
	// The initial fist or baton hull can already overlap a touching opponent.
	// Q4 tests contents on a stationary trace and crossings on a sweep.
	const idBounds bounds = idBounds( vec3_origin ).Expand( strike.radius );
	const int	   mask	  = MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE;
	gameLocal.TraceBounds( &owner, trace, muzzle, muzzle, bounds, mask, &owner );
	if ( trace.fraction == 1.0f ) {
		gameLocal.TraceBounds( &owner, trace, muzzle, muzzle + strike.reach * axis[ 0 ], bounds, mask, &owner );
	}
	return trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
}

bool jkxWeaponFire::FireStunBatonMP( idEntity &owner, const idVec3 &eye, const idMat3 &axis, const idVec3 &direction ) {
	trace_t	  trace;
	idEntity *hit = TraceMeleeMP( owner, eye, axis, trace );
	if ( !hit || !hit->fl.takedamage || hit == gameLocal.world ||
		 ( hit->IsType( idActor::Type ) && jkx::DuelIsolatedMP( owner, *hit ) ) ) {
		return false;
	}
	gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, "effects/jk2/baton_impact", false ), trace.endpos,
						  trace.c.normal.ToMat3( ), false, vec3_origin, true );
	const char *sound = owner.spawnArgs.GetString( va( "snd_kick%d", 1 + gameLocal.random.RandomInt( 4 ) ) );
	if ( *sound ) {
		hit->StartSoundShader( declManager->FindSound( sound, false ), SND_CHANNEL_WEAPON, 0, true, NULL );
	}
	// Preserve the stun baton damage identity for half absorption and no knockback.
	const jkx::batonStrike_t strike = jkx::BatonStrike( gameLocal.GameVariant( ) );
	jkx::DamageAtContactMP( *hit, &owner, &owner, direction, "damage_stun_baton", strike.damage / 22.0f, INVALID_JOINT,
							trace.endpos );
	if ( hit->IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer *>( hit )->BatonShockMP( strike.shock );
	} else if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		if ( hit->IsType( jkxMount::Type ) ) {
			const char *type = hit->spawnArgs.GetString( "veh_type" );
			if ( jkx::BatonMountShockJK3MP( *type != 0, !idStr::Icmp( type, "VH_ANIMAL" ),
											!idStr::Icmp( type, "VH_FLIER" ) ) ) {
				hit->spawnArgs.SetInt( "electrifyTime", gameLocal.time + 3000 + gameLocal.random.RandomInt( 1001 ) );
			}
		} else if ( hit->IsType( jkxNPC::Type ) ) {
			static_cast<jkxNPC *>( hit )->BatonShockJK3MP( );
		}
	}
	return true;
}

bool jkxWeaponFire::FireStunBaton( idEntity &owner, const idVec3 &origin, const idVec3 &direction ) {
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	if ( variant == jkx::gameVariant_t::JK2MP || variant == jkx::gameVariant_t::JK3MP ) {
		if ( gameLocal.isClient || !owner.IsType( idPlayer::Type ) ) {
			return false;
		}
		idPlayer &player = static_cast<idPlayer &>( owner );
		return FireStunBatonMP( player, player.GetEyePosition( ), player.viewAngles.ToMat3( ), direction );
	}
	const jkx::batonStrike_t strike = jkx::BatonStrike( variant );
	const idBounds			 hull	= idBounds( vec3_origin ).Expand( strike.radius );
	const idVec3   start  = jkxBoltProjectile::TraceSetStart( owner, origin, jkx::weapon_t::WP_STUN_BATON, false );
	trace_t trace;
	const int				 mask = CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_PROJECTILECLIP;
	gameLocal.TraceBounds( &owner, trace, start, start, hull, mask, &owner );
	if ( trace.fraction == 1.0f ) {
		gameLocal.TraceBounds( &owner, trace, start, start + strike.reach * direction, hull, mask, &owner );
	}
	idEntity *victim = trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
	if ( victim == NULL || !victim->fl.takedamage ) {
		return false;
	}
	if ( !victim->IsType( idActor::Type ) ) {
		if ( !victim->spawnArgs.GetBool( "breakable_glass" ) && !victim->spawnArgs.GetBool( "breakable_grate" ) ) {
			return false;
		}
		victim->Damage( &owner, &owner, direction, "damage_stun_baton_breakable", 1.0f, INVALID_JOINT );
		return true;
	}
	victim->spawnArgs.SetInt( "shockedUntil", gameLocal.time + strike.shock );
	gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, "effects/jk2/baton_impact", false ), trace.endpos,
						  trace.c.normal.ToMat3( ) );
	jkx::DamageAtContactMP( *victim, &owner, &owner, direction, "damage_stun_baton", 1.0f, INVALID_JOINT,
							trace.endpos );
	const idDict *definition = Definition( jkx::weapon_t::WP_STUN_BATON );
	if ( definition != NULL && definition->GetString( "snd_hit" )[ 0 ] != '\0' ) {
		victim->StartSoundShader( declManager->FindSound( definition->GetString( "snd_hit" ), false ), SND_CHANNEL_ITEM,
								  0, false, NULL );
	}
	return true;
}

bool jkxWeaponFire::GuideRocket( idProjectile &projectile, idEntity *target, int lockMsec ) {
	if ( target == NULL || !projectile.IsType( idGuidedProjectile::Type ) ) {
		return false;
	}
	const int  wedges = idMath::ClampInt( 0, 8, lockMsec / 150 );
	const bool guided = wedges == 8 || gameLocal.random.RandomFloat( ) * float( wedges ) > 2.0f ||
						gameLocal.random.RandomFloat( ) > 0.97f;
	if ( guided ) {
		static_cast<idGuidedProjectile &>( projectile ).GuideTo( target );
	}
	return guided;
}

void jkxWeaponFire::ShotShaderParms( idEntity &model, float diversity ) {
	model.SetShaderParm( SHADERPARM_DIVERSITY, diversity );
	model.SetShaderParm( SHADERPARM_TIMEOFFSET, -MS2SEC( gameLocal.realClientTime ) );
}

static int WeaponNumberSP( idPlayer &player, int slot, bool academy ) {
	if ( slot < 0 || slot >= MAX_WEAPONS ) {
		return 0;
	}
	const char		   *name   = player.spawnArgs.GetString( va( "def_weapon%d", slot ) );
	const jkx::weapon_t weapon = *name ? jkxWeaponFire::FromDefinition( name ) : jkx::CampaignWeapon( slot, academy );
	return academy ? jkx::WeaponNumberJK3( weapon ) : int( weapon );
}

bool jkxWeaponFire::AutoSelectSP( idPlayer &player, int held, int picked ) {
	const bool academy = player.GetGameTitle( ) == jkx::GAME_JK3;
	return jkx::AutoSelectPickup( cg_autoswitch.GetInteger( ), WeaponNumberSP( player, held, academy ),
								  WeaponNumberSP( player, picked, academy ), false, academy );
}

int jkxWeaponFire::RetailWeaponSlotSP( idPlayer &player, int number ) {
	const bool academy = player.GetGameTitle( ) == jkx::GAME_JK3;
	if ( number < 1 || number > ( academy ? 17 : 13 ) ) {
		return -1;
	}
	const jkx::weapon_t weapon = jkx::WeaponFromRetail( number, academy );
	const char *name = jkx::GiveWeaponName( int( weapon ) );
	if ( !name ) {
		return -1;
	}
	const int slot = player.SlotForWeapon( name );
	if ( slot >= 0 ) {
		return slot;
	}
	// A missing saber or grenade can still request the fallback or group.
	// Keep the request distinct from ownership, checked only after remapping.
	for ( int i = 0; i < MAX_WEAPONS; ++i ) {
		if ( jkx::CampaignWeapon( i, academy ) == weapon && !*player.spawnArgs.GetString( va( "def_weapon%d", i ) ) ) {
			return i;
		}
	}
	return -1;
}

static int WeaponSelectableSP( idPlayer &player, int number, bool academy ) {
	const jkx::weapon_t weapon = jkx::WeaponFromRetail( number, academy );
	const char		   *name   = jkx::GiveWeaponName( int( weapon ) );
	const int			slot   = name ? player.CanSelectWeapon( name ) : -1;
	const rvVehicle	   *ride   = academy ? player.GetVehicleController( ).GetVehicle( ) : NULL;
	const jkxMount	   *mount  = ride && ride->IsType( jkxMount::Type ) ? static_cast<const jkxMount *>( ride ) : NULL;
	int					ammo   = 0;
	int					cost   = 0;
	if ( slot >= 0 && weapon != jkx::weapon_t::WP_SABER && weapon != jkx::weapon_t::WP_STUN_BATON &&
		 weapon != jkx::weapon_t::WP_MELEE && weapon != jkx::weapon_t::WP_DET_PACK ) {
		cost								 = Min( jkxWeaponFire::Profile( player, weapon, false ).energyPerShot,
													jkxWeaponFire::Profile( player, weapon, true ).energyPerShot );
		const arsenalPickupPolicy_t *reserve = ArsenalPickupPolicy( slot );
		if ( reserve && reserve->ammoKey[ 0 ] && !idStr::Icmp( name, reserve->weapon ) ) {
			const int maximum = jkxWeaponFire::AmmoMaximumSP( player, reserve->ammoKey, reserve->maximum );
			ammo			  = idMath::ClampInt( 0, maximum, player.spawnArgs.GetInt( reserve->ammoKey ) );
		} else {
			const int index = player.inventory.AmmoIndexForWeaponClass( name );
			// Native unlimited ammunition can always pay the minimum shot.
			if ( index < 0 || index >= MAX_AMMO ) {
				return -1;
			}
			ammo = index && player.inventory.ammo[ index ] >= 0 ? player.inventory.ammo[ index ] : cost;
		}
	}
	const bool turbo = mount && gameLocal.time < mount->TurboTime( );
	return jkx::WeaponSelectableSP( number, academy, slot >= 0, ammo, cost, mount != NULL, turbo ) ? slot : -1;
}

int jkxWeaponFire::CycleWeaponSP( idPlayer &player, int originalSlot, bool next ) {
	const bool academy = player.GetGameTitle( ) == jkx::GAME_JK3;
	int		   number  = WeaponNumberSP( player, originalSlot, academy );
	for ( int i = 0; i <= ( academy ? 17 : 13 ); ++i ) {
		number		   = jkx::CycleWeaponSP( number, next, academy );
		const int slot = WeaponSelectableSP( player, number, academy );
		if ( slot >= 0 ) {
			return slot;
		}
	}
	return -1;
}

int jkxWeaponFire::DirectedWeaponSP( idPlayer &player, int originalSlot, int requestedSlot, bool cycleReady ) {
	const bool academy	 = player.GetGameTitle( ) == jkx::GAME_JK3;
	const int  requested = WeaponNumberSP( player, requestedSlot, academy );
	if ( requested < 1 || requested > ( academy ? 17 : 13 ) || ( academy && !cycleReady ) ) {
		return -1;
	}
	const int number = jkx::DirectedWeaponNumberSP( requested, academy, player.CanSelectWeapon( "weapon_saber" ) >= 0,
													player.CanSelectWeapon( "weapon_baton" ) >= 0 );
	if ( cycleReady && number >= 10 && number <= 12 ) {
		// Outcast and OpenJK Academy use any explosive key to advance from
		// the weapon in hand. A complete pass exhausts all distinct choices.
		int candidate = WeaponNumberSP( player, originalSlot, academy );
		for ( int i = 0; i < 3; ++i ) {
			candidate	   = jkx::CycleExplosiveSP( candidate );
			const int slot = WeaponSelectableSP( player, candidate, academy );
			if ( slot >= 0 ) {
				return slot;
			}
		}
	}
	if ( academy ) {
		return WeaponSelectableSP( player, number, true );
	}
	// Outcast CG_Weapon_f only checks ownership on the final request,
	// including an empty weapon when the explosive scan found nothing.
	const char *name = jkx::GiveWeaponName( int( jkx::WeaponFromRetail( number, false ) ) );
	return name ? player.CanSelectWeapon( name ) : -1;
}

static int SelectReplacement( idPlayer &player, jkx::weapon_t candidate ) {
	if ( !gameLocal.isMultiplayer ) {
		const bool academy = player.GetGameTitle( ) == jkx::GAME_JK3;
		return WeaponSelectableSP( player, academy ? jkx::WeaponNumberJK3( candidate ) : int( candidate ), academy );
	}
	const int slot = player.CanSelectWeapon( jkx::GiveWeaponName( int( candidate ) ) );
	if ( slot < 0 || !player.IsType( jkxMultiplayerPlayer::Type ) ||
		 !static_cast<jkxMultiplayerPlayer &>( player ).CanSelectArenaWeapon( slot ) ) {
		return -1;
	}
	return slot;
}

void jkxWeaponFire::OutOfAmmoChange( idPlayer &player, jkx::weapon_t empty ) {
	const bool academy = player.GetGameTitle( ) == jkx::GAME_JK3;
	const bool safe	   = cg_autoswitch.GetInteger( ) == 1;
	if ( gameLocal.isMultiplayer ) {
		for ( int ordinal = academy ? 16 : 13; ordinal > 0; --ordinal ) {
			const jkx::weapon_t candidate = jkx::AutoSwitchWeaponMP( academy, ordinal );
			if ( !jkx::AutoSwitchCandidate( candidate, empty, safe ) ) {
				continue;
			}
			const int slot = SelectReplacement( player, candidate );
			if ( slot >= 0 ) {
				player.SelectWeapon( slot, false );
				break;
			}
		}
		player.StopSound( SND_CHANNEL_WEAPON, false );
		return;
	}
	const int original = WeaponNumberSP( player, player.GetIdealWeapon( ), academy );
	const int packs	   = player.spawnArgs.GetInt( "ammo_detpack" );
	int		  slot	   = -1;
	for ( int attempt = 0;; ++attempt ) {
		const int number = jkx::ReplacementNumberSP( attempt, academy, safe );
		if ( !number ) {
			break;
		}
		if ( !jkx::ReplacementAllowedSP( number, original, packs ) ) {
			continue;
		}
		slot = SelectReplacement( player, jkx::WeaponFromRetail( number, academy ) );
		if ( slot >= 0 ) {
			break;
		}
	}
	player.SelectReplacementSP( slot );
}

// Project through collision-only brushes onto the surface that is actually drawn.
static void ProjectWeaponMark( const trace_t &trace, idEntity *hit, float diameter, float rotation ) {
	if ( !g_decals.GetBool( ) ) {
		return;
	}

	const bool worldHit = trace.c.entityNum == ENTITYNUM_WORLD;
	qhandle_t  handle	= -1;
	if ( !worldHit ) {
		const renderEntity_t *render = hit->GetRenderEntity( );
		handle						 = hit->GetModelDefHandle( );
		if ( handle < 0 || render == NULL || render->hModel == NULL ||
			 render->hModel->IsDynamicModel( ) != DM_STATIC ) {
			return;
		}
	}

	constexpr float depth	= 4.0f;
	const idVec3   &outward = trace.c.normal;
	const idMat3	axis	= idAngles( 0, 0, rotation ).ToMat3( ) * outward.ToMat3( );
	const idVec3	center	= trace.c.point - outward * depth;
	const idVec3	side	= axis[ 1 ] * ( diameter * 0.5f );
	const idVec3	top		= axis[ 2 ] * ( diameter * 0.5f );
	idFixedWinding	winding;
	winding += idVec5( center - side - top, idVec2( 0, 0 ) );
	winding += idVec5( center - side + top, idVec2( 0, 1 ) );
	winding += idVec5( center + side + top, idVec2( 1, 1 ) );
	winding += idVec5( center + side - top, idVec2( 1, 0 ) );
	const idVec3	  projectionOrigin = trace.c.point + outward * depth;
	const idMaterial *mark			   = declManager->FindMaterial( "jkx/impact/cooling_scorch" );
	if ( worldHit ) {
		gameRenderWorld->ProjectDecalOntoWorld( winding, projectionOrigin, true, 1.0f, mark, gameLocal.time );
	} else {
		gameRenderWorld->ProjectDecal( handle, winding, projectionOrigin, true, 1.0f, mark, gameLocal.time );
	}
}

/*
===============
idGameLocal::WeaponImpactEffect
===============
*/
const idDecl *idGameLocal::WeaponImpactEffect( const idDict &attack, const trace_t &trace,
											   float &particleAttenuation ) {
	particleAttenuation = 1.0f;
	if ( world == NULL || GameVariant( ) == jkx::gameVariant_t::NONE || trace.c.material == NULL ||
		 ( trace.c.material->GetSurfaceFlags( ) & SURF_NOIMPACT ) != 0 ) {
		return GetEffect( attack, "fx_impact", trace.c.materialType, trace.c.material );
	}

	idEntity  *hit = GetTraceEntity( trace );
	const bool actorImpact =
		hit != NULL && ( hit->IsType( idActor::GetClassType( ) ) || hit->IsType( idAFAttachment::GetClassType( ) ) ||
						 ( hit->GetTeamMaster( ) && hit->GetTeamMaster( )->IsType( idActor::GetClassType( ) ) ) );
	if ( isMultiplayer && actorImpact ) {
		return GetEffect( attack, "fx_impact", trace.c.materialType, trace.c.material );
	}
	if ( !actorImpact && trace.c.entityNum != ENTITYNUM_WORLD &&
		 ( hit == NULL ||
		   !( hit->IsType( idStaticEntity::GetClassType( ) ) || hit->IsType( idMover::GetClassType( ) ) ||
			  hit->IsType( idMover_Binary::GetClassType( ) ) || hit->IsType( idDamagable::GetClassType( ) ) ) ) ) {
		return GetEffect( attack, "fx_impact", trace.c.materialType, trace.c.material );
	}

	struct impact_t {
		const char		 *definition;
		jkx::impactMark_t mark;
		const char		 *wallEffect;
		bool			  chargeScaledSparks;
	};

	static constexpr impact_t impacts[] = {
		{ "bryar", jkx::PistolMark( 1 ), "effects/blaster_wall_sparks", true },
		{ "e11", jkx::PistolMark( 1 ), "effects/blaster_wall_sparks", true },
		{ "projectile_e11", jkx::PistolMark( 1 ), "effects/blaster_wall_sparks", true },
		{ "ceiling_turret_projectile", jkx::PistolMark( 1 ), "effects/blaster_wall_sparks", true },
		{ "ceiling_retail_projectile", jkx::PistolMark( 1 ), "effects/blaster_wall_sparks", true },
		{ "emplaced", { 10, 10 }, "effects/blaster_wall_sparks", true },
		{ "bowcaster", { 13, 16, 1, 0, true }, NULL },
		{ "repeater_primary", { 2.5f, 5 }, "effects/repeater_wall_spark" },
		{ "repeater_alt", { 40, 60, 1, 0, true }, NULL },
		{ "disruptor_alt", { 5, 10, 2 }, NULL },
		{ "disruptor", { 9, 14 }, NULL },
		{ "demp2_alt", { 10, 30, 2, 0, true }, NULL },
		{ "demp2", { 14.5f, 19, 2 }, NULL },
		{ "flechette_pellet", { 5.5f, 7, 1, 900 }, NULL },
		{ "flechette_grenade", { 25.5f, 29 }, NULL },
		{ "rocket", { 20, 30 }, NULL },
		{ "thermal", { 25.5f, 29 }, NULL } };
	const char *name = attack.GetString( "classname" );
	for ( const impact_t &impact : impacts ) {
		if ( idStr::Icmpn( name, impact.definition, strlen( impact.definition ) ) != 0 ) {
			continue;
		}
		// PelletWallEffect already projects the arena pellet, after prediction acceptance.
		if ( !actorImpact && !( isMultiplayer && attack.GetBool( "flechette_pellet" ) ) ) {
			idPlayer			   *viewer = GetLocalPlayer( );
			const renderView_t	   *view   = viewer ? viewer->GetRenderView( ) : NULL;
			const jkx::impactMark_t mark =
				attack.GetInt( "bolt_charge" ) > 1 && !idStr::Icmp( impact.definition, "bryar" )
					? jkx::PistolMark( attack.GetInt( "bolt_charge" ) )
					: impact.mark;
			if ( view && mark.Visible( ( view->vieworg - trace.c.point ).LengthSqr( ) ) ) {
				// Local marks must never advance the gameplay random stream.
				idRandom  visual( time ^ idMath::Ftoi( trace.c.point.x + trace.c.point.y + trace.c.point.z ) );
				const int count =
					mark.count + ( !idStr::Icmp( impact.definition, "repeater_alt" ) ? visual.RandomInt( 2 ) : 0 );
				for ( int i = 0; i < count; ++i ) {
					const float angle = mark.rotate ? visual.RandomFloat( ) * 360.0f : 0.0f;
					ProjectWeaponMark( trace, hit, mark.Diameter( visual.RandomFloat( ) ), angle );
				}
			}
		}
		// FX_BryarAltHitWall groups charge levels in pairs. Keep the
		// contact plane separate from the actor-specific impact path.
		if ( !actorImpact && !idStr::Icmp( impact.definition, "bryar" ) && attack.GetBool( "bolt_charged" ) ) {
			const int charge = attack.GetInt( "bolt_charge" );
			if ( charge >= 2 && charge <= 5 ) {
				const char	 *suffix	 = GameVariant( ) == jkx::gameVariant_t::JK2MP ? "_jk2mp" : "";
				const char	 *effectName = va( "effects/bryar_wall_impact%d%s", charge <= 3 ? 2 : 3, suffix );
				const idDecl *wall		 = declManager->FindType( DECL_EFFECT, effectName, false );
				if ( wall ) {
					return wall;
				}
			}
		}
		if ( impact.wallEffect != NULL ) {
			const idDecl *wallEffect = declManager->FindType( DECL_EFFECT, impact.wallEffect, false );
			if ( wallEffect != NULL ) {
				if ( impact.chargeScaledSparks ) {
					// The BSE declaration reserves the full-charge count.
					const float charge	= idMath::ClampFloat( 0.0f, 1.0f, attack.GetFloat( "impact_charge" ) );
					particleAttenuation = 0.5f + 0.5f * charge;
				}
				return wallEffect;
			}
		}
		// Converted attacks own their impact effect. Material-specific defaults inherited
		// from Q4 must not replace it on living actors or their ragdolls.
		if ( actorImpact ) {
			return GetEffect( attack, "fx_impact" );
		}
		break;
	}
	return GetEffect( attack, "fx_impact", trace.c.materialType, trace.c.material );
}

static bool UsesJediReserves( ) {
	return gameLocal.world && gameLocal.GameVariant( ) != jkx::gameVariant_t::NONE;
}

bool rvWeapon::UsesMetalBoltAmmo( ) const {
	return owner != NULL && UsesJediReserves( ) && spawnArgs.GetBool( "metal_bolt_ammo" );
}

// The authored stations and campaign persistence already own these
// reserves. Weapon spending and HUD queries use the same live dictionary.
const char *rvWeapon::ReserveKey( int &maximum ) const {
	// This limit also clamps the pre-shot balance during command replay.
	// Pickup and station eligibility use their own retail limits.
	const bool extra = owner && owner->spawnArgs.GetBool( "siege_double_ammo" ) && jkx::SiegeJK3MP( );
	maximum = 0;
	if ( owner != NULL && UsesJediReserves( ) ) {
		if ( spawnArgs.GetBool( "tripmine_ammo" ) ) {
			maximum = extra ? 20
					  : gameLocal.isMultiplayer
						  ? jkx::ArenaAmmoLimit( 10, TRIPMINE_AMMO_MAX )
						  : jkxWeaponFire::AmmoMaximumSP( *owner, "ammo_tripmine", TRIPMINE_AMMO_MAX );
			return "ammo_tripmine";
		}
		if ( spawnArgs.GetBool( "detpack_ammo" ) ) {
			maximum = extra ? 20
					  : gameLocal.isMultiplayer
						  ? jkx::ArenaAmmoLimit( 11, DETPACK_AMMO_MAX )
						  : jkxWeaponFire::AmmoMaximumSP( *owner, "ammo_detpack", DETPACK_AMMO_MAX );
			return "ammo_detpack";
		}
	}
	if ( owner != NULL && UsesJediReserves( ) && spawnArgs.GetBool( "thermal_ammo" ) ) {
		maximum = extra ? 20 : jkxWeaponFire::AmmoMaximumSP( *owner, "ammo_thermal", 10 );
		return "ammo_thermal";
	}
	if ( UsesMetalBoltAmmo( ) ) {
		maximum = extra ? 600 : jkxWeaponFire::AmmoMaximumSP( *owner, "ammo_metal_bolts", 400 );
		return "ammo_metal_bolts";
	}
	if ( owner != NULL && UsesJediReserves( ) && spawnArgs.GetBool( "power_cell_ammo" ) ) {
		maximum = extra ? 600 : jkxWeaponFire::AmmoMaximumSP( *owner, "ammo_powercell", 300 );
		return "ammo_powercell";
	}
	return NULL;
}
