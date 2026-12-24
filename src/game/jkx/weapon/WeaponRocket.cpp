#include "../../Game_local.h"
#include "../../Weapon.h"
#include "../../Projectile.h"
#include "WeaponRocket.h"
#include "RocketIntercept.h"
#include "../mp/RocketLock.h"
#include "../hud/ClassicHud.h"
#include "../ai/CeilingTurret.h"
#include "../ai/NPC.h"
#include "../vehicle/Mount.h"
#include "../mp/Player.h"
#include "Weapon.h"
#include "../jk3mp/Siege.h"


CLASS_DECLARATION( jkxWeapon, jkxWeaponRocket )
END_CLASS

void jkx::ArmRocketJK3MP( idProjectile &projectile, int &contents ) {
	const gameVariant_t variant = gameLocal.GameVariant( );
	if ( variant != gameVariant_t::JK3MP ) {
		return;
	}
	const char *name = projectile.GetEntityDefName( );
	const int	health =
		RocketHealthMP( variant, !idStr::Icmp( name, "rocket_projectile" ), !idStr::Icmp( name, "rocket_guided" ) );
	if ( !health ) {
		return;
	}
	// Raven assigns MASK_SHOT to contents as well as the movement mask.
	// Native shots use either the solid/body hull or CONTENTS_PROJECTILE.
	contents |= MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILE;
	projectile.health		 = health;
	projectile.fl.takedamage = true;
	// Killed delegates to Explode with no direct victim. That disarms
	// the missile before splash and keeps credit with its launcher.
	projectile.spawnArgs.SetBool( "detonate_on_death", true );
	projectile.spawnArgs.SetBool( "interceptable_rocket", true );
}

jkxWeapon::fireProfile_t jkxWeaponRocket::FireProfile( bool altFire ) const {
	return jkxWeaponFire::Profile( *owner, jkx::weapon_t::WP_ROCKET_LAUNCHER, altFire );
}

void jkxWeaponRocket::Save( idSaveGame *savefile ) const {
	lockTarget.Save( savefile );
	savefile->WriteInt( lockMsec );
	savefile->WriteInt( lockSeenTime );
}

void jkxWeaponRocket::Restore( idRestoreGame *savefile ) {
	lockTarget.Restore( savefile );
	savefile->ReadInt( lockMsec );
	savefile->ReadInt( lockSeenTime );
	lockMsec = idMath::ClampInt( 0, LOCK_FULL_MSEC, lockMsec );
}

bool jkxWeaponRocket::FriendlyLockMP( const idPlayer &viewer, const idEntity &target, bool display ) {
	if ( target.IsType( idPlayer::Type ) ) {
		return jkxMultiplayerPlayer::OnSameTeam( viewer, static_cast<const idPlayer &>( target ) );
	}
	// OnSameTeam ignores non-vehicle NPCs against players. CG_DrawRocketLocking
	// also checks the NPC client info and the vehicle pilot before drawing.
	const bool vehicle = target.IsType( jkxMount::Type );
	if ( !gameLocal.IsTeamGame( ) || ( !vehicle && !display ) ) {
		return false;
	}
	const idDict &args = target.spawnArgs;
	const int	  side =
		jkx::rocketLock_t::NPCSide( *args.GetString( "team" ) != 0, args.GetInt( "team" ), args.GetInt( "teamowner" ),
									args.GetInt( "alliedTeam" ), args.GetInt( "teamnodmg" ) );
	if ( side == ( viewer.team == TEAM_MARINE ? 1 : 2 ) ) {
		return true;
	}
	if ( vehicle && display ) {
		const jkxMount &craft = static_cast<const jkxMount &>( target );
		const idActor  *pilot = craft.GetNumPositions( ) ? craft.GetPosition( 0 )->GetDriver( ) : NULL;
		return pilot && pilot->IsType( idPlayer::Type ) &&
			   jkxMultiplayerPlayer::OnSameTeam( viewer, *static_cast<const idPlayer *>( pilot ) );
	}
	return false;
}

static bool RocketNPCJK3MP( const idEntity &target ) {
	return target.IsType( jkxNPC::Type ) || target.IsType( jkxMount::Type );
}

