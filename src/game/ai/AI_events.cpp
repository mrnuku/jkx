



#include "../Game_local.h"
#include "../Target.h"

#include "AI.h"

#ifndef __GAME_PROJECTILE_H__
#include "../Projectile.h"
#endif

#include "AI_Manager.h"
#include "../vehicle/Vehicle.h"
#include "../spawner.h"


#define idAI_EVENT( eventname, inparms, outparm)					\
	const idEventDef AI_##eventname( #eventname, inparms, outparm);	\
	void idAI::Event_##eventname


/***********************************************************************

	AI Events

***********************************************************************/

// Get / Set
const idEventDef AI_GetLeader						( "getLeader", NULL, 'e' );
const idEventDef AI_SetLeader						( "setLeader", "E" );
const idEventDef AI_GetEnemy						( "getEnemy", NULL, 'e' );
const idEventDef AI_SetEnemy						( "setEnemy", "E" );
const idEventDef AI_SetHealth						( "setHealth", "f" );
const idEventDef AI_SetTalkState					( "setTalkState", "d" );
const idEventDef AI_ResetTalkCount					( "resetTalkCount" );
const idEventDef AI_SetScript						( "setScript", "ss" );
const idEventDef AI_SetMoveSpeed					( "setMoveSpeed", "d" );
const idEventDef AI_SetPassivePrefix				( "setPassivePrefix", "s" );

// Enable / Disable
const idEventDef AI_EnableClip						( "enableClip" );
const idEventDef AI_DisableClip						( "disableClip" );
const idEventDef AI_EnableGravity					( "enableGravity" );
const idEventDef AI_DisableGravity					( "disableGravity" );
const idEventDef AI_EnableAFPush					( "enableAFPush" );
const idEventDef AI_DisableAFPush					( "disableAFPush" );
const idEventDef AI_EnableDamage					( "enableDamage" );
const idEventDef AI_DisableDamage					( "disableDamage" );
const idEventDef AI_EnableTarget					( "enableTarget" );
const idEventDef AI_DisableTarget					( "disableTarget" );
const idEventDef AI_EnableMovement					( "enableMovement" );
const idEventDef AI_DisableMovement					( "disableMovement" );
const idEventDef AI_TakeDamage						( "takeDamage", "f" );
const idEventDef AI_SetUndying						( "setUndying", "f" );
const idEventDef AI_EnableAutoBlink					( "enableAutoBlink" );
const idEventDef AI_DisableAutoBlink				( "disableAutoBlink" );

// Scripted Sequences
const idEventDef AI_ScriptedMove					( "scriptedMove", "efd" );
const idEventDef AI_ScriptedFace					( "scriptedFace", "ed" );
const idEventDef AI_ScriptedAnim					( "scriptedAnim", "sddd" );
const idEventDef AI_ScriptedPlaybackMove			( "scriptedPlaybackMove", "sdd" );
const idEventDef AI_ScriptedPlaybackAim				( "scriptedPlaybackAim", "sdd" );
const idEventDef AI_ScriptedAction					( "scriptedAction", "ed" );
const idEventDef AI_ScriptedDone					( "scriptedDone", NULL, 'd' );
const idEventDef AI_ScriptedStop					( "scriptedStop" );
const idEventDef AI_ScriptedJumpDown				( "scriptedJumpDown", "f" );

// Misc
static const idEventDef AI_HoldAnim( "jkxHoldAnim", NULL, 'd' );
static const idEventDef AI_HoldUpperAnim( "jkxHoldUpperAnim", NULL, 'd' );
static const idEventDef AI_PlayUpperAnim( "jkxPlayUpperAnim", "s", 'd' );
static const idEventDef AI_PlayBodyAnim( "playBodyAnim", "s", 'd' );
static const idEventDef AI_LookTarget( "jkxLookTarget", "s", 'd' );
static const idEventDef AI_SetNamedEnemy( "setNamedEnemy", "s", 'd' );
static const idEventDef AI_ViewTarget( "jkxViewTarget", "s", 'd' );
static const idEventDef AI_WatchTarget( "jkxWatchTarget", "s", 'd' );
static const idEventDef AI_SetNamedLeader( "setNamedLeader", "s", 'd' );
const idEventDef AI_LookAt							( "lookAt", "E" );
const idEventDef AI_Attack							( "attack", "ss" );
static const idEventDef AI_ScriptedE11Shot( "<jkxScriptedE11Shot>", "s" );
static const idEventDef AI_CombatE11Shot( "<jkxCombatE11Shot>", "sd" );
static const idEventDef AI_WeaponChargeFire( "<weaponChargeFire>", "ssd" );
const idEventDef AI_LockEnemyOrigin					( "lockEnemyOrigin" );
const idEventDef AI_StopThinking					( "stopThinking" );
const idEventDef AI_JumpFrame						( "<jumpframe>" );
const idEventDef AI_RealKill						( "<kill>" );
const idEventDef AI_Kill							( "kill" );
const idEventDef AI_RemoveUpdateSpawner				( "removeUpdateSpawner" );
const idEventDef AI_AllowHiddenMovement				( "allowHiddenMovement", "d" );
const idEventDef AI_Speak							( "speak", "s" );
const idEventDef AI_SpeakRandom						( "speakRandom", "s" );
const idEventDef AI_IsSpeaking						( "isSpeaking", NULL, 'f' );
const idEventDef AI_IsTethered						( "isTethered", NULL, 'f' );
const idEventDef AI_IsWithinTether					( "isWithinTether", NULL, 'f' );
const idEventDef AI_LaunchMissile					( "launchMissile", "vv", 'e' );
const idEventDef AI_AttackMelee						( "attackMelee", "s", 'd' );
const idEventDef AI_DirectDamage					( "directDamage", "es" );
const idEventDef AI_RadiusDamageFromJoint			( "radiusDamageFromJoint", "ss" );
const idEventDef AI_MeleeAttackToJoint				( "meleeAttackToJoint", "ss", 'd' );
const idEventDef AI_CanBecomeSolid					( "canBecomeSolid", NULL, 'f' );
const idEventDef AI_BecomeSolid						( "becomeSolid" );
const idEventDef AI_BecomeRagdoll					( "becomeRagdoll", NULL, 'd' );
const idEventDef AI_BecomePassive					( "becomePassive", "d" );
const idEventDef AI_BecomeAggressive				( "becomeAggressive" );
const idEventDef AI_StopRagdoll						( "stopRagdoll" );
const idEventDef AI_FaceEnemy						( "faceEnemy" );
const idEventDef AI_FaceEntity						( "faceEntity", "E" );

//jshepard
const idEventDef AI_FindEnemy						( "findEnemy", "f", 'e');

void idAI::Event_Activate( idEntity *activator )											{ Activate( activator );}
void idAI::Event_Touch( idEntity *other, trace_t *trace )									{ OnTouch( other, trace ); }
void idAI::Event_SetEnemy( idEntity *ent )													{ if ( !ent ) ClearEnemy(); else SetEnemy( ent );}
void idAI::Event_DirectDamage( idEntity *damageTarget, const char *damageDefName )			{ DirectDamage( damageDefName, damageTarget ); }
void idAI::Event_RadiusDamageFromJoint( const char *jointname, const char *damageDefName )	{ RadiusDamageFromJoint( jointname, damageDefName ); }
void idAI::Event_CanBecomeSolid( void )														{ idThread::ReturnFloat( CanBecomeSolid() ); }
void idAI::Event_BecomeSolid( void )														{ BecomeSolid(); }
void idAI::Event_BecomeNonSolid( void )														{ BecomeNonSolid(); }
void idAI::Event_BecomeRagdoll( void )														{ idThread::ReturnInt( StartRagdoll() ); }
void idAI::Event_StopRagdoll( void )														{ StopRagdoll(); SetPhysics( &physicsObj ); }
void idAI::Event_SetHealth( float newHealth )												{ health = newHealth; fl.takedamage = true; if( health > 0 ) aifl.dead = false; else aifl.dead = true; }
void idAI::Event_FaceEnemy( void )															{ FaceEnemy(); }
void idAI::Event_FaceEntity( idEntity *ent )												{ FaceEntity( ent ); }
void idAI::Event_SetTalkState( int state )													{ SetTalkState ( (talkState_t)state );  }
// Quake 4: The Awakening scripts restart an NPC's conversation from its first line.
void idAI::Event_ResetTalkCount( void )														{ talkMessage = TALKMSG_NONE; SetTalkState( TALK_OK ); }
void idAI::Event_Speak( const char *speechDecl )											{ Speak( speechDecl ); }
void idAI::Event_SpeakRandom( const char *speechDecl )										{ Speak( speechDecl, true ); }
void idAI::Event_GetLeader( void )															{ idThread::ReturnEntity( leader ); }
void idAI::Event_SetLeader( idEntity* ent )													{ SetLeader ( ent ); }
void idAI::Event_GetEnemy( void )															{ idThread::ReturnEntity( enemy.ent ); }
void idAI::Event_TakeDamage( float takeDamage )												{ fl.takedamage = ( takeDamage ) ? true : false; }
void idAI::Event_SetUndying( float setUndying )												{ aifl.undying = ( setUndying ) ? true : false; }


void idAI::Event_IsSpeaking ( void )														{ idThread::ReturnFloat ( IsSpeaking ( ) ); }
void idAI::Event_IsTethered ( void )														{ idThread::ReturnFloat ( IsTethered ( ) ); }
void idAI::Event_IsWithinTether ( void )													{ idThread::ReturnFloat ( IsWithinTether ( ) ); }
void idAI::Event_IsMoving ( void )															{ idThread::ReturnFloat ( move.fl.moving  ); }

