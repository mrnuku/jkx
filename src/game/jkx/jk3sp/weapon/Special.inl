// Copyright (C) 2026 JKX
// Included by the campaign saber owner inside namespace jkx.
static bool FocusSchemeJK3SP( ) {
	return cvarSystem->GetCVarBool( "g_saberNewControlScheme" );
}

static bool FocusHeldJK3SP( const usercmd_t &cmd ) {
	return ( cmd.flags & UCF_FORCE_FOCUS ) != 0;
}

static saberMoveName_t PullAttackJK3SP( idPlayer &actor, int style ) {
	const bool focus = FocusSchemeJK3SP( );
	if ( style < 1 || style > 3 || SecondaryStyleJK3SP( actor, style ) || SaberFlagJK3( actor, "noPullAttack" ) ||
		 actor.spawnArgs.GetInt( "force_pull_level" ) < 3 || !( actor.usercmd.buttons & BUTTON_ATTACK ) ||
		 actor.spawnArgs.GetInt( "pullAttackReady" ) <= gameLocal.time ||
		 ( focus ? !FocusHeldJK3SP( actor.usercmd ) || actor.usercmd.forwardmove >= 0
				 : actor.usercmd.forwardmove || actor.usercmd.rightmove ) ) {
		return LS_NONE;
	}
	idEntityPtr<idEntity> ref;
	ref.SetSpawnId( actor.spawnArgs.GetInt( "pullAttackTarget" ) );
	idEntity *target = ref.GetEntity( );
	if ( target && target->IsType( jkxNPC::Type ) && target->health > 0 ) {
		idActor	   &victim = *static_cast<idActor *>( target );
		const char *pose   = victim.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
		if ( !LockedAnimationJK3( pose ) && !jkxSaberMoveController::IsPaired( target ) &&
			 !DownForCutSP( victim, true ) && jkxNPC::CanThrowActorSP( actor, victim, true, 3 ) &&
			 victim.GetAnimator( )->GetAnim( "BOTH_PULLED_INAIR_F" ) &&
			 victim.GetAnimator( )->GetAnim( "BOTH_PULLED_INAIR_B" ) ) {
			const float distance = ( OutcastActorOrigin( actor ) - OutcastActorOrigin( victim ) ).Length( );
			if ( focus || PullRangeJK3SP( style == 1, distance ) ) {
				return style == 1 ? LS_PULL_ATTACK_STAB : LS_PULL_ATTACK_SWING;
			}
		}
	}
	// The focus scheme permits an unpaired swing even without a valid target.
	actor.spawnArgs.Delete( "pullAttackTarget" );
	return !focus ? LS_NONE : style == 1 ? LS_PULL_ATTACK_STAB : LS_PULL_ATTACK_SWING;
}

static void BeginPullAttackJK3SP( idPlayer &actor, int until ) {
	if ( actor.spawnArgs.GetInt( "pullAttackReady" ) <= gameLocal.time ) {
		return;
	}
	idEntityPtr<idEntity> ref;
	ref.SetSpawnId( actor.spawnArgs.GetInt( "pullAttackTarget" ) );
	actor.spawnArgs.Delete( "pullAttackReady" );
	actor.spawnArgs.Delete( "force_pose" );
	actor.spawnArgs.Delete( "force_weapon_until" );
	idEntity *target = ref.GetEntity( );
	if ( !target || !target->IsType( jkxNPC::Type ) || target->health <= 0 ) {
		return;
	}
	idActor &victim = *static_cast<idActor *>( target );
	idVec3	 dir	= OutcastActorOrigin( actor ) - OutcastActorOrigin( victim );
	dir.z			= 0.0f;
	dir.Normalize( );
	const char *pose = dir * victim.viewAxis[ 0 ] > 0.0f ? "BOTH_PULLED_INAIR_F" : "BOTH_PULLED_INAIR_B";
	idAnimator &anim = *victim.GetAnimator( );
	const int	clip = anim.GetAnim( pose );
	if ( !clip ) {
		return;
	}
	anim.PlayAnim( ANIMCHANNEL_TORSO, clip, gameLocal.time, 0 );
	anim.PlayAnim( ANIMCHANNEL_LEGS, clip, gameLocal.time, 0 );
	victim.spawnArgs.SetInt( "pullAttackOwner", gameLocal.GetSpawnId( &actor ) );
	victim.spawnArgs.SetInt( "pullAttackUntil", until );
	actor.spawnArgs.SetInt( "pullAttackUntil", until );
	PlayForceCue( actor, "snd_pull" );
}

