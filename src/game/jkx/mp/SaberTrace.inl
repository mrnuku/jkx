// Copyright (C) 2026 JKX
// Included next to the controller's contact pass and native ray tracer.
static idCVar g_saberInterpolate( "g_saberInterpolate", "1", CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE | CVAR_NETWORKSYNC,
								  "Retry a missed Outcast saber attack from the blade back toward its hilt" );
static idCVar d_saberInterpolate( "d_saberInterpolate", "0", saberTraceCheat | CVAR_INTEGER,
								  "Academy attack trace retries (1 includes angular interpolation)" );
static idCVar g_saberTraceSaberFirst( "g_saberTraceSaberFirst", "0",
									  CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE | CVAR_NETWORKSYNC,
									  "Prioritize sabers in Academy interpolation (1 always, 2+ duels only)" );
static idCVar g_saberWallDamageScale( "g_saberWallDamageScale", "0.4", CVAR_GAME | CVAR_FLOAT | CVAR_SERVERINFO,
									  "Academy arena saber damage multiplier against non-client targets" );


static victimContact_t *FirstBodyContact( contactPass_t &pass );
bool SaberDamageForTrace( const heldBlade_t &sweep, contactPass_t &pass, saberTracePose_t &tracePose,
						  const idVec3 &start, const idVec3 &end, float multiplier, bool extrapolate,
						  const idVec3 &bladeAxis );

static void TraceMissedBladeMP( const heldBlade_t &sweep, contactPass_t &pass, saberTracePose_t &pose,
								const idVec3 &axis ) {
	for ( int i = 0; i < 5; ++i ) {
		const idVec3 start = sweep.base + axis * SaberReverseReachMP( i );
		if ( SaberDamageForTrace( sweep, pass, pose, start, sweep.base, 1.0f, false, axis ) || pass.victims.Num( ) ||
			 pass.guard.defender >= 0 || pass.flightClashMP ) {
			break;
		}
	}
}

