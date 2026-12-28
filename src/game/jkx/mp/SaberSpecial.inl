// Copyright (C) 2026 JKX
// PM_GroundDistance measures the current player hull, not the eye or a ray.
float jkxMultiplayerPlayer::GroundDistanceMP( ) const {
	const idPhysics &physics = *GetPhysics( );
	const idVec3	 origin	 = physics.GetOrigin( );
	trace_t			 trace;
	gameLocal.TraceBounds( this, trace, origin, origin + physics.GetGravityNormal( ) * 4096.0f, physics.GetBounds( ),
						   MASK_SOLID, this );
	return trace.fraction * 4096.0f;
}

jkx::saberMoveName_t jkxMultiplayerPlayer::SaberKickMP( bool melee, bool returning ) const {
	using namespace jkx;
	if ( !( usercmd.buttons & BUTTON_ZOOM ) || !( usercmd.forwardmove || usercmd.rightmove ) ) {
		return LS_NONE;
	}
	const idAnimBlend *legs		 = const_cast<idAnimator &>( animator ).CurrentAnim( ANIMCHANNEL_LEGS );
	const int		   remaining = legs->GetEndTime( ) - gameLocal.time;
	const bool		   flipping	 = FlipPoseMP( legs->AnimFullName( ), true ).flipping;
	if ( !melee ) {
		if ( SaberStyle( ) != 7 || !spawnArgs.GetBool( "saber_active", "1" ) ) {
			return LS_NONE;
		}
		if ( returning ) {
			// PM_CheckAltKickAttack is consulted only for a quick kick
			// during a return, not the ordinary READY case.
			if ( ( usercmd.buttons & BUTTON_ATTACK ) || ( flipping && remaining > 250 ) ||
				 HiltRestrictsMovementJK3( spawnArgs, "noKicks" ) || guardTime > gameLocal.time ) {
				return LS_NONE;
			}
		} else if ( IsCrouching( ) || usercmd.upmove < 0 || InRollMP( predicted.jumpMove ) ) {
			return LS_NONE;
		}
	}
	const idPhysics_Player &physics	 = *static_cast<const idPhysics_Player *>( GetPhysics( ) );
	const bool				grounded = returning || physics.HasWalkableSupport( );
	return KickForInputMP( usercmd.forwardmove, usercmd.rightmove, grounded, flipping && remaining > 0,
						   grounded ? 0.0f : GroundDistanceMP( ), physics.GetLinearVelocity( ).z, melee );
}

jkx::saberMoveName_t jkxMultiplayerPlayer::SaberKataMP( int style ) const {
	using namespace jkx;
	const int both = BUTTON_ATTACK | BUTTON_ZOOM;
	if ( ( usercmd.buttons & both ) != both || predicted.flight.rank || !weapon ||
		 !weapon->IsType( jkxWeaponSaber::Type ) ) {
		return LS_NONE;
	}
	const int				paired	= PairedStyleJK3MP( spawnArgs );
	const idPhysics_Player &physics = *static_cast<const idPhysics_Player *>( GetPhysics( ) );
	const int				move	= static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).Current( );
	const saberMoveName_t	selected =
		KataForInputMP( style, move, paired && paired != style, physics.HasWalkableSupport( ), true,
						usercmd.forwardmove, usercmd.rightmove, usercmd.upmove, predicted.forcePower );
	if ( selected == LS_NONE || HiltAttackJK3( spawnArgs, "kataMove", 1 ) == LS_NONE ||
		 HiltAttackJK3( spawnArgs, "kataMove", 2 ) == LS_NONE ) {
		return LS_NONE;
	}
	return HiltSpecialMP( selected, HiltAttackJK3( spawnArgs, "kataMove" ) );
}

bool jkxMultiplayerPlayer::ForceSaberSpecialMP( ) const {
	if ( GetGameTitle( ) != jkx::GAME_JK3 || !weapon || !weapon->IsType( jkxWeaponSaber::Type ) ||
		 !( usercmd.buttons & BUTTON_ZOOM ) || predicted.flight.rank || predicted.rejected.attack ||
		 !spawnArgs.GetBool( "saber_active", "1" ) || WeaponHandActive( ) || GrappleUntilMP( ) ) {
		return false;
	}
	const jkx::saberMoveName_t current = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).Current( );
	if ( SaberKataMP( SaberStyle( ) ) != jkx::LS_NONE ) {
		return true;
	}
	const bool returning = current >= jkx::LS_R_TL2BR && current <= jkx::LS_R_T2B;
	return ( returning || current == jkx::LS_READY ) && SaberKickMP( false, returning ) != jkx::LS_NONE;
}

