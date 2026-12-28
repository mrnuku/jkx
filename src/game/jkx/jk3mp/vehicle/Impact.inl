// Copyright (C) 2026 JKX
#include "Impact.h"
#include "Fighter.h"
#include "../../jk3/vehicle/Fighter.h"
#include "../BrushDamage.h"
#include "../ai/ThrowPolicy.h"
#include "../../entity/PeriodicMover.h"
#include "../../mp/DamageContact.h"
#include "../../mp/DuelContact.h"

// rvVehicle::AddDriver sets the Q4 vehicle team to the pilot's, even on
// a neutral speeder. Both G_CanBeEnemy and WP_FireVehicleWeapon compare
// the hull to the target, including an unattended craft or a Siege NPC.
static bool HullTeammateJK3MP( const idDict &args, const idActor &target ) {
	const int side = target.IsType( idPlayer::Type ) ? ( target.team == TEAM_MARINE	  ? 1
														 : target.team == TEAM_STROGG ? 2
																					  : 0 )
													 : jkx::ActorSessionTeamJK3MP( target.spawnArgs );
	return jkx::AlliedHullJK3MP( gameLocal.IsTeamGame( ), jkx::ActorSessionTeamJK3MP( args ), side );
}

static bool FriendlyImpactJK3MP( const idDict &args, const idActor &target ) {
	return !gameLocal.serverInfo.GetBool( "si_teamDamage" ) && HullTeammateJK3MP( args, target );
}

// BG_KnockDownable and G_CanBeEnemy govern the shove independently of
// damage. Repeated impacts add momentum without restarting the fall.
static void StrikeRiderTargetJK3MP( jkxMount &mount, idActor &target, const idVec3 &momentum ) {
	jkxMultiplayerPlayer *player =
		target.IsType( jkxMultiplayerPlayer::Type ) ? static_cast<jkxMultiplayerPlayer *>( &target ) : NULL;
	const bool emplaced = player ? player->OperatingGun( ) : target.spawnArgs.GetInt( "emplacedIndex" ) != 0;
	if ( !jkx::KnockDownableJK3MP( target.IsInVehicle( ), emplaced ) || jkx::DuelIsolatedMP( mount, target ) ||
		 FriendlyImpactJK3MP( mount.spawnArgs, target ) ) {
		return;
	}
	if ( player ) {
		if ( !player->KnockedDown( ) ) {
			player->KnockDown( 1100 );
		}
		// PM_VehicleImpact credits the pilot for the direct melee hit,
		// but stores the hull itself for a subsequent fall.
		player->RememberPusher( &mount );
	} else if ( target.IsType( jkxNPC::Type ) && target.spawnArgs.GetInt( "forceHandExtend" ) != 8 ) {
		// NPCs retain codemp's HANDEXTEND_KNOCKDOWN value rather than the player enum.
		static_cast<jkxNPC &>( target ).ApplyThrowJK3MP( 0, true );
	}
	idPhysics &physics = *target.GetPhysics( );
	physics.SetLinearVelocity( physics.GetLinearVelocity( ) + momentum + idVec3( 0, 0, 200 ) );
}

// The slide endpoint is the hull origin, not a weapon contact. Probe
// ahead of the nose before either wing, then fall back to the plane.
static bool ShipProbeJK3MP( jkxMount &mount, const idVec3 &start, const idVec3 &forward ) {
	trace_t		   trace;
	const idBounds bounds( idVec3( -24, -24, -24 ), idVec3( 24, 24, 24 ) );
	return gameLocal.TraceBounds( &mount, trace, start, start + forward * 256.0f, bounds,
								  mount.GetPhysics( )->GetClipMask( ), &mount );
}

static jkx::shipRegionMP_t FlyVehicleImpactDirJK3MP( jkxMount &mount, const idVec3 &origin, const idVec3 &normal,
													 const idMat3 &axis, float yaw ) {
	if ( !ShipProbeJK3MP( mount, origin, axis[ 0 ] ) ) {
		const int	 removed = mount.spawnArgs.GetInt( "vehRemovedSurfaces" );
		const idVec3 left	 = axis[ 1 ] * 128.0f;
		if ( jkx::WingProbeJK3MP( removed, true ) && ShipProbeJK3MP( mount, origin - left, axis[ 0 ] ) ) {
			return jkx::SHIP_RIGHT;
		}
		if ( jkx::WingProbeJK3MP( removed, false ) && ShipProbeJK3MP( mount, origin + left, axis[ 0 ] ) ) {
			return jkx::SHIP_LEFT;
		}
	}
	return jkx::ImpactPlaneJK3MP( idMath::AngleDelta( normal.ToYaw( ), yaw ) );
}

