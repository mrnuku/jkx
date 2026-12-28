// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "Blaster.h"
#include "WeaponPresentation.h"
#include "BoltFlight.h"
#include "../common/weapon/Muzzle.h"
#include "Terminal.h"
#include "Demp.h"
#include "../sp/weapon/MissileTrail.h"
#include "../movement/Trajectory.h"
#include "../sp/WeaponData.h"
#include "HitLocation.h"
#include "../../ai/AI_Manager.h"
#include "../../Projectile.h"
#include "../../spawner.h"
#include "SaberBlade.h"
#include "SaberMoveController.h"
#include "SaberMissile.h"
#include "BoltProjectile.h"
#include "../entity/WeaponShooter.h"
#include "../mp/Charge.h"
#include "../mp/Player.h"
#include "../ai/Stormtrooper.h"
#include "../mp/DamageContact.h"
#include "../ai/AlertEvents.h"
#include "../OutcastRandom.h"

static const idEventDef EV_NoghriGasCloud( "<noghriGasCloud>", "vd" );
static const idEventDef EV_DempAltRadiusDamage( "<dempAltRadiusDamage>", "vdf" );

CLASS_DECLARATION( idProjectile, jkxBoltProjectile )
EVENT( EV_NoghriGasCloud, jkxBoltProjectile::NoghriGasCloudThink )
EVENT( EV_DempAltRadiusDamage, jkxBoltProjectile::AltRadiusDamage )
END_CLASS

// WP_SaberStartMissileBlockCheck looks toward the defender first, then
// follows the bolt's path in case the direct trace caught an obstacle.
jkxBoltProjectile *jkxBoltProjectile::IncomingSP( idActor &wielder, float yaw ) {
	const float		   radius	= 256.0f;
	float			   closest	= radius;
	jkxBoltProjectile *incoming = NULL;
	const idVec3	   forward	= idAngles( 0, yaw, 0 ).ToForward( );
	for ( idEntity *ent = gameLocal.activeEntities.Next( ); ent != NULL; ent = ent->activeNode.Next( ) ) {
		if ( !ent->IsType( jkxBoltProjectile::Type ) || ent->IsHidden( ) ) {
			continue;
		}
		jkxBoltProjectile *bolt = static_cast<jkxBoltProjectile *>( ent );
		if ( bolt->GetOwner( ) == &wielder || !bolt->IsMovingMissile( ) ||
			 bolt->spawnArgs.GetString( "def_splash_damage" )[ 0 ] ||
			 !( bolt->GetPhysics( )->GetClipMask( ) & jkxSaberMoveController::HELD_GUARD_CONTENTS ) ) {
			continue;
		}
		const idVec3 position  = bolt->GetPhysics( )->GetOrigin( );
		idVec3		 direction = position - jkx::OutcastActorOrigin( wielder );
		const float	 distance  = direction.Normalize( );
		idVec3		 velocity  = bolt->GetPhysics( )->GetLinearVelocity( );
		if ( velocity.Normalize( ) == 0.0f ||
			 !jkx::IncomingBolt( distance, closest, direction * forward, direction * velocity ) ) {
			continue;
		}
		trace_t			trace;
		const idBounds &bounds = bolt->GetPhysics( )->GetBounds( );
		const int		mask   = bolt->GetPhysics( )->GetClipMask( );
		idVec3			top	   = wielder.GetPhysics( )->GetAbsBounds( ).GetCenter( );
		top.z				   = wielder.GetPhysics( )->GetAbsBounds( )[ 1 ].z - 4.0f;
		gameLocal.TraceBounds( &wielder, trace, position, top, bounds, mask, bolt );
		if ( trace.fraction < 1.0f && trace.c.entityNum != wielder.entityNumber ) {
			gameLocal.TraceBounds( &wielder, trace, position, position + velocity * radius, bounds, mask, bolt );
			if ( trace.fraction < 1.0f && trace.c.entityNum != wielder.entityNumber ) {
				continue;
			}
		}
		incoming = bolt;
		closest	 = distance;
	}
	return incoming;
}

jkxBoltProjectile::~jkxBoltProjectile( ) {
	visual.Clear( );
}

void jkxBoltProjectile::Think( ) {
	idProjectile::Think( );
	if ( !gameLocal.isNewFrame || gameLocal.isClient || gameLocal.isMultiplayer || state != LAUNCHED || !owner ) {
		return;
	}
	FlightAlerts( GetPhysics( )->GetOrigin( ) );
}

void jkxBoltProjectile::FlightAlerts( const idVec3 &position ) {
	// Outcast G_RunMissile submits a visible shot regardless of who fired it.
	jkx::AddAlertEvent( *owner.GetEntity( ), position, 512.0f, jkx::alertLevel_t::DISCOVERED, jkx::alertType_t::SIGHT );
	if ( !spawnArgs.GetString( "def_splash_damage" )[ 0 ] && jk2::RandomInteger( gameLocal.random, 11 ) == 0 ) {
		jkx::AddAlertEvent( *owner.GetEntity( ), position, 48.0f, jkx::alertLevel_t::DANGER, jkx::alertType_t::SIGHT );
	}
}