CLASS_DECLARATION( idActor, idAI )
	EVENT( EV_Activate,							idAI::Event_Activate )
	EVENT( EV_Touch,							idAI::Event_Touch )
	
	// Enable / Disable
	EVENT( AI_EnableClip,						idAI::Event_EnableClip )
	EVENT( AI_DisableClip,						idAI::Event_DisableClip )
	EVENT( AI_EnableGravity,					idAI::Event_EnableGravity )
	EVENT( AI_DisableGravity,					idAI::Event_DisableGravity )
	EVENT( AI_EnableAFPush,						idAI::Event_EnableAFPush )
	EVENT( AI_DisableAFPush,					idAI::Event_DisableAFPush )
	EVENT( AI_EnableDamage,						idAI::Event_EnableDamage )
	EVENT( AI_DisableDamage,					idAI::Event_DisableDamage )
	EVENT( AI_EnablePain,						idAI::Event_EnablePain )
	EVENT( AI_DisablePain,						idAI::Event_DisablePain )
	EVENT( AI_EnableTarget,						idAI::Event_EnableTarget )
	EVENT( AI_DisableTarget,					idAI::Event_DisableTarget )
	EVENT( AI_TakeDamage,						idAI::Event_TakeDamage )
	EVENT( AI_SetUndying,						idAI::Event_SetUndying )
	EVENT( AI_EnableAutoBlink,					idAI::Event_EnableAutoBlink )
	EVENT( AI_DisableAutoBlink,					idAI::Event_DisableAutoBlink )

	// Scripted sequences
	EVENT( AI_StartNavGoal, idAI::Event_StartNavGoal )
	EVENT( AI_SetActor, idAI::Event_SetActor )
	EVENT( AI_LookTarget, idAI::Event_LookTarget )
	EVENT( AI_SetNamedEnemy, idAI::Event_SetNamedEnemy )
	EVENT( EV_SetUseScript, idAI::Event_SetUseScript )
	EVENT( AI_ViewTarget, idAI::Event_ViewTarget )
	EVENT( AI_WatchTarget, idAI::Event_WatchTarget )
	EVENT( AI_SetNamedLeader, idAI::Event_SetNamedLeader )
	EVENT( AI_PlayBodyAnim, idAI::Event_PlayBodyAnim )
	EVENT( AI_PlayUpperAnim, idAI::Event_PlayUpperAnim )
	EVENT( AI_HoldAnim, idAI::Event_HoldAnim )
	EVENT( AI_HoldUpperAnim, idAI::Event_HoldUpperAnim )
	EVENT( AI_NavGoalStatus, idAI::Event_NavGoalStatus )
	EVENT( AI_ScriptedMove,						idAI::Event_ScriptedMove )
	EVENT( AI_ScriptedFace,						idAI::Event_ScriptedFace )
	EVENT( AI_ScriptedAnim,						idAI::Event_ScriptedAnim )
	EVENT( AI_ScriptedAction,					idAI::Event_ScriptedAction )
	EVENT( AI_ScriptedPlaybackMove,				idAI::Event_ScriptedPlaybackMove )
	EVENT( AI_ScriptedPlaybackAim,				idAI::Event_ScriptedPlaybackAim )
	EVENT( AI_ScriptedDone,						idAI::Event_ScriptedDone )
	EVENT( AI_ScriptedStop,						idAI::Event_ScriptedStop )
	EVENT( AI_ScriptedJumpDown,					idAI::Event_ScriptedJumpDown )

	// Get / Set 
	EVENT( AI_SetTalkState,						idAI::Event_SetTalkState )
	EVENT( AI_ResetTalkCount,					idAI::Event_ResetTalkCount )
	EVENT( AI_SetLeader,						idAI::Event_SetLeader )
	EVENT( AI_GetLeader,						idAI::Event_GetLeader )
	EVENT( AI_SetEnemy,							idAI::Event_SetEnemy )
	EVENT( AI_GetEnemy,							idAI::Event_GetEnemy )
	EVENT( EV_GetAngles,						idAI::Event_GetAngles )
	EVENT( EV_SetAngles,						idAI::Event_SetAngles )
	EVENT( AI_SetScript,						idAI::Event_SetScript )
	EVENT( AI_SetMoveSpeed,						idAI::Event_SetMoveSpeed )
	EVENT( AI_SetPassivePrefix,					idAI::Event_SetPassivePrefix )
	
	// Misc
	EVENT( AI_Attack,							idAI::Event_Attack )
	EVENT( AI_ScriptedE11Shot, idAI::Event_ScriptedE11Shot )
	EVENT( AI_CombatE11Shot, idAI::Event_CombatE11Shot )
	EVENT( AI_WeaponChargeFire, idAI::Event_WeaponChargeFire )
	EVENT( AI_AttackMelee,						idAI::Event_AttackMelee )

	EVENT( AI_LookAt,							idAI::Event_LookAt )
	EVENT( AI_DirectDamage,						idAI::Event_DirectDamage )
	EVENT( AI_RadiusDamageFromJoint,			idAI::Event_RadiusDamageFromJoint )
	EVENT( AI_CanBecomeSolid,					idAI::Event_CanBecomeSolid )
	EVENT( AI_BecomeSolid,						idAI::Event_BecomeSolid )
	EVENT( EV_BecomeNonSolid,					idAI::Event_BecomeNonSolid )
	EVENT( AI_BecomeRagdoll,					idAI::Event_BecomeRagdoll )
	EVENT( AI_BecomePassive,					idAI::Event_BecomePassive )
	EVENT( AI_BecomeAggressive,					idAI::Event_BecomeAggressive )
	EVENT( AI_StopRagdoll,						idAI::Event_StopRagdoll )
	EVENT( AI_SetHealth,						idAI::Event_SetHealth )
	EVENT( AI_FaceEnemy,						idAI::Event_FaceEnemy )
	EVENT( AI_FaceEntity,						idAI::Event_FaceEntity )
	EVENT( AI_StopThinking,						idAI::Event_StopThinking )
	EVENT( AI_LockEnemyOrigin,					idAI::Event_LockEnemyOrigin )
	EVENT( AI_JumpFrame,						idAI::Event_JumpFrame )
	EVENT( AI_RealKill,							idAI::Event_RealKill )
	EVENT( AI_Kill,								idAI::Event_Kill )
	EVENT( AI_RemoveUpdateSpawner,				idAI::Event_RemoveUpdateSpawner )
	EVENT( AI_AllowHiddenMovement,				idAI::Event_AllowHiddenMovement )
	EVENT( AI_Speak,							idAI::Event_Speak )
	EVENT( AI_SpeakRandom,						idAI::Event_SpeakRandom )
	EVENT( AI_IsSpeaking,						idAI::Event_IsSpeaking )
	EVENT( AI_IsTethered,						idAI::Event_IsTethered )
	EVENT( AI_IsWithinTether,					idAI::Event_IsWithinTether )
	EVENT( EV_IsMoving,							idAI::Event_IsMoving )
	EVENT( AI_TakeDamage,						idAI::Event_TakeDamage )
	EVENT( AI_FindEnemy,						idAI::Event_FindEnemy )
	EVENT( EV_SetKey,							idAI::Event_SetKey )
	// RAVEN BEGIN
	// twhitaker: needed this for difficulty settings
	EVENT( EV_PostSpawn,						idAI::Event_PostSpawn )
	// RAVEN END
END_CLASS

/*
=====================
idAI::Event_PredictEnemyPos
=====================
*/
void idAI::Event_PredictEnemyPos( float time ) {
	predictedPath_t path;
	idEntity*		enemyEnt = enemy.ent;

	// if no enemy set
	if ( !enemyEnt ) {
		idThread::ReturnVector( physicsObj.GetOrigin() );
		return;
	}

	// predict the enemy movement
	idAI::PredictPath( enemyEnt, aas, enemy.lastKnownPosition, enemyEnt->GetPhysics()->GetLinearVelocity(), SEC2MS( time ), SEC2MS( time ), ( move.moveType == MOVETYPE_FLY ) ? SE_BLOCKED : ( SE_BLOCKED | SE_ENTER_LEDGE_AREA ), path );

	idThread::ReturnVector( path.endPos );
}

/*
=====================
idAI::Event_TestAnimMoveTowardEnemy
=====================
*/
void idAI::Event_TestAnimMoveTowardEnemy( const char *animname ) {
	int				anim;
	predictedPath_t path;
	idVec3			moveVec;
	float			yaw;
	idVec3			delta;
	idEntity		*enemyEnt;
	
	enemyEnt = enemy.ent;
	if ( !enemyEnt ) {
		idThread::ReturnInt( false );
		return;
	}

	anim = GetAnim( ANIMCHANNEL_LEGS, animname );
	if ( !anim ) {
		gameLocal.DWarning( "missing '%s' animation on '%s' (%s)", animname, name.c_str(), GetEntityDefName() );
		idThread::ReturnInt( false );
		return;
	}

	delta = enemyEnt->GetPhysics()->GetOrigin() - physicsObj.GetOrigin();
    yaw = delta.ToYaw();

	moveVec = animator.TotalMovementDelta( anim ) * idAngles( 0.0f, yaw, 0.0f ).ToMat3() * physicsObj.GetGravityAxis();
	idAI::PredictPath( this, aas, physicsObj.GetOrigin(), moveVec, 1000, 1000, ( move.moveType == MOVETYPE_FLY ) ? SE_BLOCKED : ( SE_ENTER_OBSTACLE | SE_BLOCKED | SE_ENTER_LEDGE_AREA ), path );

	if ( DebugFilter(ai_debugMove) ) {
		gameRenderWorld->DebugLine( colorGreen, physicsObj.GetOrigin(), physicsObj.GetOrigin() + moveVec, gameLocal.msec );
		gameRenderWorld->DebugBounds( path.endEvent == 0 ? colorYellow : colorRed, physicsObj.GetBounds(), physicsObj.GetOrigin() + moveVec, gameLocal.msec );
	}

	idThread::ReturnInt( path.endEvent == 0 );
}

/*
=====================
idAI::Event_TestAnimMove
=====================
*/
void idAI::Event_TestAnimMove( const char *animname ) {
	int				anim;
	predictedPath_t path;
	idVec3			moveVec;
	int				animLen;

	anim = GetAnim( ANIMCHANNEL_LEGS, animname );
	if ( !anim ) {
		gameLocal.DWarning( "missing '%s' animation on '%s' (%s)", animname, name.c_str(), GetEntityDefName() );
		idThread::ReturnInt( false );
		return;
	}

	moveVec = animator.TotalMovementDelta( anim ) * idAngles( 0.0f, move.ideal_yaw, 0.0f ).ToMat3() * physicsObj.GetGravityAxis();
	animLen = animator.AnimLength( anim );
	idAI::PredictPath( this, aas, physicsObj.GetOrigin(), moveVec, 1000, 1000, ( move.moveType == MOVETYPE_FLY ) ? SE_BLOCKED : ( SE_ENTER_OBSTACLE | SE_BLOCKED | SE_ENTER_LEDGE_AREA ), path );

	if (  DebugFilter(ai_debugMove) ) {
		gameRenderWorld->DebugLine( colorGreen, physicsObj.GetOrigin(), physicsObj.GetOrigin() + moveVec, gameLocal.msec );
		gameRenderWorld->DebugBounds( path.endEvent == 0 ? colorYellow : colorRed, physicsObj.GetBounds(), physicsObj.GetOrigin() + moveVec, gameLocal.msec );
	}

	idThread::ReturnInt( path.endEvent == 0 );
}

/*
=====================
idAI::Event_TestMoveToPosition
=====================
*/
void idAI::Event_TestMoveToPosition( const idVec3 &position ) {
	predictedPath_t path;

	idAI::PredictPath( this, aas, physicsObj.GetOrigin(), position - physicsObj.GetOrigin(), 1000, 1000, ( move.moveType == MOVETYPE_FLY ) ? SE_BLOCKED : ( SE_ENTER_OBSTACLE | SE_BLOCKED | SE_ENTER_LEDGE_AREA ), path );

	if ( DebugFilter(ai_debugMove) ) {
		gameRenderWorld->DebugLine( colorGreen, physicsObj.GetOrigin(), position, gameLocal.msec );
 		gameRenderWorld->DebugBounds( colorYellow, physicsObj.GetBounds(), position, gameLocal.msec );
		if ( path.endEvent ) {
			gameRenderWorld->DebugBounds( colorRed, physicsObj.GetBounds(), path.endPos, gameLocal.msec );
		}
	}

	idThread::ReturnInt( path.endEvent == 0 );
}

/*
=====================
idAI::Event_TestMeleeAttack
=====================
*/
void idAI::Event_TestMeleeAttack( void ) {
	bool result = TestMelee();
	idThread::ReturnInt( result );
}

/*
=====================
idAI::Event_TestAnimAttack
=====================
*/
void idAI::Event_TestAnimAttack( const char *animname ) {
	int				anim;
	predictedPath_t path;

	anim = GetAnim( ANIMCHANNEL_LEGS, animname );
	if ( !anim ) {
		gameLocal.DWarning( "missing '%s' animation on '%s' (%s)", animname, name.c_str(), GetEntityDefName() );
		idThread::ReturnInt( false );
		return;
	}

	idAI::PredictPath( this, aas, physicsObj.GetOrigin(), animator.TotalMovementDelta( anim ), 1000, 1000, ( move.moveType == MOVETYPE_FLY ) ? SE_BLOCKED : ( SE_ENTER_OBSTACLE | SE_BLOCKED | SE_ENTER_LEDGE_AREA ), path );

	idThread::ReturnInt( path.blockingEntity && ( path.blockingEntity == enemy.ent ) );
}

