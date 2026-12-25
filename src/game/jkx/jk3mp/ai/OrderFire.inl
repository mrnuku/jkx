// Both orders submit a server shot. The behavior owns selection and
// facing, while the existing infantry weapon path owns timing and effects.
void jkxNPC::OrderFireJK3MP( idActor &target, const idVec3 &muzzle, const idVec3 &aim ) {
	const jkx::weapon_t weapon	= jkxWeaponFire::Equipped( *this );
	const bool			allowed = !spawnArgs.GetBool( "dontFire" ) && !jkx::ProtectedTargetJK3MP( *this, target );
	if ( !jkx::OrderFireReadyJK3MP( allowed, gameLocal.time, spawnArgs.GetInt( "weaponUntil" ),
									spawnArgs.GetInt( "shotTime" ), spawnArgs.GetInt( "attackDelay" ) ) ||
		 !jkx::InfantryWeaponJK3MP( weapon ) || weapon == jkx::weapon_t::WP_MELEE ) {
		return;
	}
	const float distance = ( aim - muzzle ).LengthSqr( );
	if ( jkx::InfantryRocketUnsafeJK3MP( weapon, distance ) ) {
		return;
	}
	const bool alternate = jkx::InfantryAlternateJK3MP( weapon, spawnArgs.GetBool( "alt_fire" ), distance );
	CheckAttackScript( );
	if ( GetEnemy( ) == &target && health > 0 && target.health > 0 ) {
		ShootInfantryJK3MP( weapon, alternate, false, jk2::ActorHeadSpot( *this ), muzzle, aim );
	}
}

void jkxNPC::NavigationFireJK3MP( ) {
	// Native ScriptedMove owns the arena goal. The campaign-only
	// BeginNavGoal flag is never set by the server's SET_NAVGOAL stub.
	if ( gameLocal.isClient || !aifl.scripted || !move.goalEntity ||
		 move.goalEntity->GetInstance( ) != GetInstance( ) || aifl.action || aifl.dead ||
		 spawnArgs.GetBool( "inactive" ) || spawnArgs.GetBool( "passive" ) || combat.fl.ignoreEnemies ||
		 spawnArgs.GetBool( "no_ranged_fire" ) || spawnArgs.GetBool( "anim_hold_upper" ) || painTime > gameLocal.time ||
		 health <= 0 || IsHidden( ) || WaitingForOrder( ) ) {
		return;
	}
	// NPC_BSDefault keeps an existing enemy with LOOK off. A nav task
	// suppresses autonomous movement, never replace its goal to chase.
	idEntity *target = GetEnemy( );
	if ( target && !ValidEnemyJK3MP( *target, true ) ) {
		ClearEnemy( target->health <= 0 );
		target = NULL;
	}
	if ( !target && spawnArgs.GetBool( "look_for_enemies", "1" ) && CheckClassicEnemyJK3MP( ) ) {
		target = GetEnemy( );
	}
	if ( !target || !target->IsType( idActor::Type ) ) {
		return;
	}
	idActor		&actor	= *static_cast<idActor *>( target );
	const idVec3 aim	= jkx::ArenaSenseOrigin( actor );
	const idVec3 eyes	= jk2::ActorHeadSpot( *this );
	const idVec3 muzzle = jkxWeaponFire::CalcMuzzlePointMP( jkxWeaponFire::Equipped( *this ), true, eyes, viewAxis );
	TurnToward( aim );
	idVec3		delta	 = aim - jkx::OutcastActorOrigin( *this );
	const float distance = delta.LengthSqr( );
	delta.Normalize( );
	if ( jkx::BobaFacingJK3MP( distance, delta * viewAxis[ 0 ] ) && CanShootAt( actor, muzzle ) ) {
		OrderFireJK3MP( actor, muzzle, aim );
	}
}
