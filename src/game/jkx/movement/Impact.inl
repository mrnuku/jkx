#include "Impact.h"
#include "../sp/force/ThrowActor.h"

namespace jkx {
// G_Throw, without the minimum upward launch added by ForceThrow.
static void ThrowOnImpact( idActor &target, const idVec3 &direction, float force ) {
	const bool academy = target.GetGameTitle( ) == GAME_JK3;
	if ( academy ) {
		const char *kind = target.spawnArgs.GetString( "npc_class" );
		if ( target.fl.noknockback || !idStr::Icmp( kind, "atst" ) || !idStr::Icmp( kind, "rancor" ) ||
			 !idStr::Icmp( kind, "sand_creature" ) ) {
			return;
		}
	}
	const float mass	= target.spawnArgs.GetFloat( "physicsBounce" );
	const float speed	= ThrowSpeedSP( g_knockback.GetFloat( ), force, mass );
	idPhysics  *body	= target.GetPhysics( );
	idVec3		impulse = direction * speed;
	if ( g_gravity.GetFloat( ) > 0 ) {
		impulse *= 0.8f;
		impulse.z = direction.z * speed * ThrowVerticalScaleSP( academy, body->HasGroundContacts( ), true );
	}
	body->SetLinearVelocity( body->GetLinearVelocity( ) + impulse );
	if ( target.spawnArgs.GetInt( "dodgeMoveUntil" ) <= gameLocal.time ) {
		target.spawnArgs.SetInt( "dodgeMoveUntil", gameLocal.time + ThrowHoldSP( force ) );
	}
}

// Called for each slide plane. The deduplicated touch queue also sees
// stationary ground contacts, which must never inflict impact damage.
static bool ClientImpact( idPlayer &player, const trace_t &trace, const idVec3 &velocity, bool grounded,
						  int clipMask ) {
	const gameVariant_t variant = GameVariant( player.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant == gameVariant_t::NONE || variant == gameVariant_t::JK2MP || player.spectating ||
		 trace.c.entityNum < 0 || trace.c.entityNum > ENTITYNUM_WORLD ) {
		return false;
	}
	const float speed = velocity.Length( );
	if ( !ClientImpactAllowed( variant, speed, gameLocal.time - player.spawnArgs.GetInt( "lastOnGround" ) ) ) {
		return false;
	}
	const bool world = trace.c.entityNum == ENTITYNUM_WORLD;
	idEntity  *other = gameLocal.entities[ trace.c.entityNum ];
	if ( !other || other == &player ) {
		return false;
	}
	const bool brush	= !world && other->spawnArgs.GetBool( "breakable" );
	const int  material = brush ? other->spawnArgs.GetInt( "q3_material" ) : 0;
	const bool glass	= brush && ( other->spawnArgs.GetBool( "breakable_glass" ) || material == 1 );
	const bool grate	= brush && ( other->spawnArgs.GetBool( "breakable_grate" ) || material == 12 );
	const int  flags =
		brush ? other->spawnArgs.GetInt( "q3_spawnflags", other->spawnArgs.GetBool( "breakable_thin" ) ? "8" : "0" )
			  : 0;
	const bool easy = brush && EasyBreakBrush( variant, glass || material == 6, grate, flags, other->health );
	// Client_CheckImpactBBrush runs only on the Academy server. Its
	// special-jump exclusion was commented out in the released source.
	if ( variant == gameVariant_t::JK3MP && !easy ) {
		return false;
	}

	const float		   magnitude  = ClientImpactMagnitude( variant, speed, easy );
	const bool		   damageSelf = !gameLocal.isMultiplayer && player.fl.takedamage &&
									!player.spawnArgs.GetBool( "no_impact_damage" ) &&
									!( trace.c.material && ( trace.c.material->GetSurfaceFlags( ) & SURF_NODAMAGE ) ) &&
									!( world && trace.c.normal.z > 0.5f );
	const idClipModel *clip		  = other->GetPhysics( )->GetClipModel( );
	const bool architecture = !glass && ( brush || ( clip && !clip->IsTraceModel( ) && !clip->IsRenderModel( ) ) );
	idEntityPtr<idEntity> hit( other );
	float				  force = 0.0f;
	if ( !world && magnitude >= 100.0f ) {
		idVec3 dir1 = velocity;
		dir1.Normalize( );
		idVec3 dir2 = other->GetPhysics( )->GetOrigin( );
		if ( dir2 == vec3_origin ) {
			// World-space brush models have a zero origin, so use the travel direction.
			dir2 = dir1;
		} else {
			dir2 -= player.GetPhysics( )->GetOrigin( );
			dir2.Normalize( );
		}
		const idVec3 top = other->GetPhysics( )->GetAbsBounds( )[ 1 ];
		const bool	 water =
			( gameLocal.Contents( &player, top, NULL, mat3_identity, MASK_WATER, other ) & MASK_WATER ) != 0;
		force = ImpactForce( variant, magnitude, dir1 * dir2, water );
		// A recently pulled actor must not slam its caster on the return trip.
		const bool puller =
			!gameLocal.isMultiplayer &&
			IgnorePullerImpactSP( gameLocal.time, player.spawnArgs.GetInt( "forcePushTime" ),
								  player.spawnArgs.GetInt( "forcePuller" ), gameLocal.GetSpawnId( other ) );
		if ( force >= 1.0f && !puller ) {
			if ( other->IsType( idActor::Type ) && other->GetGameTitle( ) != TITLE_UNSET ) {
				// Both campaigns call pain, not G_Damage, when a player runs into an NPC.
				if ( other->fl.takedamage ) {
					static_cast<idActor *>( other )->Pain( &player, &player, int( force ), dir2, INVALID_JOINT );
				}
				if ( hit.GetEntity( ) ) {
					ThrowOnImpact( *static_cast<idActor *>( other ), dir2, force );
				}
			} else if ( other->fl.takedamage && !other->IsType( idActor::Type ) ) {
				other->Damage( &player, &player, velocity, "damage_impact", float( int( force ) ), INVALID_JOINT );
			}
		}
	}
	if ( damageSelf ) {
		const int damage =
			ImpactInjury( variant, magnitude, force, grounded, architecture,
						  player.spawnArgs.GetFloat( "jump_start_height" ), player.GetPhysics( )->GetOrigin( ).z );
		if ( damage > 0 ) {
			player.Damage( NULL, NULL, vec3_origin, "damage_impact", float( damage ), INVALID_JOINT );
		}
	}
	// A shattered brush clears its solidity before firing its target chain.
	// Keep the remainder of this slide instead of clipping to the vanished plane.
	return !world && ( !hit.GetEntity( ) || !( hit.GetEntity( )->GetPhysics( )->GetContents( ) & clipMask ) );
}
} // namespace jkx