/*
=====================
idAI::Event_LockEnemyOrigin
=====================
*/
void idAI::Event_LockEnemyOrigin ( void ) {
	enemy.fl.lockOrigin = true;
}

/*
=====================
idAI::Event_StopThinking
=====================
*/
void idAI::Event_StopThinking( void ) {
	BecomeInactive( TH_THINK );
	idThread *thread = idThread::CurrentThread();
	if ( thread ) {
		thread->DoneProcessing();
	}
}

/*
=====================
idAI::Event_JumpFrame
=====================
*/
void idAI::Event_JumpFrame( void ) {
	aifl.jump = true;
}

/*
=====================
idAI::Event_EnableClip
=====================
*/
void idAI::Event_EnableClip( void ) {
	physicsObj.SetClipMask( MASK_MONSTERSOLID );
	Event_EnableGravity ( );
}

/*
=====================
idAI::Event_DisableClip
=====================
*/
void idAI::Event_DisableClip( void ) {
	physicsObj.SetClipMask( 0 );
	Event_DisableGravity ( );
}

/*
=====================
idAI::Event_EnableGravity
=====================
*/
void idAI::Event_EnableGravity( void ) {
	OverrideFlag ( AIFLAGOVERRIDE_NOGRAVITY, false );
}

/*
=====================
idAI::Event_DisableGravity
=====================
*/
void idAI::Event_DisableGravity( void ) {
	OverrideFlag ( AIFLAGOVERRIDE_NOGRAVITY, true );
}

/*
=====================
idAI::Event_EnableAFPush
=====================
*/
void idAI::Event_EnableAFPush( void ) {
	move.fl.allowPushMovables = true;
}

/*
=====================
idAI::Event_DisableAFPush
=====================
*/
void idAI::Event_DisableAFPush( void ) {
	move.fl.allowPushMovables = false;
}

/*
=====================
idAI::Event_EnableDamage
=====================
*/
void idAI::Event_EnableDamage ( void ) { 
	OverrideFlag ( AIFLAGOVERRIDE_DAMAGE, true );
}

/*
=====================
idAI::Event_DisableDamage
=====================
*/
void idAI::Event_DisableDamage ( void ) { 
	OverrideFlag ( AIFLAGOVERRIDE_DAMAGE, false );
}

/*
===============
idAI::Event_DisablePain
===============
*/
void idAI::Event_DisablePain( void ) {
	OverrideFlag ( AIFLAGOVERRIDE_DISABLEPAIN, true );
}

/*
===============
idAI::Event_EnablePain
===============
*/
void idAI::Event_EnablePain( void ) {
	OverrideFlag ( AIFLAGOVERRIDE_DISABLEPAIN, false );
}

/*
===============
idAI::Event_EnableTarget
===============
*/
void idAI::Event_EnableTarget ( void ) {
	fl.notarget = false;
}

/*
===============
idAI::Event_DisableTarget
===============
*/
void idAI::Event_DisableTarget ( void ) {
	fl.notarget = true;
}


/*
=====================
idAI::Event_EnableAutoBlink
=====================
*/
void idAI::Event_EnableAutoBlink( void ) {
	fl.allowAutoBlink = true;
}

/*
=====================
idAI::Event_DisableAutoBlink
=====================
*/
void idAI::Event_DisableAutoBlink( void ) {
	fl.allowAutoBlink = false;
}

/*
=====================
idAI::Event_BecomeAggressive
=====================
*/
void idAI::Event_BecomeAggressive ( void ) {
	combat.fl.ignoreEnemies = false;
	combat.fl.aware = true;
	ForceTacticalUpdate ( );
}

/*
=====================
idAI::Event_BecomePassive
=====================
*/
void idAI::Event_BecomePassive ( int ignoreEnemies ) {
	combat.fl.ignoreEnemies = (ignoreEnemies != 0);
	combat.fl.aware = false;
	SetEnemy ( NULL );
	ForceTacticalUpdate ( );
}

/*
=====================
idAI::Event_LookAt
=====================
*/
void idAI::Event_LookAt	( idEntity* lookAt ) {
	lookTarget = lookAt;
}

/*
=====================
idAI::LookAtEntity
=====================
*/
void idAI::LookAtEntity( idEntity *ent, float duration ) {
	if ( ent == this ) {
		ent = NULL;
	}

	if ( ( ent != focusEntity.GetEntity() ) || ( focusTime < gameLocal.time ) ) {
		focusEntity	= ent;
		alignHeadTime = gameLocal.time;
		forceAlignHeadTime = gameLocal.time + SEC2MS( 1 );
		blink_time = 0;
	}

	focusTime = gameLocal.time + SEC2MS( duration );
}

/*
================
idAI::Event_ThrowMoveable
================
*/
void idAI::Event_ThrowMoveable( void ) {
	idEntity *ent;
	idEntity *moveable = NULL;

	for ( ent = GetNextTeamEntity(); ent != NULL; ent = ent->GetNextTeamEntity() ) {
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( ent->GetBindMaster() == this && ent->IsType( idMoveable::GetClassType() ) ) {
// RAVEN END
			moveable = ent;
			break;
		}
	}
	if ( moveable ) {
		moveable->Unbind();
		moveable->PostEventMS( &EV_SetOwner, 200, NULL );
	}
}

/*
================
idAI::Event_ThrowAF
================
*/
void idAI::Event_ThrowAF( void ) {
	idEntity *ent;
	idEntity *af = NULL;

	for ( ent = GetNextTeamEntity(); ent != NULL; ent = ent->GetNextTeamEntity() ) {
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( ent->GetBindMaster() == this && ent->IsType( idAFEntity_Base::GetClassType() ) ) {
// RAVEN END
			af = ent;
			break;
		}
	}
	if ( af ) {
		af->Unbind();
		af->PostEventMS( &EV_SetOwner, 200, NULL );
	}
}

/*
================
idAI::Event_SetAngles
================
*/
void idAI::Event_SetAngles( idAngles const &ang ) {
	move.current_yaw = ang.yaw;
	viewAxis = idAngles( 0, move.current_yaw, 0 ).ToMat3();
}

/*
================
idAI::Event_GetAngles
================
*/
void idAI::Event_GetAngles( void ) {
	idThread::ReturnVector( idVec3( 0.0f, move.current_yaw, 0.0f ) );
}

/*
================
idAI::Event_RealKill
================
*/
void idAI::Event_RealKill( void ) {
	health = 0;

	if ( af.IsLoaded() ) {
		// clear impacts
		af.Rest();

		// physics is turned off by calling af.Rest()
		BecomeActive( TH_PHYSICS );
	}

	Killed( this, this, 0, vec3_zero, INVALID_JOINT );
}

/*
================
idAI::Event_Kill
================
*/
void idAI::Event_Kill( void ) {
	PostEventMS( &AI_RealKill, 0 );
}

/*
================
idAI::Event_RemoveUpdateSpawner
================
*/
void idAI::Event_RemoveUpdateSpawner( void ) {
	// Detach from any spawners
	if( GetSpawner() ) {
		GetSpawner()->Detach( this );
		SetSpawner( NULL );
	}

	PostEventMS( &EV_Remove, 0 );
}
/*
=====================
idAI::Event_FindActorsInBounds
=====================
*/
void idAI::Event_FindActorsInBounds( const idVec3 &mins, const idVec3 &maxs ) {
	idEntity *	ent;
	idEntity *	entityList[ MAX_GENTITIES ];
	int			numListedEntities;
	int			i;

// RAVEN BEGIN
// ddynerman: multiple clip worlds
	numListedEntities = gameLocal.EntitiesTouchingBounds( this, idBounds( mins, maxs ), CONTENTS_BODY, entityList, MAX_GENTITIES );
// RAVEN END
	for( i = 0; i < numListedEntities; i++ ) {
		ent = entityList[ i ];
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( ent != this && !ent->IsHidden() && ( ent->health > 0 ) && ent->IsType( idActor::GetClassType() ) ) {
// RAVEN END
			idThread::ReturnEntity( ent );
			return;
		}
	}

	idThread::ReturnEntity( NULL );
}

/*
=====================
idAI::Event_ClosestReachableEnemyOfEntity
=====================
*/
void idAI::Event_ClosestReachableEnemyOfEntity( idEntity *team_mate ) {
	idActor *actor;
	idActor *ent;
	idActor	*bestEnt;
	float	bestDistSquared;
	float	distSquared;
	idVec3	delta;
	int		areaNum;
	int		enemyAreaNum;
	aasPath_t path;
	
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
	if ( !team_mate->IsType( idActor::GetClassType() ) ) {
// RAVEN END
		gameLocal.Error( "Entity '%s' is not an AI character or player", team_mate->GetName() );
	}

	actor = static_cast<idActor *>( team_mate );

	const idVec3 &origin = physicsObj.GetOrigin();
	areaNum = PointReachableAreaNum( origin );

	bestDistSquared = idMath::INFINITY;
	bestEnt = NULL;
	for( ent = actor->enemyList.Next(); ent != NULL; ent = ent->enemyNode.Next() ) {
		if ( ent->fl.hidden ) {
			continue;
		}
		delta = ent->GetPhysics()->GetOrigin() - origin;
		distSquared = delta.LengthSqr();
		if ( distSquared < bestDistSquared ) {
			const idVec3 &enemyPos = ent->GetPhysics()->GetOrigin();
			enemyAreaNum = PointReachableAreaNum( enemyPos );
			if ( ( areaNum != 0 ) && PathToGoal( path, areaNum, origin, enemyAreaNum, enemyPos ) ) {
				bestEnt = ent;
				bestDistSquared = distSquared;
			}
		}
	}

	idThread::ReturnEntity( bestEnt );
}

/*
=====================
idAI::Event_EntityInAttackCone
=====================
*/
void idAI::Event_EntityInAttackCone( idEntity *ent ) {
	float	attack_cone;
	idVec3	delta;
	float	yaw;
	float	relYaw;
	
	if ( !ent ) {
		idThread::ReturnInt( false );
		return;
	}

	delta = ent->GetPhysics()->GetOrigin() - GetEyePosition();

	// get our gravity normal
	const idVec3 &gravityDir = GetPhysics()->GetGravityNormal();

	// infinite vertical vision, so project it onto our orientation plane
	delta -= gravityDir * ( gravityDir * delta );

	delta.Normalize();
	yaw = delta.ToYaw();

	attack_cone = spawnArgs.GetFloat( "attack_cone", "70" );
	relYaw = idMath::AngleNormalize180( move.ideal_yaw - yaw );
	if ( idMath::Fabs( relYaw ) < ( attack_cone * 0.5f ) ) {
		idThread::ReturnInt( true );
	} else {
		idThread::ReturnInt( false );
	}
}

/*
================
idAI::Event_CanReachPosition
================
*/
void idAI::Event_CanReachPosition( const idVec3 &pos ) {
	aasPath_t	path;
	int			toAreaNum;
	int			areaNum;

	toAreaNum = PointReachableAreaNum( pos );
	areaNum	= PointReachableAreaNum( physicsObj.GetOrigin() );
	if ( !toAreaNum || !PathToGoal( path, areaNum, physicsObj.GetOrigin(), toAreaNum, pos ) ) {
		idThread::ReturnInt( false );
	} else {
		idThread::ReturnInt( true );
	}
}

