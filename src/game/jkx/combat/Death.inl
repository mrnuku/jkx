#include "Death.h"
#include "../gamesys/Animation.h"
#include "../weapon/SaberOffense.h"

namespace jkx {
static int DrawDeathPose( int bound ) {
	return jk2::RandomInteger( gameLocal.random, bound );
}

static const char *AvailableDeathPose( idActor &actor, int pose ) {
	const char *name = DeathPoseName( pose );
	return name && actor.GetAnimator( )->GetAnim( name ) ? name : NULL;
}

static idAngles DeathTorsoAngles( idActor &actor ) {
	// CG_Player's renderInfo uses the thoracic bolt's negative Z axis.
	idVec3 origin;
	idMat3 axis;
	const jointHandle_t chest = actor.GetAnimator( )->GetJointHandle( "thoracic" );
	if ( chest != INVALID_JOINT && actor.GetJointWorldTransform( chest, gameLocal.time, origin, axis ) ) {
		return ( -axis[ 2 ] ).ToAngles( ).Normalize180( );
	}
	return ang_zero;
}

static float DeathForwardSpeed( idActor &actor, const idVec3 &velocity ) {
	if ( gameLocal.isMultiplayer && actor.IsType( idPlayer::Type ) ) {
		return static_cast<idPlayer &>( actor ).viewAngles.ToForward( ) * velocity;
	}
	return actor.viewAxis[ 0 ] * velocity;
}

static bool CrouchDeathJK3( const char *clip ) {
	static const char *const crouch[] = {
		"BOTH_SIT1", "BOTH_SIT2", "BOTH_SIT3", "BOTH_CROUCH1", "BOTH_CROUCH1IDLE", "BOTH_CROUCH1WALK", "BOTH_CROUCH1WALKBACK",
		"BOTH_CROUCH2TOSTAND1", "BOTH_CROUCH3", "BOTH_KNEES1", "BOTH_CROUCHATTACKBACK1", "BOTH_ROLL_STAB",
		"BOTH_STAND_TO_KNEEL", "BOTH_KNEEL_TO_STAND", "BOTH_TURNCROUCH1", "BOTH_CROUCH4", "BOTH_KNEES2", "BOTH_KNEES2TO1"
	};
	for ( const char *name : crouch ) {
		if ( !idStr::Icmp( clip, name ) ) {
			return true;
		}
	}
	return false;
}

static bool FlippingDeathJK3( const char *clip, bool campaign ) {
	if ( campaign && !idStr::Icmpn( clip, "BOTH_ALORA_FLIP_", 16 ) ) {
		return true;
	}
	static const char *const extra[] = {
		"BOTH_BUTTERFLY_FL1", "BOTH_BUTTERFLY_FR1", "BOTH_JUMPATTACK6", "BOTH_JUMPATTACK7",
		"BOTH_FORCEWALLRUNFLIP_END", "BOTH_FORCEWALLRUNFLIP_ALT", "BOTH_FLIP_ATTACK7", "BOTH_A7_SOULCAL"
	};
	for ( const char *name : extra ) {
		if ( !idStr::Icmp( clip, name ) ) {
			return true;
		}
	}
	return false;
}

static int RollDeathJK3SP( const char *clip, int remaining ) {
	if ( !idStr::Icmp( clip, "BOTH_GETUP_BROLL_L" ) || !idStr::Icmp( clip, "BOTH_GETUP_BROLL_R" ) ) {
		return DEATH_LYING_UP;
	}
	if ( !idStr::Icmp( clip, "BOTH_GETUP_FROLL_L" ) || !idStr::Icmp( clip, "BOTH_GETUP_FROLL_R" ) ) {
		return DEATH_LYING_DN;
	}
	if ( !idStr::Icmp( clip, "BOTH_GETUP_BROLL_F" ) && remaining > 350 ) {
		return DEATH_FALLING_UP;
	}
	if ( !idStr::Icmp( clip, "BOTH_GETUP_BROLL_B" ) && remaining > 250 ) {
		return remaining > 950 ? DEATH_LYING_UP : DEATH_LAND;
	}
	if ( !idStr::Icmp( clip, "BOTH_GETUP_FROLL_B" ) && remaining <= 1100 && remaining > 250 ) {
		return DEATH_LAND;
	}
	return 0;
}

const char *CheckSpecialDeathAnim( idActor &actor, deathMotion_t *motion ) {
	if ( motion ) {
		*motion = {};
	}
	const gameVariant_t variant = GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant == gameVariant_t::NONE || variant == gameVariant_t::JK2MP ) {
		return NULL;
	}
	idAnimator &animator = *actor.GetAnimator( );
	const idAnimBlend &legs = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const char *clip = legs.AnimFullName( );
	if ( !*clip ) {
		return NULL;
	}
	const bool academy = actor.GetGameTitle( ) == GAME_JK3;
	int remaining = legs.GetEndTime( ) - gameLocal.time;
	int length = NominalAnimLength( animator, legs.AnimNum( ) );
	if ( variant == gameVariant_t::JK3SP ) {
		const int roll = RollDeathJK3SP( clip, remaining );
		if ( roll ) {
			return AvailableDeathPose( actor, roll );
		}
		if ( actor.IsType( idPlayer::Type ) && !idStr::Icmpn( clip, "BOTH_KNOCKDOWN", 14 ) ) {
			length += 4000;
			if ( actor.spawnArgs.GetInt( "staffFallPose" ) == legs.AnimNum( ) ) {
				remaining += 4000;
			}
		}
	}
	const bool roll = !idStr::Icmpn( clip, "BOTH_ROLL_", 10 );
	const bool getupRoll = academy && ( !idStr::Icmpn( clip, "BOTH_GETUP_BROLL_", 17 ) || !idStr::Icmpn( clip, "BOTH_GETUP_FROLL_", 17 ) );
	if ( remaining > 0 && ( ( roll && ( !idStr::Icmp( clip + 10, "F" ) || !idStr::Icmp( clip + 10, "B" ) || !idStr::Icmp( clip + 10, "L" ) || !idStr::Icmp( clip + 10, "R" ) ) ) || getupRoll ) ) {
		return AvailableDeathPose( actor, DEATH_ROLL );
	}
	const bool spin = SpinningSaberAnim( clip );
	if ( ( academy && FlippingDeathJK3( clip, !gameLocal.isMultiplayer ) ) || ( !roll && !spin && SpinFlipOrRollPose( clip ) ) ) {
		return AvailableDeathPose( actor, DEATH_FLIP );
	}
	if ( !gameLocal.isMultiplayer && spin ) {
		const float viewYaw = actor.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( actor ).viewAngles.yaw : actor.viewAxis[ 0 ].ToYaw( );
		const float yaw = idMath::AngleNormalize180( DeathTorsoAngles( actor ).yaw - viewYaw );
		return AvailableDeathPose( actor, idMath::Fabs( yaw ) > 135 ? DEATH_SPIN_BACK : yaw < -60 ? DEATH_SPIN_R : yaw > 60 ? DEATH_SPIN_L : 0 );
	}
	const idVec3 velocity = actor.GetPhysics( )->GetLinearVelocity( );
	const float thrown = DeathForwardSpeed( actor, velocity );
	if ( !idStr::Icmpn( clip, "BOTH_KNOCKDOWN", 14 ) || !idStr::Icmpn( clip, "BOTH_FORCE_GETUP", 16 ) ||
		 !idStr::Icmpn( clip, "BOTH_GETUP", 10 ) || ( variant == gameVariant_t::JK3SP &&
		 ( !idStr::Icmp( clip, "BOTH_PLAYER_PA_3_FLY" ) || !idStr::Icmp( clip, "BOTH_RELEASED" ) || !idStr::Icmp( clip, "BOTH_LK_DL_ST_T_SB_1_L" ) ) ) ) {
		idStr name = clip;
		name.ToUpper( );
		return AvailableDeathPose( actor, KnockdownDeath( name.c_str( ), remaining, length - remaining, thrown, variant ) );
	}
	if ( !gameLocal.isMultiplayer ) {
		if ( InOnGroundAnim( actor ) ) {
			return AvailableDeathPose( actor, DeathTorsoAngles( actor ).pitch < 0 ? DEATH_LYING_UP : DEATH_LYING_DN );
		}
		if ( academy ? CrouchDeathJK3( clip ) : jk2::CrouchPose( clip ) ) {
			const char *pose = AvailableDeathPose( actor, thrown < -200 ? DEATH_BACKWARD1 : DEATH_CROUCHED );
			if ( pose && motion && thrown < -200 && velocity.z > 0 && velocity.z < 100 ) {
				motion->lift = true;
			}
			return pose;
		}
	}
	return NULL;
}