bool jkxMultiplayerPlayer::StabDownTargetMP( ) {
	if ( jkx::HiltRestrictsMovementJK3( spawnArgs, "noStabDown" ) ) {
		return false;
	}
	const idVec3 origin = jkx::OutcastActorOrigin( *this );
	const idVec3 extent( 15, 15, 15 );
	trace_t		 hit;
	gameLocal.TraceBounds( this, hit, origin, origin + idAngles( 0, viewAngles.yaw, 0 ).ToForward( ) * 164.0f,
						   idBounds( -extent, extent ), MASK_PLAYERSOLID, this );
	if ( hit.c.entityNum < 0 || hit.c.entityNum >= ENTITYNUM_WORLD ) {
		return false;
	}
	idEntity *target = gameLocal.entities[ hit.c.entityNum ];
	if ( !target || !( target->IsType( idPlayer::Type ) || target->IsType( idAI::Type ) ) ) {
		return false;
	}
	// BG_InKnockDown includes ordinary, rolling and Force get-ups.
	if ( target->IsType( jkxMultiplayerPlayer::Type ) &&
		 jkx::KnockedDown( static_cast<jkxMultiplayerPlayer *>( target )->predicted.hand ) ) {
		return true;
	}
	const char *clip = target->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	return !idStr::Icmpn( clip, "BOTH_KNOCKDOWN", 14 ) || !idStr::Icmpn( clip, "BOTH_GETUP", 10 ) ||
		   !idStr::Icmpn( clip, "BOTH_FORCE_GETUP_", 17 );
}

// Outcast alone needs a player in the forward lane and scales the flip
// height to that player's origin. Academy removed both checks.
static idPlayer *TraceSaberOpponent( idPlayer &player ) {
	const idVec3 origin	 = jkx::OutcastActorOrigin( player );
	const idVec3 forward = idAngles( 0, player.viewAngles.yaw, 0 ).ToForward( );
	const idVec3 extent( 15, 15, 8 );
	trace_t		 trace;
	gameLocal.TraceBounds( &player, trace, origin, origin + forward * 200.0f, idBounds( -extent, extent ),
						   MASK_PLAYERSOLID, &player );
	if ( trace.fraction >= 1.0f || trace.c.entityNum < 0 || trace.c.entityNum >= MAX_CLIENTS ) {
		return NULL;
	}
	idEntity *hit = gameLocal.entities[ trace.c.entityNum ];
	return hit && hit->IsType( idPlayer::Type ) ? static_cast<idPlayer *>( hit ) : NULL;
}

