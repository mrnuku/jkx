// Copyright (C) 2026 JKX
#include "../jk3sp/weapon/SaberCombat.h"

// Bounds-only movers can carry CONTENTS_BODY. Include those doors in the
// architectural trace without letting a character hide the obstruction behind it.
static void TraceRollPath( idPlayer &player, trace_t &trace, const idVec3 &origin, const idVec3 &end,
						   const idBounds &hull ) {
	const int architecture = CONTENTS_SOLID | CONTENTS_PLAYERCLIP;
	gameLocal.TraceBounds( &player, trace, origin, end, hull, architecture, &player );
	idBounds swept;
	swept.FromBoundsTranslation( hull, origin, mat3_identity, trace.endpos - origin );
	idClipModel *models[ MAX_GENTITIES ];
	const int	 count = gameLocal.ClipModelsTouchingBounds( &player, swept, CONTENTS_BODY, models, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		const idClipModel *clip	  = models[ i ];
		const idEntity	  *entity = clip->GetEntity( );
		if ( !entity || clip->IsRenderModel( ) || ( clip->GetContents( ) & architecture ) ||
			 ( !entity->IsType( idDoor::Type ) && !entity->spawnArgs.GetBool( "breakable_glass" ) ) ) {
			continue;
		}
		const idClipModel bounds{ idTraceModel( hull ) };
		trace_t			  candidate;
		gameLocal.TranslationModel( &player, candidate, origin, end, &bounds, mat3_identity, -1,
									clip->GetCollisionModel( ), clip->GetOrigin( ), clip->GetAxis( ) );
		if ( candidate.fraction < trace.fraction ) {
			trace			  = candidate;
			trace.c.entityNum = entity->entityNumber;
		}
	}
}

// Raven PM_TryRoll. Only the player's selected live enemy bypasses the path preflight.
// Actual movement always collides through idPhysics_Player.
static bool CanRollTo( idPlayer &player, idPhysics_Player &physics, const idAngles &angles, int direction,
					   bool academy ) {
	const idActor *enemy = jkx::PlayerLookEnemy( player );
	if ( enemy && enemy->health > 0 ) {
		return true;
	}
	const idMat3 axis		  = idAngles( 0.0f, angles.yaw, 0.0f ).ToMat3( );
	const idVec3 directions[] = { axis[ 0 ], -axis[ 0 ], axis[ 1 ], -axis[ 1 ] };
	const idVec3 origin		  = physics.GetOrigin( );
	const idVec3 end		  = origin + directions[ direction ] * 192.0f;
	idBounds	 hull		  = physics.GetBounds( );
	hull[ 0 ].z += 18.0f;
	hull[ 1 ].z = hull[ 0 ].z - 18.0f + idPlayer::MovementHullHeight( true );
	trace_t trace;
	TraceRollPath( player, trace, origin, end, hull );
	const bool blocked = trace.fraction < 1.0f;
	idEntity  *hit	   = blocked ? gameLocal.entities[ trace.c.entityNum ] : NULL;
	if ( !blocked ) {
		gameLocal.TraceBounds( &player, trace, end, end + physics.GetGravityNormal( ) * 256.0f, hull, CONTENTS_SOLID,
							   &player );
	}
	const bool floor = !blocked && trace.fraction < 1.0f;
	const bool door	 = hit && hit->IsType( idDoor::Type );
	return jkx::RollPathClear( blocked, door && jkx::EntIsUnlockedDoor( *static_cast<idDoor *>( hit ), academy ),
							   !door && hit && hit->spawnArgs.GetBool( "breakable_glass" ), floor );
}

static bool RunningForRoll( const char *legs, bool academy ) {
	return !idStr::Cmp( legs, "BOTH_FORCEHEAL_START" ) ||
		   jkx::RunningAnim( legs, academy ? jkx::gameVariant_t::JK3SP : jkx::gameVariant_t::JK2SP );
}

static void StartRoll( idDict &args, jkxWeaponSaber *saber, int direction, int length ) {
	// Both games clear the saber move only after accepting the roll.
	if ( saber ) {
		saber->StopSwing( );
	}
	args.SetInt( "roll_direction", direction );
	args.SetInt( "roll_until", gameLocal.time + length );
}