static idEntity *ShipCrashKillerJK3MP( const jkxMount &mount, bool crew = false ) {
	idEntityPtr<idEntity> ref;
	const int			  deadline = mount.spawnArgs.GetInt( "vehOtherKillerTime" );
	if ( ( deadline > gameLocal.time || ( crew && deadline > 0 && deadline == gameLocal.time ) ) &&
		 ref.SetSpawnId( mount.spawnArgs.GetInt( "vehOtherKiller" ) ) ) {
		idEntity *killer = ref.GetEntity( );
		if ( killer && killer->IsType( idActor::Type ) && killer->GetInstance( ) == mount.GetInstance( ) ) {
			return killer;
		}
	}
	return gameLocal.world;
}

// Unlike an ordinary falling death, the zero-delay crew path in
// player_die resolves the attacking craft's pilot at destruction time.
static idEntity *ShipCrewKillerJK3MP( jkxMount &mount, idEntity *attacker ) {
	// Native Damage records the final hit only after Killed has returned.
	const jkx::crewCreditJK3MP_t source =
		jkx::CrewCreditJK3MP( attacker == &mount, mount.spawnArgs.GetInt( "vehOtherKillerTime" ), gameLocal.time );
	if ( source == jkx::crewCreditJK3MP_t::PILOT_PUSHER ) {
		idActor *pilot = mount.GetPosition( 0 )->GetDriver( );
		if ( pilot && pilot->GetInstance( ) == mount.GetInstance( ) && pilot->IsType( jkxMultiplayerPlayer::Type ) ) {
			if ( idActor *pusher = static_cast<jkxMultiplayerPlayer *>( pilot )->RecentPusherMP( true ) ) {
				return pusher;
			}
		}
		return &mount;
	}
	if ( source == jkx::crewCreditJK3MP_t::RECORDED ) {
		attacker = ShipCrashKillerJK3MP( mount, true );
	}
	if ( !attacker || !attacker->IsType( idActor::Type ) || attacker->GetInstance( ) != mount.GetInstance( ) ) {
		return &mount;
	}
	if ( attacker->IsType( jkxMount::Type ) ) {
		idActor *pilot = static_cast<jkxMount *>( attacker )->GetPosition( 0 )->GetDriver( );
		if ( pilot && pilot->GetInstance( ) == mount.GetInstance( ) ) {
			return pilot;
		}
	}
	return attacker;
}

// Native slide clipping has already run. Add Raven's extra push to the
// clipped velocity but measure incidence from the original approach.
static void BounceFighterJK3MP( idPhysics &physics, idAngles &impulse, const idAngles &angles, idVec3 approach,
								const idVec3 &normal, float mass, float speed, float other, float strength, bool ship,
								bool struck ) {
	approach.Normalize( );
	const float dot	 = Max( 0.1f, -( approach * normal ) );
	const float push = jkx::FighterPushJK3MP( speed, other, mass, ship, struck, gameLocal.isServer );
	if ( push ) {
		physics.SetLinearVelocity( physics.GetLinearVelocity( ) + normal * ( push * dot ) );
	}
	const idAngles away		= normal.ToAngles( );
	const float	   modifier = MS2SEC( gameLocal.GetMSec( ) ) * 60.0f;
	if ( normal.z ) {
		const float delta = idMath::AngleDelta( away.pitch, angles.pitch );
		impulse.pitch = jkx::FighterNormalizeJK3( angles.pitch +
												  jkx::FighterBounceJK3MP( mass, strength, delta, ship ) * modifier );
	}
	if ( normal.x || normal.y ) {
		const float delta = idMath::AngleDelta( away.yaw, angles.yaw );
		impulse.roll =
			jkx::FighterNormalizeJK3( angles.roll - jkx::FighterBounceJK3MP( mass, strength, delta, ship ) * modifier );
	}
}

