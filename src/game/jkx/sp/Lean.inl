#include "Lean.h"
#include "../gamesys/Animation.h"
#include "../gamesys/PlayerAnimation.h"

static bool LeanThirdPerson( const idDict &args ) {
	return pm_thirdPerson.GetBool( ) && !args.GetBool( "binoculars_active" ) && !args.GetBool( "goggles_active" ) &&
		   !args.GetBool( "disruptor_zoom" );
}

static bool LeanUseTarget( idPlayer *player ) {
	trace_t		 trace;
	const idVec3 start = player->GetEyePosition( );
	const idVec3 end   = start + player->viewAngles.ToForward( ) * 64.0f;
	gameLocal.TracePoint( player, trace, start, end, MASK_SHOT_BOUNDINGBOX, player );
	idEntity *hit = trace.fraction < 1.0f ? gameLocal.entities[ trace.c.entityNum ] : NULL;
	return AimUseControl( player, hit, trace, start, end ) != NULL ||
		   ( hit && ( hit->spawnArgs.GetBool( "floor_station" ) ||
					  ( hit->IsType( idAI::Type ) && hit->health > 0 && !hit->IsHidden( ) &&
						hit->spawnArgs.GetBool( "actor_player_usable" ) &&
						( hit->spawnArgs.GetBool( "actor_native_use" ) ||
						  hit->spawnArgs.GetString( "actor_use_function" )[ 0 ] != '\0' ) ) ) );
}

void idPlayer::UpdateLean( ) {
	const int  now		= gameLocal.time;
	const int  previous = spawnArgs.GetInt( "leanofs" );
	int		   debounce = spawnArgs.GetInt( "leanStopDebounceTime" );
	int		   until	= spawnArgs.GetInt( "leanDodgeUntil" );
	const bool use		= ( usercmd.buttons & BUTTON_USE ) != 0;
	if ( !use && !previous && !debounce && !until ) {
		return;
	}
	if ( health <= 0 || gameLocal.inCinematic || privateCameraView || gameLocal.GetCamera( ) || IsInVehicle( ) ||
		 noclip || spectating || GuiActive( ) || objectiveSystemOpen || g_dragEntity.GetInteger( ) ||
		 ( vrSystem && vrSystem->IsActive( ) ) || CampaignControl( *this ).Locked( ) ||
		 jkxSaberMoveController::IsPaired( this ) ) {
		spawnArgs.Delete( "leanofs" );
		spawnArgs.Delete( "leanStopDebounceTime" );
		spawnArgs.Delete( "leanDodgeUntil" );
		return;
	}
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const bool				 third	 = LeanThirdPerson( spawnArgs );
	const int				 right	 = usercmd.rightmove;
	int offset = jkx::LeanOffset( variant, previous, third, use, right, usercmd.forwardmove, usercmd.upmove );
	if ( use && !third && right && !usercmd.forwardmove && usercmd.upmove <= 0 ) {
		// Trace even at full extension. Turning against a wall could
		// otherwise put the eye inside solid architecture.
		const idVec3 eye  = GetEyePosition( );
		idVec3		 side = -viewAngles.ToMat3( )[ 1 ];
		side.z			  = offset < 0 ? 0.25f : -0.25f;
		const idBounds bounds( idVec3( -8, -8, -4 ), idVec3( 8, 8, 4 ) );
		trace_t		   trace;
		gameLocal.TraceBounds( this, trace, eye, eye + side * offset, bounds, MASK_PLAYERSOLID, this );
		offset	 = int( idMath::Floor( offset * trace.fraction ) );
		debounce = 20;
	}
	if ( offset != previous ) {
		spawnArgs.SetInt( "leanofs", offset );
	}

	if ( variant == jkx::gameVariant_t::JK3SP && use && third && right && animator.ModelDef( ) ) {
		const jkx::animationHold_t hold	 = jkx::ReadAnimationHold( spawnArgs ).Pending( now );
		const char				  *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
		const bool				   dodge = !idStr::Icmpn( torso, "BOTH_DODGE_", 11 );
		const bool attack = ( usercmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM | BUTTON_FORCE | BUTTON_FORCE_GRIP |
												  BUTTON_FORCE_LIGHTNING ) ) ||
							forceConsoleBinding >= 0;
		const bool busy	  = ( weapon && ( !weapon->IsReady( ) || weapon->GetNextAttackTime( ) > now ) ) ||
							now < spawnArgs.GetInt( "force_weapon_until" ) || now < spawnArgs.GetInt( "roll_until" ) ||
							now < until || now < spawnArgs.GetInt( "sonicPainUntil" ) ||
							now < spawnArgs.GetInt( "saberThrowLegEnd" );
		const bool focused =
			focusEnt.GetEntity( ) &&
			( focusType == FOCUS_VEHICLE || focusType == FOCUS_USABLE_VEHICLE || focusType == FOCUS_USABLE );
		if ( !hold.upper && !hold.lower && !legsAnim.Disabled( ) && !torsoAnim.Disabled( ) &&
			 jkx::OkayToLeanJK3( physicsObj.HasWalkableSupport( ), dodge, busy, attack,
								 physicsObj.GetLinearVelocity( ) != vec3_origin, focused || LeanUseTarget( this ) ) ) {
			const char *direction = jkx::LeanDirectionJK3( right, usercmd.forwardmove );
			const bool	held	  = !idStr::Icmpn( torso, "BOTH_DODGE_HOLD_", 16 );
			const bool	toHold	  = dodge && !held;
			const bool	same	  = held && !idStr::Icmp( torso + 16, direction );
			const int	anim   = animator.GetAnim( va( "BOTH_DODGE_%s%s", same || toHold ? "HOLD_" : "", direction ) );
			const int	length = jkx::NominalAnimLength( animator, anim );
			if ( length > 0 ) {
				int duration = until - now;
				if ( !same ) {
					const float rate = jkx::GetTimeScaleMod( *this );
					animator.PlayAnim( ANIMCHANNEL_TORSO, anim, now, 100 );
					jkx::SetBodyPlaybackRate( animator, ANIMCHANNEL_TORSO, anim, rate );
					duration = jkx::CampaignAnimHold( length, rate );
				}
				duration = jkx::LeanDodgeTimeJK3( duration, same, toHold );
				if ( animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) != anim ) {
					animator.SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, now, 100 );
					animator.CurrentAnim( ANIMCHANNEL_LEGS )->AllowFrameCommands( false );
				}
				until = now + duration;
				spawnArgs.SetInt( "leanDodgeUntil", until );
				debounce = ( duration + 49 ) / 50;
			}
		}
	}
	if ( until && until <= now ) {
		spawnArgs.Delete( "leanDodgeUntil" );
	}
	if ( debounce > 0 ) {
		spawnArgs.SetInt( "leanStopDebounceTime", debounce - 1 );
		usercmd.rightmove = 0;
		usercmd.buttons &= ~BUTTON_USE;
	}
}