void jkxBoltProjectile::Explode( const trace_t *collision, bool showExplodeFX, idEntity *ignore,
								 const char *sndExplode ) {
	if ( state == LAUNCHED && owner && !gameLocal.isClient && !gameLocal.isMultiplayer ) {
		const idVec3 position = collision ? collision->endpos : GetPhysics( )->GetOrigin( );
		if ( collision ) {
			// G_RunMissile checks the last segment before G_MissileImpacted reports the hit.
			FlightAlerts( position );
		}
		const jkx::alertLevel_t sound = collision ? jkx::alertLevel_t::SUSPICIOUS : jkx::alertLevel_t::DISCOVERED;
		if ( g_debugWeapon.GetBool( ) ) {
			gameLocal.Printf( "JK2_BOLT_IMPACT t=%d owner=%s collision=%d position=%s\n", gameLocal.time,
							  owner->GetName( ), int( collision != NULL ), position.ToString( 1 ) );
		}
		jkx::AddAlertEvent( *owner.GetEntity( ), position, 256.0f, sound, jkx::alertType_t::SOUND );
		jkx::AddAlertEvent( *owner.GetEntity( ), position, 512.0f, jkx::alertLevel_t::DISCOVERED,
							jkx::alertType_t::SIGHT );
	}
	const bool	 pulse	= state == LAUNCHED && !gameLocal.isClient && spawnArgs.GetBool( "demp2_alt" );
	const idVec3 origin = collision ? collision->endpos : GetPhysics( )->GetOrigin( );
	if ( state == LAUNCHED && collision && ( !gameLocal.isMultiplayer || ( !pulse && gameLocal.isServer ) ) &&
		 GetGameTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( spawnArgs.GetString( "def_bolt" ), "demp2_bolt" ) ) {
		idEntity *hit = gameLocal.GetTraceEntity( *collision );
		if ( gameLocal.isMultiplayer && hit && hit->IsType( jkxMultiplayerPlayer::Type ) && hit->fl.takedamage ) {
			static_cast<jkxMultiplayerPlayer *>( hit )->DempDecloakJK3MP( );
		} else if ( !gameLocal.isMultiplayer && hit && hit->IsType( jkxStormtrooper::Type ) && hit->fl.takedamage ) {
			static_cast<jkxStormtrooper *>( hit )->DempDecloakJK3( );
		}
	}
	if ( pulse ) {
		// The expanding shell owns all impact damage, including a direct hit.
		spawnArgs.Set( "def_splash_damage", "" );
		// DEMP2_AltDetonate emits a second, world-aligned model at the same
		// endpoint. Send it once from the authority, never on a snapshot replay.
		const int duration = jkx::DempShellDuration( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) );
		if ( duration ) {
			const int	  scale = jkx::DempShellScale( spawnArgs.GetInt( "demp2_charge", "1" ) );
			const char	 *name	= va( "effects/jk2/demp2_shell_%d_%d", duration, scale );
			const idDecl *shell = declManager->FindType( DECL_EFFECT, name, false );
			if ( shell ) {
				gameLocal.PlayEffect( shell, origin, mat3_identity, false, vec3_origin, gameLocal.isMultiplayer, false,
									  EC_IMPACT );
			}
		}
	}
	const bool gas = state == LAUNCHED && collision && !gameLocal.isMultiplayer && spawnArgs.GetBool( "noghri_gas" );
	if ( state == LAUNCHED && collision && !idStr::Icmp( spawnArgs.GetString( "def_bolt" ), "bolt_tusken" ) ) {
		const idEntity *hit = gameLocal.GetTraceEntity( *collision );
		if ( hit && hit->IsType( idActor::Type ) ) {
			spawnArgs.Set( "snd_explode", "sound/jk3/academy_hit_body.wav" );
		}
	}
	idProjectile::Explode( collision, showExplodeFX, ignore, sndExplode );
	if ( gas ) {
		CancelEvents( &EV_Remove );
		gameLocal.PlayEffect( spawnArgs, "fx_gas", origin, mat3_identity );
		spawnArgs.SetInt( "gas_fx_time", gameLocal.time + 250 );
		PostEventMS( &EV_NoghriGasCloud, 100, origin, gameLocal.time );
	}
	if ( pulse ) {
		CancelEvents( &EV_Remove );
		PostEventMS( &EV_DempAltRadiusDamage, 50, origin, gameLocal.time, 0.0f );
	}
}

// Academy g_missile.cpp schedules gas independently of the direct hit.
void jkxBoltProjectile::NoghriGasCloudThink( const idVec3 &origin, int startTime ) {
	const int age	   = gameLocal.time - startTime;
	idEntity *attacker = GetOwner( );
	if ( attacker ) {
		jkx::AddAlertEvent( *attacker, origin, 200.0f, jkx::alertLevel_t::DANGER, jkx::alertType_t::SIGHT, false,
							50.0f );
	}
	if ( gameLocal.time > spawnArgs.GetInt( "gas_fx_time" ) ) {
		gameLocal.PlayEffect( spawnArgs, "fx_gas", origin, mat3_identity );
		spawnArgs.SetInt( "gas_fx_time", gameLocal.time + 250 );
		if ( g_debugWeapon.GetBool( ) ) {
			gameLocal.Printf( "NOGHRI_CLOUD age=%d\n", age );
		}
	}
	const int chance = 4 - idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	int		  damage = 0;
	if ( age <= 2500 && gameLocal.random.RandomInt( chance ) == 0 ) {
		damage = 1 + gameLocal.random.RandomInt( 4 );
		gameLocal.RadiusDamage( origin, this, attacker, attacker, attacker, "noghri_gas_damage", float( damage ) );
	}
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "NOGHRI_GAS age=%d damage=%d\n", age, damage );
	}
	if ( age > 3000 ) {
		PostEventMS( &EV_Remove, 0 );
	} else {
		PostEventMS( &EV_NoghriGasCloud, 100, origin, startTime );
	}
}