bool FallingDeath( idActor &actor, const char *damageDefName ) {
	if ( gameLocal.isMultiplayer || actor.GetGameTitle( ) == TITLE_UNSET ) {
		return false;
	}
	if ( damageDefName && ( !idStr::Icmp( damageDefName, "damage_fall" ) || !idStr::Icmp( damageDefName, "damage_fall_unprotected" ) ||
							 !idStr::Icmp( damageDefName, "damage_target_fall" ) ) ) {
		return true;
	}
	const char *legs = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const char *torso = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	return !idStr::Icmp( legs, torso ) && ( !idStr::Icmp( legs, "BOTH_FALLDEATH1" ) || !idStr::Icmp( legs, "BOTH_FALLDEATH1INAIR" ) );
}

static int FallImpactPose( idActor &actor ) {
	const idAnimBlend &legs = *actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const char *torso = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	if ( !actor.GetPhysics( )->HasGroundContacts( ) && actor.GetPhysics( )->GetLinearVelocity( ).z < 0 &&
		 idStr::Icmp( legs.AnimFullName( ), "BOTH_FALLDEATH1INAIR" ) && idStr::Icmp( torso, "BOTH_FALLDEATH1INAIR" ) ) {
		return DEATH_INAIR;
	}
	if ( InOnGroundAnim( actor ) ) {
		return DeathTorsoAngles( actor ).pitch < 0 ? DEATH_LYING_UP : DEATH_LYING_DN;
	}
	if ( jk2::InKnockdown( legs, gameLocal.time ) ) {
		return DeathTorsoAngles( actor ).pitch < 0 ? DEATH_FALLING_UP : DEATH_FALLING_DN;
	}
	return DEATH_LAND;
}