bool jkxWeaponRocket::IsLockCandidate( const idEntity *target ) const {
	if ( !target || target == owner || target->health <= 0 || target->IsHidden( ) ) {
		return false;
	}
	if ( !gameLocal.isMultiplayer ) {
		// CG_ScanForRocketLock accepts clients and WP_TURRET, regardless of team.
		return ( target->IsType( idActor::Type ) || target->IsType( jkxCeilingTurret::Type ) ||
				 target->IsType( jkxMount::Type ) ) &&
			   !target->spawnArgs.GetBool( "cloaked" ) && !target->spawnArgs.GetBool( "saboteurCloaked" );
	}
	const bool academy = owner->GetGameTitle( ) == jkx::GAME_JK3;
	if ( target->GetInstance( ) != owner->GetInstance( ) ||
		 jkx::rocketLock_t::IgnoreTarget( target->fl.notarget, academy,
										  target->spawnArgs.GetBool( "cloak_owns_notarget" ) ) ) {
		return false;
	}
	const bool eligible = target->IsType( idPlayer::Type ) ? !static_cast<const idPlayer *>( target )->spectating
														   : academy && RocketNPCJK3MP( *target );
	return eligible && !FriendlyLockMP( *owner, *target, false );
}

void jkxWeaponRocket::ClearLock( ) {
	lockTarget	 = NULL;
	lockMsec	 = 0;
	lockSeenTime = 0;
}

void jkxWeaponRocket::UpdateLock( ) {
	bool altFire = false;
	bool paused	 = false;
	if ( owner == NULL || wfl.disabled || IsHidden( ) || !IsReady( ) ||
		 !owner->GetHeldWeaponInput( altFire, &paused ) ) {
		if ( !paused ) {
			ClearLock( );
		}
		return;
	}
	if ( !altFire ) {
		// CG_ScanForRocketLock only runs during alternate fire. Preserve
		// the acquired target until the release shot has been launched.
		if ( weaponChargeTime < 0 ) {
			ClearLock( );
		}
		return;
	}
	const idVec3 start = owner->GetEyePosition( );
	const idVec3 end   = start + owner->viewAngles.ToForward( ) * 8192.0f;
	trace_t		 hit;
	gameLocal.TracePoint( owner, hit, start, end, MASK_SHOT_BOUNDINGBOX, owner );
	idEntity *target = hit.fraction < 1.0f && hit.c.entityNum >= 0 && hit.c.entityNum < ENTITYNUM_WORLD
						   ? gameLocal.entities[ hit.c.entityNum ]
						   : NULL;
	if ( !IsLockCandidate( target ) ) {
		const int grace = lockMsec == LOCK_FULL_MSEC ? 1000 : 500;
		if ( !IsLockCandidate( lockTarget.GetEntity( ) ) || gameLocal.time - lockSeenTime > grace ) {
			ClearLock( );
		}
		return;
	}
	if ( lockTarget.GetEntity( ) != target ) {
		ClearLock( );
		lockTarget = target;
	} else {
		const int previous = lockMsec;
		lockMsec		   = Min( LOCK_FULL_MSEC, lockMsec + gameLocal.msec );
		if ( previous < LOCK_FULL_MSEC && lockMsec == LOCK_FULL_MSEC && !jkxClassicHud::ClassicHudActive( ) ) {
			StartSound( "snd_lock", SND_CHANNEL_ITEM, 0, false, NULL );
		}
	}
	lockSeenTime = gameLocal.time;
}