void jkx::DempDetonateMP( idProjectile &projectile, int charge, bool tap ) {
	// WP_DEMP2_AltFire uses a single unexpanded trace, not a flight
	// through the intervening frames. Preserve the native terminal event.
	idEntity	*shooter = projectile.GetOwner( );
	const idVec3 start	 = projectile.GetPhysics( )->GetOrigin( );
	const idVec3 end	 = start + 4096.0f * projectile.GetPhysics( )->GetAxis( )[ 0 ];
	trace_t		 trace;
	gameLocal.TracePoint( &projectile, trace, start, end, MASK_SHOT_BOUNDINGBOX, shooter );
	if ( trace.fraction == 1.0f || trace.c.normal == vec3_origin ) {
		trace.c.normal.Set( 0, 1, 0 );
	}
	projectile.spawnArgs.SetInt( "demp2_charge", charge );
	projectile.spawnArgs.SetInt( "demp2_pulse_amount", DempDamageMP( charge, tap ) );
	projectile.GetPhysics( )->SetOrigin( trace.endpos );
	// PlayDetonateEffect points a gravity-free bolt against its velocity.
	projectile.GetPhysics( )->SetLinearVelocity( -trace.c.normal );
	projectile.Explode( &trace, true );
}

void jkxBoltProjectile::AltRadiusDamage( const idVec3 &origin, int startTime, float lastRadius ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const bool				 arena	 = jkx::DempArena( variant );
	idEntity				*shooter = GetOwner( );
	if ( !jkx::DempOwner( variant, shooter && shooter->IsType( idPlayer::Type ),
						  shooter && shooter->IsType( jkxWeaponShooter::Type ) ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int	elapsed = gameLocal.time - startTime;
	const int	charge	= spawnArgs.GetInt( "demp2_charge", "1" );
	const float radius	= jkx::DempRadius( variant, elapsed, charge );
	// Both MP versions use MOD_DEMP2 even for the alternate shell.
	// SP reads the weapon's base alternate damage even on a fully charged missile.
	const char *damage = arena ? "demp2_damage" : "demp2_pulse_damage";
	const float scale  = spawnArgs.GetInt( "demp2_pulse_amount", arena ? "1" : "15" ) / 15.0f;
	idEntity   *targets[ MAX_GENTITIES ];
	const int	count =
		gameLocal.EntitiesTouchingBounds( this, idBounds( origin ).Expand( radius ), -1, targets, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *target = targets[ i ];
		if ( !target->fl.takedamage || !target->GetPhysics( )->GetContents( ) ) {
			continue;
		}
		const idBounds &bounds	= target->GetPhysics( )->GetAbsBounds( );
		idVec3			nearest = origin;
		nearest.Clamp( bounds[ 0 ], bounds[ 1 ] );
		idVec3 delta = nearest - origin;
		// Halving vertical distance gives Raven's ellipsoidal reach.
		delta.z *= 0.5f;
		const float distance = delta.Length( );
		if ( !jkx::DempPulseHit( variant, charge, target == shooter, distance, lastRadius, radius ) ) {
			continue;
		}
		idVec3 direction = target->GetPhysics( )->GetOrigin( ) - origin;
		if ( idActor::UsesDamageImpulse( *target ) ) {
			// Restore Raven's actor origin from the Q4 foot position before the pulse bias.
			direction.z += target->GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
		}
		direction.z += 12.0f;
		direction.Normalize( );
		jkx::DamageAtContactMP( *target, arena ? shooter : this, shooter, direction, damage, scale, INVALID_JOINT,
								origin, false );
		if ( target->fl.takedamage && target->IsType( idActor::Type ) ) {
			if ( !arena ) {
				target->spawnArgs.SetInt( "shockedUntil", gameLocal.time + 2000 );
				if ( variant == jkx::gameVariant_t::JK3SP && target->IsType( jkxStormtrooper::Type ) ) {
					static_cast<jkxStormtrooper *>( target )->DempDecloakJK3( );
				}
			} else if ( variant == jkx::gameVariant_t::JK3MP && target->IsType( jkxMultiplayerPlayer::Type ) ) {
				static_cast<jkxMultiplayerPlayer *>( target )->DempShockJK3MP( );
				static_cast<jkxMultiplayerPlayer *>( target )->DempDecloakJK3MP( );
			}
		}
		if ( g_debugWeapon.GetBool( ) ) {
			gameLocal.Printf( "DEMP2_PULSE_HIT target=%s elapsed=%d radius=%.2f distance=%.2f\n", target->GetName( ),
							  gameLocal.time - startTime, radius, distance );
		}
	}
	if ( elapsed < jkx::DempShellDuration( variant ) ) {
		PostEventMS( &EV_DempAltRadiusDamage, 50, origin, startTime, radius );
	} else {
		PostEventMS( &EV_Remove, 0 );
	}
}

void jkxBoltProjectile::Hide( ) {
	idProjectile::Hide( );
	visual.Clear( );
}

idVec3 jkxBoltProjectile::TraceSetStart( idEntity &owner, const idVec3 &muzzle, jkx::weapon_t weapon, bool alternate ) {
	const jkx::muzzleTrace_t trace =
		jkx::MuzzleTrace( jkx::GameVariant( owner.GetGameTitle( ), gameLocal.isMultiplayer ), weapon, alternate );
	return TraceSetStartBounds( owner, muzzle, trace, idBounds( vec3_origin ).Expand( jkx::MuzzleRadius( trace ) ) );
}

idVec3 jkxBoltProjectile::TraceSetStartBounds( idEntity &owner, const idVec3 &muzzle, jkx::muzzleTrace_t trace,
											   const idBounds &box ) {
	const bool actor = owner.IsType( idActor::Type );
	if ( trace == jkx::muzzleTrace_t::None || ( !actor && !owner.IsType( jkxWeaponShooter::Type ) ) ) {
		return muzzle;
	}
	idVec3 start = owner.GetPhysics( )->GetOrigin( );
	if ( trace == jkx::muzzleTrace_t::AtMuzzleHeight ) {
		// SP WP_TraceSetStart always uses a five-unit box on the muzzle plane.
		start.z = muzzle.z;
	} else {
		// MP G_BoxInBounds skips the trace only for complete containment.
		const idBounds &bounds = owner.GetPhysics( )->GetAbsBounds( );
		if ( bounds.ContainsPoint( muzzle + box[ 0 ] ) && bounds.ContainsPoint( muzzle + box[ 1 ] ) ) {
			return muzzle;
		}
		if ( actor ) {
			if ( trace == jkx::muzzleTrace_t::FromEye ) {
				start = static_cast<idActor &>( owner ).GetEyePosition( );
			} else {
				// Q4's origin is at the feet. Arena ps.origin is 24 units up.
				start.z += 24.0f;
			}
		}
	}
	const int mask = CONTENTS_SOLID | CONTENTS_PROJECTILECLIP;
	trace_t	  clearance;
	if ( trace == jkx::muzzleTrace_t::FromOrigin && box[ 0 ] == vec3_origin && box[ 1 ] == vec3_origin ) {
		if ( gameLocal.Contents( &owner, start, NULL, mat3_identity, mask, &owner ) ||
			 !gameLocal.TracePoint( &owner, clearance, start, muzzle, mask, &owner ) ) {
			return muzzle;
		}
	} else if ( gameLocal.TraceBounds( &owner, clearance, start, start, box, mask, &owner ) ||
				!gameLocal.TraceBounds( &owner, clearance, start, muzzle, box, mask, &owner ) ) {
		// A solid starting hull leaves the original muzzle alone.
		return muzzle;
	}
	return clearance.endpos;
}

void jkxBoltProjectile::Launch( const idVec3 &start, const idVec3 &direction, const idVec3 &pushVelocity,
								float timeSinceFire, float damagePower ) {
	spawnArgs.SetInt( "bolt_birth", gameLocal.time - SEC2MS( timeSinceFire ) );
	const bool pistol	   = jk2::IsBryarBolt( this );
	const bool arenaPistol = gameLocal.isMultiplayer && pistol;
	// The native projectile definition carries the authoritative charge on
	// both peers. Damage power can also contain a player power-up multiplier.
	int charge = int( damagePower );
	if ( pistol && !spawnArgs.GetString( "def_bolt_charged" )[ 0 ] ) {
		charge = 1;
	} else if ( gameLocal.isClient || arenaPistol || ( pistol && spawnArgs.FindKey( "bryar_charge" ) ) ) {
		charge = spawnArgs.GetInt( "bryar_charge", "1" );
	}
	spawnArgs.SetBool( "bolt_charged", charge > 1 && spawnArgs.GetString( "def_bolt_charged" )[ 0 ] != '\0' );
	if ( spawnArgs.GetBool( "demp2_alt" ) ) {
		spawnArgs.SetInt( "speed", 4096 );
		spawnArgs.SetFloat( "fuse", 1.0f );
		spawnArgs.SetBool( "detonate_on_fuse", true );
		spawnArgs.Set( "def_damage", "" );
	} else if ( owner && !idStr::Icmp( spawnArgs.GetString( "def_bolt" ), "demp2_bolt" ) ) {
		if ( jkx::DempArena( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) ) ) {
			// Both player and shooter get the same 35-point MP bolt.
			const idDict *base = gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_damage" ), false );
			if ( base && base->GetInt( "damage" ) > 0 ) {
				damagePower *= 35.0f / base->GetInt( "damage" );
			}
		} else if ( !owner->IsType( idPlayer::Type ) ) {
			const int skill = g_skill.GetInteger( );
			damagePower *= ( skill <= 0 ? 6.0f : skill == 1 ? 12.0f : 18.0f ) / 15.0f;
		} else {
			damagePower *= spawnArgs.GetInt( "campaign_bolt_damage", "15" ) / 15.0f;
		}
	}
	const bool rifle = jk2::IsBlasterBolt( this );
	if ( rifle || pistol ) {
		spawnArgs.SetBool( "clipmask_rendermodel", true );
		spawnArgs.SetBool( "detonate_on_fuse", false );
		// Academy MP checks ET_NPC. Its temporary shooter client fires
		// player-strength bolts without acquiring an actual player slot.
		// WP_FireBlasterMissile fixes ET_NPC damage at ten without
		// reducing velocity. WP_FireBryarPistol has no NPC exception.
		const bool arenaNPC = gameLocal.isMultiplayer && owner && owner->IsType( jkxNPC::Type ) &&
							  owner->GetGameTitle( ) == jkx::GAME_JK3;
		const bool npc =
			!arenaNPC && owner && !owner->IsType( idPlayer::Type ) && !jkxWeaponShooter::ArenaShooter( GetOwner( ) );
		const int skill	 = g_skill.GetInteger( );
		int		  damage = 14;
		float	  speed	 = 1800.0f;
		if ( rifle ) {
			// Academy's Boba Fett explicitly bypasses both NPC reductions.
			const bool reduced = npc && !( jkx::GameVariant( owner->GetGameTitle( ), gameLocal.isMultiplayer ) ==
											   jkx::gameVariant_t::JK3SP &&
										   !idStr::Icmp( owner->spawnArgs.GetString( "npc_class" ), "bobafett" ) );
			spawnArgs.Set( "def_bolt", npc ? "bolt_e11_npc" : "bolt_e11" );
			damage = arenaNPC ? 10 : reduced ? ( skill <= 0 ? 6 : skill == 1 ? 12 : 16 ) : 20;
			if ( !npc && !gameLocal.isMultiplayer ) {
				damage = spawnArgs.GetInt( "campaign_bolt_damage", "20" );
			}
			const idDict *base = gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_damage" ), false );
			if ( base && base->GetInt( "damage" ) > 0 ) {
				damagePower *= float( damage ) / base->GetInt( "damage" );
			}
			// SP reduces damage by entity number, but reduces speed only
			// for a nonzero clientNum. The shooter client starts zeroed.
			speed = reduced && !owner->IsType( jkxWeaponShooter::Type ) ? ( skill < 2 ? 1150.0f : 1610.0f ) : 2300.0f;
		} else {
			if ( npc ) {
				spawnArgs.Set( "def_damage", "damage_bryar_imperial" );
			}
			spawnArgs.SetBool( "shield_reflectable", true );
			const bool alternate = spawnArgs.GetString( "def_bolt_charged" )[ 0 ] != '\0';
			spawnArgs.Set( "def_bolt", npc && !alternate ? "bolt_bryar_npc" : "bolt_bryar" );
			spawnArgs.SetInt( "bolt_charge", idMath::ClampInt( 1, 5, charge ) );
			if ( arenaPistol && !npc ) {
				const int level	   = spawnArgs.GetInt( "bolt_charge" );
				speed			   = jkx::pistolSpeedMP;
				damage			   = jkx::PistolDamageMP( alternate, level );
				const idDict *base = gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_damage" ), false );
				if ( base && base->GetInt( "damage" ) > 0 ) {
					damagePower = ( damagePower / level ) * damage / base->GetInt( "damage" );
				}
				if ( alternate ) {
					const idBounds box	= idBounds( vec3_origin ).Expand( jkx::PistolRadiusMP( level ) );
					idClipModel	  *clip = new idClipModel( idTraceModel( box ) );
					clip->SetOwner( GetPhysics( )->GetClipModel( )->GetOwner( ) );
					GetPhysics( )->SetClipModel( clip, 1.0f );
				}
			} else {
				if ( !npc && spawnArgs.GetInt( "campaign_bolt_damage", "14", damage ) ) {
					const idDict *base = gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_damage" ), false );
					if ( base && base->GetInt( "damage" ) > 0 ) {
						damagePower *= float( damage ) / base->GetInt( "damage" );
					}
				}
				damage *= spawnArgs.GetInt( "bolt_charge" );
			}
		}
		spawnArgs.SetFloat( "speed", speed );
		idProjectile::Launch( start, direction, vec3_origin, timeSinceFire, damagePower );
		if ( g_debugWeapon.GetBool( ) ) {
			gameLocal.Printf( "%s_LAUNCH time=%d shooter=%s speed=%.0f damage=%d\n", rifle ? "E11" : "BRYAR",
							  gameLocal.time, owner ? owner->GetName( ) : "",
							  GetPhysics( )->GetLinearVelocity( ).Length( ), damage );
		}
		return;
	}
	idProjectile::Launch( start, direction, pushVelocity, timeSinceFire, damagePower );
	if ( !gameLocal.isClient && spawnArgs.GetBool( "demp2_alt" ) && jkxWeaponShooter::ArenaShooter( GetOwner( ) ) ) {
		// The shooter has a zero-initialized weaponChargeTime.
		jkx::DempDetonateMP( *this, jkx::DempChargeMP( gameLocal.time ), jkx::DempTapMP( gameLocal.time ) );
	}
}

void jkxBoltProjectile::LocateBlasterImpact( idActor &actor, const trace_t &collision, const idVec3 &direction ) {
	ClearImpactRegion( );
	if ( actor.GetModelDefHandle( ) < 0 || actor.GetAnimator( )->GetJointHandle( "cranium" ) == INVALID_JOINT ||
		 collision.c.id >= 0 ) {
		return;
	}
	const float	 radius = GetPhysics( )->GetBounds( ).GetRadius( );
	const idVec3 span	= direction * ( radius + CM_CLIP_EPSILON );
	modelTrace_t hit;
	if ( !gameRenderWorld->ModelTrace( hit, actor.GetModelDefHandle( ), collision.endpos - span,
									   collision.endpos + span, radius ) ||
		 !hit.surfaceName ) {
		return;
	}
	impactRegion = jkx::HumanoidHitWeight( actor, hit.surfaceName, hit.point, false ).location;
}

int jkxBoltProjectile::BlasterDamage( int damage, const idAnimator &animator, int joint ) const {
	if ( impactRegion >= 0 ) {
		return ( damage * jkx::HitWeight( ImpactRegion( ) ).damageQuarters + 3 ) / 4;
	}
	// Older converted meshes retain joint weights but have no authored surface names.
	const idDeclModelDef *model = animator.ModelDef( );
	if ( !model || animator.GetJointHandle( "cranium" ) == INVALID_JOINT ) {
		return damage;
	}
	const int *parents = model->JointParents( );
	while ( joint >= 0 && joint < model->NumJoints( ) ) {
		const char *name = model->GetJointName( joint );
		if ( !idStr::Icmp( name, "cranium" ) || !idStr::Icmp( name, "cervical" ) ) {
			return damage * 2;
		}
		if ( name[ 0 ] == 'r' || name[ 0 ] == 'l' ) {
			const char *part = name + 1;
			if ( !idStr::Icmp( part, "hand" ) || !idStr::Icmpn( part, "_d", 2 ) ||
				 !idStr::Icmp( part, "hang_tag_bone" ) || !idStr::Icmp( part, "talus" ) ||
				 !idStr::Icmp( part, "tarsal" ) ) {
				return ( damage + 3 ) / 4;
			}
			if ( !idStr::Icmpn( part, "femur", 5 ) || !idStr::Icmp( part, "tibia" ) ) {
				return ( damage * 3 + 3 ) / 4;
			}
			if ( !idStr::Icmpn( part, "humerus", 7 ) || !idStr::Icmpn( part, "radius", 6 ) ) {
				return ( damage + 1 ) / 2;
			}
		}
		joint = parents[ joint ];
	}
	return damage;
}

void jkxBoltProjectile::BindMissileTrail( jkx::weapon_t weapon, bool alternate ) {
	const idEntity *shooter = GetOwner( );
	if ( !shooter || gameLocal.isMultiplayer ) {
		return;
	}
	const jkx::gameVariant_t variant = jkx::GameVariant( shooter->GetGameTitle( ), false );
	const idDict			*data	 = jkx::WeaponDataSP( variant, weapon );
	if ( data ) {
		// CG_Missile selects the flight light and loop independently of the
		// trail callback. Reuse Create's light and Launch's sound channel.
		const char *flight = data->GetString( alternate ? "snd_altmissile" : "snd_missile" );
		if ( *flight && declManager->FindSound( flight, false ) ) {
			spawnArgs.Set( "snd_fly", flight );
		}
		float  radius;
		idVec3 color;
		if ( renderLight.shader &&
			 data->GetFloat( alternate ? "source_altmissilelight" : "source_missilelight", "0", radius ) &&
			 radius >= 0 &&
			 data->GetVector( alternate ? "source_altmissilelightcolor" : "source_missilelightcolor", "1 1 1",
							  color ) ) {
			renderLight.lightRadius.Set( radius, radius, radius );
			for ( int i = 0; i < 3; ++i ) {
				renderLight.shaderParms[ i ] = color[ i ];
			}
			lightColor = color;
		}
	}
	if ( data && weapon == jkx::weapon_t::WP_DEMP2 ) {
		spawnArgs.SetInt( alternate ? "demp2_pulse_amount" : "campaign_bolt_damage",
						  data->GetInt( alternate ? "source_altdamage" : "source_damage", "15" ) );
	}
	if ( shooter->IsType( idPlayer::Type ) && ( jkx::BryarPistol( weapon ) || weapon == jkx::weapon_t::WP_BLASTER ) ) {
		const jkx::weapon_t source = jkx::PistolDamageSourceSP( variant, weapon );
		const idDict	   *damage = source == weapon ? data : jkx::WeaponDataSP( variant, source );
		int					value;
		if ( damage && damage->GetInt( alternate ? "source_altdamage" : "source_damage", "0", value ) && value >= 0 ) {
			spawnArgs.SetInt( "campaign_bolt_damage", value );
		}
	}
	const char	 *callback =
		data ? data->GetString( alternate ? "source_altmissilecallback" : "source_missilecallback" ) : "";
	if ( callback[ 0 ] ) {
		// Save the imported callback identity, never a pointer or a reference
		// to the firer's mutable inventory. Reflection can change the owner.
		spawnArgs.Set( "missile_callback", callback );
	}
}

void jkxBoltProjectile::RestartBlasterTrail( ) {
	if ( !gameLocal.isMultiplayer && spawnArgs.GetInt( "bolt_tail_ms" ) > 0 ) {
		spawnArgs.SetInt( "bolt_birth", gameLocal.time );
		return;
	}
	if ( !jk2::UsesBlasterImpact( this ) ) {
		return;
	}
	spawnArgs.SetInt( "bolt_birth", gameLocal.time );
	// Only the campaign callback switches to NPCshot on ownership changes.
	const bool npc = !gameLocal.isMultiplayer && owner && !owner->IsType( idPlayer::Type );
	if ( jk2::IsBlasterBolt( this ) ) {
		spawnArgs.Set( "def_bolt", npc ? "bolt_e11_npc" : "bolt_e11" );
	} else {
		const bool primary = !spawnArgs.GetString( "def_bolt_charged" )[ 0 ];
		spawnArgs.Set( "def_bolt", npc && primary ? "bolt_bryar_npc" : "bolt_bryar" );
	}
	visual.Clear( );
}

#include "../jk3mp/RepeaterOrb.inl"

void jkxBoltProjectile::presentation_t::Clear( ) {
	if ( orb != -1 ) {
		gameRenderWorld->FreeEntityDef( orb );
		orb = -1;
	}
	orbRoll	 = 0;
	orbFrame = -1;
	headFrame = -1;
	for ( int index = 0; index < layerCount; ++index ) {
		boltLayer_t &layer = layers[ index ];
		if ( layer.handle != -1 ) {
			gameRenderWorld->FreeEntityDef( layer.handle );
			layer.handle = -1;
		}
	}
	layerCount = -1;
	trailProfile = NULL;
}

void jkxBoltProjectile::presentation_t::ReadLayers( const char *name, int charge ) {
	layerCount			  = 0;
	const idDict *profile = gameLocal.FindEntityDefDict( name, false );
	const int	  count	  = profile == NULL ? 0 : profile->GetInt( "layers" );
	if ( count < 1 || count > MAX_BOLT_LAYERS ) {
		gameLocal.Warning( "Invalid JKX bolt profile for '%s'", name );
		return;
	}
	for ( int index = 0; index < count; ++index ) {
		boltLayer_t &layer = layers[ index ];
		layer.extent	   = profile->GetVector( va( "layer%d_extent", index ) );
		layer.color		   = profile->GetVec4( va( "layer%d_color", index ) );
		layer.sprite	   = profile->GetBool( va( "layer%d_sprite", index ) );
		layer.material	   = declManager->FindMaterial( profile->GetString( va( "layer%d_material", index ) ), false );
		if ( layer.material == NULL || !( layer.extent.z > 0 && layer.extent.z <= 256 ) ||
			 !( idMath::Fabs( layer.extent.x ) <= 4096 && idMath::Fabs( layer.extent.y ) <= 4096 ) ||
			 ( !layer.sprite && layer.extent.x <= layer.extent.y ) ) {
			gameLocal.Warning( "Invalid JKX bolt layer %d for '%s'", index, name );
			return;
		}
	}
	layerCount = count;
	// FX_BryarAltProjectileThink repeats the powerup effect for each extra unit.
	// The charged profile already supplies its first two additive layers.
	static_assert( jkx::BryarFlightLayers( 5 ) <= MAX_BOLT_LAYERS );
	if ( count == 5 && !idStr::Icmp( name, "bolt_bryar_charge" ) ) {
		while ( layerCount < jkx::BryarFlightLayers( charge ) ) {
			layers[ layerCount++ ] = layers[ 3 ];
			layers[ layerCount++ ] = layers[ 4 ];
		}
	}
}

// Prediction and replication share this presentation. Never submit the
// head again for replayed commands or a second view of the same frame.
static void PresentBoltCone( jkxBoltProjectile::presentation_t &visual, const char *effect, const idVec3 &origin,
							 const idVec3 &direction ) {
	if ( !gameLocal.isNewFrame || visual.headFrame == gameLocal.framenum || !gameLocal.GetLocalPlayer( ) ) {
		return;
	}
	visual.headFrame	= gameLocal.framenum;
	const idDecl *graph = declManager->FindType( DECL_EFFECT, effect, false );
	if ( graph ) {
		gameLocal.PlayEffect( graph, origin, direction.ToMat3( ) );
	}
}

void jkxBoltProjectile::Present( ) {
	idProjectile::Present( );
	if ( state != LAUNCHED || IsHidden( ) ) {
		visual.Clear( );
		return;
	}
	idVec3 direction = GetPhysics( )->GetLinearVelocity( );
	const char *sideShot  = spawnArgs.GetString( "fx_side_shot" );
	if ( !gameLocal.isMultiplayer && *sideShot ) {
		// The side barrel uses trDelta alone. The main gun shortens its trail on launch.
		PresentBoltCone( visual, sideShot, GetPhysics( )->GetOrigin( ),
						 jkx::BoltFlightDirection( direction, vec3_origin ) );
		return;
	}
	const bool blaster	 = jk2::UsesBlasterImpact( this );
	const int  tailMsec	 = gameLocal.isMultiplayer ? 0 : spawnArgs.GetInt( "bolt_tail_ms" );
	if ( !gameLocal.isMultiplayer &&
		 !idStr::Icmp( spawnArgs.GetString( "missile_callback" ), "FX_FlechetteProjectileThink" ) ) {
		direction = jkx::MissileHeadingSource( direction );
		direction.Normalize( );
	} else if ( gameLocal.isMultiplayer || blaster || tailMsec > 0 ) {
		direction = jkx::BoltFlightDirection( direction, GetPhysics( )->GetAxis( )[ 0 ], gameLocal.isMultiplayer );
	} else if ( direction.Normalize( ) == 0 ) {
		visual.Clear( );
		return;
	}
	const char *key = spawnArgs.GetBool( "bolt_charged" ) ? "def_bolt_charged" : "def_bolt";
	const int	charge = spawnArgs.GetInt( "bolt_charge" );
	if ( !gameLocal.isMultiplayer && visual.layerCount < 0 ) {
		const bool	npc		= owner && !owner->IsType( idPlayer::Type );
		const char *profile = jkx::MissileTrailSP( spawnArgs.GetString( "missile_callback" ), npc, charge );
		if ( profile && gameLocal.FindEntityDefDict( profile, false ) ) {
			visual.trailProfile = profile;
		}
	}
	Present( visual, entityNumber, visual.trailProfile ? visual.trailProfile : spawnArgs.GetString( key ), charge,
			 blaster, gameLocal.time - spawnArgs.GetInt( "bolt_birth" ), GetPhysics( )->GetOrigin( ), direction,
			 tailMsec );
}

void jkxBoltProjectile::Present( presentation_t &visual, int entityNumber, const char *profile, int charge,
								 bool blaster, int age, const idVec3 &origin, const idVec3 &direction, int tailMsec ) {
	if ( visual.layerCount < 0 ) {
		visual.ReadLayers( profile, charge );
	}
	// Q4 builds _sprite in the entity's local YZ plane. Face the viewer even for remote shots.
	idPlayer		   *viewer = gameLocal.GetLocalPlayer( );
	const renderView_t *view   = viewer ? viewer->GetRenderView( ) : NULL;
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && !idStr::Icmp( profile, "repeater_alt_bolt" ) ) {
		visual.DistortionOrbJK3MP( entityNumber, origin, view );
	}
	const bool	bowcaster = !idStr::Icmp( profile, "bowcaster_bolt" );
	const float scale	  = jkx::BoltTailScale( gameLocal.isMultiplayer, blaster || bowcaster, age, tailMsec );
	if ( bowcaster && view ) {
		const idEntity *source	= gameLocal.entities[ entityNumber ];
		const bool		academy = ( source ? source->GetGameTitle( ) : gameLocal.gameTitle ) == jkx::GAME_JK3;
		PresentBoltCone(
			visual, va( "effects/%s/bowcaster/shot%s", academy ? "jk3" : "jk2", gameLocal.isMultiplayer ? "_mp" : "" ),
			origin, direction );
	}
	const bool			bloom  = blaster && jkxWeaponPresentation::UseHDRBloom( );
	for ( int index = 0; index < visual.layerCount; ++index ) {
		presentation_t::boltLayer_t &layer	= visual.layers[ index ];
		renderEntity_t entity = { };
		entity.entityNum	  = entityNumber;
		entity.axis							= layer.sprite && view ? view->viewaxis : mat3_identity;
		entity.origin		  = origin + direction * ( layer.extent.x * scale );
		entity.hModel		  = renderModelManager->FindModel( layer.sprite ? "_sprite" : "_beam" );
		entity.customShader	  = layer.material;
		entity.noShadow = entity.noSelfShadow = true;
		for ( int channel = 0; channel < 4; ++channel ) {
			entity.shaderParms[ channel ] = layer.color[ channel ];
		}
		// Keep the authored core, line and head. Extra charge layers already add energy.
		if ( bloom && index < 3 ) {
			entity.shaderParms[ SHADERPARM_BRIGHTNESS ] = index == 0 ? 2.5f : 4.0f;
		}
		entity.bounds.Zero( );
		if ( layer.sprite ) {
			entity.shaderParms[ SHADERPARM_SPRITE_WIDTH ]  = layer.extent.z;
			entity.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = layer.extent.z;
		} else {
			const idVec3 end = origin + direction * ( layer.extent.y * scale );
			entity.bounds.AddPoint( end - entity.origin );
			entity.shaderParms[ SHADERPARM_BEAM_WIDTH ] = layer.extent.z;
			for ( int axis = 0; axis < 3; ++axis ) {
				entity.shaderParms[ SHADERPARM_BEAM_END_X + axis ] = end[ axis ];
			}
		}
		entity.bounds.ExpandSelf( layer.extent.z );
		if ( layer.handle == -1 ) {
			layer.handle = gameRenderWorld->AddEntityDef( &entity );
			if ( index == 0 && layer.handle >= 0 && gameLocal.isClient &&
				 cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
				gameLocal.Printf(
					"JKX_BOLT_%s spawn=%d profile=%s layers=%d\n", entityNumber < MAX_CLIENTS ? "PREVIEW" : "RENDER",
					gameLocal.GetSpawnId( gameLocal.entities[ entityNumber ] ), profile, visual.layerCount );
			}
		} else {
			gameRenderWorld->UpdateEntityDef( layer.handle, &entity );
		}
	}
}
