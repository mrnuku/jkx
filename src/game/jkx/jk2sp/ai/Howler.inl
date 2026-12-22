// Raven's first Howler has one delayed bite. The attack and contact
// deadlines are separate so a long clip never applies damage twice.
void jkxHowler::AttackJK2( ) {
	const int now = gameLocal.time;
	if ( !spawnArgs.FindKey( "attacking" ) ) {
		StopMove( MOVE_STATUS_DONE );
		spawnArgs.SetInt( "attacking", now + jkx::HowlerRecoveryJK2( jk2::RandomFloat( gameLocal.random, 0, 1 ) ) );
		spawnArgs.SetInt( "attack_dmg", now + 200 );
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
	const float distance = ( target - physicsObj.GetOrigin( ) ).ToVec2( ).Length( );
	if ( visible && ( !jkx::TimerDone( spawnArgs, "attacking", now ) ||
					  ( distance <= jkx::HowlerReachSP( false, false ) && !spawnArgs.FindKey( "takingPain" ) ) ) ) {
		AttackJK2( );
		return;
	}
	if ( visible && spawnArgs.FindKey( "takingPain" ) ) {
		jkx::TimerDone2( spawnArgs, "takingPain", now, true );
		return;
	}
	if ( MoveToEnemy( ) ) {
		Gait( "run" );
	}
}
