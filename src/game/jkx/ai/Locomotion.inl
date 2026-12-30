// Copyright (C) 2026 JKX
#include "Locomotion.h"
#include "../jk3mp/ai/Steering.h"

namespace jkx {
static void QuietGaitAlertJK3SP( jkxNPC &actor, bool crouched, bool running, bool backward ) {
	// NPC_Think issues one movement command per FRAMETIME/2. Don't
	// roll once per rendered frame or wait for a footstep frame command.
	const int odds = QuietGaitOddsJK3SP( crouched, running, backward, actor.team == TEAM_MARINE );
	if ( odds && QuietGaitTickJK3SP( gameLocal.time, gameLocal.msec ) && !jkx::ForceClass( actor, "sand_creature" ) &&
		 !jk2::RandomInteger( gameLocal.random, odds ) ) {
		AddAlertEvent( actor, OutcastActorOrigin( actor ), 16, alertLevel_t::MINOR, alertType_t::SOUND, true );
	}
}

static int RunSpeedJK3MP( const char *type, int run ) {
	const char *const unscaled[] = { "probe",	 "gonk", "r2d2",  "r5d2",	"mark1", "mark2",
									 "protocol", "atst", "mouse", "seeker", "remote" };
	for ( const char *name : unscaled ) {
		if ( !idStr::Icmp( type, name ) ) {
			return run;
		}
	}
	return int( NPCSpeedJK3MP( true, false, run, 0 ) );
}

float GaitSpeed( const idDict &args, bool running, const char *defaultSpeed ) {
	// idAI::Spawn treats script_* as callback names. Only ICARUS writes those
	// overrides after spawn. An explicit SET speed of zero must still win.
	if ( !defaultSpeed ) {
		defaultSpeed = running ? "300" : "90";
	}
	const char *fallback = args.GetString( running ? "runSpeed" : "walkSpeed", defaultSpeed );
	const char *profile	 = args.GetString( running ? "run_speed" : "walk_speed", fallback );
	return Max( 0.0f, args.GetFloat( running ? "script_run_speed" : "script_walk_speed", profile ) );
}

static int ApproachSpeed( idDict &args, int now, int requested, int walk, float distance ) {
	// Preserve the 20 Hz acceleration step on Q4's independent physics
	// clock. Dictionary state travels through the existing entity save.
	int tick	= args.GetInt( "npc_speed_tick", "-1" );
	int current = args.GetInt( "npc_current_speed" );
	if ( tick < 0 || tick > now || now - tick > 100 ) {
		current = 0;
		tick	= now - 50;
	}
	const int  acceleration = args.GetInt( "npc_acceleration", "15" );
	const bool slow			= !args.GetBool( "no_slowdown" );
	while ( now - tick >= 50 ) {
		const int desired = DesiredNPCSpeed( requested, current, distance, slow );
		current			  = AccelerateNPC( current, desired, walk, acceleration );
		tick += 50;
	}
	if ( tick != args.GetInt( "npc_speed_tick", "-1" ) ) {
		args.SetInt( "npc_speed_tick", tick );
		if ( current != args.GetInt( "npc_current_speed" ) ) {
			args.SetInt( "npc_current_speed", current );
		}
	}
	return current;
}

static idVec3 SeekVelocityJK3( const idVec3 &current, const idVec3 &direction, float maximum, float distance,
							   float radius ) {
	// USENEWNAVSYSTEM skips ClientAlterSpeed for Academy SP NPCs.
	// STEER::Seek and DeActivate apply up to 150 units of steering force
	// per NPC frame at unit mass, then cap velocity at the chosen gait.
	idVec3 velocity( current.x, current.y, 0 );
	idVec3 steering = direction * SeekSpeedJK3( maximum, distance, 2 * radius ) - velocity;
	steering.Truncate( 150.0f * gameLocal.msec / 50.0f );
	velocity += steering;
	velocity.Truncate( maximum );
	if ( velocity.LengthSqr( ) < 100.0f ) {
		velocity.Zero( );
	}
	return velocity;
}
}

bool jkxNPC::HasForcedMoveSP( ) const {
	return !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2 && health > 0 &&
		   ( spawnArgs.GetInt( "forced_forwardmove" ) || spawnArgs.GetInt( "forced_rightmove" ) );
}