static void TraceInterpolatedBladeJK3MP( const heldBlade_t &sweep, contactPass_t &pass, saberTracePose_t &pose,
										 const idVec3 &before, const idVec3 &after, int mode ) {
	// WP_SaberPositionUpdate spends no extra traces outside the weapon timer.
	if ( sweep.controller->EndTime( ) <= gameLocal.time ) {
		mode = 0;
	}
	const bool duel	 = gameLocal.gameType == GAME_DUEL || gameLocal.gameType == GAME_TOURNEY ||
					   DuelOpponentMP( *sweep.actor.GetEntity( ) ) >= 0;
	const bool first = SaberFirstJK3MP( mode, g_saberTraceSaberFirst.GetInteger( ), duel );
	for ( int phase = first ? 0 : 1; phase <= 1; ++phase ) {
		pass.saberFirstMP = phase == 0;
		SaberDamageForTrace( sweep, pass, pose, sweep.base, sweep.tip, 1.0f, false, after );
		if ( !mode || pass.victims.Num( ) || pass.guard.defender >= 0 || pass.flightClashMP ) {
			break;
		}
		// CheckSaberDamage disables the reverse samples in SP-style damage mode.
		if ( !sweep.sweptMP ) {
			TraceMissedBladeMP( sweep, pass, pose, after );
			if ( pass.victims.Num( ) || pass.guard.defender >= 0 || pass.flightClashMP ) {
				break;
			}
		}
		const idAngles old		  = before.ToAngles( );
		const idAngles now		  = after.ToAngles( );
		const float	   pitch	  = idMath::AngleDelta( old.pitch, now.pitch );
		const float	   yaw		  = idMath::AngleDelta( old.yaw, now.yaw );
		const bool	   transition = sweep.move >= LS_T1_BR__R && sweep.move <= LS_T1_BL__L;
		if ( SaberMidpointJK3MP( mode, sweep.attackMP || transition, pitch, yaw ) ) {
			// Raven adds the signed half-deltas to the old angles but the
			// base displacement to the current hilt, not the previous hilt.
			const idVec3 axis = idAngles( old.pitch + pitch * 0.5f, old.yaw + yaw * 0.5f, 0 ).ToForward( );
			const idVec3 base = sweep.base + ( sweep.base - sweep.previousBase ) * 0.5f;
			SaberDamageForTrace( sweep, pass, pose, base, base + axis * sweep.maxLengthMP, 1.0f, false, axis );
			if ( pass.victims.Num( ) || pass.guard.defender >= 0 || pass.flightClashMP ) {
				break;
			}
		}
	}
	pass.saberFirstMP = false;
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
		if ( !pass.thrown && actor && gameLocal.isMultiplayer ) {
			wielder = actor;
			if ( actor->IsType( jkxMultiplayerPlayer::Type ) ) {
				owner = static_cast<jkxMultiplayerPlayer *>( actor );
			}
			if ( pass.guard.defender >= 0 ) {
				previous			= pass.guard;
				pass.guard.defender = -1;
				pass.guard.fraction = 1.0f;
			}
		}
	}

	void Add( idEntity &target, float amount, float at, const hitWeight_t &hit, const idVec3 &point, const idVec3 &axis,
			  const idVec3 &surface, bool cut = false ) {
		if ( !wielder ) {
			AddSaberDamage( pass, target, amount, at, hit, point, axis, surface, cut );
		} else if ( SaberFirstHitMP( at, fraction, pass.guard.fraction ) ) {
			fraction = at;
			victim	 = &target;
			weight	 = hit;
			normal	 = surface;
		}
	}

	bool Finish( bool hitWorld ) {
		if ( !wielder ) {
			return hitWorld;
		}
		if ( !gameLocal.isClient && wielder->GetGameTitle( ) == jkx::GAME_JK3 && sweep.baseDamage > 0 &&
			 !sweep.controller->Paired( ) ) {
			// CheckSaberDamage resolves a struck flying hilt before either
			// fighter can enter the ordinary parry or saber lock branches.
			trace_t		hilt;
			const float radius = SaberTraceRadius( *wielder, sweep.index );
			const int	mask   = MASK_SOLID | jkxSaberMoveController::HELD_GUARD_CONTENTS;
			if ( radius > 0 ) {
				gameLocal.TraceBounds( wielder, hilt, start, start + direction * reach,
									   idBounds( vec3_origin ).Expand( radius ), mask, wielder );
			} else {
				gameLocal.TracePoint( wielder, hilt, start, start + direction * reach, mask, wielder );
			}
			if ( hilt.fraction < Min( fraction, pass.guard.fraction ) &&
				 hilt.c.id == jkxSaberMoveController::FLIGHT_GUARD_ID &&
				 ( hilt.c.contents & jkxSaberMoveController::HELD_GUARD_CONTENTS ) ) {
				idEntity			 *hit	 = gameLocal.GetTraceEntity( hilt );
				jkxNPC				 *npc	 = hit && hit->IsType( jkxNPC::Type ) ? static_cast<jkxNPC *>( hit ) : NULL;
				jkxMultiplayerPlayer *player = hit && hit->IsType( jkxMultiplayerPlayer::Type )
												   ? static_cast<jkxMultiplayerPlayer *>( hit )
												   : NULL;
				const bool			  friendly =
					npc ? npc->SameSideJK3MP( *wielder )
						: player && ( owner ? player->team == owner->team
											: wielder->IsType( jkxNPC::Type ) &&
												  static_cast<jkxNPC *>( wielder )->SameSideJK3MP( *player ) );
				if ( ( npc || player ) && !DuelIsolatedMP( *wielder, *hit ) &&
					 !( gameLocal.IsTeamGame( ) && friendly && !g_friendlySaber.GetBool( ) ) ) {
					int damage = int( sweep.baseDamage );
					if ( sweep.sweptMP ) {
						const int raw =
							int( idMath::Ceil( SaberRayDamageJK3MP( sweep.baseDamage, length, hilt.fraction ) ) );
						damage = owner ? owner->ScaleSaberTraceMP( raw, sweep.index )
									   : ScaleNPCBladeJK3MP( *wielder, raw, sweep.index );
					}
					damage = SiegeSaberDamageMP( damage, SiegeJK3MP( ) &&
															 wielder->spawnArgs.GetBool( "siege_more_saber_damage" ) );
					const bool extra = ExtraDefenseJK3MP( sweep.move );
					if ( player ) {
						player->SmashThrownSaberJK3MP( *wielder, damage, extra );
					} else if ( jkx::SmashHiltJK3MP( damage, extra ) ) {
						npc->DeflectHiltJK3MP( *wielder );
					}
					if ( !pass.flightClashMP ) {
						if ( owner || player ) {
							( owner ? owner : player )->SaberClash( hilt.endpos );
						} else if ( npc && wielder->IsType( jkxNPC::Type ) ) {
							static_cast<jkxNPC *>( wielder )->SaberClash( hilt.endpos, *npc );
						}
						pass.flightClashMP = true;
					}
					pass.guard	 = previous;
					pass.wallHit = false;
					return false;
				}
			}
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
		if ( owner && player && gameLocal.IsTeamGame( ) && static_cast<idPlayer *>( victim )->team == owner->team &&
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
				damage		  = owner ? owner->ScaleSaberTraceMP( raw, sweep.index )
									  : ScaleNPCBladeJK3MP( *wielder, raw, sweep.index );
			}
			const int trace =
				SiegeSaberDamageMP( damage, SiegeJK3MP( ) && wielder->spawnArgs.GetBool( "siege_more_saber_damage" ) );
			damage = player ? SaberBodyDamageJK3MP( sweep.move, trace, jkx::HasEquippedSaber( *victim ), SiegeJK3MP( ),
													SaberDamageModeJK3MP( ) )
							: trace;
			if ( player && sweep.sweptMP && d_saberBattleLog.GetBool( ) && !gameLocal.isClient ) {
				gameLocal.Printf( "JKX_SABER_RAY t=%d attacker=%s target=%s rate=%.3f length=%.9f fraction=%.9f "
								  "trace=%d damage=%d\n",
								  gameLocal.time, wielder->GetName( ), victim->GetName( ), sweep.baseDamage, length,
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
	idActor				 *wielder  = NULL;
	jkxMultiplayerPlayer *owner	   = NULL;
	idEntity			 *victim   = NULL;
	float				  fraction = 1.0f;
	hitWeight_t			  weight;
	idVec3				  normal;
	bladeGuard_t		  previous = { vec3_origin, -1, 1.0f, vec3_origin, vec3_origin };
};

static void PrepareDuelDamage( idActor &owner, const heldBlade_t &sweep, contactPass_t &pass ) {
	const bool			   active = sweep.baseDamage > 0 && !sweep.controller->Paired( );
	const victimContact_t *first  = sweep.sweptMP ? NULL : FirstBodyContact( pass );
	bool				   hit	  = false;
	for ( int i = 0; i < pass.victims.Num( ); ++i ) {
		victimContact_t &sample = pass.victims[ i ];
		sample.damage			= -1.0f;
		idEntity *victim		= sample.entity.GetEntity( );
		if ( !active || ( pass.blocked && pass.guard.defender < 0 ) ||
			 ( !sweep.sweptMP && ( first != &sample || pass.guard.defender >= 0 ) ) || !victim ||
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
	const bool guarded = active && ( pass.guard.defender >= 0 || pass.flightClashMP || pass.blocked );
	if ( !guarded && !hit ) {
		return;
	}
	const saberContact_t contact = !guarded					   ? saberContact_t::HIT
								   : pass.bodyParry != LS_NONE ? saberContact_t::BODY_PARRY
															   : saberContact_t::CLASH;
	if ( owner.IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer &>( owner ).RecordSaberWound( contact, int( sweep.baseDamage ), sweep.style );
	} else {
		int idle   = owner.spawnArgs.GetInt( "saberIdleWound" );
		int attack = owner.spawnArgs.GetInt( "saberAttackWound" );
		RecordSaberWoundJK3MP( gameLocal.time, contact, idle, attack );
		owner.spawnArgs.SetInt( "saberIdleWound", idle );
		owner.spawnArgs.SetInt( "saberAttackWound", attack );
	}
}

static void MergeSaberDamageMP( idList<contactPass_t> &passes, const idList<heldBlade_t> &blades = heldBlades ) {
	if ( gameLocal.GameVariant( ) != gameVariant_t::JK3MP ) {
		return;
	}
	// CompareWielders orders the two hilts and all their blades by owner.
	for ( int i = 0; i < passes.Num( ); ) {
		jkx::saberVictimsMP_t victims;
		victimContact_t		 *hits[ 15 ] = { };
		idActor				 *owner		 = blades[ i ].actor.GetEntity( );
		bool				  spent		 = false;
		while ( i < passes.Num( ) && blades[ i ].actor.GetEntity( ) == owner ) {
			const heldBlade_t &blade = blades[ i ];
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