static const char *SelectSpecialJK3SP( idPlayer &actor, int style, idVec3 &velocity, int &power, bool reserved,
									   bool committed, bool attacking ) {
	const idDict	&args	   = actor.spawnArgs;
	const usercmd_t &cmd	   = actor.usercmd;
	const bool		 focus	   = FocusSchemeJK3SP( );
	const bool		 held	   = FocusHeldJK3SP( cmd );
	const bool		 secondary = SecondaryStyleJK3SP( actor, style );
	const bool		 dual	   = EquippedSaber( &actor, 2 ) != NULL;
	const bool		 third	   = pm_thirdPerson.GetBool( ) && !PlayerSaberOpticsActive( actor );
	const int		 cost	   = SpecialCostJK3SP( focus, false );
	if ( !committed && !reserved ) {
		const saberMoveName_t special = SpecialAttackJK3( actor, style, power );
		if ( special != LS_NONE ) {
			return saberMoveData[ special ].anim;
		}
		const saberMoveName_t pull = PullAttackJK3SP( actor, style );
		if ( pull != LS_NONE && SpecialReserveJK3SP( actor, cost ) ) {
			power = cost;
			return saberMoveData[ pull ].anim;
		}
	}
	if ( !idStr::Cmp( args.GetString( "jump_pose" ), "BOTH_FORCELONGLEAP_START" ) &&
		 args.GetInt( "jump_pose_end" ) - gameLocal.time >= 200 ) {
		return "BOTH_FORCELONGLEAP_ATTACK";
	}
	if ( !third || args.GetBool( "lock_player_weapons" ) || args.GetBool( "script_player_locked" ) ||
		 gameLocal.time < args.GetInt( "force_grip_until" ) ) {
		return NULL;
	}
	const idPhysics_Player &body		= *static_cast<idPhysics_Player *>( actor.GetPlayerPhysics( ) );
	const bool				grounded	= body.HasWalkableSupport( );
	const bool				jumped		= body.HasJumped( ) || args.GetInt( "takeoff_until" ) > gameLocal.time;
	const int				sinceGround = gameLocal.time - args.GetInt( "last_ground", "-1000" );
	const int				rank		= args.GetInt( "force_jump_level" );
	const bool				recovered	= gameLocal.time > args.GetInt( "force_rage_recovery" );
	const idMat3			axes		= idAngles( 0, actor.viewAngles.yaw, 0 ).ToMat3( );
	if ( cmd.rightmove ) {
		const bool right	   = cmd.rightmove > 0;
		const int  replacement = HiltAttackJK3( args, right ? "jumpAtkRightMove" : "jumpAtkLeftMove" );
		const int  lateral	   = SpecialCostJK3SP( focus, false, true );
		if ( secondary || replacement == LS_NONE || committed || args.FindKey( "wall_direction" ) || !attacking ||
			 !( cmd.buttons & BUTTON_ATTACK ) || rank < 1 ||
			 !( reserved || ( focus ? held && ( grounded || sinceGround <= 250 )
									: TryingCartwheelJK3( rank, cmd.rightmove, true, grounded, cmd.upmove, jumped,
														  sinceGround ) ) ) ||
			 !SpecialReserveJK3SP( actor, lateral ) ) {
			return NULL;
		}
		power = lateral;
		if ( replacement > LS_NONE ) {
			return saberMoveData[ replacement ].anim;
		}
		if ( style != 7 && SaberFlagJK3( actor, "noCartwheels" ) ) {
			power = 0;
			return NULL;
		}
		velocity = axes[ 1 ] * ( right ? -190.0f : 190.0f );
		if ( style == 7 ) {
			velocity.z = body.GetLinearVelocity( ).z;
			return saberMoveData[ right ? LS_BUTTERFLY_RIGHT : LS_BUTTERFLY_LEFT ].anim;
		}
		velocity.z = 225.0f;
		return right ? "BOTH_ARIAL_RIGHT" : "BOTH_CARTWHEEL_LEFT";
	}
	const bool crouch = actor.IsCrouching( ) || cmd.upmove < 0;
	if ( cmd.forwardmove < 0 ) {
		const int replacement = HiltAttackJK3( args, "jumpAtkBackMove" );
		if ( !secondary && style == 7 && !committed && replacement != LS_NONE && rank > 1 && recovered &&
			 ( grounded || sinceGround <= 250 ) && ( reserved || jumped || cmd.upmove > 0 ) && !( focus && held ) ) {
			return saberMoveData[ replacement > LS_NONE ? replacement : LS_A_BACKFLIP_ATK ].anim;
		}
		return grounded && !SaberFlagJK3( actor, "noBackAttack" ) && !( focus && held )
				   ? PlayerRearAttack( actor, style, crouch )
				   : NULL;
	}
	if ( cmd.forwardmove == 0 && !committed ) {
		return NULL;
	}
	const int	leap = HiltAttackJK3( args, "jumpAtkFwdMove" );
	const bool	jump = !secondary && rank > 1 && leap != LS_NONE &&
					   ( reserved || JumpForwardJK3SP( focus, held, grounded, cmd.upmove > 0, jumped, sinceGround ) );
	const char *pose = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	if ( jump && ( style == 2 || style == 5 ) &&
		 ( committed || !idStr::Icmp( pose, "BOTH_JUMP1" ) || !idStr::Icmp( pose, "BOTH_FORCEJUMP1" ) ||
		   !idStr::Icmp( pose, "BOTH_INAIR1" ) || !idStr::Icmp( pose, "BOTH_FORCEINAIR1" ) ) &&
		 SpecialReserveJK3SP( actor, cost ) ) {
		if ( leap > LS_NONE ) {
			return saberMoveData[ leap ].anim;
		}
		power			= cost;
		idActor *target = PlayerLookEnemy( actor );
		if ( target ) {
			return FlipOverAttack( actor, *target, axes[ 0 ], velocity );
		}
		// PM_CheckFlipOverAttackMove(false) permits an empty lane.
		velocity   = axes[ 0 ] * 150.0f;
		velocity.z = 250.0f;
		return saberMoveData[ FlipOverMove( ) ].anim;
	}
	const int lunge = HiltAttackJK3( args, "lungeAtkMove" );
	if ( !committed && ( focus ? held : crouch ) && lunge != LS_NONE &&
		 ( style == 1 || style == 4 || style == 6 || style == 7 || dual ) && SpecialReserveJK3SP( actor, cost ) ) {
		power = cost;
		if ( lunge > LS_NONE ) {
			return saberMoveData[ lunge ].anim;
		}
		if ( dual || style >= 6 ) {
			return saberMoveData[ dual || style == 6 ? LS_SPINATTACK_DUAL : LS_SPINATTACK ].anim;
		}
		velocity   = axes[ 0 ] * 150.0f;
		velocity.z = 50.0f;
		return saberMoveData[ LS_A_LUNGE ].anim;
	}
	if ( jump && recovered && ( ( style >= 6 && !committed ) || ( !dual && ( style == 3 || style == 4 ) ) ) &&
		 SpecialReserveJK3SP( actor, cost ) ) {
		power = cost;
		if ( leap > LS_NONE ) {
			return saberMoveData[ leap ].anim;
		}
		if ( style == 6 ) {
			return saberMoveData[ LS_JUMPATTACK_DUAL ].anim;
		}
		if ( style == 7 ) {
			return saberMoveData[ jk2::RandomInteger( gameLocal.random, 2 ) ? LS_JUMPATTACK_STAFF_LEFT
																			: LS_JUMPATTACK_STAFF_RIGHT ]
				.anim;
		}
		return StrongJumpAttack( axes[ 0 ], velocity );
	}
	return NULL;
}
