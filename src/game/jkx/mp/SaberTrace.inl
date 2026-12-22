// Included next to the controller's contact pass and native ray tracer.
static idCVar g_saberInterpolate( "g_saberInterpolate", "1", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE | CVAR_NETWORKSYNC,
								  "Retry a missed Outcast saber attack from the blade back toward its hilt" );
static idCVar g_saberWallDamageScale( "g_saberWallDamageScale", "0.4", CVAR_GAME | CVAR_FLOAT,
									  "Academy arena saber damage multiplier against non-client targets" );
static idCVar g_friendlySaber( "g_friendlySaber", "0", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE | CVAR_NETWORKSYNC,
							   "Allow idle saber contacts against teammates" );

static victimContact_t *FirstBodyContact( contactPass_t &pass );
bool SaberDamageForTrace( const heldBlade_t &sweep, contactPass_t &pass, saberTracePose_t &tracePose,
						  const idVec3 &start, const idVec3 &end, float multiplier, bool extrapolate,
						  const idVec3 &bladeAxis );

static void TraceMissedBladeMP( const heldBlade_t &sweep, contactPass_t &pass, saberTracePose_t &pose,
								const idVec3 &axis ) {
	// Only Outcast retries by default. An idle test has spent its deadline already.
	if ( gameLocal.GameVariant( ) != gameVariant_t::JK2MP || !g_saberInterpolate.GetBool( ) || !sweep.hasSaberMotion ||
		 sweep.baseDamage <= 5 || pass.victims.Num( ) || pass.guard.defender >= 0 ) {
		return;
	}
	for ( int i = 0; i < 5; ++i ) {
		const idVec3 start = sweep.base + axis * SaberReverseReachJK2MP( i );
		if ( SaberDamageForTrace( sweep, pass, pose, start, sweep.base, 1.0f, false, axis ) || pass.victims.Num( ) ||
			 pass.guard.defender >= 0 ) {
			break;
		}
	}
}

// BG_InKnockDownOnGround limits the actual hit more tightly than move selection.
static bool StabDownVictimMP( idEntity &victim ) {
	const idAnimBlend *legs = victim.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *clip = legs->AnimFullName( );
	return StabDownWindowMP( !idStr::Icmpn( clip, "BOTH_KNOCKDOWN", 14 ) || !idStr::Icmp( clip, "BOTH_RELEASED" ),
							 !idStr::Icmpn( clip, "BOTH_GETUP", 10 ) || !idStr::Icmpn( clip, "BOTH_FORCE_GETUP_", 17 ),
							 !idStr::Icmp( clip, "BOTH_LK_DL_ST_T_SB_1_L" ),
							 !idStr::Icmp( clip, "BOTH_PLAYER_PA_3_FLY" ), gameLocal.time - legs->GetStartTime( ),
							 legs->GetEndTime( ) - gameLocal.time );
}

// CheckSaberDamage gets one collision per ray. Finish resolves that collision
// before adding damage, independent of the order of native broad-phase results.
class arenaRay_t {
public:
	arenaRay_t( const heldBlade_t &blade, contactPass_t &contacts, const idVec3 &from, const idVec3 &axis,
				float distance, float range )
		: sweep( blade ), pass( contacts ), start( from ), direction( axis ), length( distance ), reach( range ) {
		idActor *actor = sweep.actor.GetEntity( );
		if ( !pass.thrown && actor && actor->IsType( jkxMultiplayerPlayer::Type ) ) {
			owner = static_cast<jkxMultiplayerPlayer *>( actor );
			if ( pass.guard.defender >= 0 ) {
				previous			= pass.guard;
				pass.guard.defender = -1;
				pass.guard.fraction = 1.0f;
			}
		}
	}

	void Add( idEntity &target, float amount, float at, const hitWeight_t &hit, const idVec3 &point, const idVec3 &axis,
			  const idVec3 &surface, bool cut = false ) {
		if ( !owner ) {
			AddSaberDamage( pass, target, amount, at, hit, point, axis, surface, cut );
		} else if ( SaberFirstHitMP( at, fraction, pass.guard.fraction ) ) {
			fraction = at;
			victim	 = &target;
			weight	 = hit;
			normal	 = surface;
		}
	}

