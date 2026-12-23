#include "Impact.h"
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

bool jkxMount::CollideJK3MP( const trace_t &collision, const idVec3 & ) {
	// PM_SlideMove only runs the ground crash branch on speeders. Do not
	// fall through to Q4's separate collision damage on a walker or animal.
	if ( !gameLocal.isServer || health <= 0 || idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" ) ) {
		return false;
	}
	const int number = collision.c.entityNum;
	idEntity *hit	 = number >= 0 && number <= ENTITYNUM_WORLD ? gameLocal.entities[ number ] : NULL;
	if ( !hit || ( hit != gameLocal.world && hit->GetInstance( ) != GetInstance( ) ) ) {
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
	const bool actor = hit->IsType( idPlayer::Type ) || hit->IsType( jkxNPC::Type );
	// StepMove already clipped the callback velocity. Use the momentum
	// entering the native slide, not the throttle demanded against a wall.
	const float					 horizontal = idMath::Fabs( approachVelocity.x ) + idMath::Fabs( approachVelocity.y );
	const jkx::speederImpactMP_t impact =
		jkx::SpeederImpactJK3MP( horizontal, approachVelocity.z, approachVelocity.Length( ),
								 spawnArgs.GetFloat( "veh_mass" ), spawnArgs.GetFloat( "veh_toughness" ), missile,
								 rotor, brush, actor, gameLocal.time, spawnArgs.GetInt( "impactDebounce" ) );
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
	Damage( gameLocal.world, gameLocal.world, vec3_zero, "damage_impact", impact.selfDamage, INVALID_JOINT );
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
