// Copyright (C) 2026 JKX
// Raven's first Howler has one delayed bite. The attack and contact
// deadlines are separate so a long clip never applies damage twice.
void jkxHowler::AttackJK2( ) {
	const int now = gameLocal.time;
	if ( !spawnArgs.FindKey( "attacking" ) ) {
		StopMove( MOVE_STATUS_DONE );
		spawnArgs.SetInt( "attacking", now + jkx::HowlerRecovery( jk2::RandomFloat( gameLocal.random, 0, 1 ) ) );
		spawnArgs.SetInt( "attack_dmg", now + jkx::HOWLER_BITE_DELAY );
		const int attack = animator.GetAnim( "melee_attack" );
		if ( attack ) {
			animator.PlayAnim( ANIMCHANNEL_ALL, attack, now, 0 );
		}
	}
	if ( jkx::TimerDone2( spawnArgs, "attack_dmg", now, true ) && enemy.ent ) {
		TryDamage( false, 5 );
	}
	jkx::TimerDone2( spawnArgs, "attacking", now, true );
}

void jkxHowler::CombatJK2( ) {
	const int	 now	 = gameLocal.time;
	const idVec3 target	 = enemy.ent->GetPhysics( )->GetOrigin( );
	const bool	 visible = CanSee( enemy.ent, false );
	if ( visible ) {
		TurnToward( target );
	}
	// The original checks line of sight before the attack clock. A wall
	// delays the bite check until the next clear decision.
	const float distanceSquared = target.Dist2XY( physicsObj.GetOrigin( ) );
	const bool	hasGoal			= move.fl.moving && move.goalEntity && move.goalEntity != enemy.ent.GetEntity( );
	if ( jkx::HowlerBite( visible, hasGoal, distanceSquared, spawnArgs.FindKey( "takingPain" ) != NULL,
						  jkx::TimerDone( spawnArgs, "attacking", now ) ) ) {
		AttackJK2( );
		return;
	}
	if ( visible && !hasGoal && spawnArgs.FindKey( "takingPain" ) ) {
		jkx::TimerDone2( spawnArgs, "takingPain", now, true );
		return;
	}
	if ( MoveToEnemy( ) ) {
		Gait( "run" );
	}
}
