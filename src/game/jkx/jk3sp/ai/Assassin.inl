// Copyright (C) 2026 JKX
#include "../../force/ThrowImpulse.h"
#include "../../sp/force/ThrowActor.h"

// G_Throw is independent of the preceding DAMAGE_NO_KNOCKBACK hit.
// ForceThrow adds a minimum launch speed which this bubble does not.
static void BubbleShieldThrowJK3( idActor &actor, const idVec3 &direction ) {
	const char *kind = actor.spawnArgs.GetString( "npc_class" );
	if ( !idStr::Icmp( kind, "atst" ) || !idStr::Icmp( kind, "rancor" ) || !idStr::Icmp( kind, "sand_creature" ) ) {
		return;
	}
	idPhysics  &physics = *actor.GetPhysics( );
	const float speed	= jkx::ThrowSpeedSP( g_knockback.GetFloat( ), 10, actor.spawnArgs.GetFloat( "physicsBounce" ) );
	const bool	gravity = g_gravity.GetFloat( ) > 0;
	idVec3		impulse = direction * ( speed * ( gravity ? 0.8f : 1.0f ) );
	impulse.z = direction.z * speed * jkx::ThrowVerticalScaleSP( true, physics.HasGroundContacts( ), gravity );
	physics.SetLinearVelocity( physics.GetLinearVelocity( ) + impulse );
	const int hold = jkx::ThrowHoldSP( 10 );
	if ( actor.IsType( idPlayer::Type ) ) {
		static_cast<idPhysics_Player *>( static_cast<idPlayer &>( actor ).GetPlayerPhysics( ) )->SetKnockBack( hold );
	} else if ( actor.spawnArgs.GetInt( "dodgeMoveUntil" ) <= gameLocal.time &&
				actor.spawnArgs.GetInt( "damageMoveUntil" ) <= gameLocal.time ) {
		actor.spawnArgs.SetInt( "dodgeMoveUntil", gameLocal.time + hold );
	}
}

static void BubbleShieldPushEnt( jkxStormtrooper &owner, idEntity &other, bool touchedEnemy ) {
	if ( !other.IsType( idActor::Type ) ||
		 ( !touchedEnemy && !idStr::Icmp( other.spawnArgs.GetString( "npc_class" ), "assassin_droid" ) ) ) {
		return;
	}
	idActor &actor = static_cast<idActor &>( other );
	idVec3	 dir   = jkx::OutcastActorOrigin( actor ) - jkx::OutcastActorOrigin( owner );
	if ( !jkx::BubbleShieldContact( dir.LengthSqr( ), touchedEnemy ) ) {
		return;
	}
	dir.Normalize( );
	const int damage =
		( idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) + 1 ) * ( 5 + jk2::RandomInteger( gameLocal.random, 6 ) );
	other.Damage( &owner, &owner, dir, "damage_assassin_shock", static_cast<float>( damage ), INVALID_JOINT );
	BubbleShieldThrowJK3( actor, dir );
	other.spawnArgs.SetInt( "shockedUntil", gameLocal.time + 1000 );
}

static void BubbleShieldUpdate( jkxStormtrooper &owner, idEntity *opponent, int lastSeen ) {
	idDict	 &args = owner.spawnArgs;
	const int now  = gameLocal.time;
	if ( owner.health <= 0 ) {
		args.SetBool( "bubbleShield", false );
		return;
	}
	const int armor = jkx::BubbleChargeJK3( args.GetInt( "npc_shield" ) );
	args.SetInt( "npc_shield", armor );
	const bool active = jkx::BubbleShieldReady( armor, !jkx::TimerDone( args, "ShieldsDown", now ) );
	args.SetBool( "bubbleShield", active );
	if ( !active ) {
		return;
	}
	args.SetInt( "bubbleIntensity", jkx::BubbleIntensityJK3( armor ) );
	// Raven schedules the firing gap now but still repels on this tick.
	if ( now - lastSeen < 1000 && jkx::TimerDone( args, "ShieldsUp", now ) ) {
		args.SetInt( "ShieldsDown", now + 2000 );
		args.SetInt( "ShieldsUp", now + 4000 + jk2::RandomInteger( gameLocal.random, 1001 ) );
	}
	idEntity *touched = NULL;
	for ( int i = 0; opponent && i < owner.GetPhysics( )->GetNumContacts( ); ++i ) {
		if ( owner.GetPhysics( )->GetContact( i ).entityNum == opponent->entityNumber ) {
			touched = opponent;
			BubbleShieldPushEnt( owner, *touched, true );
			break;
		}
	}
	idEntity	  *nearby[ 128 ];
	const idBounds bounds = idBounds( jkx::OutcastActorOrigin( owner ) ).Expand( 75.0f );
	const int	   count  = gameLocal.EntitiesTouchingBounds( &owner, bounds, MASK_MONSTERSOLID, nearby, 128 );
	for ( int i = 0; i < count; ++i ) {
		if ( nearby[ i ] != touched && nearby[ i ] != &owner ) {
			BubbleShieldPushEnt( owner, *nearby[ i ], false );
		}
	}
}