void jkxWeaponRocket::UpdateRocketLockMP( ) {
	const int	 now   = gameLocal.time;
	const idMat3 aim	 = owner->viewAngles.ToMat3( );
	const bool	 academy = owner->GetGameTitle( ) == jkx::GAME_JK3;
	const idVec3 start =
		jkxWeaponFire::CalcMuzzlePointMP( jkx::weapon_t::WP_ROCKET_LAUNCHER, academy, owner->GetEyePosition( ), aim );
	const idVec3 end = start + aim[ 0 ] * 2048.0f;
	trace_t		 hit;
	gameLocal.TracePoint( owner, hit, start, end, MASK_PLAYERSOLID, owner );
	idEntity *target =
		hit.fraction < 1.0f && hit.c.entityNum >= 0 && hit.c.entityNum < ( academy ? ENTITYNUM_WORLD : MAX_CLIENTS )
			? gameLocal.entities[ hit.c.entityNum ]
			: NULL;
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) && ( gameLocal.framenum % 20 == 0 ) ) {
		gameLocal.Printf( "JKX_ROCKET_AIM slot=%d hit=%d eligible=%d start=(%s) end=(%s)\n", owner->entityNumber,
						  hit.c.entityNum, IsLockCandidate( target ), start.ToString( ), hit.endpos.ToString( ) );
	}
	// The trace can spend the lock on a teammate. Check hostility again
	// when drawing the indicator and when actually firing the missile.
	if ( target && ( target == owner || target->GetInstance( ) != owner->GetInstance( ) ||
					 ( target->IsType( idPlayer::Type ) ? static_cast<idPlayer *>( target )->spectating
														: !academy || !RocketNPCJK3MP( *target ) ) ) ) {
		target = NULL;
	}
	if ( academy && target && target->IsType( jkxMultiplayerPlayer::Type ) ) {
		const jkxMultiplayerPlayer	 &player = *static_cast<const jkxMultiplayerPlayer *>( target );
		const jkx::predictionState_t &state	 = player.ForceGlowStateMP( );
		if ( jkx::rocketLock_t::BreakLockJK3MP( state.enhancement.pullEffect, state.throwReady,
												player.ForceGlowTimeMP( ) ) ) {
			ClearLock( );
			return;
		}
	}
	idEntity *locked = lockTarget.GetEntity( );
	if ( jkx::rocketLock_t::Replace( locked != NULL, locked == target, now, lockSeenTime ) ) {
		ClearLock( );
		lockTarget	   = target;
		rocketLockTime = now;
		locked		   = target;
	}
	if ( !locked ) {
		return;
	}
	if ( locked == target ) {
		lockSeenTime = now;
	} else if ( !target && ( !academy || hit.fraction == 1.0f || hit.c.entityNum >= ENTITYNUM_WORLD ) ) {
		// Freeze the visible wedges on a miss. Release still uses the
		// original lock time, including time spent off target.
		return;
	}
	const bool siege	= jkx::SiegeJK3MP( );
	const int previous = lockMsec;
	lockMsec			= now - rocketLockTime;
	if ( jkx::rocketLock_t::Wedges( previous, siege ) < 8 && jkx::rocketLock_t::Wedges( lockMsec, siege ) == 8 &&
		 IsLockCandidate( locked ) ) {
		if ( owner->IsLocalClient( ) && !jkxClassicHud::ClassicHudActive( ) ) {
			StartSound( "snd_lock", SND_CHANNEL_ITEM, 0, false, NULL );
		}
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_ROCKET_LOCK slot=%d target=%d elapsed=%d\n", owner->entityNumber,
							  locked->entityNumber, lockMsec );
		}
	}
}

void jkxWeaponRocket::CancelTrigger( ) {
	weaponChargeTime = -1;
	ClearLock( );
}

void jkxWeaponRocket::ProcessTrigger( bool altFire ) {
	if ( !altFire && weaponChargeTime < 0 ) {
		jkxWeapon::ProcessTrigger( false );
		return;
	}
	const fireProfile_t profile = FireProfile( true );
	if ( gameLocal.time < nextAttackTime || ( AmmoAvailable( ) >= 0 && AmmoAvailable( ) < profile.energyPerShot ) ) {
		CancelTrigger( );
		return;
	}
	if ( altFire ) {
		if ( weaponChargeTime < 0 ) {
			weaponChargeTime = gameLocal.time;
		}
		if ( gameLocal.isMultiplayer ) {
			UpdateRocketLockMP( );
		}
		return;
	}
	// Keep the acquired target alive through the synchronous server launch.
	FireShot( true, profile );
	CancelTrigger( );
}

void jkxWeaponRocket::Think( ) {
	if ( gameLocal.isNewFrame && !gameLocal.isMultiplayer ) {
		UpdateLock( );
	}
	jkxWeapon::Think( );
}

void jkxWeaponRocket::OnLaunchProjectile( idProjectile *projectile ) {
	jkxWeapon::OnLaunchProjectile( projectile );
	if ( projectile == NULL ) {
		return;
	}
	const bool altFire	 = projectile->IsType( idGuidedProjectile::GetClassType( ) );
	idEntity  *target	 = lockTarget.GetEntity( );
	bool	   guided	 = false;
	if ( altFire && gameLocal.isMultiplayer ) {
		const int elapsed = target ? gameLocal.time - rocketLockTime : 0;
		guided			  = IsLockCandidate( target ) && jkx::rocketLock_t::Guided( elapsed, jkx::SiegeJK3MP( ) );
		if ( guided ) {
			static_cast<idGuidedProjectile *>( projectile )->GuideTo( target );
		}
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_ROCKET_RELEASE slot=%d target=%d elapsed=%d guided=%d\n", owner->entityNumber,
							  target ? target->entityNumber : -1, elapsed, guided );
		}
	} else if ( altFire && IsLockCandidate( target ) ) {
		// Retail code/game/g_weapon.cpp: eight 150 ms wedges, with a
		// partial-lock chance and a guaranteed fully acquired target.
		guided = jkxWeaponFire::GuideRocket( *projectile, target, lockMsec );
	}
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_ROCKET_SHOT %d %d %d %.2f %d %s\n", gameLocal.time, int( altFire ), TotalAmmoCount( ),
						  projectile->GetPhysics( )->GetLinearVelocity( ).Length( ), lockMsec,
						  guided ? target->GetName( ) : "-" );
	}
}