void jkxNPC::ApplyFlightInputSP( ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET || health <= 0 || gameLocal.msec <= 0 ||
		 ( !HasForcedMoveSP( ) && !spawnArgs.GetInt( "script_lean" ) && !spawnArgs.GetInt( "leanofs" ) ) ) {
		return;
	}
	// Flight and probe drift already supply vertical thrust. Only change the horizontal command.
	const float seconds	 = MS2SEC( gameLocal.msec );
	idVec3		velocity = physicsObj.GetLinearVelocity( );
	idVec3		delta	 = velocity * seconds;
	ApplyScriptInputSP( delta );
	velocity.x = delta.x / seconds;
	velocity.y = delta.y / seconds;
	physicsObj.SetLinearVelocity( velocity );
}

idVec3 jkxNPC::DirectCommandSP( int forward, int right, float speed, bool walking ) const {
	forward			 = jkx::NpcCommandAxisSP( false, forward, spawnArgs.GetInt( "forced_forwardmove" ) );
	right			 = jkx::NpcCommandAxisSP( false, right, spawnArgs.GetInt( "forced_rightmove" ) );
	idVec3 direction = viewAxis[ 0 ] * forward - viewAxis[ 1 ] * right;
	direction.Normalize( );
	const float scale = Max( idMath::Abs( forward ), idMath::Abs( right ) ) / 127.0f;
	return direction * scale * jkx::ScriptCommandSpeed( speed, forward < 0, walking, physicsObj.OnGround( ) );
}

bool jkxNPC::UpdateMoveIntent( idVec3 &delta ) {
	const bool moveDir = UpdateGaitIntent( delta );
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) != jkx::TITLE_UNSET && health > 0 &&
		 move.moveType == MOVETYPE_ANIM && !moveDir ) {
		ApplyScriptInputSP( delta );
		return HasForcedMoveSP( );
	}
	return false;
}

static float ResultSpeedSP( const idPhysics_Monster &physics ) {
	return !physics.IsAtRest( ) && gameLocal.msec > 0 ? ( physics.GetMoveDelta( ).Length( ) / gameLocal.msec ) * 1000.0f
													  : 0.0f;
}

static bool UpdateGaitStallJK3SP( idDict &args, const idPhysics_Monster &physics, bool eligible ) {
	const int  previous = args.GetInt( "gaitStallStart", "-1" );
	const int  since   = eligible ? jkx::GaitStallStartJK3SP( gameLocal.time, previous, ResultSpeedSP( physics ) ) : -1;
	const bool stalled = jkx::GaitStalledJK3SP( gameLocal.time, since, physics.OnGround( ) );
	if ( since != previous ) {
		args.SetInt( "gaitStallStart", since );
	}
	if ( stalled != args.GetBool( "gaitStalled" ) ) {
		args.SetBool( "gaitStalled", stalled );
	}
	return stalled;
}