/*
================
idAI::Event_CanReachEntity
================
*/
void idAI::Event_CanReachEntity( idEntity *ent ) {
	aasPath_t	path;
	int			toAreaNum;
	int			areaNum;
	idVec3		pos;

	if ( !ent ) {
		idThread::ReturnInt( false );
		return;
	}

	if ( move.moveType != MOVETYPE_FLY ) {
		if ( !ent->GetFloorPos( 64.0f, pos ) ) {
			idThread::ReturnInt( false );
			return;
		}
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( ent->IsType( idActor::GetClassType() ) && static_cast<idActor *>( ent )->OnLadder() ) {
// RAVEN END
			idThread::ReturnInt( false );
			return;
		}
	} else {
		pos = ent->GetPhysics()->GetOrigin();
	}

	toAreaNum = PointReachableAreaNum( pos );
	if ( !toAreaNum ) {
		idThread::ReturnInt( false );
		return;
	}

	const idVec3 &org = physicsObj.GetOrigin();
	areaNum	= PointReachableAreaNum( org );
	if ( !toAreaNum || !PathToGoal( path, areaNum, org, toAreaNum, pos ) ) {
		idThread::ReturnInt( false );
	} else {
		idThread::ReturnInt( true );
	}
}

/*
================
idAI::Event_CanReachEnemy
================
*/
void idAI::Event_CanReachEnemy( void ) {
	aasPath_t	path;
	int			toAreaNum = 0;
	int			areaNum;
	idVec3		pos;
	idEntity	*enemyEnt;

	enemyEnt = enemy.ent;
	if ( !enemyEnt ) {
		idThread::ReturnInt( false );
		return;
	}

	if ( move.moveType != MOVETYPE_FLY ) {
		if( enemyEnt->IsType( idActor::GetClassType() ) ){
			idActor *enemyAct = static_cast<idActor *>( enemyEnt );
			if ( enemyAct->OnLadder() ) {
				idThread::ReturnInt( false );
				return;
			}
			enemyAct->GetAASLocation( aas, pos, toAreaNum );
		}
	}  else {
		pos = enemyEnt->GetPhysics()->GetOrigin();
		toAreaNum = PointReachableAreaNum( pos );
	}

	if ( !toAreaNum ) {
		idThread::ReturnInt( false );
		return;
	}

	const idVec3 &org = physicsObj.GetOrigin();
	areaNum	= PointReachableAreaNum( org );
	if ( !PathToGoal( path, areaNum, org, toAreaNum, pos ) ) {
		idThread::ReturnInt( false );
	} else {
		idThread::ReturnInt( true );
	}
}

/*
================
idAI::Event_GetReachableEntityPosition
================
*/
void idAI::Event_GetReachableEntityPosition( idEntity *ent ) {
	int		toAreaNum;
	idVec3	pos;

	if ( move.moveType != MOVETYPE_FLY ) {
		if ( !ent->GetFloorPos( 64.0f, pos ) ) {
			idThread::ReturnInt( false );
			return;
		}
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( ent->IsType( idActor::GetClassType() ) && static_cast<idActor *>( ent )->OnLadder() ) {
// RAVEN END
			idThread::ReturnInt( false );
			return;
		}
	} else {
		pos = ent->GetPhysics()->GetOrigin();
	}

	if ( aas ) {
		toAreaNum = PointReachableAreaNum( pos );
		aas->PushPointIntoAreaNum( toAreaNum, pos );
	}

	idThread::ReturnVector( pos );
}

void idAI::Event_HoldAnim( ) {
	idThread::ReturnInt( HoldAnimation( false ) );
}

void idAI::Event_HoldUpperAnim( ) {
	idThread::ReturnInt( HoldAnimation( true ) );
}

bool idAI::HoldAnimation( bool upperOnly ) {
	const idDeclModelDef *model		= animator.ModelDef( );
	const idAnimBlend	 *animation = animator.CurrentAnim( ANIMCHANNEL_TORSO );
	const int			  torsoJoints = model != NULL ? model->NumJointsOnChannel( ANIMCHANNEL_TORSO ) : 0;
	const int			  legJoints	  = model != NULL ? model->NumJointsOnChannel( ANIMCHANNEL_LEGS ) : 0;
	const int			  headJoints  = model != NULL ? model->NumJointsOnChannel( ANIMCHANNEL_HEAD ) : 0;
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 || model == NULL || aifl.dead ||
		 torsoJoints <= 0 || torsoJoints + legJoints + headJoints != animator.NumJoints( ) || animation == NULL ||
		 animation->AnimNum( ) <= 0 || animation->NumFrames( ) <= 0 || ( upperOnly && legJoints <= 0 ) ||
		 ( !upperOnly && !ScriptedBegin( false ) ) ) {
		gameLocal.Warning( "JKX_ANIMATION_HOLD_UNAVAILABLE on '%s'", GetName( ) );
		return false;
	}

	const int		   animNum	 = animation->AnimNum( );
	const int		   lastFrame = animation->NumFrames( ) - 1;
	const frameBlend_t frame	 = { 0, lastFrame, lastFrame, 1.0f, 0.0f };
	if ( upperOnly ) {
		// Keep the leg animation state and main movement state out of an upper-channel hold.
		torsoAnim.GetStateThread( ).Clear( );
		animator.SetFrame( ANIMCHANNEL_TORSO, animNum, frame );
		return true;
	}
	animator.SetFrame( ANIMCHANNEL_TORSO, animNum, frame );
	SetAnimState( ANIMCHANNEL_LEGS, "Wait_Frame" );
	SetAnimState( ANIMCHANNEL_TORSO, "Torso_ScriptedAnim" );
	DisableAnimState( ANIMCHANNEL_LEGS );
	if ( legJoints > 0 ) {
		animator.SetFrame( ANIMCHANNEL_LEGS, animNum, frame );
	}
	SetState( "Wait_ScriptedDone" );
	PostState( "State_ScriptedStop" );
	return true;
}

void idAI::Event_PlayBodyAnim( const char *clip ) {
	idThread::ReturnInt( PlayAnimation( clip, false ) );
}

void idAI::Event_PlayUpperAnim( const char *clip ) {
	idThread::ReturnInt( PlayAnimation( clip, true ) );
}

bool idAI::PlayAnimation( const char *clip, bool upperOnly ) {
	const idDeclModelDef *model = animator.ModelDef( );
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 || model == NULL ||
		 GetAnim( ANIMCHANNEL_TORSO, clip ) == 0 ) {
		gameLocal.Warning( "JKX_ANIMATION_UNAVAILABLE on '%s' (clip '%s')", GetName( ), clip );
		return false;
	}
	const int  torsoJoints = model->NumJointsOnChannel( ANIMCHANNEL_TORSO );
	const int  legJoints   = model->NumJointsOnChannel( ANIMCHANNEL_LEGS );
	const int  headJoints  = model->NumJointsOnChannel( ANIMCHANNEL_HEAD );
	const bool valid	   = torsoJoints > 0 && torsoJoints + legJoints + headJoints == animator.NumJoints( ) &&
							 ( !upperOnly || legJoints > 0 );
	if ( !valid ) {
		gameLocal.Warning( "JKX_ANIMATION_CHANNEL_INVALID on '%s' (clip '%s')", GetName( ), clip );
		return false;
	}
	ScriptedAnim( clip, 0, false, false, upperOnly );
	return aifl.scripted;
}

static idEntity *FindActorTarget( const char *target ) {
	idEntity *destination = idStr::Icmp( target, "kyle" ) == 0 ? gameLocal.GetLocalPlayer( ) : NULL;
	for ( int i = 0; destination == NULL && i < ENTITYNUM_MAX_NORMAL && target[ 0 ] != '\0'; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( entity != NULL &&
			 ( idStr::Icmp( target, entity->spawnArgs.GetString( "source_targetname" ) ) == 0 ||
			   idStr::Icmp( target, entity->spawnArgs.GetString( "source_script_targetname" ) ) == 0 ) ) {
			destination = entity;
		}
	}
	return destination;
}

void idAI::Event_LookTarget( const char *target ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		idThread::ReturnInt( 0 );
		return;
	}

	if ( idStr::Icmp( target, "null" ) == 0 || idStr::Icmp( target, "none" ) == 0 ) {
		Event_LookAt( NULL );
		if ( focusType == AIFOCUS_TARGET ) {
			SetFocus( AIFOCUS_NONE, 0 );
		}
		idThread::ReturnInt( 1 );
		return;
	}

	idEntity *destination = FindActorTarget( target );
	if ( destination == NULL || destination == this ) {
		gameLocal.Warning( "JKX_LOOK_TARGET_INVALID on '%s' (target '%s')", GetName( ), target );
		idThread::ReturnInt( 0 );
		return;
	}
	Event_LookAt( destination );
	idThread::ReturnInt( 1 );
}

void idAI::Event_WatchTarget( const char *target ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( idStr::Icmp( target, "null" ) == 0 || idStr::Icmp( target, "none" ) == 0 ) {
		spawnArgs.Delete( "watch_target_id" );
		idThread::ReturnInt( 1 );
		return;
	}
	idEntity *destination = FindActorTarget( target );
	if ( destination == NULL || destination == this ) {
		gameLocal.Warning( "JKX_WATCH_TARGET_INVALID on '%s' (target '%s')", GetName( ), target );
		idThread::ReturnInt( 0 );
		return;
	}
	spawnArgs.SetInt( "watch_target_id", gameLocal.GetSpawnId( destination ) );
	idThread::ReturnInt( 1 );
}

void idAI::Event_ViewTarget( const char *target ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		idThread::ReturnInt( 0 );
		return;
	}
	idEntity *destination = FindActorTarget( target );
	if ( destination == NULL || destination == this ) {
		gameLocal.Warning( "JKX_VIEW_TARGET_INVALID on '%s' (target '%s')", GetName( ), target );
		idThread::ReturnInt( 0 );
		return;
	}
	const bool skipping = gameLocal.skipCinematic || gameLocal.IsCinematicSkipRunning( );
	idVec3	   point	= destination->GetPhysics( )->GetOrigin( );
	if ( !skipping && destination->IsType( idActor::GetClassType( ) ) ) {
		point = static_cast<idActor *>( destination )->GetEyePosition( );
	}
	idVec3 direction;
	physicsObj.GetGravityAxis( ).ProjectVector( point - GetEyePosition( ), direction );
	if ( Square( direction.x ) + Square( direction.y ) > 0.0f ) {
		Event_SetActor( "SET_DYAW", direction.ToYaw( ) );
	}
	spawnArgs.Delete( "view_aim_point" );
	if ( !skipping && direction.LengthSqr( ) > 0.0f ) {
		const float pitch =
			idMath::ClampFloat( lookMin.pitch, lookMax.pitch, -idMath::AngleNormalize180( direction.ToPitch( ) ) );
		spawnArgs.SetFloat( "view_pitch", pitch );
		spawnArgs.SetVector( "view_aim_point", point );
	}
	idThread::ReturnInt( 1 );
}

void idAI::Event_SetNamedLeader( const char *target ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		idThread::ReturnInt( 0 );
		return;
	}
	idEntity *destination = FindActorTarget( target );
	if ( destination == NULL || destination == this || !destination->IsType( idActor::Type ) ) {
		gameLocal.Warning( "JKX_LEADER_INVALID on '%s' (target '%s')", GetName( ), target );
		idThread::ReturnInt( 0 );
		return;
	}
	SetLeader( destination );
	idThread::ReturnInt( 1 );
}