static void PlayRollEventSP( idActor &actor ) {
	// CG_EntityEvent dispatches EV_ROLL on acceptance. The jump voice and
	// body sound have independent channels, even for a landing roll.
	const jkx::gameVariant_t variant = jkx::GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer );
	const jkx::rollSounds_t	 sounds	 = jkx::RollSoundsSP( variant );
	if ( !sounds.body ) {
		return;
	}
	if ( variant == jkx::gameVariant_t::JK3SP ) {
		jkx::PlayAnimationVoice( actor, sounds.voice, 0 );
	} else {
		actor.StartSoundShader( declManager->FindSound( sounds.voice ), SND_CHANNEL_ANY, 0, false, NULL );
	}
	actor.StartSoundShader( declManager->FindSound( sounds.body ), SND_CHANNEL_BODY, 0, false, NULL );
	if ( jkx::LogEnabled( d_animation, 2 ) && g_showFrameCmds.GetBool( ) ) {
		gameLocal.Printf( "JKX_ROLL_EVENT actor=%s voice=%s body=%s\n", actor.GetName( ), sounds.voice, sounds.body );
	}
}

// G_Damage calls G_StartRoll directly when a held blade shears the nose off
// a speeder. The attacker is already swinging, so PM_TryRoll would reject it.
void jkx::StartSpeederRollJK3( idActor &attacker, int side ) {
	if ( GameVariant( attacker.GetGameTitle( ), gameLocal.isMultiplayer ) != gameVariant_t::JK3SP ||
		 ( !attacker.IsType( idPlayer::Type ) && !attacker.IsType( jkxJedi::Type ) ) ) {
		return;
	}
	// UpdateRider supplies a side. Only G_StartRoll draws a random one.
	const bool	right	  = side ? side > 0 : gameLocal.random.RandomInt( 2 ) != 0;
	const int	direction = right ? JK2_MOVE_RIGHT : JK2_MOVE_LEFT;
	idAnimator &animator  = *attacker.GetAnimator( );
	const int	clip	  = animator.GetAnim( jk2RollClips[ direction ] );
	const int	length	  = RollHold( animator.AnimLength( clip ), GetTimeScaleMod( attacker ) );
	if ( length <= 0 ) {
		return;
	}
	if ( attacker.IsType( jkxJedi::Type ) ) {
		if ( !static_cast<jkxJedi &>( attacker ).StartSpeederRollJK3( jk2RollClips[ direction ], length ) ) {
			return;
		}
	} else {
		idPlayer	   &player = static_cast<idPlayer &>( attacker );
		jkxWeaponSaber *saber = player.weapon && player.weapon->IsType( jkxWeaponSaber::Type )
									? static_cast<jkxWeaponSaber *>( player.weapon )
									: NULL;
		StartRoll( player.spawnArgs, saber, direction, length );
	}
	PlayRollEventSP( attacker );
}

static bool TryRoll( idPlayer &player, idPhysics_Player &physics, idAnimator &animator, const usercmd_t &input,
					 const idAngles &angles, idDict &args, jkx::gameVariant_t variant, bool soulCal ) {
	if ( input.forwardmove == 0 && input.rightmove == 0 ) {
		return false;
	}
	const bool				   academy = variant == jkx::gameVariant_t::JK3SP;
	jkxWeaponSaber			  *saber   = player.weapon && player.weapon->IsType( jkxWeaponSaber::Type )
											 ? static_cast<jkxWeaponSaber *>( player.weapon )
											 : NULL;
	const jkx::saberMoveName_t move	   = saber ? saber->HeldMoves( ).Current( ) : jkx::LS_READY;
	const char				  *torso   = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	const char				  *legs	   = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	if ( !jkx::PlayerCanRoll( move, jkx::SpecialAttackForVariant( torso, variant ),
							  jkx::SpinningSaberMovement( legs, academy ), jkx::JumpCameraAllowsFlip( player ),
							  academy && jkx::AcademyAttack( move ), soulCal ) ) {
		return false;
	}
	const int direction = JK2MoveDirection( input );
	const int clip		= animator.GetAnim( jk2RollClips[ direction ] );
	const int length	= jkx::RollHold( animator.AnimLength( clip ), jkx::GetTimeScaleMod( player ) );
	if ( length <= 0 || !CanRollTo( player, physics, angles, direction, academy ) ) {
		return false;
	}
	StartRoll( args, saber, direction, length );
	PlayRollEventSP( player );
	return true;
}
