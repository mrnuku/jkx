#include "Impact.h"
#include "../../vehicle/Fighter.h"
#include "../ai/NPCSpawn.h"
#include "../ai/ThrowPolicy.h"
#include "../../entity/PeriodicMover.h"
#include "../../mp/DamageContact.h"
#include "../../mp/DuelContact.h"

// G_CanBeEnemy uses the vehicle's authored NPC team. rvVehicle::AddDriver
// sets the Q4 vehicle team to the pilot's, even on a neutral speeder.
static bool FriendlyImpactJK3MP( const idDict &args, const idActor &target ) {
	if ( !gameLocal.IsTeamGame( ) || gameLocal.serverInfo.GetBool( "si_teamDamage" ) ) {
		return false;
	}
	const int side = jkx::NPCTeamJK3MP(
		*args.GetString( "npc_map_team" ) != 0, args.GetInt( "npc_map_team" ), args.GetInt( "teamowner" ),
		args.GetInt( "teamuser", args.GetString( "alliedTeam", "0" ) ), args.GetInt( "teamnodmg" ) );
	return ( side == 1 && target.team == TEAM_MARINE ) || ( side == 2 && target.team == TEAM_STROGG );
}

// BG_KnockDownable and G_CanBeEnemy govern the shove independently of
// damage. Repeated impacts add momentum without restarting the fall.
static void StrikeRiderTargetJK3MP( jkxMount &mount, idActor &target, idEntity *attacker, const idVec3 &momentum ) {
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
		player->RememberPusher( attacker );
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

static jkx::shipRegionMP_t FlyVehicleImpactDirJK3MP( jkxMount &mount, const trace_t &collision, const idMat3 &axis,
													 float yaw ) {
	const idVec3 origin = collision.endpos + idVec3( 0, 0, jkx::fighterCenterJK3MP );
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
	return jkx::ImpactPlaneJK3MP( idMath::AngleDelta( collision.c.normal.ToYaw( ), yaw ) );
}

static idEntity *ShipCrashKillerJK3MP( const jkxMount &mount ) {
	idEntityPtr<idEntity> ref;
	if ( mount.spawnArgs.GetInt( "vehOtherKillerTime" ) > gameLocal.time &&
		 ref.SetSpawnId( mount.spawnArgs.GetInt( "vehOtherKiller" ) ) ) {
		idEntity *killer = ref.GetEntity( );
		if ( killer && killer->IsType( idActor::Type ) && killer->GetInstance( ) == mount.GetInstance( ) ) {
			return killer;
		}
	}
	return gameLocal.world;
}

bool jkxMount::CollideJK3MP( const trace_t &collision, const idVec3 & ) {
	// PM_SlideMove skips crash damage on walkers and animals.
	const bool fighter = Fighter( );
	if ( !gameLocal.isServer || health <= 0 ||
		 ( !fighter && idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) ) {
		return false;
	}
	const int number = collision.c.entityNum;
	idEntity *hit	 = number >= 0 && number <= ENTITYNUM_WORLD ? gameLocal.entities[ number ] : NULL;
	if ( !hit || hit == this || ( hit != gameLocal.world && hit->GetInstance( ) != GetInstance( ) ) ) {
		return false;
	}
	idActor	  *pilot = GetPosition( 0 )->GetDriver( );
	const bool missile =
		pilot && hit->IsType( idProjectile::Type ) && static_cast<idProjectile *>( hit )->GetOwner( ) == pilot;
	const bool rotor =
		hit->IsType( jkxPeriodicMover::Type ) && static_cast<jkxPeriodicMover *>( hit )->ImpactInsteadOfPush( );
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
		if ( jkx::FatalShipImpactJK3MP( removed, vehicle, brush, direction * collision.c.normal ) ) {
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
										   missile, rotor, false, actor, gameLocal.time, debounce, true, scale )
				: jkx::SpeederImpactJK3MP( horizontal, approachVelocity.z, approachVelocity.Length( ), mass, toughness,
										   missile, rotor, brush, actor, gameLocal.time, debounce );
	if ( !impact.selfDamage ) {
		return false;
	}
	if ( impact.slow ) {
		speed *= MS2SEC( gameLocal.GetMSec( ) );
	}
	spawnArgs.SetInt( "impactDebounce", gameLocal.time + 200 );
	if ( spawnArgs.FindKey( "fx_impact" ) ) {
		PlayEffect( "fx_impact", physicsObj.GetOrigin( ), viewAxis );
	}
	spawnArgs.SetInt( "vehLastImpactDmg", impact.magnitude );
	Damage( gameLocal.world, gameLocal.world, vec3_zero, "damage_impact", impact.selfDamage, INVALID_JOINT );
	if ( fighter && spawnArgs.GetBool( "veh_surfDestruction" ) ) {
		const jkx::shipRegionMP_t first = FlyVehicleImpactDirJK3MP( *this, collision, viewAxis, viewAngles.yaw );
		DamageRegionJK3MP( first, impact.magnitude * 7, rotor, true );
		// Taking off one wing can expose another obstruction. At most two
		// sections can be hit, even when both sets of wings come off.
		const jkx::shipRegionMP_t second = FlyVehicleImpactDirJK3MP( *this, collision, viewAxis, viewAngles.yaw );
		if ( second != first ) {
			DamageRegionJK3MP( second, impact.magnitude * 7, rotor, true );
		}
	}
	if ( hit->fl.takedamage ) {
		idEntity *attacker = pilot ? static_cast<idEntity *>( pilot ) : this;
		if ( actor ) {
			StrikeRiderTargetJK3MP( *this, *static_cast<idActor *>( hit ), attacker, approachVelocity );
		}
		jkx::DamageAtContactMP( *hit, attacker, attacker, vec3_zero, "academy_melee_damage", impact.targetDamage,
								INVALID_JOINT, physicsObj.GetOrigin( ) );
	}
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "impactMP %d %s target=%d speed=%.1f damage=%d health=%d\n", gameLocal.time, GetName( ),
						  number, approachVelocity.Length( ), impact.selfDamage, health );
	}
	return false;
}