static bool TimedDeathThrow( idActor &actor ) {
	if ( actor.IsType( idPlayer::Type ) ) {
		return static_cast<idPhysics_Player *>( static_cast<idPlayer &>( actor ).GetPlayerPhysics( ) )->GetKnockBack( ) > 0;
	}
	return actor.spawnArgs.GetInt( "damageMoveUntil" ) > gameLocal.time || actor.spawnArgs.GetInt( "dodgeMoveUntil" ) > gameLocal.time;
}

const char *PickDeathAnim( idActor &actor, hitLoc_t region, int damage, const char *damageDefName, int cliffFall, const idVec3 *launch,
						  deathMotion_t *motion ) {
	if ( motion ) {
		*motion = {};
	}
	const gameTitle_t title = actor.GetGameTitle( );
	if ( title == TITLE_UNSET ) {
		return NULL;
	}
	const bool academy = title == GAME_JK3;
	const char *name = damageDefName ? damageDefName : "";
	const int maximum = actor.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( actor ).inventory.maxHealth : actor.spawnArgs.GetInt( "health", "100" );
	const idVec3 velocity = launch ? *launch : actor.GetPhysics( )->GetLinearVelocity( );
	int pose = 0;
	if ( gameLocal.isMultiplayer ) {
		pose = RegionalDeathMP( region, damage, maximum, velocity.LengthSqr( ) != 0, !idStr::Icmpn( name, "damage_saber_", 13 ), DrawDeathPose );
	} else if ( FallingDeath( actor, name ) ) {
		pose = FallImpactPose( actor );
	} else if ( !idStr::Icmp( name, "damage_noair" ) || !idStr::Icmp( name, "damage_openq4_drown" ) ||
				!idStr::Icmp( name, "damage_target_electrocute" ) ||
				( !idStr::Icmp( name, "damage_painTrigger" ) && actor.spawnArgs.GetInt( "shockedUntil" ) > gameLocal.time ) ||
				( academy && ( !idStr::Icmp( name, "damage_force_drain" ) || !idStr::Icmp( name, "noghri_gas_damage" ) ) ) ) {
		pose = 17;
	} else {
		// A disintegrating shot and Academy's concussion alt fire own their launch.
		if ( idStr::Icmp( name, "disruptor_alt_damage" ) && ( !academy || idStr::Icmp( name, "concussion_alt_damage" ) ) &&
			 velocity.z > 0 && ( launch || TimedDeathThrow( actor ) ) ) {
			idVec3 direction = velocity;
			const float speed = direction.Normalize( );
			deathMotion_t result;
			const int thrown = ThrownDeathSP( academy, speed, actor.viewAxis[ 0 ] * direction,
											 cliffFall == 2 && AvailableDeathPose( actor, DEATH_CLIFF ), result, DrawDeathPose );
			const char *clip = AvailableDeathPose( actor, thrown );
			if ( clip ) {
				if ( motion ) {
					*motion = result;
					motion->lift = result.lift && velocity.z < 100;
				}
				return clip;
			}
		}
		if ( !idStr::Icmp( name, "damage_force_lightning" ) || !idStr::Icmp( name, "damage_force_grip" ) ) {
			pose = 17;
		} else {
			pose = RegionalDeathSP( academy, region, damage, maximum, DeathForwardSpeed( actor, velocity ), DrawDeathPose );
		}
	}
	const char *clip = AvailableDeathPose( actor, pose );
	if ( !clip && gameLocal.isMultiplayer && !academy ) {
		return AvailableDeathPose( actor, 1 );
	}
	if ( !clip ) {
		const int numbered = NumberedDeath( gameLocal.isMultiplayer, DrawDeathPose,
										  [&actor]( int id ) { return AvailableDeathPose( actor, id ) != NULL; } );
		clip = DeathPoseName( numbered );
	}
	return clip;
}
} // namespace jkx