void idAI::Event_SetUseScript( float selection ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		idThread::ReturnFloat( 0.0f );
		return;
	}
	if ( selection == 0.0f ) {
		spawnArgs.Delete( "actor_use_function" );
	} else if ( selection == 2.0f && idStr::Icmp( spawnArgs.GetString( "source_script_targetname" ), "jan" ) == 0 &&
				FindTargetScript( "icarus_post_jan_busy", *this ) != NULL ) {
		spawnArgs.Set( "actor_use_function", "icarus_post_jan_busy" );
	} else {
		idThread::ReturnFloat( 0.0f );
		return;
	}
	idThread::ReturnFloat( 1.0f );
}

void idAI::Event_SetNamedEnemy( const char *target ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( idStr::Icmp( target, "null" ) == 0 || idStr::Icmp( target, "none" ) == 0 ) {
		spawnArgs.Delete( "script_enemy" );
		ClearEnemy( );
		idThread::ReturnInt( 1 );
		return;
	}
	idEntity *destination = FindActorTarget( target );
	if ( destination == NULL || destination == this || !destination->IsType( idActor::Type ) ||
		 destination->health <= 0 || destination->fl.notarget || !SetEnemy( destination, true ) ) {
		gameLocal.Warning( "JKX_ENEMY_INVALID on '%s' (target '%s')", GetName( ), target );
		idThread::ReturnInt( 0 );
		return;
	}
	spawnArgs.SetInt( "script_enemy", gameLocal.GetSpawnId( destination ) );
	ForceTacticalUpdate( );
	idThread::ReturnInt( 1 );
}

bool idAI::SetActorWidth( float halfWidth ) {
	if ( !cinematic || GetPhysics( ) != &physicsObj || !( halfWidth >= 1.0f && halfWidth <= 128.0f ) ||
		 halfWidth != float( int( halfWidth ) ) ) {
		return false;
	}
	idClipModel *clip = physicsObj.GetClipModel( );
	if ( clip == NULL || !clip->IsTraceModel( ) ) {
		return false;
	}
	const idBounds oldBounds = clip->GetBounds( );
	idBounds	   bounds	 = oldBounds;
	bounds[ 0 ].x			 = -halfWidth;
	bounds[ 0 ].y			 = -halfWidth;
	bounds[ 1 ].x			 = halfWidth;
	bounds[ 1 ].y			 = halfWidth;
	const bool box			 = clip->GetTraceModel( )->type == TRM_BOX;
	if ( box && bounds == oldBounds ) {
		return true;
	}
	const idTraceModel shape( bounds );
	const bool		   expands = !box || bounds[ 0 ].x < oldBounds[ 0 ].x || bounds[ 0 ].y < oldBounds[ 0 ].y ||
								 bounds[ 1 ].x > oldBounds[ 1 ].x || bounds[ 1 ].y > oldBounds[ 1 ].y;
	const bool		   linked  = clip->IsLinked( );
	if ( expands && linked && clip->IsEnabled( ) && clip->GetContents( ) != 0 ) {
		const idClipModel proposed( shape );
		if ( gameLocal.Contents( this, clip->GetOrigin( ), &proposed, clip->GetAxis( ), physicsObj.GetClipMask( ),
								 this ) != 0 ) {
			gameLocal.Warning( "JKX_ACTOR_WIDTH_BLOCKED on '%s' (half-width %g)", GetName( ), halfWidth );
			return false;
		}
	}
	// Replace only the movement hull shape. Preserve origin, height, contents,
	// owner, enabled/link state and the SDK's separate combat hit models.
	clip->Unlink( );
	clip->LoadModel( shape, NULL );
	if ( linked ) {
		clip->Link( );
	}
	return true;
}