const char *jkxMultiplayerPlayer::SelectSaberSpecialMP( int style, bool pairedJump, bool attack, idVec3 &velocity ) {
	using namespace jkx;
	saberSpecialCost = 0;
	velocity.Zero( );
	if ( predicted.rejected.attack || health <= 0 || spectating || !weapon ||
		 !weapon->IsType( jkxWeaponSaber::Type ) ) {
		return NULL;
	}
	const jkxSaberMoveController &moves	   = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
	const saberMoveName_t		  current  = moves.Current( );
	const idPhysics_Player		 &physics  = *static_cast<idPhysics_Player *>( GetPlayerPhysics( ) );
	const float					  vertical = physics.GetLinearVelocity( ).z;
	const idVec3				  forward  = idAngles( 0, viewAngles.yaw, 0 ).ToForward( );
	if ( GetGameTitle( ) == GAME_JK2 ) {
		if ( current == LS_READY && style == 1 && usercmd.forwardmove > 0 && !usercmd.rightmove && IsCrouching( ) &&
			 weapon->GetNextAttackTime( ) <= gameLocal.time ) {
			velocity = forward * saberLungeSpeed;
			return saberMoveData[ LS_A_LUNGE ].anim;
		}
		if ( !CanSaberJump( ) ||
			 !SaberJumpAttack( style, current, gameLocal.time - moves.StartTime( ), physics.HasJumped( ),
							   usercmd.forwardmove, usercmd.rightmove, vertical ) ||
			 GroundDistanceMP( ) >= 32 ) {
			return NULL;
		}
		if ( style == 3 ) {
			velocity   = forward * 300.0f;
			velocity.z = 280.0f;
			return saberMoveData[ LS_A_JUMP_T__B_ ].anim;
		}
		idPlayer *target = TraceSaberOpponent( *this );
		if ( !target ) {
			return NULL;
		}
		velocity   = forward * 50.0f;
		velocity.z = SaberFlipSpeed( OutcastActorOrigin( *target ).z - OutcastActorOrigin( *this ).z );
		idRandom random( usercmd.gameTime );
		random.RandomInt( );
		return saberMoveData[ SaberCommandIndex( random.GetSeed( ), 2 ) ? LS_A_FLIP_STAB : LS_A_FLIP_SLASH ].anim;
	}
	// BG_EnoughForcePowerForMove posts EV_NOAMMO only for a valid
	// gesture. The saber consumes this as a HUD warning, never a switch.
	const bool localFeedback = IsLocalClient( ) && gameLocal.isNewFrame;
	const int  both			 = BUTTON_ATTACK | BUTTON_ZOOM;
	if ( localFeedback && predicted.forcePower < saberKataPowerMP && !predicted.flight.rank &&
		 ( usercmd.buttons & both ) == both && !WeaponHandActive( ) && !GrappleUntilMP( ) &&
		 spawnArgs.GetBool( "saber_active", "1" ) ) {
		const int pairedStyle = PairedStyleJK3MP( spawnArgs );
		if ( KataGestureMP( style, current, pairedStyle && pairedStyle != style, physics.HasWalkableSupport( ), true,
							usercmd.forwardmove, usercmd.rightmove, usercmd.upmove ) != LS_NONE ) {
			classicSelector.forceFlashTime = gameLocal.time + 1000;
		}
	}
	if ( ForceSaberSpecialMP( ) ) {
		const saberMoveName_t kata = SaberKataMP( style );
		if ( kata != LS_NONE ) {
			saberSpecialCost = saberKataPowerMP;
			return saberMoveData[ kata ].anim;
		}
		return saberMoveData[ SaberKickMP( false, current != LS_READY ) ].anim;
	}
	// The Academy PM_CheckJump conversion of a cut in progress is
	// commented out in both releases. Only fresh attacks use this path.
	if ( current != LS_READY || !attack || !CanSaberJump( ) || predicted.rejected.jump || WeaponHandActive( ) ) {
		return NULL;
	}
	const bool		grounded	= physics.HasWalkableSupport( );
	const int		paired		= PairedStyleJK3MP( spawnArgs );
	const bool		secondary	= paired && paired != style;
	const bool		recovering	= predicted.enhancement.rageRecovery >= gameLocal.time;
	saberMoveName_t move		= LS_NONE;
	int				replacement = -1;
	int				cost		= saberAltAttackPowerFB;
	if ( usercmd.rightmove ) {
		move		= CartwheelAttackJK3MP( style );
		replacement = HiltAttackJK3( spawnArgs, usercmd.rightmove > 0 ? "jumpAtkRightMove" : "jumpAtkLeftMove" );
		cost		= saberAltAttackPowerLR;
	} else if ( pairedJump && ( style == 6 || style == 7 ) && !secondary && !recovering ) {
		move		= style == 6 ? LS_JUMPATTACK_DUAL : LS_JUMPATTACK_STAFF_RIGHT;
		replacement = HiltAttackJK3( spawnArgs, "jumpAtkFwdMove" );
	} else if ( usercmd.forwardmove > 0 ) {
		const bool special =
			SpecialAttackForVariant( animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ), gameVariant_t::JK3MP );
		if ( !special ) {
			move =
				ForwardGestureMP( style, secondary, grounded, IsCrouching( ),
								  FlipPoseMP( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ), true ).special,
								  grounded ? 0.0f : GroundDistanceMP( ), vertical );
		}
		if ( move != LS_NONE ) {
			replacement = HiltAttackJK3(
				spawnArgs, move == LS_A_FLIP_SLASH || move == LS_A_JUMP_T__B_ ? "jumpAtkFwdMove" : "lungeAtkMove" );
		} else if ( !secondary && grounded && predicted.forcePower >= cost && StabDownTargetMP( ) ) {
			move = style == 6 ? LS_STABDOWN_DUAL : style == 7 ? LS_STABDOWN_STAFF : LS_STABDOWN;
		}
	} else if ( usercmd.forwardmove < 0 && !secondary &&
				BackflipMP( style, ForceRank( "force_jump_level" ), usercmd.upmove > 0 || predicted.jumpHeld,
							recovering, vertical, grounded ? 0.0f : GroundDistanceMP( ) ) ) {
		move		= LS_A_BACKFLIP_ATK;
		replacement = HiltAttackJK3( spawnArgs, "jumpAtkBackMove" );
		cost		= 0;
	}
	if ( move == LS_NONE ) {
		return NULL;
	}
	if ( predicted.forcePower < cost ) {
		if ( localFeedback ) {
			classicSelector.forceFlashTime = gameLocal.time + 1000;
		}
		return NULL;
	}
	const saberMoveName_t chosen = HiltSpecialMP( move, replacement );
	if ( chosen == LS_NONE || !animator.GetAnim( saberMoveData[ chosen ].anim ) ) {
		return NULL;
	}
	saberSpecialCost = cost;
	if ( replacement < 0 ) {
		if ( CartwheelJK3MP( move ) ) {
			velocity   = idAngles( 0, viewAngles.yaw, 0 ).ToMat3( )[ 1 ] * ( usercmd.rightmove > 0 ? -190.0f : 190.0f );
			velocity.z = CartwheelLiftJK3MP( move );
		} else if ( move == LS_A_LUNGE ) {
			velocity = forward * saberLungeSpeed;
		} else if ( move == LS_A_FLIP_SLASH || move == LS_A_JUMP_T__B_ ) {
			velocity   = forward * ( move == LS_A_FLIP_SLASH ? 150.0f : 300.0f );
			velocity.z = move == LS_A_FLIP_SLASH ? 400.0f : 280.0f;
		} else if ( move == LS_A_BACKFLIP_ATK ) {
			velocity   = physics.GetLinearVelocity( );
			velocity.z = 500.0f;
		}
	}
	return saberMoveData[ chosen ].anim;
}