bool jkxNPC::UpdateGaitIntent( idVec3 &delta ) {
	const bool arena = gameLocal.isMultiplayer;
	const bool campaign = !arena && GetGameTitle( ) == jkx::GAME_JK3;
	// PmoveSingle suppresses a stalled stride after movement. Keep submitting
	// steering even when Legs_Idle no longer supplies a translating clip.
	bool idleStride = false;
	const char *clip	   = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const bool	crouchStride =
		!arena && move.fl.crouching &&
		( !idStr::Cmp( clip, "BOTH_CROUCH1WALK" ) || !idStr::Cmp( clip, "BOTH_CROUCH1WALKBACK" ) );
	bool retreatStride = false;
	if ( campaign ) {
		const bool	wasIdle	 = spawnArgs.GetBool( "gaitStalled" );
		const bool	idle	 = !idStr::Cmpn( clip, "idle", 4 ) || !idStr::Cmpn( clip, "BOTH_STAND", 10 );
		// PM_Footsteps also drops the movement pose while crouched or
		// backing up. Its crouch idle is a held frame, not a walk cycle.
		const bool duckIdle	 = move.fl.crouching && !idStr::Cmp( clip, jkx::HumanoidCrouchClip( false, false, false ) );
		retreatStride = move.idealDirection == MOVEDIR_BACKWARD && jkx::BackwardSaberGaitJK3SP( clip );
		const bool	forward	 = move.moveCommand == MOVE_TO_ENEMY || move.moveCommand == MOVE_TO_ENTITY ||
							   move.moveCommand == MOVE_TO_POSITION || move.moveCommand == MOVE_TO_POSITION_DIRECT;
		const bool eligible = forward && move.fl.moving && move.moveType == MOVETYPE_ANIM && health > 0 &&
							  !aifl.action && !aifl.scripted && !marchHeld && CanMove( ) &&
							  !animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) &&
							  jkx::GaitStallPoseJK3SP( move.fl.allowAnimMove, ForwardGaitAlias( clip ) != NULL,
													   retreatStride, crouchStride, wasIdle, idle, duckIdle );
		UpdateGaitStallJK3SP( spawnArgs, physicsObj, eligible );
		idleStride = eligible && wasIdle && ( idle || duckIdle );
	}
	if ( health <= 0 || ( !move.fl.allowAnimMove && !idleStride ) || !move.fl.moving ||
		 move.moveType != MOVETYPE_ANIM ||
		 ( move.moveCommand != MOVE_TO_ENEMY && move.moveCommand != MOVE_TO_ENTITY &&
		   move.moveCommand != MOVE_TO_POSITION && move.moveCommand != MOVE_TO_POSITION_DIRECT ) ||
		 GetGameTitle( ) == jkx::TITLE_UNSET || ( arena && GetGameTitle( ) != jkx::GAME_JK3 ) ) {
		return false;
	}
	const char *kind   = spawnArgs.GetString( "npc_class" );
	const bool	mine   = !idStr::Icmp( kind, "minemonster" );
	const bool	howler = !idStr::Icmp( kind, "howler" );
	const bool	beast  = !idStr::Icmp( kind, "wampa" ) || !idStr::Icmp( kind, "rancor" );
	if ( !arena ) {
		const idAnimBlend *body		= animator.CurrentAnim( ANIMCHANNEL_ALL );
		const bool		   mineGait = mine && !aifl.scripted && !CinematicOwnsBehavior( ) &&
									  ( !idStr::Icmp( body->AnimFullName( ), "BOTH_RUN1" ) ||
										!idStr::Icmp( body->AnimFullName( ), "BOTH_WALK1" ) );
		if ( marchHeld || ( body->AnimNum( ) && !mineGait ) ) {
			// These monsters already applied their full-body gait in ApplyScriptMoveSpeed.
			if ( ( howler || beast ) && !marchHeld && !aifl.scripted &&
				 delta.ToVec2( ).LengthSqr( ) > VECTOR_EPSILON ) {
				spawnArgs.SetFloat( "lastPathYaw", delta.ToYaw( ) );
			}
			return false;
		}
		// PM_WalkMove supplies travel for in-place crouch cycles in both campaigns.
		if ( !mineGait && !idleStride && !crouchStride && !( retreatStride && !aifl.action && !aifl.scripted ) &&
			 delta.ToVec2( ).LengthSqr( ) <= VECTOR_EPSILON ) {
			// NPC_BSCinematic can watch someone other than the goal. The
			// backwards gait plays in place while the command drives travel.
			if ( !aifl.scripted || !CinematicOrder( ) || !spawnArgs.GetInt( "watch_target_id" ) ||
				 move.idealDirection != MOVEDIR_BACKWARD ) {
				return false;
			}
			if ( idStr::Icmp( clip, "BOTH_WALKBACK1" ) && idStr::Icmp( clip, "BOTH_RUNBACK1" ) &&
				 !( campaign && IsType( jkxJedi::Type ) && jkx::BackwardSaberGaitJK3SP( clip ) ) ) {
				return false;
			}
		}
	}
	const idVec3 origin	   = physicsObj.GetOrigin( );
	idVec3		 direction = move.seekPos - origin;
	direction.z			   = 0;
	if ( direction.Normalize( ) <= VECTOR_EPSILON || ( arena && move.fl.blocked ) ) {
		delta.Zero( );
		return false;
	}
	bool		 moveDir	  = false;
	const bool	 running	  = !move.fl.noRun && ( move.fl.noWalk || move.fl.running );
	const int	 walk		  = int( jkx::GaitSpeed( spawnArgs, false ) );
	const int	 base		  = int( jkx::GaitSpeed( spawnArgs, true ) );
	const bool	 rememberPath = mine || howler || beast;
	const int	 run		  = arena ? jkx::RunSpeedJK3MP( kind, base ) : base;
	const int	 requested	  = running ? run : walk;
	const bool	 ducked = move.fl.crouching &&
						  ( arena || !jk2::InKnockdown( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) );
	const float	 distance	  = ( move.moveDest - origin ).Length( );
	const idMat3 yaw		  = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
	idVec3		 velocity;
	if ( !arena && GetGameTitle( ) == jkx::GAME_JK3 ) {
		velocity = jkx::SeekVelocityJK3( physicsObj.GetLinearVelocity( ), direction, requested, distance, move.range );
		// Academy STEER::DeActivate retains the last nonzero steering heading through a stop.
		if ( rememberPath && velocity.LengthSqr( ) > 0 ) {
			spawnArgs.SetFloat( "lastPathYaw", velocity.ToYaw( ) );
		}
		idVec3 heading = velocity;
		if ( heading.Normalize( ) > 0 ) {
			const bool backward = jkx::MoveCommandByte( heading * yaw[ 0 ] ) < 0;
			if ( backward ) {
				velocity *= 0.75f;
			}
			if ( !idleStride && physicsObj.OnGround( ) && animator.GetJointHandle( "lower_lumbar" ) != INVALID_JOINT ) {
				jkx::QuietGaitAlertJK3SP( *this, ducked, running, backward );
			}
		}
		// STEER::DeActivate writes the speed before PM_WalkMove caps it.
		if ( ducked && physicsObj.OnGround( ) ) {
			velocity *= 0.5f;
		}
	} else {
		// NPC_MoveToGoal saves the route direction before turning or strafing.
		if ( rememberPath ) {
			spawnArgs.SetFloat( "lastPathYaw", direction.ToYaw( ) );
		}
		const bool slide = move.idealDirection != MOVEDIR_FORWARD || ( move.goalEntity && move.goalEntity == leader ) ||
						   ( enemy.ent && move.goalEntity && move.goalEntity->spawnArgs.GetBool( "combat_point" ) );
		const bool enemyGoal = move.moveCommand == MOVE_TO_ENEMY || ( enemy.ent && move.goalEntity == enemy.ent );
		const bool combatMove =
			jkx::CombatMove( slide, enemyGoal, move.goalEntity.GetSpawnId( ), spawnArgs.GetInt( "watch_target_id" ) );
		int speed = requested;
		if ( !combatMove ) {
			const int	current = jkx::ApproachSpeed( spawnArgs, gameLocal.time, requested, walk, distance );
			const float angle	= idMath::Fabs( idMath::AngleNormalize180( move.current_yaw - move.ideal_yaw ) );
			speed				= jkx::TurnSpeedNPC( current, angle, distance );
			direction			= yaw[ 0 ];
			if ( arena && current <= walk ) {
				// MP limits the forward byte, then restores run speed. The
				// combat moveDir path bypasses this byte in PM_WalkMove.
				const float wish = run * ( Min( 64, speed ) / 127.0f );
				velocity		 = direction * jkx::DuckWishSpeed( wish, run, ducked, physicsObj.OnGround( ) );
			} else {
				velocity = direction * jkx::DuckWishSpeed( speed, speed, ducked, physicsObj.OnGround( ) );
			}
		} else {
			// Combat and slide moves retain their exact horizontal direction
			// instead of reconstructing it from quantized command bytes.
			// Outcast PM_WalkMove uses the original moveDir for the wish direction
			// even when ClientThink changed the command byte used for speed.
			moveDir = !arena && physicsObj.OnGround( ) && HasForcedMoveSP( );
			if ( arena && !running ) {
				speed = run;
			} else if ( !arena && running && physicsObj.OnGround( ) &&
						jkx::NpcCommandAxisSP( false, jkx::MoveCommandByte( direction * yaw[ 0 ] ),
											   spawnArgs.GetInt( "forced_forwardmove" ) ) < 0 ) {
				speed = int( speed * 0.75f );
			}
			velocity = direction * jkx::DuckWishSpeed( speed, speed, ducked, physicsObj.OnGround( ) );
		}
	}
	const float vertical = delta.z;
	delta				 = ( arena ? velocity * viewAxis.Transpose( ) : velocity ) * MS2SEC( gameLocal.msec );
	if ( !arena ) {
		delta.z = vertical;
	}
	return moveDir;
}