	bool Finish( bool hitWorld ) {
		if ( !owner ) {
			return hitWorld;
		}
		if ( !victim ) {
			if ( pass.guard.defender < 0 && previous.defender >= 0 ) {
				pass.guard = previous;
			}
			return hitWorld;
		}
		pass.guard = previous;
		if ( !sweep.sweptMP ) {
			// The native blade was clipped before submission. A nearer body wins this ray.
			pass.wallHit = false;
		}
		const bool academy = gameLocal.GameVariant( ) == gameVariant_t::JK3MP;
		const bool player  = victim->IsType( idPlayer::Type );
		if ( player && gameLocal.IsTeamGame( ) && static_cast<idPlayer *>( victim )->team == owner->team &&
			 sweep.baseDamage == ( academy ? 1 : 5 ) && !g_friendlySaber.GetBool( ) ) {
			return false;
		}
		if ( academy && player && jkx::StabDownMP( sweep.move ) && !StabDownVictimMP( *victim ) ) {
			return false;
		}
		int damage = int( sweep.baseDamage );
		if ( academy ) {
			if ( sweep.sweptMP ) {
				const int raw = int( idMath::Ceil( SaberRayDamageJK3MP( sweep.baseDamage, length, fraction ) ) );
				damage		  = owner->ScaleSaberTraceMP( raw, sweep.index );
			}
			const int trace =
				SiegeSaberDamageMP( damage, SiegeJK3MP( ) && owner->spawnArgs.GetBool( "siege_more_saber_damage" ) );
			damage = player ? SaberBodyDamageJK3MP( sweep.move, trace, jkx::HasEquippedSaber( *victim ), SiegeJK3MP( ),
													SaberDamageModeJK3MP( ) )
							: trace;
			if ( player && sweep.sweptMP && d_saberBattleLog.GetBool( ) && !gameLocal.isClient ) {
				gameLocal.Printf( "JKX_SABER_RAY t=%d attacker=%s target=%s rate=%.3f length=%.9f fraction=%.9f "
								  "trace=%d damage=%d\n",
								  gameLocal.time, owner->GetName( ), victim->GetName( ), sweep.baseDamage, length,
								  fraction, trace, damage );
			}
		} else {
			damage = SaberBodyDamage( sweep.move, damage, player && !victim->spawnArgs.GetInt( "saber_offense" ) );
		}
		const idVec3 point = start + direction * ( reach * fraction );
		// In the reverse Outcast traces, dir still points from saberStart to saberEnd.
		const idVec3 hitDirection = !academy && pass.sampleRays > 1 ? -direction : direction;
		AddSaberDamage( pass, *victim, damage, fraction, weight, point, hitDirection, normal );
		if ( academy && pass.victims.Num( ) > 0 ) {
			for ( int i = 0; i < pass.victims.Num( ); ++i ) {
				victimContact_t &sample = pass.victims[ i ];
				if ( sample.entity.GetEntity( ) == victim && sample.point == vec3_origin ) {
					sample.point = point;
				}
			}
		}
		return false;
	}

private:
	const heldBlade_t	 &sweep;
	contactPass_t		 &pass;
	const idVec3		 &start;
	const idVec3		 &direction;
	float				  length;
	float				  reach;
	jkxMultiplayerPlayer *owner	   = NULL;
	idEntity			 *victim   = NULL;
	float				  fraction = 1.0f;
	hitWeight_t			  weight;
	idVec3				  normal;
	bladeGuard_t		  previous = { vec3_origin, -1, 1.0f, vec3_origin, vec3_origin };
};

