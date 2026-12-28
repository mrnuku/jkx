// Copyright (C) 2026 JKX
bool jkxJedi::DecideKickJK3( idEntity &opponent, bool multi ) {
	const int		   now	= gameLocal.time;
	const idAnimBlend &legs = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const bool recovering	= InChaseRoll( legs, now ) || jk2::InKnockdown( legs, now ) || CombatPhase( ) == GETTING_UP;
	if ( !jkx::JediKickChoiceJK3( JediRandomInt, Rank( ), spawnArgs.GetInt( "aggression", "3" ), recovering,
								  !opponent.IsType( idPlayer::Type ) || opponent.health > 0,
								  now >= spawnArgs.GetInt( "kickDebounce" ) ) ) {
		return false;
	}
	const jkx::saberMoveName_t kick = jkx::AutoKickJK3SP( *this, &opponent, viewAxis[ 0 ].ToYaw( ), multi, NULL );
	if ( kick == jkx::LS_NONE ) {
		return false;
	}
	// G_PickAutoKick stores the move for PM_WeaponLightsaber, even if a
	// previous attack has not yet returned the saber to ready.
	spawnArgs.SetInt( "saberMoveNext", kick );
	spawnArgs.SetInt( "kickDebounce", now + 3000 + JediRandomInt( 7001 ) );
	return true;
}

bool jkxJedi::PlayQueuedKickJK3( ) {
	const int kick = spawnArgs.GetInt( "saberMoveNext" );
	if ( !kick || CombatPhase( ) != READY || SaberUnavailable( ) ||
		 ( saberMoves.Current( ) != jkx::LS_READY && saberMoves.Current( ) != jkx::LS_NONE ) ) {
		return false;
	}
	spawnArgs.Delete( "saberMoveNext" );
	return kick >= jkx::LS_KICK_F && kick <= jkx::LS_KICK_L_AIR &&
		   StartMove( static_cast<jkx::saberMoveName_t>( kick ), jkxSaberMoveController::JUMP_ATTACK );
}

bool jkxJedi::TryKataJK3( bool focus ) {
	if ( SaberInFlight( ) || !jkx::JediKataMoveJK3( saberMoves.Current( ), focus ) ) {
		return false;
	}
	const idDict *primary	= jkx::SaberDefinition( spawnArgs.GetString( "saber" ) );
	const idDict *secondary = jkx::SaberDefinition( spawnArgs.GetString( "saber2" ) );
	const bool	  secondaryStyle =
		jkx::SecondarySaberJK3SP( secondary != NULL, ActiveOffhandJK3( ), primary ? primary->GetInt( "numBlades" ) : 1,
								  primary ? jkx::HiltStyleJK3( primary->GetString( "singleBladeStyle" ) ) : 0,
								  jkx::HiltStylesForbiddenJK3( primary ), saberAnimLevel );
	// WP_ForcePowerDrain exempts NPCs from special move costs, but
	// PM_CanDoKata still checks their available reserve.
	const bool stepping = gameLocal.time < spawnArgs.GetInt( "duel_step_until" );
	if ( !jkx::CanDoKataJK3(
			 GetPhysics( )->HasGroundContacts( ), secondaryStyle, stepping ? spawnArgs.GetInt( "duel_forwardmove" ) : 0,
			 stepping ? spawnArgs.GetInt( "duel_rightmove" ) : 0, 0, spawnArgs.GetInt( "forcePower", "100" ) ) ) {
		return false;
	}
	const int				   overrideMove = jkx::HiltAttackJK3( spawnArgs, "kataMove" );
	const jkx::saberMoveName_t kata =
		overrideMove < 0 ? jkx::KataJK3( saberAnimLevel ) : static_cast<jkx::saberMoveName_t>( overrideMove );
	return kata != jkx::LS_NONE && StartMove( kata, jkxSaberMoveController::JUMP_ATTACK );
}