void idAI::Event_SetActor( const char *field, float value ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || aifl.dead ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( idStr::Icmp( field, "SET_HEALTH" ) == 0 ) {
		if ( !( value >= 1 && value <= 100000 ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		Event_SetHealth( value );
	} else if ( idStr::Icmp( field, "SET_WIDTH" ) == 0 ) {
		idThread::ReturnInt( SetActorWidth( value ) ? 1 : 0 );
		return;
	} else if ( idStr::Icmp( field, "SET_WALKSPEED" ) == 0 || idStr::Icmp( field, "SET_RUNSPEED" ) == 0 ) {
		if ( !cinematic || !( value >= 0.0f && value <= 2000.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		const bool running = idStr::Icmp( field, "SET_RUNSPEED" ) == 0;
		spawnArgs.SetFloat( running ? "script_run_speed" : "script_walk_speed", value );
	} else if ( idStr::Icmp( field, "SET_ALT_FIRE" ) == 0 ) {
		if ( ( value != 0.0f && value != 1.0f ) ||
			 idStr::Icmp( spawnArgs.GetString( "def_attack_e11" ), "projectile_e11_guard" ) != 0 ) {
			idThread::ReturnInt( 0 );
			return;
		}
		spawnArgs.SetBool( "e11_alt_fire", value != 0.0f );
	} else if ( idStr::Icmp( field, "SET_AIM" ) == 0 ) {
		if ( !( value >= 1.0f && value < 6.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		// Convert the Raven aim scale to the SDK shot jitter in degrees.
		spawnArgs.SetFloat( "attack_accuracy", 2.0f * float( 6 - int( value ) ) );
	} else if ( idStr::Icmp( field, "SET_LOCKYAW_OFF" ) == 0 && value == 0.0f ) {
		spawnArgs.SetBool( "yaw_locked", false );
	} else if ( idStr::Icmp( field, "SET_LOCKYAW" ) == 0 ||
				( idStr::Icmp( field, "SET_LOCKYAW_AUTO" ) == 0 && value == 0.0f ) ) {
		if ( !( value >= -360000.0f && value <= 360000.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		const float yaw = idStr::Icmp( field, "SET_LOCKYAW_AUTO" ) == 0 ? move.current_yaw : value;
		spawnArgs.SetFloat( "lock_yaw", idMath::AngleNormalize180( yaw ) );
		spawnArgs.SetBool( "yaw_locked", true );
		Turn( );
	} else if ( idStr::Icmp( field, "SET_DYAW" ) == 0 ) {
		if ( !( value >= -360000.0f && value <= 360000.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		spawnArgs.Delete( "view_aim_point" );
		if ( GetEnemy( ) == NULL ) {
			if ( spawnArgs.GetBool( "yaw_locked" ) ) {
				spawnArgs.SetFloat( "lock_yaw", idMath::AngleNormalize180( value ) );
				Turn( );
			} else {
				TurnToward( value );
			}
		}
	} else if ( idStr::Icmp( field, "SET_FOLLOWDIST" ) == 0 ) {
		if ( !( value >= 0.0f && value <= 65536.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		spawnArgs.SetFloat( "follow_distance", value > 0.0f ? value : 96.0f );
		ForceTacticalUpdate( );
	} else if ( idStr::Icmp( field, "SET_BEHAVIOR_STATE" ) == 0 && ( value == 1.0f || value == 2.0f ) ) {
		if ( value == 2.0f ) {
			combat.tacticalMaskAvailable |= AITACTICAL_MOVE_FOLLOW_BIT;
			if ( aifl.scripted ) {
				// ICARUS follow mode takes over the actor from the previous sequence.
				// Release held animation frames as well as the old movement state.
				ScriptedStop( );
				ScriptedEnd( );
				spawnArgs.Delete( "anim_hold_until" );
				SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
				SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
				SetState( "State_Combat" );
			}
		}
		spawnArgs.SetBool( "passive", false );
		WakeUp( );
		ForceTacticalUpdate( );
	} else if ( idStr::Icmp( field, "SET_LEADER" ) == 0 && value == 0.0f ) {
		SetLeader( NULL );
	} else if ( idStr::Icmp( field, "SET_WEAPON" ) == 0 && value == 0.0f ) {
		if ( !spawnArgs.GetBool( "weapon_none" ) ) {
			spawnArgs.SetBool( "weapon_none", true );
			for ( int i = 0; i < attachments.Num( ); ++i ) {
				idEntity *attachment = attachments[ i ].ent.GetEntity( );
				if ( attachment != NULL && attachment->GetBindMaster( ) == this &&
					 attachment->spawnArgs.GetBool( "weapon_attachment" ) ) {
					attachment->Hide( );
					attachment->PostEventMS( &EV_Remove, 0 );
				}
			}
		}
	} else if ( idStr::Icmp( field, "SET_WEAPON" ) == 0 && value == 1.0f ) {
		const char	 *attachmentDef = spawnArgs.GetString( "blaster_attachment", "e11_held" );
		const idDict *weaponDef		= gameLocal.FindEntityDefDict( attachmentDef, false );
		if ( weaponDef == NULL || !weaponDef->GetBool( "weapon_attachment" ) ||
			 animator.GetJointHandle( weaponDef->GetString( "joint" ) ) == INVALID_JOINT ||
			 gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_attack_e11" ), false ) == NULL ||
			 actionRangedAttack.fl.disabled || actionRangedAttack.anims.Num( ) == 0 ) {
			gameLocal.Warning( "JKX_BLASTER_UNAVAILABLE on '%s'", GetName( ) );
			idThread::ReturnInt( 0 );
			return;
		}
		bool held = false;
		for ( int i = 0; i < attachments.Num( ); ++i ) {
			const idEntity *attachment = attachments[ i ].ent.GetEntity( );
			if ( attachment != NULL && attachment->GetBindMaster( ) == this && !attachment->IsHidden( ) &&
				 idStr::Icmp( attachment->GetEntityDefName( ), attachmentDef ) == 0 ) {
				held = true;
				break;
			}
		}
		if ( !held ) {
			idDict args;
			args.Set( "classname", attachmentDef );
			args.SetBool( "no_touch", true );
			args.SetBool( "dropToFloor", false );
			idEntity *attachment = NULL;
			if ( !gameLocal.SpawnEntityDef( args, &attachment ) || attachment == NULL ) {
				idThread::ReturnInt( 0 );
				return;
			}
			Attach( attachment );
		}
		spawnArgs.SetBool( "weapon_none", false );
		ForceTacticalUpdate( );
	} else if ( idStr::Icmp( field, "SET_VISRANGE" ) == 0 || idStr::Icmp( field, "SET_EARSHOT" ) == 0 ) {
		if ( !( value >= 0.0f && value <= 65536.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		if ( idStr::Icmp( field, "SET_VISRANGE" ) == 0 ) {
			combat.visRange = value;
			spawnArgs.SetFloat( "vis_range", value );
		} else {
			combat.earRange = value;
			spawnArgs.SetFloat( "earRange", value );
		}
	} else if ( idStr::Icmp( field, "SET_ANIM_HOLDTIME_BOTH" ) == 0 ) {
		if ( value == 0.0f ) {
			const stateCall_t *torsoState = torsoAnim.GetStateThread( ).GetState( );
			if ( aifl.scripted && torsoState != NULL &&
				 idStr::Cmp( torsoState->state->name, "Torso_ScriptedAnim" ) == 0 ) {
				// A frozen frame has no end time, but ICARUS can release it with a zero timer.
				ScriptedStop( );
				ScriptedEnd( );
				spawnArgs.Delete( "anim_hold_until" );
				SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
				SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
				SetState( "State_Combat" );
				ForceTacticalUpdate( );
			}
		} else if ( !aifl.scripted || !( value >= 1.0f && value <= 600000.0f ) ) {
			idThread::ReturnInt( 0 );
			return;
		} else {
			spawnArgs.SetInt( "anim_hold_until", gameLocal.time + int( value ) );
		}
	} else {
		if ( value != 0.0f && value != 1.0f ) {
			idThread::ReturnInt( 0 );
			return;
		}
		const bool enabled = value == 1.0f;
		if ( idStr::Icmp( field, "SET_RUNNING" ) == 0 ) {
			move.fl.noWalk = enabled;
			if ( enabled ) {
				move.fl.noRun = false;
			}
		} else if ( idStr::Icmp( field, "SET_WALKING" ) == 0 ) {
			move.fl.noRun = enabled;
			if ( enabled ) {
				move.fl.noWalk = false;
			}
		} else if ( idStr::Icmp( field, "SET_LOOK_FOR_ENEMIES" ) == 0 ) {
			combat.fl.aware = enabled;
			ForceTacticalUpdate( );
		} else if ( idStr::Icmp( field, "SET_IGNOREENEMIES" ) == 0 ) {
			combat.fl.ignoreEnemies = enabled;
			ForceTacticalUpdate( );
		} else if ( idStr::Icmp( field, "SET_CROUCHED" ) == 0 ) {
			if ( enabled &&
				 ( !HasAnim( ANIMCHANNEL_LEGS, "crouch_idle" ) || !HasAnim( ANIMCHANNEL_LEGS, "crouch_walk" ) ) ) {
				gameLocal.Warning( "JKX_CROUCH_ANIMATION_UNAVAILABLE on '%s'", GetName( ) );
				idThread::ReturnInt( 0 );
				return;
			}
			// An explicit script command owns the pose independently of a combat point.
			spawnArgs.Delete( "saberDuckUntil" );
			spawnArgs.Delete( "cp_crouched" );
			SetCombatPointCrouch( enabled );
		} else if ( idStr::Icmp( field, "SET_HOLD_DISABLE_ENEMY_PROXIMITY" ) == 0 ) {
			spawnArgs.SetBool( "hold_disable_enemy_proximity", enabled );
			if ( IsHoldingPosition( ) ) {
				StopMove( MOVE_STATUS_DONE );
			}
			ForceTacticalUpdate( );
		} else if ( idStr::Icmp( field, "SET_CHASE_ENEMIES" ) == 0 ) {
			spawnArgs.SetBool( "no_enemy_chase", !enabled );
			if ( !enabled && move.moveCommand == MOVE_TO_ENEMY ) {
				StopMove( MOVE_STATUS_DONE );
			}
			ForceTacticalUpdate( );
		} else if ( idStr::Icmp( field, "SET_FIRE_WEAPON" ) == 0 ) {
			if ( enabled && ( actionRangedAttack.fl.disabled || actionRangedAttack.anims.Num( ) == 0 ||
							  spawnArgs.GetBool( "weapon_none" ) ) ) {
				gameLocal.Warning( "JKX_FORCED_FIRE_UNAVAILABLE on '%s'", GetName( ) );
				idThread::ReturnInt( 0 );
				return;
			}
			spawnArgs.SetBool( "force_fire", enabled );
			if ( !enabled ) {
				CancelEvents( &AI_ScriptedE11Shot );
			}
		} else if ( idStr::Icmp( field, "SET_FACE_MOVEDIR" ) == 0 ) {
			spawnArgs.SetBool( "face_move_direction", enabled );
		} else if ( idStr::Icmp( field, "SET_DONTSHOOT" ) == 0 ) {
			spawnArgs.SetBool( "no_npc_shots", enabled );
		} else if ( idStr::Icmp( field, "SET_DONTFIRE" ) == 0 ) {
			spawnArgs.SetBool( "no_ranged_fire", enabled );
		} else if ( idStr::Icmp( field, "SET_LOCKED_ENEMY" ) == 0 ) {
			spawnArgs.SetBool( "locked_enemy", enabled );
		} else if ( idStr::Icmp( field, "SET_NOTARGET" ) == 0 ) {
			fl.notarget = enabled;
		} else if ( idStr::Icmp( field, "SET_USE_CP_NEAREST" ) == 0 ) {
			ReleaseCombatPoint( );
			spawnArgs.SetBool( "cover_nearest", enabled );
			ForceTacticalUpdate( );
		} else if ( idStr::Icmp( field, "SET_DONT_FLEE" ) == 0 ) {
			spawnArgs.SetBool( "no_flee", enabled );
			ForceTacticalUpdate( );
		} else if ( idStr::Icmp( field, "SET_IGNOREALERTS" ) == 0 ) {
			spawnArgs.SetBool( "ignore_alerts", enabled );
		} else if ( idStr::Icmp( field, "SET_IGNOREPAIN" ) == 0 ) {
			spawnArgs.SetBool( "ignore_pain", enabled );
		} else if ( idStr::Icmp( field, "SET_INVINCIBLE" ) == 0 ) {
			spawnArgs.SetBool( "actor_invincible", enabled );
		} else if ( idStr::Icmp( field, "SET_PLAYER_USABLE" ) == 0 ) {
			spawnArgs.SetBool( "actor_player_usable", enabled );
		} else if ( idStr::Icmp( field, "SET_NO_FORCE" ) == 0 ) {
			spawnArgs.SetBool( "force_immune", enabled );
		} else if ( idStr::Icmp( field, "SET_NO_MINDTRICK" ) == 0 ) {
			spawnArgs.SetBool( "no_mind_trick", enabled );
		} else if ( idStr::Icmp( field, "SET_MORELIGHT" ) == 0 && spawnArgs.GetBool( "actor_fill_material" ) ) {
			// Raven adds 96 ambient units instead of 32. The opt-in MD5
			// material uses the normalized difference as a diffuse fill.
			SetShaderParm( 10, enabled ? 64.0f / 255.0f : 0.0f );
		} else if ( idStr::Icmp( field, "SET_NO_COMBAT_TALK" ) == 0 ) {
			combat.fl.noChatter = enabled;
			spawnArgs.SetBool( "no_combat_talk", enabled );
		} else {
			gameLocal.Warning( "JKX_ACTOR_SET_UNSUPPORTED %s: '%s'", GetName( ), field );
			idThread::ReturnInt( 0 );
			return;
		}
	}
	idThread::ReturnInt( 1 );
}

idEntity *idAI::FindNavGoal( const char *goalName ) {
	if ( goalName[ 0 ] == '\0' || gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		return NULL;
	}
	// Difficulty filtering can leave holes before an authored marker's entity slot.
	for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity != NULL; entity = entity->spawnNode.Next( ) ) {
		if ( idStr::Icmp( entity->spawnArgs.GetString( "navgoal_name" ), goalName ) == 0 ) {
			return entity;
		}
	}
	if ( idStr::Icmp( spawnArgs.GetString( "source_targetname" ), goalName ) == 0 ) {
		return this;
	}
	return NULL;
}

bool idAI::ReachedNavGoal( const idEntity &goal ) const {
	return NavGoalOverlapsAt( goal, physicsObj.GetOrigin( ) );
}

bool idAI::NavGoalOverlapsAt( const idEntity &goal, const idVec3 &origin ) const {
	const idVec3 &point	 = goal.GetPhysics( )->GetOrigin( );
	const float	  radius = goal.spawnArgs.GetFloat( "navgoal_radius" );
	if ( radius > 0.0f ) {
		return ( point - origin ).LengthSqr( ) <= Square( radius );
	}
	const float	   width	   = goal.spawnArgs.GetFloat( "navgoal_half_width" );
	const idBounds bounds = idBounds( point ).Expand( width == 16.0f ? 12.0f : width );
	const idBounds actorBounds = physicsObj.GetAbsBounds( ).Translate( origin - physicsObj.GetOrigin( ) );
	return actorBounds.IntersectsBounds( bounds );
}

bool idAI::NavGoalOverlapDestination( const idEntity &goal, idVec3 &destination, int &destinationArea ) const {
	const idClipModel *clip = physicsObj.GetClipModel( );
	if ( aas == NULL || clip == NULL || move.moveType == MOVETYPE_FLY ||
		 physicsObj.GetGravityNormal( ) != idVec3( 0.0f, 0.0f, -1.0f ) ) {
		return false;
	}
	const idVec3 &start		= physicsObj.GetOrigin( );
	const int	  startArea = PointReachableAreaNum( start );
	if ( startArea == 0 ) {
		return false;
	}

	// Only try nearby floors, preserving the original marker as the task's completion volume.
	const idVec3 &marker = goal.GetPhysics( )->GetOrigin( );
	for ( int ring = 0; ring <= 32; ring += 4 ) {
		for ( int x = -ring; x <= ring; x += 4 ) {
			for ( int y = -ring; y <= ring; y += 4 ) {
				if ( idMath::Abs( x ) != ring && idMath::Abs( y ) != ring ) {
					continue;
				}
				const idVec3 probe = marker + idVec3( x, y, 1.0f );
				trace_t		 floor;
				gameLocal.TracePoint( this, floor, probe, probe - idVec3( 0.0f, 0.0f, 64.0f ),
									  MASK_MONSTERSOLID & ~CONTENTS_BODY, this );
				if ( floor.fraction >= 1.0f || floor.c.normal.z < 0.7f ) {
					continue;
				}
				const idVec3 candidate = floor.endpos + idVec3( 0.0f, 0.0f, 0.25f );
				if ( !NavGoalOverlapsAt( goal, candidate ) ) {
					continue;
				}
				const int area = aas->PointAreaNum( candidate );
				if ( area == 0 || area != PointReachableAreaNum( candidate ) ||
					 gameLocal.Contents( this, candidate, clip, physicsObj.GetAxis( ), MASK_MONSTERSOLID, this ) !=
						 0 ) {
					continue;
				}
				aasPath_t path;
				if ( PathToGoal( path, startArea, start, area, candidate ) ) {
					destination		= candidate;
					destinationArea = area;
					return true;
				}
			}
		}
	}
	return false;
}

static const idDoor *VerticalLift( const idEntity *entity ) {
	if ( entity == NULL || !entity->IsType( idDoor::Type ) || !entity->spawnArgs.GetBool( "unpadded_travel" ) ||
		 entity->spawnArgs.GetFloat( "movedir" ) != -2.0f ) {
		return NULL;
	}
	return static_cast<const idDoor *>( entity );
}

static bool IsMovingLift( const idDoor *lift ) {
	if ( lift == NULL ) {
		return false;
	}
	const moverState_t state = lift->GetMoverState( );
	return state != MOVER_POS1 && state != MOVER_POS2;
}

// A scripted NPC must reach the authored touch trigger before this door opens.
static bool DoorHasApproachTrigger( const idAI &actor, const idDoor &door, const idBounds &approachBounds ) {
	const char *target = door.spawnArgs.GetString( "source_targetname" );
	if ( !*target ) {
		return false;
	}
	idEntity *triggers[ 32 ];
	const int count = gameLocal.EntitiesTouchingBounds( &actor, approachBounds, CONTENTS_TRIGGER, triggers, 32 );
	for ( int i = 0; i < count; ++i ) {
		const idEntity *trigger = triggers[ i ];
		const idDict   &args	= trigger->spawnArgs;
		if ( !args.GetBool( "npc_touch" ) || args.GetBool( "inactive" ) || args.GetBool( "require_use" ) ||
			 idStr::Icmp( args.GetString( "source_target" ), target ) != 0 ) {
			continue;
		}
		const char *npcName = args.GetString( "npc_touch_name" );
		if ( !*npcName || idStr::Icmp( npcName, actor.spawnArgs.GetString( "source_script_targetname" ) ) == 0 ) {
			return true;
		}
	}
	return false;
}

bool idAI::DirectNavGoalDestination( const idEntity &goal, idVec3 &destination ) const {
	const idVec3 &start	   = physicsObj.GetOrigin( );
	const idVec3 &marker   = goal.GetPhysics( )->GetOrigin( );
	const float	  step	   = physicsObj.GetMaxStepHeight( );
	const float	  distance = ( marker.ToVec2( ) - start.ToVec2( ) ).Length( );
	if ( distance > 384.0f || step <= 0.0f || idMath::Fabs( marker.z - start.z ) > 64.0f ||
		 physicsObj.GetGravityNormal( ) != idVec3( 0.0f, 0.0f, -1.0f ) ) {
		return false;
	}
	trace_t		 fromFloor;
	trace_t		 toFloor;
	const idVec3 rise( 0.0f, 0.0f, step );
	gameLocal.TracePoint( this, fromFloor, start + rise, start - rise, MASK_MONSTERSOLID, this );
	gameLocal.TracePoint( this, toFloor, marker + rise, marker - idVec3( 0.0f, 0.0f, 64.0f ), MASK_MONSTERSOLID, this );
	if ( fromFloor.fraction == 1.0f || toFloor.fraction == 1.0f ||
		 idMath::Fabs( toFloor.endpos.z - fromFloor.endpos.z ) > step ) {
		return false;
	}
	const idDoor *fromLift = VerticalLift( gameLocal.GetTraceEntity( fromFloor ) );
	const idDoor *toLift   = VerticalLift( gameLocal.GetTraceEntity( toFloor ) );
	// An AAS seam can separate adjacent walkable floors, including lift landings.
	if ( IsMovingLift( fromLift ) || IsMovingLift( toLift ) ) {
		return false;
	}
	destination = toFloor.endpos;
	destination.z += 0.25f;
	trace_t sweep;
	gameLocal.Translation( this, sweep, start + rise, destination + rise, physicsObj.GetClipModel( ),
						   physicsObj.GetAxis( ), MASK_MONSTERSOLID, this );
	idVec3 supportEnd = destination;
	if ( sweep.fraction < 1.0f ) {
		idEntity *blocker = gameLocal.GetTraceEntity( sweep );
		if ( blocker == NULL || !blocker->IsType( idDoor::Type ) ) {
			return false;
		}
		idDoor		  &door		= *static_cast<idDoor *>( blocker );
		const idVec3   contact	= sweep.endpos - rise;
		const idBounds approach = physicsObj.GetAbsBounds( ).Translate( contact - start );
		if ( door.IsLocked( ) || VerticalLift( &door ) != NULL || !DoorHasApproachTrigger( *this, door, approach ) ) {
			return false;
		}
		supportEnd = contact;
	}
	// Validate footing up to the door. Once it opens, the next poll checks beyond it.
	const int samples = 1 + int( ( supportEnd - start ).ToVec2( ).Length( ) / 8.0f );
	for ( int i = 1; i <= samples; ++i ) {
		const idVec3 point = start + ( supportEnd - start ) * ( float( i ) / samples );
		trace_t		 support;
		gameLocal.TracePoint( this, support, point + rise, point - rise, MASK_MONSTERSOLID, this );
		if ( support.fraction == 1.0f || support.c.normal.z < 0.7f ) {
			return false;
		}
	}
	return true;
}

static bool IsNavPlatform( const idEntity *entity ) {
	return entity != NULL && entity->IsType( idMover::Type ) && entity->spawnArgs.GetBool( "scripted_mover" );
}

void idAI::Event_StartNavGoal( const char *goalName ) {

	spawnArgs.Delete( "navgoal_riding_goal" );
	spawnArgs.Delete( "navgoal_platform" );
	spawnArgs.Delete( "navgoal_landing_retry" );
	spawnArgs.Delete( "navgoal_riding_until" );
	idEntity *goal = FindNavGoal( goalName );
	if ( goal == NULL || aifl.dead ) {
		gameLocal.Warning( "JKX_NAVGOAL_INVALID %s: '%s'", GetName( ), goalName );
		idThread::ReturnInt( -1 );
		return;
	}
	// An authored self-goal is already reached and replaces the current move.
	if ( goal == this ) {
		StopMove( MOVE_STATUS_DONE );
		idThread::ReturnInt( 1 );
		return;
	}
	if ( ReachedNavGoal( *goal ) ) {
		idThread::ReturnInt( 1 );
		return;
	}
	if ( aas == NULL ) {
		gameLocal.Warning( "JKX_NAVGOAL_NO_AAS %s: '%s'", GetName( ), goalName );
		idThread::ReturnInt( -1 );
		return;
	}
	// The platform itself is dynamic and has no baked AAS. Keep the
	// task pending until a safe step onto the static landing is available.
	idEntity *ground = physicsObj.GetGroundEntity( );
	if ( IsNavPlatform( ground ) ) {
		StopMove( MOVE_STATUS_DONE );
		spawnArgs.SetInt( "navgoal_riding_goal", gameLocal.GetSpawnId( goal ) );
		spawnArgs.SetInt( "navgoal_platform", gameLocal.GetSpawnId( ground ) );
		spawnArgs.SetInt( "navgoal_riding_until", gameLocal.time + SEC2MS( ai_scriptedMoveTimeout.GetFloat( ) ) );
		idThread::ReturnInt( 0 );
		return;
	}
	// Use native movement and let the authored volume determine arrival.
	ScriptedMove( goal, 1.0f, true, true );
	Event_NavGoalStatus( goalName );
}

void idAI::Event_NavGoalStatus( const char *goalName ) {
	idEntity *goal		 = FindNavGoal( goalName );
	const int ridingGoal = spawnArgs.GetInt( "navgoal_riding_goal" );
	if ( ridingGoal != 0 && goal != NULL && gameLocal.GetSpawnId( goal ) == ridingGoal ) {
		idEntityPtr<idEntity> platform;
		platform.SetSpawnId( spawnArgs.GetInt( "navgoal_platform" ) );
		const idEntity *mover		= platform.GetEntity( );
		const int		deadline	= spawnArgs.GetInt( "navgoal_riding_until" );
		const bool		landingMove = move.moveCommand == MOVE_TO_POSITION_DIRECT && move.fl.moving;
		const bool onPlatform = mover != NULL && mover->GetPhysics( )->GetAbsBounds( ).Expand( 4.0f ).ContainsPoint(
													 physicsObj.GetOrigin( ) );
		if ( !aifl.dead && ( onPlatform || landingMove ) &&
			 ( ai_scriptedMoveTimeout.GetFloat( ) <= 0.0f || gameLocal.time < deadline ) ) {
			if ( !landingMove && mover->GetPhysics( )->GetLinearEndTime( ) <= gameLocal.time &&
				 spawnArgs.GetInt( "navgoal_landing_retry" ) <= gameLocal.time ) {
				spawnArgs.SetInt( "navgoal_landing_retry", gameLocal.time + 250 );
				idVec3 goalPoint = goal->GetPhysics( )->GetOrigin( );
				goal->GetFloorPos( 64.0f, goalPoint );
				const int	 goalArea = PointReachableAreaNum( goalPoint );
				const idVec3 start	  = physicsObj.GetOrigin( );
				const idVec3 rise	  = -physicsObj.GetGravityNormal( ) * physicsObj.GetMaxStepHeight( );
				// Search in rings for a nearby landing that actually leads to the goal.
				for ( int radius = 24; radius <= 256 && !move.fl.moving; radius += 8 ) {
					for ( int direction = 0; direction < 16 && !move.fl.moving; ++direction ) {
						const idVec3 probe = start + idAngles( 0.0f, direction * 22.5f, 0.0f ).ToForward( ) * radius;
						trace_t		 floor;
						gameLocal.TracePoint( this, floor, probe + rise, probe - rise,
											  MASK_MONSTERSOLID & ~CONTENTS_BODY, this );
						if ( floor.fraction >= 1.0f || floor.c.normal.z < 0.7f ||
							 floor.c.entityNum != ENTITYNUM_WORLD ) {
							continue;
						}
						const idVec3 landing = floor.endpos + idVec3( 0.0f, 0.0f, 0.25f );
						const int	 area	 = aas->PointAreaNum( landing );
						aasPath_t	 path;
						if ( !PathToGoal( path, area, landing, goalArea, goalPoint ) ) {
							continue;
						}
						trace_t sweep;
						gameLocal.Translation( this, sweep, start + rise, landing + rise, physicsObj.GetClipModel( ),
											   physicsObj.GetAxis( ), MASK_MONSTERSOLID, this );
						if ( sweep.fraction < 1.0f ) {
							continue;
						}
						// Check that the hull can walk there without crossing a gap.
						bool supported = true;
						for ( int step = 8; step < radius; step += 8 ) {
							const idVec3 point = start + ( landing - start ) * ( float( step ) / radius );
							trace_t		 support;
							gameLocal.TracePoint( this, support, point + rise, point - rise,
												  MASK_MONSTERSOLID & ~CONTENTS_BODY, this );
							if ( support.fraction >= 1.0f || support.c.normal.z < 0.7f ) {
								supported = false;
								break;
							}
						}
						if ( supported ) {
							const int retryTime	 = spawnArgs.GetInt( "navgoal_landing_retry" );
							const int platformId = platform.GetSpawnId( );
							ScriptedBegin( true );
							spawnArgs.SetInt( "navgoal_riding_goal", ridingGoal );
							spawnArgs.SetInt( "navgoal_platform", platformId );
							spawnArgs.SetInt( "navgoal_riding_until", deadline );
							spawnArgs.SetInt( "navgoal_landing_retry", retryTime );
							StartMove( MOVE_TO_POSITION_DIRECT, landing, 0, NULL, NULL, 4.0f );
							SetAnimState( ANIMCHANNEL_TORSO, "Torso_Idle", 4 );
							SetAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 4 );
							SetState( "State_ScriptedMove" );
						}
					}
				}
			}
			idThread::ReturnInt( 0 );
			return;
		}
		spawnArgs.Delete( "navgoal_riding_goal" );
		spawnArgs.Delete( "navgoal_platform" );
		spawnArgs.Delete( "navgoal_landing_retry" );
		spawnArgs.Delete( "navgoal_riding_until" );
		if ( !aifl.dead && !ReachedNavGoal( *goal ) ) {
			ScriptedMove( goal, 1.0f, true, true );
		}
	}
	if ( goal != NULL && !aifl.dead ) {
		if ( goal == this ) {
			idThread::ReturnInt( 1 );
			return;
		}
		if ( ReachedNavGoal( *goal ) ) {
			if ( aifl.scripted && move.goalEntity.GetEntity( ) == goal ) {
				StopMove( MOVE_STATUS_DONE );
			}
			idThread::ReturnInt( 1 );
			return;
		}
		if ( aifl.scripted && !move.fl.done && move.goalEntity.GetEntity( ) == goal ) {
			idVec3 destination;
			if ( move.moveCommand != MOVE_TO_POSITION_DIRECT || DirectNavGoalDestination( *goal, destination ) ) {
				idThread::ReturnInt( 0 );
				return;
			}
			StopMove( MOVE_STATUS_DEST_UNREACHABLE );
		}
	}
	gameLocal.Warning( "JKX_NAVGOAL_UNREACHED %s: '%s'", GetName( ), goalName );
	idThread::ReturnInt( -1 );
}

/*
================
idAI::Event_ScriptedMove
================
*/
void idAI::Event_ScriptedMove ( idEntity* destEnt, float minDist, bool endWithIdle ) {
	ScriptedMove ( destEnt, minDist, endWithIdle );
}

/*
================
idAI::Event_ScriptedFace
================
*/
void idAI::Event_ScriptedFace ( idEntity* faceEnt, bool endWithIdle ) {
	ScriptedFace ( faceEnt, endWithIdle );
}

/*
================
idAI::Event_ScriptedAnim
================
*/
void idAI::Event_ScriptedAnim ( const char* animname, int blendFrames, bool loop, bool endWithIdle ) {
	ScriptedAnim ( animname, blendFrames, loop, endWithIdle );
}

/*
================
idAI::Event_ScriptedAction
================
*/
void idAI::Event_ScriptedAction ( idEntity* actionEnt, bool endWithIdle ) {
	ScriptedAction ( actionEnt, endWithIdle );
}

/*
================
idAI::Event_ScriptedPlaybackMove
================
*/
void idAI::Event_ScriptedPlaybackMove ( const char* playback, int flags, int numFrames ) {
	ScriptedPlaybackMove ( playback, flags, numFrames );
}

/*
================
idAI::Event_ScriptedPlaybackAim
================
*/
void idAI::Event_ScriptedPlaybackAim( const char* playback, int flags, int numFrames ) {
	ScriptedPlaybackAim ( playback, flags, numFrames );
}

/*
================
idAI::Event_ScriptedDone
================
*/
void idAI::Event_ScriptedDone ( void ) {
	idThread::ReturnFloat ( !aifl.scripted );
}

/*
================
idAI::Event_ScriptedStop
================
*/
void idAI::Event_ScriptedStop ( void ) {
	ScriptedStop ( );
}

/*
================
idAI::Event_AllowHiddenMovement
================
*/
void idAI::Event_AllowHiddenMovement( int enable ) {
	move.fl.allowHiddenMove = ( enable != 0 );
}

/*
================
idAI::Event_SetScript
================
*/
void idAI::Event_SetScript ( const char* scriptName, const char* funcName ) {
	SetScript ( scriptName, funcName );
}

/*
================
idAI::Event_SetMoveSpeed
================
*/
void idAI::Event_SetMoveSpeed ( int speed ) {
	switch ( speed ) {
		case AIMOVESPEED_DEFAULT:
			move.fl.noRun = false;
			move.fl.noWalk = false;
			break;
			
		case AIMOVESPEED_RUN:
			move.fl.noRun = false;
			move.fl.noWalk = true;
			break;
			
		case AIMOVESPEED_WALK:
			move.fl.noRun = true;
			move.fl.noWalk = false;
			break;
	}
}

/*
================
idAI::Event_SetPassivePrefix
================
*/
void idAI::Event_SetPassivePrefix ( const char* prefix ) {
	SetPassivePrefix ( prefix );
}

/*
================
idAI::Event_Attack
================
*/
void idAI::Event_Attack( const char *attackName, const char *jointName ) {
	if ( gameLocal.world != NULL && idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) == 0 ) {
		if ( idStr::Cmp( attackName, "weapon" ) == 0 ) {
			attackName = spawnArgs.GetString( "weapon_attack" );
			if ( attackName[ 0 ] == '\0' ) {
				attackName = spawnArgs.GetString( "def_attack_bryar" )[ 0 ] != '\0' ? "bryar" : "e11";
			}
		} else if ( jkxWeaponFire::FromAttack( attackName ) != jk2::weapon_t::WP_NONE ) {
			if ( spawnArgs.GetString( "weapon_charge_attack" )[ 0 ] != '\0' &&
				 idStr::Cmp( spawnArgs.GetString( "weapon_charge_attack" ), attackName ) != 0 ) {
				CancelWeaponCharge( );
			}
			spawnArgs.Set( "weapon_attack", attackName );
		}
	}
	if ( spawnArgs.GetBool( "force_fire_action" ) && !spawnArgs.GetBool( "force_fire" ) ) {
		return;
	}
	const jk2::weapon_t weapon =
		gameLocal.world != NULL && idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) == 0
			? jkxWeaponFire::FromAttack( attackName )
			: jk2::weapon_t::WP_NONE;
	const bool alternate  = spawnArgs.GetBool( va( "attack_%s_altfire", attackName ) );
	const int  chargeTime = spawnArgs.GetInt( va( "attack_%s_charge_time", attackName ) );
	if ( jkxWeaponFire::Charges( weapon, alternate ) && chargeTime > 0 &&
		 !spawnArgs.GetBool( "weapon_charge_releasing" ) ) {
		if ( spawnArgs.GetString( "weapon_charge_attack" )[ 0 ] != '\0' ||
			 gameLocal.time < spawnArgs.GetInt( va( "weapon_next_%s", attackName ) ) ) {
			return;
		}
		EnsureWeaponAttachment( attackName );
		spawnArgs.Set( "weapon_charge_attack", attackName );
		spawnArgs.SetInt( "weapon_charge_start", gameLocal.time );
		const idDict *definition = jkxWeaponFire::Definition( weapon );
		if ( definition != NULL ) {
			const char *cue = definition->GetString( "snd_charge" );
			if ( cue[ 0 ] != '\0' ) {
				StartSoundShader( declManager->FindSound( cue, false ), SND_CHANNEL_ITEM, 0, false, NULL );
			}
		}
		PostEventMS( &AI_WeaponChargeFire, idMath::ClampInt( 1, 5000, chargeTime ), attackName, jointName,
					 enemy.ent != NULL ? gameLocal.GetSpawnId( enemy.ent.GetEntity( ) ) : -1 );
		return;
	}
	const bool authoredFire = spawnArgs.GetBool( "force_fire" );
	const bool altE11		= spawnArgs.GetBool( "e11_alt_fire" ) && idStr::Cmp( attackName, "e11" ) == 0;
	idEntity  *target		= authoredFire && altE11 ? NULL : enemy.ent.GetEntity( );
	if ( altE11 && ( gameLocal.time < spawnArgs.GetInt( "authored_e11_next" ) ||
					 ( !authoredFire && ( target == NULL || target->health <= 0 ) ) ) ) {
		return;
	}
	if ( !Attack( attackName, animator.GetJointHandle( jointName ), target ) || !altE11 ) {
		return;
	}

	// JK2 ShootThink starts a three-count burst on the opening attack.
	static const int followUpShots = 3;
	const int		 shotSpacing   = jkxWeaponFire::Profile( jk2::weapon_t::WP_BLASTER, true ).cadence;
	static const int recovery[]	   = { 1500, 1000, 500 };
	const int		 skill		   = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	for ( int shot = 1; shot <= followUpShots; ++shot ) {
		if ( authoredFire ) {
			PostEventMS( &AI_ScriptedE11Shot, shot * shotSpacing, jointName );
		} else {
			PostEventMS( &AI_CombatE11Shot, shot * shotSpacing, jointName, gameLocal.GetSpawnId( target ) );
		}
	}
	spawnArgs.SetInt( "authored_e11_next", gameLocal.time + followUpShots * shotSpacing + recovery[ skill ] );
}

void idAI::CancelWeaponCharge( ) {
	if ( spawnArgs.GetString( "weapon_charge_attack" )[ 0 ] != '\0' ) {
		StopSound( SND_CHANNEL_ITEM, false );
	}
	spawnArgs.Delete( "weapon_charge_attack" );
	CancelEvents( &AI_WeaponChargeFire );
	weaponPresentation.ClearChargePresentation( );
}

void idAI::Event_WeaponChargeFire( const char *attackName, const char *jointName, int targetSpawnId ) {
	const bool current = idStr::Cmp( attackName, spawnArgs.GetString( "weapon_charge_attack" ) ) == 0;
	if ( !current ) {
		return;
	}
	spawnArgs.Delete( "weapon_charge_attack" );
	weaponPresentation.ClearChargePresentation( );
	StopSound( SND_CHANNEL_ITEM, false );
	idEntity *target = enemy.ent.GetEntity( );
	if ( health <= 0 || IsHidden( ) || ai_disableAttacks.GetBool( ) || spawnArgs.GetBool( "weapon_none" ) ||
		 spawnArgs.GetBool( "no_ranged_fire" ) ||
		 ( !spawnArgs.GetBool( "force_fire" ) &&
		   ( target == NULL || gameLocal.GetSpawnId( target ) != targetSpawnId ) ) ) {
		return;
	}
	spawnArgs.SetBool( "weapon_charge_releasing", true );
	Event_Attack( attackName, jointName );
	spawnArgs.Delete( "weapon_charge_releasing" );
}

void idAI::Event_ScriptedE11Shot( const char *jointName ) {
	if ( health <= 0 ||
		 ( spawnArgs.GetString( "weapon_attack" )[ 0 ] != '\0' &&
		   idStr::Cmp( spawnArgs.GetString( "weapon_attack" ), "e11" ) != 0 ) ||
		 ai_disableAttacks.GetBool( ) || !spawnArgs.GetBool( "force_fire" ) || !spawnArgs.GetBool( "e11_alt_fire" ) ||
		 spawnArgs.GetBool( "weapon_none" ) ) {
		return;
	}
	Attack( "e11", animator.GetJointHandle( jointName ), NULL );
}

void idAI::Event_CombatE11Shot( const char *jointName, int targetSpawnId ) {
	idEntity *target = enemy.ent.GetEntity( );
	if ( health <= 0 ||
		 ( spawnArgs.GetString( "weapon_attack" )[ 0 ] != '\0' &&
		   idStr::Cmp( spawnArgs.GetString( "weapon_attack" ), "e11" ) != 0 ) ||
		 ai_disableAttacks.GetBool( ) || spawnArgs.GetBool( "force_fire" ) || !spawnArgs.GetBool( "e11_alt_fire" ) ||
		 target == NULL || target->health <= 0 || !enemy.fl.visible ||
		 gameLocal.GetSpawnId( target ) != targetSpawnId ||
		 !Attack( "e11", animator.GetJointHandle( jointName ), target ) ) {
		CancelEvents( &AI_CombatE11Shot );
	}
}

/*
================
idAI::Event_AttackMelee
================
*/
void idAI::Event_AttackMelee( const char* meleeName ) { 
	const idDict* meleeDict;
	meleeDict = gameLocal.FindEntityDefDict ( spawnArgs.GetString ( va("def_attack_%s", meleeName ) ), false );
	if ( !meleeDict ) {
		gameLocal.Error ( "missing meleeDef '%s' for ai entity '%s'", meleeName, GetName() );
	}
	AttackMelee ( meleeName, meleeDict ); 
}

/*
================
idAI::Event_ScriptedJumpDown
================
*/
void idAI::Event_ScriptedJumpDown( float yaw ) { 
	if ( animator.HasAnim( "jumpdown_start" ) )
	{
		aifl.scripted = true;
		move.ideal_yaw = yaw;
		SetState( "State_ScriptedJumpDown" );
	}
}

/*
================
idAI::Event_FindEnemy
================
*/
void idAI::Event_FindEnemy( float distSqr )	{
		idThread::ReturnEntity ( FindEnemy( false, 1, distSqr ));
}

/*
================
idAI::Event_SetKey
================
*/
void idAI::Event_SetKey( const char *key, const char *value ) {	
	spawnArgs.Set( key, value );
	
	OnSetKey ( key, value );
}

/*
================
idAI::Event_PostSpawn
================
*/
void idAI::Event_PostSpawn( void ) {
	// RAVEN BEGIN
	// twhitaker: difficulty levels
	if ( team == TEAM_MARINE ) {
		//health /= 1.0f + gameLocal.GetDifficultyModifier( );

		//buddies are a little more healthy on hard & warlord since the baddies deal so much more damage
		switch ( g_skill.GetInteger() ) {
		case 4:
			health *= 1.6f;
			break;
		case 3:
			health *= 1.4f;
			break;
		case 2:
			health *= 1.2f;
			break;
		case 0:
			health *= 1.2f;
			break;
		case 1:
		default:
			break;
		}
	} else {
		health *= 1.0f + gameLocal.GetDifficultyModifier( );
	}
	// RAVEN END
}