static void PrepareDuelDamage( jkxMultiplayerPlayer &owner, const heldBlade_t &sweep, contactPass_t &pass ) {
	const bool			   active = sweep.baseDamage > 0 && !sweep.controller->Paired( );
	const victimContact_t *first  = sweep.sweptMP ? NULL : FirstBodyContact( pass );
	bool				   hit	  = false;
	for ( int i = 0; i < pass.victims.Num( ); ++i ) {
		victimContact_t &sample = pass.victims[ i ];
		sample.damage			= -1.0f;
		idEntity *victim		= sample.entity.GetEntity( );
		if ( !active || ( !sweep.sweptMP && ( first != &sample || pass.guard.defender >= 0 ) ) || !victim ||
			 !victim->fl.takedamage || ( victim->health <= 0 && !ArenaMaglock( *victim ) ) ) {
			continue;
		}
		sample.damage = sample.total;
		hit			  = true;
		if ( victim->IsType( idPlayer::Type ) && !sweep.sweptMP && d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "SABER_PLAYER_PASS t=%d attacker=%s armed=%d incoming=%d move=%d style=%d trace=%.0f\n",
							  gameLocal.time, owner.GetName( ), int( jkx::HasEquippedSaber( *victim ) ),
							  int( sample.damage ), int( sweep.move ), sweep.style, sweep.baseDamage );
		}
	}
	if ( active && pass.guard.defender >= 0 ) {
		owner.RecordSaberWound( pass.bodyParry != LS_NONE ? saberContact_t::BODY_PARRY : saberContact_t::CLASH,
								int( sweep.baseDamage ), sweep.style );
	} else if ( hit ) {
		owner.RecordSaberWound( saberContact_t::HIT, int( sweep.baseDamage ), sweep.style );
	}
}

static void MergeSaberDamageMP( idList<contactPass_t> &passes ) {
	if ( gameLocal.GameVariant( ) != gameVariant_t::JK3MP ) {
		return;
	}
	// CompareWielders orders the two hilts and all their blades by owner.
	for ( int i = 0; i < passes.Num( ); ) {
		jkx::saberVictimsMP_t victims;
		victimContact_t		 *hits[ 15 ] = { };
		idActor				 *owner		 = heldBlades[ i ].actor.GetEntity( );
		bool				  spent		 = false;
		while ( i < passes.Num( ) && heldBlades[ i ].actor.GetEntity( ) == owner ) {
			const heldBlade_t &blade = heldBlades[ i ];
			contactPass_t	  &pass	 = passes[ i++ ];
			for ( int j = 0; j < pass.victims.Num( ); ++j ) {
				victimContact_t &sample = pass.victims[ j ];
				if ( sample.damage <= 0 ) {
					sample.damage = -1;
					continue;
				}
				if ( !owner || spent || ( victims.count && blade.baseDamage == 1 ) ) {
					sample.damage = -1;
					continue;
				}
				const int slot = victims.Add( sample.entity.GetEntityNum( ) );
				if ( slot < 0 ) {
					sample.damage = -1;
					continue;
				}
				sample.canSeverMP	  = SaberCanSeverJK3( *owner, blade.index );
				sample.impulseFlagsMP = jkx::SaberImpulseFlagsMP( *owner, blade.index );
				if ( !hits[ slot ] ) {
					hits[ slot ] = &sample;
					continue;
				}
				victimContact_t &prior = *hits[ slot ];
				prior.damage += sample.damage;
				prior.canSeverMP |= sample.canSeverMP;
				prior.impulseFlagsMP |= sample.impulseFlagsMP;
				if ( prior.point == vec3_origin ) {
					prior.point = sample.point;
				}
				if ( prior.direction == vec3_origin ) {
					prior.direction = sample.direction;
				}
				sample.damage = -1;
			}
			if ( !SaberRepeatMP( blade.sweptMP, victims.count > 0, pass.guard.defender >= 0 ) ) {
				spent = true;
			}
		}
		for ( int j = 0; j < victims.count; ++j ) {
			victimContact_t &sample = *hits[ j ];
			idEntity		*victim = sample.entity.GetEntity( );
			if ( victim && !victim->IsType( idActor::Type ) ) {
				sample.damage = SaberObjectDamageMP( int( sample.damage ), g_saberWallDamageScale.GetFloat( ) );
			}
		}
	}
}