bool jkxMount::CollideJK3MP( const trace_t &collision, const idVec3 & ) {
	// PM_SlideMove skips crash damage on walkers and animals.
	const bool fighter = Fighter( );
	if ( health <= 0 || ( !fighter && idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) ) {
		return false;
	}
	const int number = collision.c.entityNum;
	idEntity *hit	 = number >= 0 && number <= ENTITYNUM_WORLD ? gameLocal.entities[ number ] : NULL;
	if ( !hit || hit == this || ( hit != gameLocal.world && hit->GetInstance( ) != GetInstance( ) ) ) {
		return false;
	}
	idActor *pilot = GetPosition( 0 )->GetDriver( );
	if ( !gameLocal.isServer &&
		 ( !gameLocal.isClient || !pilot || pilot != gameLocal.GetLocalPlayer( ) || !OwnsSeatMP( *pilot ) ) ) {
		return false;
	}
	const idEntity *owner = hit->IsType( idProjectile::Type ) ? static_cast<idProjectile *>( hit )->GetOwner( ) : NULL;
	const bool		missile = jkx::OwnImpactMissileJK3MP( gameLocal.isServer, pilot && owner == pilot, owner == this );
	// Only the authoritative rotor hit forces surface destruction. The
	// predicting pilot still observes the ordinary speed and timer gates.
	const bool		   rotor = gameLocal.isServer && hit->IsType( jkxPeriodicMover::Type ) &&
							   static_cast<jkxPeriodicMover *>( hit )->ImpactInsteadOfPush( );
	const idClipModel *clip = hit == gameLocal.world ? NULL : hit->GetPhysics( )->GetClipModel( );
	const bool brush = ( hit == gameLocal.world || ( clip && !clip->IsTraceModel( ) && !clip->IsRenderModel( ) ) ) &&
					   collision.c.normal != vec3_zero;
	// rvVehicle is also an idActor. Vehicle-on-vehicle hits use the unscaled damage.
	const bool actor   = hit->IsType( idPlayer::Type ) || hit->IsType( jkxNPC::Type );
	const bool vehicle = hit->IsType( jkxMount::Type );
	const int  removed = spawnArgs.GetInt( "vehRemovedSurfaces" );
	if ( fighter && !missile ) {
		idVec3 direction = approachVelocity;
		direction.Normalize( );
		if ( gameLocal.isServer &&
			 jkx::FatalShipImpactJK3MP( removed, vehicle, brush, direction * collision.c.normal ) ) {
			idEntity *killer = ShipCrashKillerJK3MP( *this );
			Damage( killer, killer, vec3_zero, "damage_impact", 999999, INVALID_JOINT );
			return false;
		}
		if ( !removed && !rotor && brush && speed <= 200.0f &&
			 jkx::FighterGroundJK3( spawnArgs.GetFloat( "vehLandFraction", "1" ), collision.c.normal.z ) ) {
			return false;
		}
	}
	// StepMove already clipped the callback velocity. Use the momentum
	// entering the native slide, not the throttle demanded against a wall.
	const float					 horizontal = idMath::Fabs( approachVelocity.x ) + idMath::Fabs( approachVelocity.y );
	const float					 mass		= spawnArgs.GetFloat( "veh_mass" );
	const float					 toughness	= spawnArgs.GetFloat( "veh_toughness" );
	const int					 debounce	= spawnArgs.GetInt( "impactDebounce" );
	const float					 scale = jkx::FighterImpactScaleJK3MP( viewAngles.pitch, hit->fl.takedamage, vehicle );
	const jkx::vehicleImpactMP_t impact =
		fighter ? jkx::VehicleImpactJK3MP( horizontal, approachVelocity.z, approachVelocity.Length( ), mass, toughness,
										   missile, rotor, false, actor && gameLocal.isServer, gameLocal.time, debounce,
										   true, scale, vehicle && gameLocal.isServer )
				: jkx::SpeederImpactJK3MP( horizontal, approachVelocity.z, approachVelocity.Length( ), mass, toughness,
										   missile, rotor, brush, actor, gameLocal.time, debounce );
	if ( !impact.selfDamage ) {
		return false;
	}
	if ( impact.slow ) {
		speed *= MS2SEC( gameLocal.GetMSec( ) );
	}
	const int deadline = gameLocal.time + jkx::ImpactDelayJK3MP;
	spawnArgs.SetInt( "impactDebounce", deadline );
	if ( gameLocal.isClient && !fighter ) {
		// Record only admitted hits. No local damage, effects or reliable
		// messages are generated while replaying the pilot's wall slowdown.
		predictedSpeederImpacts.Append( deadline );
	}
	if ( fighter && !removed && !rotor ) {
		jkxMount  *other = vehicle ? static_cast<jkxMount *>( hit ) : NULL;
		const bool ship	 = !brush && other && other->Fighter( );
		if ( brush || ship ) {
			idVec3 normal = collision.c.normal;
			if ( ship ) {
				normal = collision.endpos - other->physicsObj.GetOrigin( );
				normal.Normalize( );
				normal *= jkx::FighterBounceDirectionJK3MP( speed, other->speed, gameLocal.isServer );
			}
			const float strength =
				idMath::ClampFloat( 0.1f, 2.0f, approachVelocity.Length( ) * mass / 50.0f / 2000.0f );
			BounceFighterJK3MP( physicsObj, fighterImpact, viewAngles, approachVelocity, normal, mass, speed,
								ship ? other->speed : 0.0f, strength, ship, false );
			if ( gameLocal.isServer && ship && !( other->spawnArgs.GetInt( "q3_spawnflags" ) & 2 ) ) {
				const bool valid = jkx::FighterGroundJK3( other->spawnArgs.GetFloat( "vehLandFraction", "1" ),
														  other->spawnArgs.GetFloat( "vehLandNormalZ" ) );
				if ( !jkx::FighterLandedJK3( valid, other->speed ) ) {
					BounceFighterJK3MP( other->physicsObj, other->fighterImpact, other->viewAngles,
										other->physicsObj.GetLinearVelocity( ), -normal,
										other->spawnArgs.GetFloat( "veh_mass" ), other->speed, speed, strength, true,
										true );
				}
			}
		}
	}
	if ( !gameLocal.isServer ) {
		return false;
	}
	// EV_PLAY_EFFECT_ID uses the vehicle's forward direction. The impact
	// timer and effect still fire on terrain that exempts the speeder hull.
	VehicleImpactEffectJK3( *this, viewAxis[ 0 ] );
	const bool terrain =
		hit != gameLocal.world && !idStr::Icmp( hit->spawnArgs.GetString( "source_classname" ), "terrain" );
	const bool damageHull = jkx::ImpactDamageJK3MP( fighter, terrain, hit->spawnArgs.GetInt( "q3_spawnflags" ) );
	if ( damageHull ) {
		spawnArgs.SetInt( "vehLastImpactDmg", impact.magnitude );
		Damage( gameLocal.world, gameLocal.world, vec3_zero, "damage_impact", impact.selfDamage, INVALID_JOINT );
	}
	// PM_SlideMove sets ps.origin to this impact before continuing the slide.
	// The native callback may already be at the final position, on the foot plane.
	idVec3 contact = collision.endpos;
	contact.z	   = jkx::VehicleOriginHeightJK3( contact.z );
	if ( fighter && spawnArgs.GetBool( "veh_surfDestruction" ) ) {
		const jkx::shipRegionMP_t first =
			FlyVehicleImpactDirJK3MP( *this, contact, collision.c.normal, viewAxis, viewAngles.yaw );
		DamageRegionJK3MP( first, impact.magnitude * 7, rotor, true );
		// Taking off one wing can expose another obstruction. At most two
		// sections can be hit, even when both sets of wings come off.
		const jkx::shipRegionMP_t second =
			FlyVehicleImpactDirJK3MP( *this, contact, collision.c.normal, viewAxis, viewAngles.yaw );
		if ( second != first ) {
			DamageRegionJK3MP( second, impact.magnitude * 7, rotor, true );
		}
	}
	if ( hit->fl.takedamage ) {
		idEntity *attacker = pilot ? static_cast<idEntity *>( pilot ) : this;
		if ( actor ) {
			StrikeRiderTargetJK3MP( *this, *static_cast<idActor *>( hit ), approachVelocity );
		}
		jkx::DamageAtContactMP( *hit, attacker, attacker, vec3_zero, "academy_melee_damage", impact.targetDamage,
								INVALID_JOINT, contact );
	}
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "impactMP %d %s target=%d speed=%.1f damage=%d health=%d\n", gameLocal.time, GetName( ),
						  number, approachVelocity.Length( ), damageHull ? impact.selfDamage : 0, health );
	}
	return false;
}
