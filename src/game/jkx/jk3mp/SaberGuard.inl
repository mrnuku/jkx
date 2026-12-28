// Copyright (C) 2026 JKX
// The controller snapshots both poses before either player's guard changes.
static int GuardStrengthJK3MP( const heldBlade_t &blade, bool attack ) {
	const jkxMultiplayerPlayer &player = *static_cast<jkxMultiplayerPlayer *>( blade.actor.GetEntity( ) );
	return SaberAttackPowerJK3MP( blade.style, attack && blade.attackMP, blade.travelMP,
								  player.BrokenLimbsAtJK3( gameLocal.time ) != 0 );
}

static saberMoveName_t DeflectJK3MP( const heldBlade_t &swing, const heldBlade_t &guard, saberMoveName_t pose,
									 int strength, int defense ) {
	if ( pose == LS_READY || !DeflectionFreshJK3MP( swing.ageMP, guard.ageMP ) ) {
		return LS_NONE;
	}
	const saberQuadrant_t start	 = saberMoveData[ swing.move ].startQuad;
	const int			  end	 = saberMoveData[ swing.move ].endQuad;
	const int			  facing = saberMoveData[ pose ].endQuad;
	const int			  gap	 = GuardDistanceJK3MP( start, facing );
	if ( ( !gap || ( gap == 1 && jk2::RandomInteger( gameLocal.random, 2 ) ) ) &&
		 ( strength == defense ||
		   GuardSkillDraw( jk2::RandomInteger( gameLocal.random, 32768 ), defense - strength + 1 ) >= 0 ) ) {
		return SaberBounceForAttack( start );
	}
	const int mirror = MirrorGuardJK3MP( facing );
	int		  target = RedirectQuadJK3MP( end, mirror );
	if ( target == start ) {
		target += jk2::RandomInteger( gameLocal.random, 2 ) ? -1 : 1;
		if ( target < SABER_BR ) {
			target = SABER_B;
		} else if ( target > SABER_B ) {
			target = SABER_BR;
		}
	}
	return target == mirror ? SaberBounceForAttack( start ) : static_cast<saberMoveName_t>( LS_D1_BR + target );
}

static bool BrokenDisarmJK3MP( const heldBlade_t &loser, const heldBlade_t &winner ) {
	if ( !winner.hasSaberMotion || loser.ageMP < 0 || loser.ageMP > 50 ||
		 !DisarmRollJK3MP( GuardStrengthJK3MP( loser, false ), GuardStrengthJK3MP( winner, false ), []( int count ) {
			 return jk2::RandomInteger( gameLocal.random, count );
		 } ) ) {
		return false;
	}
	idVec3 direction = winner.base - winner.previousBase;
	float  travel	 = direction.Normalize( );
	if ( travel == 0 && loser.hasSaberMotion ) {
		direction = loser.base - loser.previousBase;
		travel	  = direction.Normalize( );
	}
	if ( travel == 0 ) {
		return false;
	}
	idActor		 &other	  = *winner.actor.GetEntity( );
	const idDict *primary = ActorHiltJK3( other, false );
	const idDict *second  = other.spawnArgs.GetInt( "sab_mask2" ) ? ActorHiltJK3( other, true ) : NULL;
	// OpenJK fixes the second active hilt's bonus in the broken-parry roll.
	const int bonus =
		( primary ? primary->GetInt( "disarmBonus" ) : 0 ) + ( second ? second->GetInt( "disarmBonus" ) : 0 );
	if ( !jk2::RandomInteger( gameLocal.random, idMath::ClampInt( 1, 32768, 2 + bonus ) ) ) {
		return false;
	}
	return static_cast<jkxMultiplayerPlayer *>( loser.actor.GetEntity( ) )
		->KnockSaberOutJK3MP( loser.base, direction * ( Max( travel, 20.0f ) * 6.5f ) );
}

static bool GuardClashJK3MP( const heldBlade_t &swing, const heldBlade_t &guard, contactPass_t &self,
							 contactPass_t &other ) {
	if ( !swing.actor.GetEntity( ) || !guard.actor.GetEntity( ) ||
		 !swing.actor.GetEntity( )->IsType( jkxMultiplayerPlayer::Type ) ||
		 !guard.actor.GetEntity( )->IsType( jkxMultiplayerPlayer::Type ) || self.responseMP != LS_NONE ||
		 other.responseMP != LS_NONE ) {
		return true;
	}
	const bool					special	 = SaberSpecialContactJK3MP( swing.move );
	const int					attack	 = GuardStrengthJK3MP( swing, true );
	const int					defense	 = GuardStrengthJK3MP( guard, true );
	const jkxMultiplayerPlayer &defender = *static_cast<jkxMultiplayerPlayer *>( guard.actor.GetEntity( ) );
	const int					rank	 = defender.ForceRank( "saber_defense" );
	const bool					parrying = guard.move >= LS_PARRY_UP && guard.move <= LS_PARRY_LL;
	const bool					ready	 = guard.move == LS_READY;
	const bool					eligible = ( swing.move < LS_B1_BR || swing.move > LS_REFLECT_LL ) && !special;
	const bool canRedirect = eligible && attack < 3 && !( guard.move >= LS_B1_BR && guard.move <= LS_B1_BL );
	if ( canRedirect ) {
		self.responseMP = DeflectJK3MP( swing, guard, guard.move, attack, defense );
		if ( self.responseMP != LS_NONE ) {
			return true;
		}
	}
	const bool otherSpecial = SaberSpecialContactJK3MP( guard.move );
	if ( !otherSpecial && eligible && ( parrying || ready || guard.attackMP ) &&
		 ( ( attack < 3 && jk2::RandomInteger( gameLocal.random, 10 ) < ( canRedirect ? 3 : 7 ) ) ||
		   ( jk2::RandomInteger( gameLocal.random, 10 ) == 0 && defense >= 3 ) ) &&
		 ( defense > 2 || ( rank >= 3 && jk2::RandomInteger( gameLocal.random, defense + 1 ) ) ) ) {
		const saberMoveName_t pose = parrying ? guard.move : defender.SaberBlockQuadrant( self.guard.crossing );
		if ( pose >= LS_PARRY_UP && pose <= LS_PARRY_LL ) {
			other.responseMP = static_cast<saberMoveName_t>( LS_K1_T_ + pose - LS_PARRY_UP );
			self.responseMP	 = BrokenAttackJK3( swing.move );
			return true;
		}
	}
	if ( parrying && !otherSpecial && ( eligible || special ) ) {
		const int roll =
			rank == attack && ( attack >= 3 || special ) ? 1 + jk2::RandomInteger( gameLocal.random, 10 ) : 0;
		if ( CrushGuardJK3MP( attack, rank, defense, special, roll ) ) {
			// BG_BrokenParryForParry rolls the high guard at contact. PM_WeaponLightsaber
			// then preserves that broken pose instead of picking another direction.
			other.responseMP = BrokenParryForParry( guard.move, []( int count ) {
				return jk2::RandomInteger( gameLocal.random, count );
			} );
			return true;
		}
		if ( attack >= 3 && defense >= 3 && eligible ) {
			self.responseMP = DeflectJK3MP( swing, guard, guard.move, attack, defense );
			return true;
		}
	}
	if ( AttackClashJK3MP( swing, guard, self, other ) ) {
		return true;
	}
	if ( canRedirect && self.bladeParry != LS_NONE ) {
		self.responseMP = DeflectJK3MP( swing, guard, self.bladeParry, attack, defense );
	}
	return self.responseMP != LS_NONE || special || otherSpecial;
}
