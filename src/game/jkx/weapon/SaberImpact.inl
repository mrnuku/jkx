#include "../entity/Glass.h"
#include "../sp/entity/BreakableBrush.h"
#include "../sp/entity/BreakableModel.h"
#include "../mp/SiegeBrush.h"

namespace jkx {
static void ContactThrowSP( idActor &target, const idVec3 &direction, float strength );

static const idDict *ImpactHiltJK3( const idActor &owner, int index ) {
	return owner.GetGameTitle( ) == GAME_JK3 ? ActorHiltJK3( owner, index >= 8 ) : NULL;
}

static bool ImpactGroup2JK3( const idDict &hilt, int index ) {
	return SecondBladeStyleJK3( index % 8, hilt.GetInt( "bladeStyle2Start" ) );
}

static bool SaberTransitionJK3( const idActor &owner, int index, saberMoveName_t move ) {
	const idDict *hilt = ImpactHiltJK3( owner, index );
	return hilt && SaberInTransitionAny( move, true ) &&
		   hilt->GetBool( ImpactGroup2JK3( *hilt, index ) ? "transitionDamage2" : "transitionDamage" );
}

static bool SaberPassiveJK3( const idActor &owner, int index ) {
	const idDict *hilt = ImpactHiltJK3( owner, index );
	if ( !hilt || gameLocal.isMultiplayer ) {
		return false;
	}
	const bool second = ImpactGroup2JK3( *hilt, index );
	return hilt->GetFloat( second ? "damageScale2" : "damageScale", "1" ) <= 0.0f &&
		   hilt->GetFloat( second ? "knockbackScale2" : "knockbackScale" ) <= 0.0f;
}

static bool SaberCanSeverJK3( const idActor &owner, int index ) {
	const idDict *hilt = ImpactHiltJK3( owner, index );
	return !hilt || SaberSeverGateJK3( gameLocal.isMultiplayer, ImpactGroup2JK3( *hilt, index ),
									   hilt->GetBool( "noDismemberment" ), hilt->GetBool( "noDismemberment2" ) );
}

static float SaberIncomingJK3( const idActor &owner, int index, float amount ) {
	// WP_SaberApplyDamage rounds after summing and capping SP samples.
	// In MP CheckSaberDamage has already scaled the individual rays.
	const idDict *hilt = gameLocal.isMultiplayer ? NULL : ImpactHiltJK3( owner, index );
	if ( hilt ) {
		amount *= hilt->GetFloat( ImpactGroup2JK3( *hilt, index ) ? "damageScale2" : "damageScale", "1" );
	}
	return idMath::Ceil( Max( 0.0f, amount ) );
}

int SaberImpulseFlagsMP( const idActor &owner, int index ) {
	const idDict *hilt = ImpactHiltJK3( owner, index );
	// CheckSaberDamage tests knockbackScale for both groups before
	// choosing the bit. G_Damage reads the actual group scale later.
	return hilt ? SaberImpulseBitMP( index, ImpactGroup2JK3( *hilt, index ), hilt->GetFloat( "knockbackScale" ) ) : 0;
}

const saberImpact_t *saberImpact_t::current = NULL;

saberImpact_t::saberImpact_t( const idActor &attacker, int index, const idEntity &victim, int mask )
	: owner( attacker ), target( victim ), blade( index ), flags( mask ), previous( current ) {
	current = this;
}

saberImpact_t::~saberImpact_t( ) {
	current = previous;
}

float saberImpact_t::ScaleSP( const idEntity *attacker, const idEntity &victim ) {
	if ( !current || &current->owner != attacker || &current->target != &victim ) {
		return 0.0f;
	}
	const int	  index = current->blade;
	const idDict *hilt	= ImpactHiltJK3( current->owner, index );
	if ( !hilt ) {
		return 0.0f;
	}
	const float scale = hilt->GetFloat( ImpactGroup2JK3( *hilt, index ) ? "knockbackScale2" : "knockbackScale" );
	return scale > 0.0f || idStr::Icmp( hilt->GetString( "saberType" ), "SABER_SITH_SWORD" ) ? scale : 1.0f;
}

void saberImpact_t::AdjustMP( const idEntity *attacker, const idEntity &victim, float &velocity, bool &lock ) {
	if ( !current || !current->flags || &current->owner != attacker || &current->target != &victim ) {
		return;
	}
	lock		= true;
	float scale = 1.0f;
	for ( int i = 0; i < 4; ++i ) {
		if ( current->flags & ( 1 << i ) ) {
			const idDict *hilt = ActorHiltJK3( current->owner, ( i & 1 ) != 0 );
			if ( hilt ) {
				scale *= hilt->GetFloat( i >= 2 ? "knockbackScale2" : "knockbackScale" );
			}
		}
	}
	velocity = SaberVelocityScaleMP( current->flags, velocity, scale );
}

static idVec3 ImpactOriginJK3( const idActor &actor ) {
	// Q4 uses the feet for the humanoid origin.
	return actor.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
}

static void SaberParryImpulseJK3( idActor &owner, int index, idActor &victim, const idVec3 &point, float total ) {
	const idDict *hilt = gameLocal.isMultiplayer ? NULL : ImpactHiltJK3( owner, index );
	if ( !hilt ) {
		return;
	}
	const float scale = hilt->GetFloat( ImpactGroup2JK3( *hilt, index ) ? "knockbackScale2" : "knockbackScale" );
	if ( scale <= 0 ) {
		return;
	}
	// WP_SaberClearDamageForEntNum still gives a parrying victim half the accumulated impulse.
	idVec3 dir = ImpactOriginJK3( victim ) - point;
	dir.Normalize( );
	const float push = scale * total * 0.5f;
	ContactThrowSP( victim, dir, push );
	const bool downward = victim.GetPhysics( )->HasGroundContacts( ) && dir.z <= 0;
	if ( push > ( downward ? 25 + gameLocal.random.RandomInt( 26 ) : 75 + gameLocal.random.RandomInt( 51 ) ) ) {
		jkxNPC::StaffKnockdown( victim, dir, true, 350, &owner );
	}
}

static bool SaberBreakableJK3( const idEntity &object, const idActor &owner ) {
	const char *name = object.spawnArgs.GetString( "NPC_targetname" );
	if ( !gameLocal.isMultiplayer && *name && idStr::Icmp( name, owner.spawnArgs.GetString( "source_targetname" ) ) ) {
		return false;
	}
	return object.IsType( jkxGlass::Type ) || object.IsType( jkxBreakableBrush::Type ) ||
		   object.IsType( jkxBreakableModel::Type ) || object.IsType( jkxSiegeBrush::Type ) ||
		   object.IsType( jkxMaglock::Type ) ||
		   !idStr::Icmp( object.spawnArgs.GetString( "source_classname" ), "misc_model_breakable" );
}

static void SaberSplashJK3( idActor &owner, int index, const idVec3 &point ) {
	const idDict *hilt = gameLocal.isClient ? NULL : ImpactHiltJK3( owner, index );
	if ( !hilt ) {
		return;
	}
	const bool	second = ImpactGroup2JK3( *hilt, index );
	const float radius = hilt->GetFloat( second ? "splashRadius2" : "splashRadius" );
	const int	damage = hilt->GetInt( second ? "splashDamage2" : "splashDamage" );
	const float push   = hilt->GetFloat( second ? "splashKnockback2" : "splashKnockback" );
	if ( radius <= 0 || ( damage <= 0 && push <= 0 ) ) {
		return;
	}
	idEntity *nearby[ 128 ];
	const int count =
		gameLocal.EntitiesTouchingBounds( &owner, idBounds( point ).Expand( radius ), MASK_ALL, nearby, 128 );
	for ( int i = 0; i < count; ++i ) {
		idEntity &target = *nearby[ i ];
		if ( &target == &owner || target.GetInstance( ) != owner.GetInstance( ) ) {
			continue;
		}
		if ( !target.IsType( idActor::Type ) ) {
			// Raven checks the search box alone for breakables, even for an impulse-only splash.
			if ( target.fl.takedamage && SaberBreakableJK3( target, owner ) ) {
				target.Damage( &owner, &owner, vec3_origin, "damage_kick", 10, INVALID_JOINT );
			}
			continue;
		}
		idActor	   &actor	 = static_cast<idActor &>( target );
		idVec3		dir		 = ImpactOriginJK3( actor ) - point;
		const float distance = dir.Normalize( );
		if ( distance > radius ) {
			continue;
		}
		const float ratio = SaberSplashScaleJK3( distance, radius );
		if ( damage > 0 ) {
			actor.Damage( &owner, &owner, vec3_origin, "damage_kick", idMath::Ceil( damage * ratio ), INVALID_JOINT );
		}
		if ( push <= 0 || actor.fl.noknockback || ForceClass( actor, "atst" ) || ForceClass( actor, "rancor" ) ) {
			continue;
		}
		dir.z += 0.1f;
		dir.Normalize( );
		const float strength = push * ratio;
		idPhysics  &physics	 = *actor.GetPhysics( );
		const bool	fall =
			actor.health > 0 && SaberSplashFallJK3( strength, distance, radius, physics.HasGroundContacts( ) );
		if ( !gameLocal.isMultiplayer ) {
			ContactThrowSP( actor, dir, strength );
			if ( fall ) {
				jkxNPC::StaffKnockdown( actor, dir, true, 500, &owner );
			}
		} else if ( actor.IsType( jkxMultiplayerPlayer::Type ) ) {
			jkxMultiplayerPlayer &arena = static_cast<jkxMultiplayerPlayer &>( actor );
			idVec3				  impulse =
				dir * ThrowSpeedSP( g_knockback.GetFloat( ), strength, actor.spawnArgs.GetFloat( "physicsBounce" ) );
			if ( g_gravity.GetFloat( ) > 0 ) {
				impulse.x *= 0.8f;
				impulse.y *= 0.8f;
				impulse.z *= 1.5f;
			}
			physics.SetLinearVelocity( physics.GetLinearVelocity( ) + impulse );
			static_cast<idPhysics_Player *>( arena.GetPlayerPhysics( ) )->SetKnockBack( ThrowHoldSP( strength ) );
			if ( fall ) {
				arena.KnockDown( );
			}
		}
	}
}
} // namespace jkx
