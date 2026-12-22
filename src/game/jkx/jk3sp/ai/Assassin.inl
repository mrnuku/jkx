static void BubbleShieldPushEnt( jkxStormtrooper &owner, idEntity &other, bool touchedEnemy ) {
	if ( !other.IsType( idActor::Type ) || other.health <= 0 ||
		 !idStr::Icmp( other.spawnArgs.GetString( "npc_class" ), "assassin_droid" ) ) {
		return;
	}
	idVec3 dir = other.GetPhysics( )->GetOrigin( ) - owner.GetPhysics( )->GetOrigin( );
	if ( !jkx::BubbleShieldContact( dir.LengthSqr( ), touchedEnemy ) ) {
		return;
	}
	dir.Normalize( );
	const int damage =
		( idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) + 1 ) * ( 5 + jk2::RandomInteger( gameLocal.random, 6 ) );
	other.Damage( &owner, &owner, dir, "damage_assassin_shock", static_cast<float>( damage ), INVALID_JOINT );
	other.GetPhysics( )->SetLinearVelocity( other.GetPhysics( )->GetLinearVelocity( ) + dir * 10.0f );
	other.spawnArgs.SetInt( "shockedUntil", gameLocal.time + 1000 );
}

static void BubbleShieldUpdate( jkxStormtrooper &owner, idEntity *opponent, int lastSeen ) {
	idDict	 &args	= owner.spawnArgs;
	const int now	= gameLocal.time;
	const int armor = Min( 250, args.GetInt( "npc_shield" ) + 1 );
	args.SetInt( "npc_shield", armor );
	const bool active =
		owner.health > 0 && jkx::BubbleShieldReady( armor, !jkx::TimerDone( args, "ShieldsDown", now ) );
	args.SetBool( "bubbleShield", active );
	if ( !active ) {
		return;
	}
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
	const idBounds bounds = idBounds( owner.GetPhysics( )->GetOrigin( ) ).Expand( 75.0f );
	const int	   count  = gameLocal.EntitiesTouchingBounds( &owner, bounds, MASK_MONSTERSOLID, nearby, 128 );
	for ( int i = 0; i < count; ++i ) {
		if ( nearby[ i ] != touched && nearby[ i ] != &owner ) {
			BubbleShieldPushEnt( owner, *nearby[ i ], false );
		}
	}
}