// PmoveSingle constrains the input angles before player movement. Use
// the acknowledged pose when rewinding, not a later local animation.
void jkxMultiplayerPlayer::SaberAnglesMP( const idAngles &previous ) {
	if ( GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 || spectating ||
		 ( gameLocal.isClient && !IsLocalClient( ) ) ) {
		return;
	}
	if ( GrappleUntilMP( ) && grapplePose < 6 ) {
		viewAngles = previous;
		return;
	}
	if ( !weapon || !weapon->IsType( jkxWeaponSaber::Type ) ) {
		return;
	}
	const jkxSaberMoveController &moves		= static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
	jkx::saberMoveName_t		  move		= moves.Current( );
	int							  remaining = moves.EndTime( ) - gameLocal.time;
	if ( gameLocal.isClient && !gameLocal.isNewFrame ) {
		const rollGait_t		 &gait = rollGaits[ gameLocal.framenum % 256 ];
		const bool				  same = OwnsCommandMP( gait, gameLocal.framenum );
		const jkx::saberSpeedMP_t held = jkx::ReplaySaberSpeedMP(
			gameLocal.time, processedCommandTime, predicted.rejected.attack, same, snapshotSaberSpeed, gait.saber );
		move	  = held.move;
		remaining = held.end - gameLocal.time;
	}
	if ( remaining <= 0 ) {
		return;
	}
	const idPhysics_Player &physics = *static_cast<idPhysics_Player *>( GetPlayerPhysics( ) );
	if ( jkx::FlipTurnMP( move, remaining ) ) {
		viewAngles	   = previous;
		viewAngles.yaw = idMath::AngleNormalize180( previous.yaw + 240.0f * MS2SEC( gameLocal.GetMSec( ) ) );
	} else if ( jkx::LockSaberAnglesMP( move, remaining, !physics.HasWalkableSupport( ) ) ) {
		viewAngles = previous;
	}
}