void jkxNPC::ApplyScriptInputSP( idVec3 &delta ) {
	const int  lean			 = spawnArgs.GetInt( "script_lean" );
	const bool academy		 = GetGameTitle( ) == jkx::GAME_JK3;
	const int  forcedForward = jkx::NpcCommandAxisSP( academy, 0, spawnArgs.GetInt( "forced_forwardmove" ) );
	const int  forcedRight	 = jkx::NpcCommandAxisSP( academy, 0, spawnArgs.GetInt( "forced_rightmove" ) );
	const int  previous		 = spawnArgs.GetInt( "leanofs" );
	const bool debounce		 = spawnArgs.GetInt( "scriptLeanUntil" ) > gameLocal.time;
	if ( !lean && !forcedForward && !forcedRight && !previous && !debounce ) {
		return;
	}
	// NPC_ApplyScriptFlags first supplies Use + strafe. ClientThink then
	// overrides only nonzero forced command bytes, including while idle.
	idVec3		direction( delta.x, delta.y, 0 );
	const float distance = direction.Normalize( );
	int			forward	 = forcedForward ? forcedForward : lean ? 0 : jkx::MoveCommandByte( direction * viewAxis[ 0 ] );
	int right = forcedRight ? forcedRight : lean ? lean * 127 : jkx::MoveCommandByte( -direction * viewAxis[ 1 ] );
	// Academy's release G_OkayToLean returns false and its first-person
	// offset block is disabled. Its strafe survives as ordinary movement.
	if ( GetGameTitle( ) == jkx::GAME_JK2 ) {
		idPlayer  *player = gameLocal.GetLocalPlayer( );
		const bool third =
			pm_thirdPerson.GetBool( ) && ( !player || ( !player->spawnArgs.GetBool( "binoculars_active" ) &&
														!player->spawnArgs.GetBool( "goggles_active" ) &&
														!player->spawnArgs.GetBool( "disruptor_zoom" ) ) );
		const bool leaning = lean && !third && right && !forward;
		if ( gameLocal.time >= spawnArgs.GetInt( "scriptLeanNext" ) && ( leaning || previous ) ) {
			spawnArgs.SetInt( "scriptLeanNext", gameLocal.time + 50 );
			int offset = jkx::LeanOffset( jkx::gameVariant_t::JK2SP, previous, third, lean != 0, right, forward, 0 );
			if ( leaning ) {
				const idVec3 eye  = GetEyePosition( );
				idVec3		 side = -viewAxis[ 1 ];
				side.z			  = offset < 0 ? 0.25f : -0.25f;
				trace_t		   trace;
				const idBounds bounds( idVec3( -8, -8, -4 ), idVec3( 8, 8, 4 ) );
				gameLocal.TraceBounds( this, trace, eye, eye + side * offset, bounds, MASK_PLAYERSOLID, this );
				offset = int( idMath::Floor( offset * trace.fraction ) );
				spawnArgs.SetInt( "scriptLeanUntil", gameLocal.time + 1000 );
			}
			spawnArgs.SetInt( "leanofs", offset );
		}
		if ( leaning || debounce ) {
			right = 0;
		}
	}
	const bool walking = !move.fl.noWalk && ( move.fl.noRun || ( move.fl.moving && !move.fl.running ) );
	// Do not reapply a partial command to last frame's already scaled
	// flight velocity. ClientAlterSpeed starts with the requested speed.
	const float speed = move.moveType == MOVETYPE_FLY ? jkx::GaitSpeed( spawnArgs, !walking )
						: distance && gameLocal.msec  ? distance / MS2SEC( gameLocal.msec )
													  : jkx::GaitSpeed( spawnArgs, true );
	direction = viewAxis[ 0 ] * forward - viewAxis[ 1 ] * right;
	direction.Normalize( );
	const float scale = Max( idMath::Abs( forward ), idMath::Abs( right ) ) / 127.0f;
	const float step  = jkx::ScriptCommandSpeed( speed, forward < 0 && forcedForward, walking, physicsObj.OnGround( ) );
	delta.x			  = direction.x * scale * step * MS2SEC( gameLocal.msec );
	delta.y			  = direction.y * scale * step * MS2SEC( gameLocal.msec );
}
