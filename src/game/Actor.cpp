// RAVEN BEGIN
// bdube: note that this file is no longer merged with Doom3 updates
//
// MERGE_DATE 09/30/2004

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"
#include "jkx/ai/ActorShock.h"
#include "jkx/sp/WeaponStats.h"
#include "jkx/sp/Snapshot.h"
#include "jkx/sp/SplitAnimation.h"
#include "jkx/ai/PainVoice.h"
#include "jkx/gamesys/Character.h"
#include "jkx/gamesys/Idle.h"
#include "jkx/sp/script/Invincibility.h"
#include "jkx/sp/script/ScriptAnimation.h"
#include "jkx/sp/combat/ScriptDamage.h"
#include "jkx/sp/TeamDamage.h"
#include "jkx/sp/Damage.h"
#include "jkx/mp/Armor.h"
#include "jkx/mp/Damage.h"
#include "jkx/jk3sp/entity/AcidRain.h"
#include "jkx/sp/Knockback.h"
#include "jkx/jk3/Ragdoll.h"
#include "jkx/sp/Ragdoll.h"
#include "jkx/combat/DeathReaction.h"
#include "jkx/sp/DeathDrops.h"
#include "jkx/ai/AlertEvents.h"
#include "jkx/combat/Pain.h"
#include "Target.h"
#include "jkx/force/Powers.h"
#include "jkx/weapon/ForcePresentation.h"
#include "jkx/mp/Player.h"
#include "jkx/vehicle/Mount.h"
#include "jkx/weapon/Blaster.h"
#include "jkx/weapon/SaberMoveController.h"
#include "jkx/weapon/WeaponSaber.h"
#include "mp/match/MatchDeadline.h"
#include "jkx/entity/ActorContact.inl"
#include "jkx/entity/Disintegration.inl"
#include "jkx/common/entity/SpeedTrail.inl"


#if !defined(__GAME_PROJECTILE_H__)
	#include "Projectile.h"
#endif
#if !defined(__GAME_VEHICLE_H__)
	#include "Vehicle/Vehicle.h"
#endif

#include "jkx/ai/Jedi.h"
#include "jkx/ai/MarkCombat.h"
#include "jkx/ai/MarkPolicy.h"
#include "ai/AI.h"
#include "ai/AI_Manager.h"
#include "awakening/ContentRepairs.h"
#include "physics/Force_Drag.h"
#include "jkx/jk3sp/Grab.h"
#include "jkx/jk3sp/Grab.inl"
#include "jkx/jk3sp/entity/Breath.inl"

/***********************************************************************

	idAnimState

***********************************************************************/

/*
=====================
idAnimState::idAnimState
=====================
*/
idAnimState::idAnimState() {
	self			= NULL;
	animator		= NULL;
	idleAnim		= true;
	disabled		= true;
	channel			= ANIMCHANNEL_ALL;
	animBlendFrames = 0;
	lastAnimBlendFrames = 0;	
}

/*
=====================
idAnimState::~idAnimState
=====================
*/
idAnimState::~idAnimState() {
}

/*
=====================
idAnimState::Save
=====================
*/
void idAnimState::Save( idSaveGame *savefile ) const {

	savefile->WriteBool( idleAnim );
	savefile->WriteInt( animBlendFrames );
	savefile->WriteInt( lastAnimBlendFrames );

	savefile->WriteObject( self );

	// Save the entity owner of the animator
	savefile->WriteObject( animator->GetEntity() );

	savefile->WriteInt( channel );
	savefile->WriteBool( disabled );

// RAVEN BEGIN
// abahr:
	stateThread.Save( savefile );
// RAVEN END
}

/*
=====================
idAnimState::Restore
=====================
*/
void idAnimState::Restore( idRestoreGame *savefile, idEntity *owner ) {
	// These are embedded actor states. Saved references must not redirect their
	// animator or state callbacks to another (possibly already deleted) object.
	self = owner;
	animator = owner ? owner->GetAnimator() : NULL;
	if ( animator == NULL ) {
		savefile->Error( "idAnimState::Restore: missing owner animator" );
	}

	savefile->ReadBool( idleAnim );
	savefile->ReadInt( animBlendFrames );
	savefile->ReadInt( lastAnimBlendFrames );

	idEntity *savedSelf = NULL;
	idEntity *savedAnimatorOwner = NULL;
	savefile->ReadObject( savedSelf );
	savefile->ReadObject( savedAnimatorOwner );
	if ( savedSelf != owner || savedAnimatorOwner != owner ) {
		savefile->Error( "idAnimState::Restore: inconsistent owner references" );
	}

	savefile->ReadInt( channel );
	if ( channel < ANIMCHANNEL_ALL || channel >= ANIM_NumAnimChannels ) {
		savefile->Error( "idAnimState::Restore: invalid animation channel %d", channel );
	}
	savefile->ReadBool( disabled );

// RAVEN BEGIN
// abahr:
	stateThread.Restore( savefile, self );
// RAVEN END
}

/*
=====================
idAnimState::Init
=====================
*/
// RAVEN BEGIN
// bdube: converted self to entity ptr so any entity can use it
void idAnimState::Init( idEntity *owner, idAnimator *_animator, int animchannel ) {
// RAVEN BEGIN
	assert( owner );
	assert( _animator );
	self = owner;
	animator = _animator;
	channel = animchannel;

	stateThread.SetName ( va("%s_anim_%d", owner->GetName(), animchannel ) );
	stateThread.SetOwner ( owner );	
}

/*
=====================
idAnimState::Shutdown
=====================
*/
void idAnimState::Shutdown( void ) {
	stateThread.Clear ( true );
}

/*
=====================
idAnimState::PostState
=====================
*/
void idAnimState::PostState ( const char* statename, int blendFrames, int delay, int flags ) {
	if ( SRESULT_OK != stateThread.PostState ( statename, blendFrames, delay, flags ) ) {
		gameLocal.Error ( "Could not find state function '%s' for entity '%s'", statename, self->GetName() );
	}
	disabled = false;
}

/*
=====================
idAnimState::SetState
=====================
*/
void idAnimState::SetState( const char *statename, int blendFrames, int flags ) {
	if ( SRESULT_OK != stateThread.SetState ( statename, blendFrames, 0, flags ) ) {
		gameLocal.Error ( "Could not find state function '%s' for entity '%s'", statename, self->GetName() );
	}

	animBlendFrames = blendFrames;
	lastAnimBlendFrames = blendFrames;
	disabled = false;
	idleAnim = false;
}

/*
=====================
idAnimState::StopAnim
=====================
*/
void idAnimState::StopAnim( int frames ) {
	animBlendFrames = 0;
	animator->Clear( channel, gameLocal.time, FRAME2MS( frames ) );
}

/*
=====================
idAnimState::PlayAnim
=====================
*/
void idAnimState::PlayAnim( int anim ) {
	if ( anim ) {
		animator->PlayAnim( channel, anim, gameLocal.time, FRAME2MS( animBlendFrames ) );
	}
	animBlendFrames = 0;
}

/*
=====================
idAnimState::CycleAnim
=====================
*/
void idAnimState::CycleAnim( int anim ) {
	if ( anim ) {
		int blendTime = FRAME2MS( animBlendFrames );
		if ( channel == ANIMCHANNEL_LEGS && self->IsType( jkxNPC::Type ) ) {
			blendTime = static_cast<jkxNPC *>( self )->GaitBlendTime( channel, animator->GetAnim( anim ), blendTime );
		}
		animator->CycleAnim( channel, anim, gameLocal.time, blendTime );
		if ( self->IsType( jkxNPC::Type ) && animator->CurrentAnim( channel )->AnimNum( ) == anim ) {
			jkx::AlignSplitSP( *static_cast<jkxNPC *>( self ), *animator, channel );
		}
	}
	animBlendFrames = 0;
}

/*
=====================
idAnimState::BecomeIdle
=====================
*/
void idAnimState::BecomeIdle( void ) {
	idleAnim = true;
}

/*
=====================
idAnimState::Disabled
=====================
*/
bool idAnimState::Disabled( void ) const {
	return disabled;
}

/*
=====================
idAnimState::AnimDone
=====================
*/
bool idAnimState::AnimDone( int blendFrames ) const {
	int animDoneTime;
	
	animDoneTime = animator->CurrentAnim( channel )->GetEndTime();
	if ( animDoneTime < 0 ) {
		// playing a cycle
		return false;
	} else if ( animDoneTime - FRAME2MS( blendFrames ) <= gameLocal.time ) {
		return true;
	} else {
		return false;
	}
}

/*
=====================
idAnimState::IsIdle
=====================
*/
bool idAnimState::IsIdle( void ) const {
	return disabled || idleAnim;
}

/*
=====================
idAnimState::GetAnimFlags
=====================
*/
animFlags_t idAnimState::GetAnimFlags( void ) const {
	animFlags_t flags;

	memset( &flags, 0, sizeof( flags ) );
	if ( !disabled && !AnimDone( 0 ) ) {
		flags = animator->GetAnimFlags( animator->CurrentAnim( channel )->AnimNum() );
	}

	return flags;
}

/*
=====================
idAnimState::Enable
=====================
*/
void idAnimState::Enable( int blendFrames ) {
	if ( disabled ) {
		disabled = false;
		animBlendFrames = blendFrames;
		lastAnimBlendFrames = blendFrames;
	}
}

/*
=====================
idAnimState::Disable
=====================
*/
void idAnimState::Disable( void ) {
	disabled = true;
	idleAnim = false;
}

/*
=====================
idAnimState::UpdateState
=====================
*/
bool idAnimState::UpdateState( void ) {
	if ( disabled ) {
		return false;
	}

	stateThread.Execute ( );

	return true;
}

/***********************************************************************

	idActor

***********************************************************************/

const idEventDef AI_EnableEyeFocus( "enableEyeFocus" );
const idEventDef AI_DisableEyeFocus( "disableEyeFocus" );
const idEventDef AI_EnableBlink( "enableBlinking" );
const idEventDef AI_DisableBlink( "disableBlinking" );
const idEventDef EV_Footstep( "footstep" );
const idEventDef EV_FootstepLeft( "leftFoot" );
const idEventDef EV_FootstepRight( "rightFoot" );
const idEventDef		EV_HeavyLeftFoot( "heavyLeftFoot" );
const idEventDef		EV_HeavyRightFoot( "heavyRightFoot" );
const idEventDef		EV_PushBlur( "jkxPushBlur" );
const idEventDef		EV_BladeClash( "jkxBladeClash" );
static const idEventDef EV_BladeSmoke( "<jkxBladeSmoke>", "d" );
const idEventDef EV_EnableWalkIK( "EnableWalkIK" );
const idEventDef EV_DisableWalkIK( "DisableWalkIK" );
const idEventDef EV_EnableLegIK( "EnableLegIK", "d" );
const idEventDef EV_DisableLegIK( "DisableLegIK", "d" );
const idEventDef AI_StopAnim( "stopAnim", "dd" );
const idEventDef AI_PlayAnim( "playAnim", "ds", 'd' );
const idEventDef AI_PlayCycle( "playCycle", "ds", 'd' );
const idEventDef AI_IdleAnim( "idleAnim", "ds", 'd' );
const idEventDef AI_SetSyncedAnimWeight( "setSyncedAnimWeight", "ddf" );
const idEventDef AI_SetBlendFrames( "setBlendFrames", "dd" );
const idEventDef AI_GetBlendFrames( "getBlendFrames", "d", 'd' );
const idEventDef AI_AnimDone( "animDone", "dd", 'd' );
const idEventDef AI_OverrideAnim( "overrideAnim", "d" );
const idEventDef AI_EnableAnim( "enableAnim", "dd" );
const idEventDef AI_PreventPain( "preventPain", "f" );
const idEventDef AI_DisablePain( "disablePain" );
const idEventDef AI_EnablePain( "enablePain" );
const idEventDef AI_SetAnimPrefix( "setAnimPrefix", "s" );
const idEventDef AI_HasEnemies( "hasEnemies", NULL, 'd' );
const idEventDef AI_NextEnemy( "nextEnemy", "E", 'e' );
const idEventDef AI_ClosestEnemyToPoint( "closestEnemyToPoint", "v", 'e' );
const idEventDef AI_GetHead( "getHead", NULL, 'e' );
extern const idEventDef EV_Actor_CinematicHandProp( "jkxCinematicHandProp", "ds", 'd' );


// RAVEN BEGIN
// bdube: added
const idEventDef AI_Flashlight("flashlight", "d" );
const idEventDef AI_Teleport("teleport", "vv");
const idEventDef AI_EnterVehicle ( "enterVehicle", "e" );
const idEventDef AI_ExitVehicle ( "exitVehicle", "d" );
const idEventDef AI_PostExitVehicle ( "<exitVehicle>", "d" );

//jshepard: change animation rate
const idEventDef AI_SetAnimRate ( "setAnimRate","f");
//MCG: damage over time
const idEventDef EV_DamageOverTime ( "damageOverTime","ddEEvsfd" );
const idEventDef EV_DamageOverTimeEffect ( "damageOverTimeEffect","dds" );
// MCG: script-callable joint crawl effect
const idEventDef EV_JointCrawlEffect ( "jointCrawlEffect","sf" );

// RAVEN END

CLASS_DECLARATION( idAFEntity_Gibbable, idActor )
	EVENT( AI_EnableEyeFocus,			idActor::Event_EnableEyeFocus )
	EVENT( AI_DisableEyeFocus,			idActor::Event_DisableEyeFocus )
	EVENT( AI_EnableBlink,				idActor::Event_EnableBlink )
	EVENT( AI_DisableBlink,				idActor::Event_DisableBlink )
	EVENT( EV_Footstep,					idActor::Event_Footstep )
	EVENT( EV_FootstepLeft, idActor::Event_LeftFoot )
	EVENT( EV_FootstepRight, idActor::Event_RightFoot )
	EVENT( EV_HeavyLeftFoot, idActor::Event_HeavyLeftFoot )
	EVENT( EV_HeavyRightFoot, idActor::Event_HeavyRightFoot )
	EVENT( EV_PushBlur, idActor::Event_PushBlur )
	EVENT( EV_BladeClash, idActor::Event_BladeClash )
	EVENT( EV_BladeSmoke, idActor::Event_BladeSmoke )
	EVENT( EV_EnableWalkIK,				idActor::Event_EnableWalkIK )
	EVENT( EV_DisableWalkIK,			idActor::Event_DisableWalkIK )
	EVENT( EV_EnableLegIK,				idActor::Event_EnableLegIK )
	EVENT( EV_DisableLegIK,				idActor::Event_DisableLegIK )
	EVENT( AI_PreventPain,				idActor::Event_PreventPain )
	EVENT( AI_DisablePain,				idActor::Event_DisablePain )
	EVENT( AI_EnablePain,				idActor::Event_EnablePain )
	EVENT( AI_SetAnimPrefix,			idActor::Event_SetAnimPrefix )
	EVENT( AI_SetSyncedAnimWeight,		idActor::Event_SetSyncedAnimWeight )
	EVENT( AI_SetBlendFrames,			idActor::Event_SetBlendFrames )
	EVENT( AI_GetBlendFrames,			idActor::Event_GetBlendFrames )
	EVENT( AI_OverrideAnim,				idActor::Event_OverrideAnim )
	EVENT( AI_EnableAnim,				idActor::Event_EnableAnim )
	EVENT( AI_HasEnemies,				idActor::Event_HasEnemies )
	EVENT( AI_NextEnemy,				idActor::Event_NextEnemy )
	EVENT( AI_ClosestEnemyToPoint,		idActor::Event_ClosestEnemyToPoint )
	EVENT( EV_StopSound,				idActor::Event_StopSound )
	EVENT( AI_GetHead,					idActor::Event_GetHead )
	EVENT( EV_Actor_CinematicHandProp, idActor::Event_CinematicHandProp )

	// RAVEN BEGIN
	// bdube: added
	EVENT( AI_Flashlight,				idActor::Event_Flashlight )
	EVENT( AI_Teleport,					idActor::Event_Teleport )
	EVENT( AI_EnterVehicle,				idActor::Event_EnterVehicle )

	// twhitaker: Yeah... this just got confusing.
	// basically, I need a delay in between the time the space bar is hit and the time the person actually get's ejected.
	// this is mostly for things such as screen fades when exiting a vehicle.  This was the least obtrusive way I could think of.
	EVENT( AI_ExitVehicle,				idActor::Event_PreExitVehicle )
	EVENT( AI_PostExitVehicle,			idActor::Event_ExitVehicle )

// jshepard: added
	EVENT( AI_SetAnimRate,				idActor::Event_SetAnimRate )

// twhitaker: added animation support (mostly for vehicle purposes)
	EVENT( AI_PlayAnim,					idActor::Event_PlayAnim )

// MCG: added recurring damage
	EVENT( EV_DamageOverTime,			idActor::Event_DamageOverTime )
	EVENT( EV_DamageOverTimeEffect,		idActor::Event_DamageOverTimeEffect )
// MCG: script-callable joint crawl effect
	EVENT( EV_JointCrawlEffect,			idActor::Event_JointCrawlEffect )
// RAVEN END

END_CLASS

CLASS_STATES_DECLARATION ( idActor )
	STATE ( "Wait_Frame",				idActor::State_Wait_Frame )
	STATE ( "Wait_LegsAnim",			idActor::State_Wait_LegsAnim )
	STATE ( "Wait_TorsoAnim",			idActor::State_Wait_TorsoAnim )
END_CLASS_STATES

// RAVEN END

/*
=====================
idActor::idActor
=====================
*/
idActor::idActor( void )
{
	viewAxis.Identity();

	use_combat_bbox		= false;
	head				= NULL;

	damageDealtScale	= 1.0f;
	damageTakenScale	= 1.0f;

	eyeOffset.Zero();
	chestOffset.Zero();
	modelOffset.Zero();

	team				= 0;
	rank				= 0;
	fovDot				= 0.0f;
	pain_debounce_time	= 0;
	pain_delay			= 0;

	leftEyeJoint		= INVALID_JOINT;
	rightEyeJoint		= INVALID_JOINT;
	soundJoint			= INVALID_JOINT;
	eyeOffsetJoint		= INVALID_JOINT;
	chestOffsetJoint	= INVALID_JOINT;
	neckJoint			= INVALID_JOINT;
	headJoint			= INVALID_JOINT;

	deltaViewAngles.Zero();

	painTime			= 0;
	inDamageEvent		= false;
	disablePain			= true;
	allowEyeFocus		= false;
	
	blink_anim			= NULL;
	blink_time			= 0;
	blink_min			= 0;
	blink_max			= 0;

	finalBoss			= false;

	attachments.SetGranularity( 1 );

	enemyNode.SetOwner( this );
	enemyList.SetOwner( this );

	teamNode.SetOwner ( this );

	memset( &flashlight, 0, sizeof( flashlight ) );
	flashlightHandle = -1;
	flashlightBackoff.Zero();
	flashlightTraceTime = -1;
	memset( &flashlightBeam, 0, sizeof( flashlightBeam ) );
	flashlightBeamHandle = -1;
	flashlightBeamMode = FLASHLIGHT_BEAM_NONE;
	flashlightBeamLength = 0.0f;
	flashlightBeamReach = 0.0f;
	flashlightBeamSpread = 0.0f;
	flashlightLensOffset.Zero();
	flashlightLensJoint = INVALID_JOINT;

	deathPushTime	= 0;
	deathPushForce.Zero();
	deathPushJoint	= INVALID_JOINT;
	
	lightningEffects = 0;
	lightningNextTime = 0;
}

/*
=====================
idActor::~idActor
=====================
*/
idActor::~idActor( void ) {
	ClearDisintegration( );
	ClearSpeedTrail( );
	ClearActorContact( );
	if ( !gameLocal.isMultiplayer ) {
		jkx::ClearGrab( *this );
	}
	ClearForceGlow( );
	// RAVEN BEGIN
	// bdube: flashlights
	if ( flashlightHandle != -1 )	{
		gameRenderWorld->FreeLightDef( flashlightHandle );
		flashlightHandle = -1;
	}
	FreeFlashlightBeam();
// RAVEN END

	int i;
	idEntity *ent;

	StopSound( SND_CHANNEL_ANY, false );

	delete combatModel;
	combatModel = NULL;

	if ( head.GetEntity() ) {
		head.GetEntity()->ClearBody();
		head.GetEntity()->PostEventMS( &EV_Remove, 0 );
	}

	// remove any attached entities
	for( i = 0; i < attachments.Num(); i++ ) {
		ent = attachments[ i ].ent.GetEntity();
		if ( ent ) {
			ent->PostEventMS( &EV_Remove, 0 );
		}
	}

	ShutdownThreads();
}

/*
=====================
idActor::Spawn
=====================
*/
static bool CinematicPropModelAvailable( const char *model ) {
	if ( model[ 0 ] == '\0' ) {
		return false;
	}
	const idDeclModelDef *modelDef =
		static_cast<const idDeclModelDef *>( declManager->FindType( DECL_MODELDEF, model, false ) );
	if ( modelDef == NULL ) {
		return false;
	}
	modelDef->Touch( );
	const idRenderModel *renderModel = modelDef->ModelHandle( );
	return renderModel != NULL && !renderModel->IsDefaultModel( ) && renderModel->NumJoints( ) > 0 &&
		   ( idStr::Cmpn( renderModel->Name( ), "models/jk2/", 11 ) == 0 ||
			 idStr::Cmpn( renderModel->Name( ), "models/jk3/", 11 ) == 0 );
}

void idActor::Spawn( void ) {
	idEntity		*ent;
	idStr			jointName;
	float			fovDegrees;
	float			fovDegreesClose;

	animPrefix	= "";

	spawnArgs.GetInt( "rank", "0", rank );
	spawnArgs.GetInt( "team", "0", team );
	spawnArgs.GetVector( "offsetModel", "0 0 0", modelOffset );

	spawnArgs.GetBool( "use_combat_bbox", "0", use_combat_bbox );	

	viewAxis = GetPhysics()->GetAxis();

	spawnArgs.GetFloat( "fov", "90", fovDegrees );
	spawnArgs.GetFloat( "fovClose", "200", fovDegreesClose );
	spawnArgs.GetFloat( "fovCloseRange", "180", fovCloseRange );
	SetFOV( fovDegrees, fovDegreesClose );

	pain_debounce_time	= 0;

	pain_delay = SEC2MS( spawnArgs.GetFloat( "pain_delay" ) );

	LoadAF ( );

	if ( spawnArgs.GetBool( "terrain_foot_placement" ) ) {
		spawnArgs.SetInt( "ik_numLegs", 0 );
		if ( animator.ModelHandle( ) && animator.GetAnim( IK_ANIM ) ) {
			const idDict *bindings =
				gameLocal.FindEntityDefDict( va( "walk_ik/%s", animator.ModelHandle( )->Name( ) ), false );
			if ( bindings && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET &&
				 !jkx::CompatibleWalkIK( *animator.ModelDef( ), *bindings ) ) {
				gameLocal.Warning( "Ignoring incompatible walk IK on %s", animator.ModelHandle( )->Name( ) );
			} else if ( bindings ) {
				for ( const idKeyValue *kv = bindings->MatchPrefix( "ik_" ); kv;
					  kv				   = bindings->MatchPrefix( "ik_", kv ) ) {
					spawnArgs.Set( kv->GetKey( ), kv->GetValue( ) );
				}
			}
		}
	}
	walkIK.Init( this, IK_ANIM, modelOffset );

	// the animation used to be set to the IK_ANIM at this point, but that was fixed, resulting in
	// attachments not binding correctly, so we're stuck setting the IK_ANIM before attaching things.
	animator.ClearAllAnims( gameLocal.time, 0 );
// RAVEN BEGIN
// jscott: new setframe stuff
	frameBlend_t frameBlend = { 0, 0, 0, 1.0f, 0 };
	animator.SetFrame( ANIMCHANNEL_ALL, animator.GetAnim( IK_ANIM ), frameBlend );
// RAVEN END

	if ( cinematic && spawnArgs.GetBool( "cinematic_hand_props" ) ) {
		const char *const modelKeys[] = { "cinematic_comlink_model", "cinematic_crystal_model",
										  "cinematic_datapad_model", "cinematic_beerglass_model",
										  "cinematic_scepter_model", "cinematic_scepter_only_model" };
		for ( const char *key : modelKeys ) {
			const char *model = spawnArgs.GetString( key );
			if ( model[ 0 ] != '\0' && !CinematicPropModelAvailable( model ) ) {
				gameLocal.Warning( "JKX_CINEMATIC_PROP_ASSET_MISSING '%s' on '%s'", model, GetName( ) );
			}
		}
	}

	// spawn any attachments we might have
	const idKeyValue *kv = spawnArgs.MatchPrefix( "def_attach", NULL );
	while ( kv ) {
		idDict args;

		args.Set( "classname", kv->GetValue().c_str() );

		// make items non-touchable so the player can't take them out of the character's hands
		args.Set( "no_touch", "1" );

		// don't let them drop to the floor
		args.Set( "dropToFloor", "0" );
		
		gameLocal.SpawnEntityDef( args, &ent );
		if ( !ent ) {
			gameLocal.Error( "Couldn't spawn '%s' to attach to entity '%s'", kv->GetValue().c_str(), name.c_str() );
		} else {
			Attach( ent );
		}
		kv = spawnArgs.MatchPrefix( "def_attach", kv );
	}

	SetupDamageGroups();

	// MP sets up heads on players from UpdateModelSetup()
	if( !gameLocal.isMultiplayer || !IsType( idPlayer::GetClassType() ) ) {
		SetupHead ( );
	}

	// clear the bind anim
	animator.ClearAllAnims( gameLocal.time, 0 );

	idEntity *headEnt = head.GetEntity();
	idAnimator *headAnimator;
	if ( headEnt ) {
		headAnimator = headEnt->GetAnimator();
	} else {
		headAnimator = &animator;
	}

	// set up blinking
	blink_anim = headAnimator->GetAnim( "blink" );
	blink_time = 0;	// it's ok to blink right away
	blink_min = SEC2MS( spawnArgs.GetFloat( "blink_min", "0.5" ) );
	blink_max = SEC2MS( spawnArgs.GetFloat( "blink_max", "8" ) );
	fl.allowAutoBlink	= spawnArgs.GetBool( "allowAutoBlink", "1" );

	if ( spawnArgs.GetString( "sound_bone", "", jointName ) ) {
		soundJoint = animator.GetJointHandle( jointName );
		if ( soundJoint == INVALID_JOINT ) {
			gameLocal.Warning( "idAnimated '%s' at (%s): cannot find joint '%s' for sound playback", name.c_str(), GetPhysics()->GetOrigin().ToString(0), jointName.c_str() );
		}
	}

	finalBoss = spawnArgs.GetBool( "finalBoss" );

// RAVEN BEGIN
// bdube: flashlight
	flashlightJoint = animator.GetJointHandle( spawnArgs.GetString ( "joint_flashlight", "flashlight" ) );

	memset( &flashlight, 0, sizeof( flashlight ) );
	flashlight.suppressLightInViewID = entityNumber + 1;
	flashlight.allowLightInViewID = 0;
	flashlight.lightId = 1 + entityNumber;	

	flashlight.allowLightInViewID = 1;

	idVec3	color;
	spawnArgs.GetVector ( "flashlightColor", "1 1 1", color );
	
	flashlight.pointLight							= spawnArgs.GetBool( "flashlightPointLight", "1" );
	flashlight.shader								= declManager->FindMaterial( spawnArgs.GetString( "mtr_flashlight", "muzzleflash" ), false );
	flashlight.shaderParms[ SHADERPARM_RED ]		= color[0];
	flashlight.shaderParms[ SHADERPARM_GREEN ]		= color[1];
	flashlight.shaderParms[ SHADERPARM_BLUE ]		= color[2];
	flashlight.shaderParms[ SHADERPARM_TIMESCALE ]	= 1.0f;

// RAVEN BEGIN
// dluetscher: added a default detail level to each render light
	flashlight.detailLevel = DEFAULT_LIGHT_DETAIL_LEVEL;
// RAVEN END

	flashlight.lightRadius[0] = flashlight.lightRadius[1] = 
		flashlight.lightRadius[2] = spawnArgs.GetFloat ( "flashlightRadius" );

	if ( !flashlight.pointLight ) {
		flashlight.target	= spawnArgs.GetVector( "flashlightTarget" );
		flashlight.up		= spawnArgs.GetVector( "flashlightUp" );
		flashlight.right	= spawnArgs.GetVector( "flashlightRight" );
		flashlight.end		= spawnArgs.GetVector( "flashlightTarget" );
		rvNormalizeProjectedRenderLight( flashlight, GetName(), "actor-flashlight" );
	}
	
	spawnArgs.GetVector ( "flashlightOffset", "0 0 0", flashlightOffset );

	// openQ4: the visible beam reaches flashlightRadius and opens at
	// flashlightAngle (degrees from its axis). Retail authored both for every
	// marine flashlight but read neither for a projected light; without an
	// angle the beam follows the light's own projection.
	flashlightBeamReach = Max( 0.0f, spawnArgs.GetFloat( "flashlightRadius", "0" ) );
	const float beamAngle = spawnArgs.GetFloat( "flashlightAngle", "0" );
	if ( beamAngle > 0.0f ) {
		flashlightBeamSpread = idMath::Tan( DEG2RAD( idMath::ClampFloat( 1.0f, 60.0f, beamAngle ) ) );
	} else if ( !flashlight.pointLight && flashlight.target.LengthSqr() > 0.0f ) {
		flashlightBeamSpread = Max( flashlight.up.Length(), flashlight.right.Length() ) / flashlight.target.Length();
	} else {
		flashlightBeamSpread = idMath::Tan( DEG2RAD( 15.0f ) );
	}
	// read the lens position while the level loads, not when a script first
	// turns the flashlight on
	if ( spawnArgs.GetString( "fx_flashlight", "" )[0] ) {
		UpdateFlashlightLens();
	}

	if ( spawnArgs.GetString( "flashlight_flaresurf", NULL ) ) {
		HideSurface( spawnArgs.GetString( "flashlight_flaresurf", NULL ) );
	}

// RAVEN END

	stateThread.SetName ( GetName() );
	stateThread.SetOwner ( this );

// RAVEN BEGIN
// cdr: Obstacle Avoidance
	fl.isAIObstacle = true;
// RAVEN END

	FinishSetup();
}

/*
================
idActor::FinishSetup
================
*/
void idActor::FinishSetup( void ) {
	if ( spawnArgs.GetBool ( "flashlight", "0" ) ) {
		FlashlightUpdate ( true );
	}

	SetupBody();
}

/*
================
idActor::SetupHead
================
*/
void idActor::SetupHead( const char* headDefName, idVec3 headOffset ) {
	idAFAttachment		*headEnt;
	idStr				jointName;
	jointHandle_t		joint;
	const idKeyValue	*sndKV;

	if ( gameLocal.isClient && head.GetEntity() == NULL ) {
		return;
	}

	// If we don't pass in a specific head model, try looking it up
	if( !headDefName[ 0 ] ) {
		headDefName = spawnArgs.GetString( "def_head", "" );
// jshepard: allow for heads to override persona defs
		headDefName = spawnArgs.GetString( "override_head", headDefName );		
	} 

	if ( headDefName[ 0 ] ) {
		// free the old head if we want a new one
		if( gameLocal.isServer ) {
			if( head && idStr::Icmp( head->spawnArgs.GetString( "classname" ), headDefName ) ) {
				head->SetName( va( "%s_oldhead", name.c_str() ) );
				head->PostEventMS( &EV_Remove, 0 );
				head = NULL;
			} else if( head ) {
				// the current head is OK
				return;
			}
		}

		jointName = spawnArgs.GetString( "joint_head" );
		joint = animator.GetJointHandle( jointName );
		if ( joint == INVALID_JOINT ) {
			gameLocal.Error( "Joint '%s' not found for 'joint_head' on '%s'", jointName.c_str(), name.c_str() );
		}

		// copy any sounds in case we have frame commands on the head
		idDict	args;
		sndKV = spawnArgs.MatchPrefix( "snd_", NULL );
		while( sndKV ) {
			args.Set( sndKV->GetKey(), sndKV->GetValue() );
			sndKV = spawnArgs.MatchPrefix( "snd_", sndKV );
		}

		if ( !gameLocal.isClient ) {
			args.Set( "classname", headDefName );
			if( !gameLocal.SpawnEntityDef( args, ( idEntity ** )&headEnt ) ) {
				gameLocal.Warning( "idActor::SetupHead() - Unknown head model '%s'\n", headDefName );
				return;
			}
			headEnt->spawnArgs.Set( "classname", headDefName );

			headEnt->SetName( va( "%s_head", name.c_str() ) );
			headEnt->SetBody ( this, headEnt->spawnArgs.GetString ( "model" ), joint );
			head = headEnt;
		} else {
			// we got our spawnid from the server
			headEnt = head.GetEntity();
			headEnt->SetBody ( this, headEnt->spawnArgs.GetString ( "model" ), joint );
			headEnt->GetRenderEntity()->suppressSurfaceInViewID = entityNumber + 1;
		}

		headEnt->BindToJoint( this, joint, true );
		headEnt->GetPhysics()->SetOrigin( vec3_origin + headOffset );		
		headEnt->GetPhysics()->SetAxis( mat3_identity );
	} else if ( head ) {
		head->PostEventMS( &EV_Remove, 0 );
		head = NULL;
	}

	if ( head ) {
		int i;
		// set the damage joint to be part of the head damage group
		for( i = 0; i < damageGroups.Num(); i++ ) {
			if ( damageGroups[ i ] == "head" ) {
				head->SetDamageJoint ( static_cast<jointHandle_t>( i ) );
				break;
			}
		}
		
		head->InitCopyJoints ( );
		head->SetInstance( instance );
	}
}

/*
================
idActor::Restart
================
*/
void idActor::Restart( void ) {
	assert( !head.GetEntity() );
	// MP sets up heads from UpdateModelSetup()
	if( !gameLocal.isMultiplayer ) {
		SetupHead();
	}
	FinishSetup();
}

/*
================
idActor::Save

archive object for savegame file
================
*/
void idActor::Save( idSaveGame *savefile ) const {
	idActor *ent;
	int i;

	savefile->WriteInt( team );

	// cnicholson: 	This line was already commented out, so we aint changing it.
	// No need to write/read teamNode
	// idLinkList<idActor>		teamNode;

	savefile->WriteInt( rank );
	savefile->WriteMat3( viewAxis );

// twhitaker: this confuses me... should we be writing out enemyList.Num() or enemyList.Next()->enemyNode->Num().  I'm not sure what these variables represent.
// cnicholson: bdube said to do it how id does it, so here goes:
    savefile->WriteInt( enemyList.Num() );
	for ( ent = enemyList.Next(); ent != NULL; ent = ent->enemyNode.Next() ) {
		savefile->WriteObject( ent );
	}

	savefile->WriteInt( lightningNextTime );// cnicholson: Added unwritten var
	savefile->WriteInt( lightningEffects );	// cnicholson: Added unwritten var

	savefile->WriteFloat( fovDot );
	savefile->WriteFloat( fovCloseDot );
	savefile->WriteFloat( fovCloseRange );
	savefile->WriteVec3( eyeOffset );
	savefile->WriteVec3( chestOffset );
	savefile->WriteVec3( modelOffset );
	savefile->WriteAngles( deltaViewAngles );

	savefile->WriteInt( pain_debounce_time );
	savefile->WriteInt( pain_delay );

	savefile->WriteInt( damageGroups.Num() );
	for( i = 0; i < damageGroups.Num(); i++ ) {
		savefile->WriteString( damageGroups[ i ] );
	}

	savefile->WriteInt( damageScale.Num() );
	for( i = 0; i < damageScale.Num(); i++ ) {
		savefile->WriteFloat( damageScale[ i ] );
	}
//MCG
	savefile->WriteBool( inDamageEvent );

	savefile->WriteBool( use_combat_bbox );

	savefile->WriteJoint( leftEyeJoint );
	savefile->WriteJoint( rightEyeJoint );
	savefile->WriteJoint( soundJoint );
	savefile->WriteJoint( eyeOffsetJoint );	
	savefile->WriteJoint( chestOffsetJoint );
	savefile->WriteJoint( neckJoint );
	savefile->WriteJoint( headJoint );

	walkIK.Save( savefile );

	savefile->WriteString( animPrefix );
	savefile->WriteString( painType );
	savefile->WriteString( painAnim );
	
	savefile->WriteInt( blink_anim );
	savefile->WriteInt( blink_time );
	savefile->WriteInt( blink_min );
	savefile->WriteInt( blink_max );

	headAnim.Save( savefile );
	torsoAnim.Save( savefile );
	legsAnim.Save( savefile );

	stateThread.Save( savefile );

	// idEntityPtr<idAFAttachment>	head;
	head.Save( savefile );	// cnicholson: Added unwritten var

	savefile->WriteBool( disablePain );
	savefile->WriteBool( allowEyeFocus );
	savefile->WriteBool( finalBoss );

	savefile->WriteInt( painTime );

	savefile->WriteInt( attachments.Num() );
	for ( i = 0; i < attachments.Num(); i++ ) {
		attachments[i].ent.Save( savefile );
		savefile->WriteInt( attachments[i].channel );
	}

	vehicleController.Save ( savefile );

	// These aren't saved in the same order as they're declared, due to the dependency (I didn't see the need to change the order of declaration)
	savefile->WriteInt ( flashlightHandle );
	savefile->WriteJoint ( flashlightJoint );
	savefile->WriteVec3 ( flashlightOffset );
	savefile->WriteRenderLight ( flashlight );

	savefile->WriteInt( deathPushTime );
	savefile->WriteVec3( deathPushForce );
	savefile->WriteJoint( deathPushJoint );
}

/*
================
idActor::Restore

unarchives object from save game file
================
*/
void idActor::Restore( idRestoreGame *savefile ) {
	turnSampleTime = -1;
	int i, num;
	idActor *ent;

	savefile->ReadInt( team );

// cnicholson: 	This line was already commented out, so we aint changing it.
// No need to write/read teamNode
	// idLinkList<idActor>		teamNode;

	savefile->ReadInt( rank );
	savefile->ReadMat3( viewAxis );

	savefile->ReadInt( num );
	if ( num < 0 || num > MAX_SAVEGAME_ACTOR_ENEMIES ) {
		savefile->Error( "idActor::Restore: invalid enemy count %d", num );
	}
	for ( i = 0; i < num; i++ ) {
		savefile->ReadObject( ent );
		assert( ent );
		if ( ent ) {
			ent->enemyNode.AddToEnd( enemyList );
		}
	}

	// openQ4: in the order Save writes them. They were read crossed, so a game
	// saved during a lightning death came back with the effect count and the
	// next effect's time exchanged.
	savefile->ReadInt( lightningNextTime );
	savefile->ReadInt( lightningEffects );

	savefile->ReadFloat( fovDot );
	savefile->ReadFloat( fovCloseDot );
	savefile->ReadFloat( fovCloseRange );
	savefile->ReadVec3( eyeOffset );
	savefile->ReadVec3( chestOffset );
	savefile->ReadVec3( modelOffset );
	savefile->ReadAngles( deltaViewAngles );

	savefile->ReadInt( pain_debounce_time );
	savefile->ReadInt( pain_delay );

	savefile->ReadInt( num );
	if ( num < 0 || num > animator.NumJoints() ) {
		savefile->Error( "idActor::Restore: invalid damage group count %d", num );
	}
	damageGroups.SetGranularity( 1 );
	damageGroups.SetNum( num );
	for( i = 0; i < num; i++ ) {
		savefile->ReadString( damageGroups[ i ] );
	}

	savefile->ReadInt( num );
	if ( num < 0 || num > animator.NumJoints() ) {
		savefile->Error( "idActor::Restore: invalid damage scale count %d", num );
	}
	damageScale.SetNum( num );
	for( i = 0; i < num; i++ ) {
		savefile->ReadFloat( damageScale[ i ] );
	}
//MCG
	savefile->ReadBool( inDamageEvent );

	savefile->ReadBool( use_combat_bbox );

	savefile->ReadJoint( leftEyeJoint );
	savefile->ReadJoint( rightEyeJoint );
	savefile->ReadJoint( soundJoint );
	savefile->ReadJoint( eyeOffsetJoint );	
	savefile->ReadJoint( chestOffsetJoint );
	savefile->ReadJoint( neckJoint );
	savefile->ReadJoint( headJoint );

	// openQ4: a save made before the Awakening's eye joints were corrected holds
	// none for its Tanks and Retches. Neither has a separate head or an eye_height.
	if ( eyeOffsetJoint == INVALID_JOINT && spawnArgs.FindKey( "eye_height" ) == NULL &&
		!spawnArgs.GetString( "def_head" )[ 0 ] ) {
		eyeOffsetJoint = Awakening_IntendedJoint( &animator, spawnArgs.GetString( "joint_eyeOffset" ) );
	}

	walkIK.Restore( savefile, this );

	savefile->ReadString( animPrefix );
	savefile->ReadString( painType );
	savefile->ReadString( painAnim );
	
	savefile->ReadInt( blink_anim );
	savefile->ReadInt( blink_time );
	savefile->ReadInt( blink_min );
	savefile->ReadInt( blink_max );

	headAnim.Restore( savefile, this );
	torsoAnim.Restore( savefile, this );
	legsAnim.Restore( savefile, this );

	stateThread.Restore( savefile, this );

// cnicholson: Restore unread var
	// idEntityPtr<idAFAttachment>	head;
	head.Restore(savefile);

	savefile->ReadBool( disablePain );
	savefile->ReadBool( allowEyeFocus );
	savefile->ReadBool( finalBoss );

	savefile->ReadInt( painTime );

	savefile->ReadInt( num );
	if ( num < 0 || num > MAX_SAVEGAME_ACTOR_ATTACHMENTS ) {
		savefile->Error( "idActor::Restore: invalid attachment count %d", num );
	}
	for ( i = 0; i < num; i++ ) {
		idAttachInfo &attach = attachments.Alloc();
		attach.ent.Restore( savefile );
		savefile->ReadInt( attach.channel );
		if ( attach.channel < ANIMCHANNEL_ALL || attach.channel >= ANIM_NumAnimChannels ) {
			savefile->Error( "idActor::Restore: invalid attachment animation channel %d", attach.channel );
		}
	}

// RAVEN BEGIN
// bdube: added
	vehicleController.Restore ( savefile );
	// Saved handles only describe presence; cleanup must own current renderer IDs.
	int savedFlashlightHandle;
	savefile->ReadInt( savedFlashlightHandle );
	savefile->ReadJoint ( flashlightJoint );
	savefile->ReadVec3 ( flashlightOffset );
	savefile->ReadRenderLight ( flashlight );
	if ( savedFlashlightHandle != -1 ) {
		rvNormalizeProjectedRenderLight( flashlight, GetName(), "actor-flashlight" );
		flashlightHandle = gameRenderWorld->AddLightDef( &flashlight );
	}

	savefile->ReadInt( deathPushTime );
	savefile->ReadVec3( deathPushForce );
	savefile->ReadJoint( deathPushJoint );

// mekberg: update this
	FlashlightUpdate( );
// RAVEN END
}

/*
================
idActor::ValidateRestoredBindings
================
*/
void idActor::ValidateRestoredBindings( idRestoreGame *savefile ) const {
	idAFEntity_Gibbable::ValidateRestoredBindings( savefile );

	// Vehicle code indexes the vehicle's positions with the saved position.
	const rvVehicle *vehicle = vehicleController.GetVehicle();
	if ( vehicle != NULL ) {
		const int position = vehicleController.GetPosition();
		if ( position < 0 || position >= vehicle->GetNumPositions() ) {
			savefile->Error( "idActor::Restore: actor '%s' holds position %d of vehicle '%s', which has %d",
				name.c_str(), position, vehicle->GetName(), vehicle->GetNumPositions() );
		}
	}
}

/*
================
idActor::Hide
================
*/
void idActor::Hide( void ) {
	ClearDisintegration( );
	ClearSpeedTrail( );
	ClearActorContact( );
	idEntity *ent;
	idEntity *next;

	idAFEntity_Base::Hide();
	if ( head.GetEntity() ) {
		head.GetEntity()->Hide();
	}

	for( ent = GetNextTeamEntity(); ent != NULL; ent = next ) {
		next = ent->GetNextTeamEntity();
		if ( ent->GetBindMaster() == this ) {
			ent->Hide();
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
			if ( ent->IsType( idLight::GetClassType() ) ) {
// RAVEN END
				static_cast<idLight *>( ent )->Off();
			}
		}
	}
	UnlinkCombat();
}

/*
================
idActor::Show
================
*/
void idActor::Show( void ) {
	idEntity *ent;
	idEntity *next;

	idAFEntity_Base::Show();
	if ( head.GetEntity() ) {
		head.GetEntity()->Show();
	}
	for( ent = GetNextTeamEntity(); ent != NULL; ent = next ) {
		next = ent->GetNextTeamEntity();
		if ( ent->GetBindMaster() == this ) {
			ent->Show();
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
			if ( ent->IsType( idLight::GetClassType() ) ) {
// RAVEN END
				static_cast<idLight *>( ent )->On();
			}
		}
	}
	LinkCombat();
}

/*
==============
idActor::GetDefaultSurfaceType
==============
*/
int	idActor::GetDefaultSurfaceType( void ) const {
	return SURFTYPE_FLESH;
}

/*
================
idActor::ProjectOverlay
================
*/
void idActor::ProjectOverlay( const idVec3 &origin, const idVec3 &dir, float size, const char *material ) {
	idEntity *ent;
	idEntity *next;

	idEntity::ProjectOverlay( origin, dir, size, material );

	for( ent = GetNextTeamEntity(); ent != NULL; ent = next ) {
		next = ent->GetNextTeamEntity();
		if ( ent->GetBindMaster() == this ) {
			if ( ent->fl.takedamage && ent->spawnArgs.GetBool( "bleed" ) ) {
				ent->ProjectOverlay( origin, dir, size, material );
			}
		}
	}
}

/*
================
idActor::LoadAF
================
*/
bool idActor::LoadAF( const char* keyname, bool purgeAF /* = false */ ) {
	idStr fileName;

	if ( !keyname || !*keyname ) {
		keyname = "ragdoll";
	}

	if ( !spawnArgs.GetString( keyname, "*unknown*", fileName ) || !fileName.Length() ) {
		return false;
	}
	af.SetAnimator( GetAnimator() );
	return af.Load( this, fileName, purgeAF );
}

/*
=====================
idActor::SetupBody
=====================
*/
void idActor::SetupBody( void ) {
	const char*		jointname;
	idAnimator*		headAnimator;
	float			height;

	animator.ClearAllAnims( gameLocal.time, 0 );
	animator.ClearAllJoints();

	// Cache the head entity pointer and determine which animator to use
	idAFAttachment *headEnt = head.GetEntity();
	if ( headEnt ) {
		headAnimator = headEnt->GetAnimator();
	} else {
		headAnimator = GetAnimator( );
	}
	
	// Get left eye joint
	if ( !headEnt || !headEnt->spawnArgs.GetString ( "joint_leftEye", "", &jointname ) ) {		
		jointname = spawnArgs.GetString( "joint_leftEye" );
	}
	leftEyeJoint = headAnimator->GetJointHandle( jointname );

	// Get right eye joint
	if ( !headEnt || !headEnt->spawnArgs.GetString ( "joint_rightEye", "", &jointname ) ) {		
		jointname = spawnArgs.GetString( "joint_rightEye" );
	}
	rightEyeJoint = headAnimator->GetJointHandle( jointname );
				
	// If head height is specified, just use that
	if ( spawnArgs.GetFloat( "eye_height", "0", height ) ) {
		SetEyeHeight( height );
	} else { 
		// See if there is an eye offset joint specified, if not just use the left eye joint
		if ( !headEnt || !headEnt->spawnArgs.GetString( "joint_eyeOffset", "", &jointname ) ) {		
			jointname = spawnArgs.GetString( "joint_eyeOffset" );
		}
		// Get the eye offset joint
		eyeOffsetJoint = headAnimator->GetJointHandle( jointname );
		if ( eyeOffsetJoint == INVALID_JOINT ) {
			// openQ4: the Awakening's Tank and Retch name eye joints their meshes
			// spell differently, which left their eyes at their feet
			eyeOffsetJoint = Awakening_IntendedJoint( headAnimator, jointname );
		}
	}

	// If eye height is specified, just use that
	if ( spawnArgs.GetFloat( "chest_height", "0", height ) ) {
		SetChestHeight( height );
	} else { 
		// See if there is an eye offset joint specified, if not just use the left eye joint
		spawnArgs.GetString( "joint_chestOffset", "", &jointname );
		// Get the chest offset joint
		chestOffsetJoint = animator.GetJointHandle( jointname );
	}

	// Get the neck joint
	spawnArgs.GetString( "joint_look_neck", "", &jointname );
	neckJoint = animator.GetJointHandle( jointname );

	// Get the head joint
	spawnArgs.GetString( "joint_look_head", "", &jointname );
	headJoint = animator.GetJointHandle( jointname );

	headAnim.Init( this, &animator, ANIMCHANNEL_HEAD );
	torsoAnim.Init( this, &animator, ANIMCHANNEL_TORSO );
	legsAnim.Init( this, &animator, ANIMCHANNEL_LEGS );
}

/*
=====================
idActor::PointVisible
=====================
*/
bool idActor::PointVisible(const idVec3& point) const
{
	trace_t results;
	idVec3 start, end;

	start = GetEyePosition();
	end = point;
	end[2] += 1.0f;

	gameLocal.clip[0]->TracePoint(results, start, end, MASK_OPAQUE, this);
	return (results.fraction >= 1.0f);
}

/*
=====================
idActor::ThinkMatchPaused
=====================
*/
void idActor::ThinkMatchPaused( int deltaMsec ) {
	idAFEntity_Gibbable::ThinkMatchPaused( deltaMsec );
	if ( deltaMsec <= 0 ) {
		return;
	}

	// Retain the last presented pair while the simulation is paused.
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.FindKey( "anim_hold_until" ) ) {
		jkx::animationHold_t hold = jkx::ReadAnimationHold( spawnArgs );
		mpMatchShiftOptionalDeadline( hold.upper, deltaMsec );
		mpMatchShiftOptionalDeadline( hold.lower, deltaMsec );
		jkx::WriteAnimationHold( spawnArgs, hold );
	}
	forceGlowFrame = gameLocal.framenum;
	if ( actorContact ) {
		actorContact->Pause( deltaMsec );
	}
	if ( forceRefraction.start >= 0 ) {
		forceRefraction.start += deltaMsec;
	}
	for ( int i = 0; i < forcePuffs.Num( ); ++i ) {
		mpMatchShiftTimeOrigin( forcePuffs[ i ].start, deltaMsec );
	}
	mpMatchShiftOptionalDeadline( lightningNextTime, deltaMsec );
	mpMatchShiftOptionalDeadline( pain_debounce_time, deltaMsec );
	mpMatchShiftOptionalDeadline( blink_time, deltaMsec );
	mpMatchShiftOptionalDeadline( painTime, deltaMsec );
	mpMatchShiftOptionalDeadline( deathPushTime, deltaMsec );
	stateThread.ShiftMatchTime( deltaMsec );
	headAnim.GetStateThread().ShiftMatchTime( deltaMsec );
	torsoAnim.GetStateThread().ShiftMatchTime( deltaMsec );
	legsAnim.GetStateThread().ShiftMatchTime( deltaMsec );
}

#include "jkx/gamesys/Face.inl"

/*
=====================
idActor::CheckBlink
=====================
*/
void idActor::CheckBlink( void ) {
	if ( IsType( idPlayer::Type ) && GetGameTitle( ) != jkx::TITLE_UNSET ) {
		UpdateHeadAnimation( health <= 0 );
	}
	// check if it's time to blink
	if ( !blink_anim || ( health <= 0 ) || ( blink_time > gameLocal.time ) || !fl.allowAutoBlink ) {
		return;
	}

	idAnimator *animator = head.GetEntity() ? head->GetAnimator() : &this->animator;
	animator->PlayAnim( ANIMCHANNEL_EYELIDS, blink_anim, gameLocal.time, 1 );

	// set the next blink time
	blink_time = gameLocal.time + blink_min + gameLocal.random.RandomFloat() * ( blink_max - blink_min );
}

const rvVehicle *idActor::RiderMountJK3( ) const {
	const rvVehicle *mount = vehicleController.GetVehicle( );
	if ( !mount || mount != GetBindMaster( ) || !mount->IsType( jkxMount::Type ) ||
		 mount->GetGameTitle( ) != jkx::GAME_JK3 || vehicleController.GetPosition( ) != 0 ||
		 !mount->GetNumPositions( ) ) {
		return NULL;
	}
	const rvVehiclePosition *seat = mount->GetPosition( 0 );
	if ( !seat->fl.bindDriver || !seat->fl.driverVisible || seat->GetDriver( ) != this ) {
		return NULL;
	}
	const char *type = mount->spawnArgs.GetString( "veh_type" );
	return !idStr::Icmp( type, "VH_ANIMAL" ) || !idStr::Icmp( type, "VH_SPEEDER" ) ? mount : NULL;
}

bool idActor::RiderTransformJK3( idVec3 &origin, idMat3 &axis ) const {
	const rvVehicle *mount = RiderMountJK3( );
	if ( !mount ) {
		return false;
	}
	// CG_PlayerAngles takes the vehicle orientation for exposed riders.
	// Arena CG_Player copies only yaw. Cancel the driver's physics axis
	// because UpdateModelTransform multiplies it back in.
	const idMat3 &hull	 = mount->GetAxis( );
	const idMat3  facing = gameLocal.isMultiplayer ? idAngles( 0, hull[ 0 ].ToYaw( ), 0 ).ToMat3( ) : hull;
	axis				 = facing * GetPhysics( )->GetAxis( ).Transpose( );
	// Bound physics already placed the rider at the driver tag. Only the
	// model's world-space origin lift remains, even on a bank or a slope.
	origin = modelOffset * facing.Transpose( );
	return true;
}

/*
================
idActor::GetPhysicsToVisualTransform
================
*/
bool idActor::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	if ( af.IsActive() ) {
		af.GetPhysicsToVisualTransform( origin, axis );
		return true;
	}
// RAVEN BEGIN
// bdube: position player in seat (nmckenzie: copy and paste from the player version of this call)
	if ( vehicleController.IsDriving ( ) ) {
		if ( RiderTransformJK3( origin, axis ) ) {
			return true;
		}
		vehicleController.GetDriverPosition ( origin, axis );
		return true;
	}
// RAVEN END

	origin = modelOffset;
	axis = viewAxis;
	return true;
}

/*
================
idActor::AllowsPresentationInterpolation

Movers and the geometry riding them are drawn on the camera's presentation time
so nothing beats against the interpolated eye.  Actors are deliberately left out
in multiplayer: remote players are already smoothed from snapshots, and drawing
them up to one tic behind the authoritative pose would change where a shot has
to be led relative to what the server rewinds to.
================
*/
bool idActor::AllowsPresentationInterpolation( void ) const {
	// The reasons above are about REMOTE actors: they are already smoothed from
	// snapshots, and drawing them behind the authoritative pose would move where a
	// shot has to be led relative to what the server rewinds to.  Neither reason
	// reaches the client's own body.  It is suppressed in its owner's view
	// (suppressSurfaceInViewID), so the owner never sees it directly and never
	// leads a shot against it; the only way it reaches that owner is as its own
	// shadow.  Excluding it pinned the whole silhouette to the 60 Hz tic while the
	// eye was drawn on the presentation clock, which shows up as a staggering own
	// shadow in first person and disappears in third person only because that view
	// puts the camera back on the authoritative clock as well.
	if ( gameLocal.isMultiplayer && this != static_cast< const idActor * >( gameLocal.GetLocalPlayer() ) ) {
		// A spectating client fires no shots, so nothing it draws is ever rewound
		// against (MP-07). Its free or followed camera and every body it shows
		// share the presentation clock instead of the bodies stepping at 60 Hz.
		const idPlayer *localPlayer = gameLocal.GetLocalPlayer();
		if ( localPlayer == NULL || !localPlayer->spectating ) {
			return false;
		}
	}
	return idAFEntity_Gibbable::AllowsPresentationInterpolation();
}

/*
================
idActor::GetPhysicsToSoundTransform
================
*/
bool idActor::GetPhysicsToSoundTransform( idVec3 &origin, idMat3 &axis ) {
	if ( soundJoint != INVALID_JOINT ) {
		animator.GetJointTransform( soundJoint, gameLocal.time, origin, axis );
		origin += modelOffset;
		axis = viewAxis;
	} else {
		origin = GetPhysics()->GetGravityNormal() * -eyeOffset.z;
		axis.Identity();
	}
	return true;
}

/***********************************************************************

	script state management

***********************************************************************/

/*
================
idActor::ShutdownThreads
================
*/
void idActor::ShutdownThreads( void ) {
	headAnim.Shutdown();
	torsoAnim.Shutdown();
	legsAnim.Shutdown();
}

/*
=====================
idActor::OnStateThreadClear
=====================
*/
void idActor::OnStateThreadClear( const char *statename, int flags ) {
}

/*
=====================
idActor::SetState
=====================
*/
void idActor::SetState( const char *statename, int flags ) {
	OnStateThreadClear( statename, flags );
	stateThread.SetState ( statename, 0, 0, flags );
}

/*
=====================
idActor::PostState
=====================
*/
void idActor::PostState ( const char* statename, int delay, int flags ) {
	if ( SRESULT_OK != stateThread.PostState ( statename, 0, delay, flags ) ) {
		gameLocal.Error ( "unknown state '%s' on entity '%s'", statename, GetName() );
	}
}

/*
=====================
idActor::InterruptState
=====================
*/
void idActor::InterruptState ( const char* statename, int delay, int flags ) {
	if ( SRESULT_OK != stateThread.InterruptState ( statename, 0, delay, flags ) ) {
		gameLocal.Error ( "unknown state '%s' on entity '%s'", statename, GetName() );
	}
}

/*
=====================
idActor::UpdateState
=====================
*/
void idActor::UpdateState ( void ) {
	stateThread.Execute ( );
}

/***********************************************************************

	vision

***********************************************************************/

/*
=====================
idActor::setFov
=====================
*/
void idActor::SetFOV( float fov, float fovClose ) {
	fovDot = idMath::Cos( DEG2RAD( fov * 0.5f ) );
	fovCloseDot = idMath::Cos( DEG2RAD( fovClose * 0.5f ) );
}

/*
=====================
idActor::SetEyeHeight
=====================
*/
void idActor::SetEyeHeight( float height ) {
	eyeOffset = GetPhysics()->GetGravityNormal() * -height;
}

/*
=====================
idActor::EyeHeight
=====================
*/
float idActor::EyeHeight( void ) const {
	return eyeOffset.z;
}

/*
=====================
idActor::SetChestHeight
=====================
*/
void idActor::SetChestHeight( float height ) {
	chestOffset = GetPhysics()->GetGravityNormal() * -height;
}

/*
=====================
idActor::GetEyePosition
=====================
*/
idVec3 idActor::GetEyePosition( void ) const {
	return GetPhysics()->GetOrigin() + eyeOffset * viewAxis;
}

/*
=====================
idActor::GetChestPosition
=====================
*/
idVec3 idActor::GetChestPosition( void ) const {
	return GetPhysics()->GetOrigin() + chestOffset * viewAxis;
}

// RAVEN BEGIN
// bdube: flashlights

/*
=====================
idActor::GetGroundEntity
=====================
*/
idEntity* idActor::GetGroundEntity( void ) const {
	return static_cast<idPhysics_Actor*>(GetPhysics())->GetGroundEntity();
}

void idActor::ClearForceGlow( ) {
	jkx::ClearForceGlows( forceGlowHandles );
	forcePuffs.Clear( );
	forceRefraction.start = -1;
	forceGlowFrame = -1;
}

/*
=====================
idActor::Present
=====================
*/
void idActor::Present( void ) {
	if ( !gameLocal.isMultiplayer && !disintegration && !IsHidden( ) && health <= 0 &&
		 spawnArgs.FindKey( "disintegrate_time" ) ) {
		StartDisintegration( spawnArgs.GetVector( "disintegrate_point" ), spawnArgs.GetInt( "disintegrate_time" ) );
	}
	if ( disintegration && gameLocal.isNewFrame ) {
		if ( health > 0 && ( !gameLocal.isClient || IsType( idPlayer::Type ) ) ) {
			ClearDisintegration( );
			spawnArgs.Delete( "disintegrate_time" );
			UpdateVisuals( );
		} else if ( jkx::BurnExpired( gameLocal.isMultiplayer, gameLocal.time - disintegration->start ) ) {
			Hide( );
			return;
		}
	}
	if ( gameLocal.isNewFrame && forceGlowFrame != gameLocal.framenum ) {
		jk2::PresentActorShock( *this );
		forceGlowFrame = gameLocal.framenum;
		if ( !gameLocal.isMultiplayer && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
			jkx::PresentForceGlow( *this, forceGlowHandles, forcePuffs, jkx::CampaignForceGlow( *this ) );
		} else if ( gameLocal.isMultiplayer && IsType( jkxMultiplayerPlayer::Type ) ) {
			jkxMultiplayerPlayer &player = static_cast<jkxMultiplayerPlayer &>( *this );
			if ( player.spectating || player.MindTrickHidden( ) ) {
				ClearForceGlow( );
			} else {
				const jkx::predictionState_t &state = player.ForceGlowStateMP( );
				const int					  now	= player.ForceGlowTimeMP( );
				jkx::forceGlowSource_t		  source;
				const bool					  academy = GetGameTitle( ) == jkx::GAME_JK3;
				const jkx::enhancementMP_t	 &powers  = state.enhancement;
				source.rage							  = powers.rageUntil && powers.rageUntil >= now;
				source.protect						  = powers.protectUntil && powers.protectUntil >= now;
				source.absorb =
					jkx::ShowAbsorbMP( academy, player.IsLocalClient( ),
									   powers.absorbUntil && powers.absorbUntil >= now, player.AbsorbFlashMP( ) );
				source.hand =
					jkx::HandGlowMP( now, state.throwReady, state.gripUntil, jkx::FirstPersonForceView( *this ) );
				source.body = jkx::BodyGlowMP( GetGameTitle( ) == jkx::GAME_JK3, now, state.enhancement.pushEffectTime,
											   player.MindTrickHidden( ) );
				source.academyBody = source.body;
				if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
					source.refraction = &forceRefraction;
					source.pull		  = state.enhancement.pullEffect;
				}
				jkx::PresentForceGlow( *this, forceGlowHandles, forcePuffs, source );
			}
		} else if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && IsType( jkxNPC::Type ) ) {
			jkx::forceGlowSource_t source;
			source.rage	   = spawnArgs.GetBool( "force_rage" );
			source.protect = spawnArgs.GetBool( "force_protect" );
			jkx::PresentForceGlow( *this, forceGlowHandles, forcePuffs, source );
		}
	}
	idAFEntity_Gibbable::Present();
	if ( gameLocal.isNewFrame ) {
		PresentSpeedTrail( );
	}
	if ( disintegration && gameLocal.isNewFrame ) {
		disintegration->Draw( *this, GetGameTitle( ) == jkx::GAME_JK3 );
		ClearActorContact( );
		return;
	}
	if ( gameLocal.isNewFrame && GetGameTitle( ) != jkx::TITLE_UNSET ) {
		const idPlayer *viewer = gameLocal.GetLocalPlayer( );
		if ( !viewer || viewer->GetInstance( ) != GetInstance( ) || IsHidden( ) || fl.networkStale ||
			 modelDefHandle < 0 || !cg_shadows.GetInteger( ) ) {
			ClearActorContact( );
		} else {
			if ( !actorContact ) {
				actorContact = new jkxActorContact;
			}
			actorContact->Present( *this );
		}
	}
	jkx::BreathPuffs( *this );

	FlashlightUpdate();
}

/*
=====================
idActor::Event_Teleport
=====================
*/
void idActor::Event_Teleport( idVec3 &newPos, idVec3 &newAngles ) {
	Teleport ( newPos, newAngles.ToAngles(), NULL );
}

/*
=====================
idActor::Event_EnterVehicle
=====================
*/
void idActor::Event_EnterVehicle ( idEntity* vehicle ) {
	if ( IsInVehicle ( ) ) {
		return;
	}
	EnterVehicle ( vehicle );
}

/*
=====================
idActor::Event_ExitVehicle
=====================
*/
void idActor::Event_ExitVehicle ( bool force ) {
	if ( !IsInVehicle ( ) ) {
		return;
	}
	ExitVehicle ( force );
}

static bool MountExitBlocked( const rvVehicle &ride, bool force ) {
	if ( !ride.IsType( jkxMount::Type ) ) {
		return false;
	}
	// A replica follows the confirmed bind. On the campaign side only a
	// forced ejection can interrupt the boarding animation.
	return gameLocal.isClient ||
		   ( !gameLocal.isMultiplayer && !force && gameLocal.time < ride.spawnArgs.GetInt( "boardingUntil" ) );
}

/*
=====================
idActor::Event_PreExitVehicle
=====================
*/
void idActor::Event_PreExitVehicle ( bool force ) {
	if ( !IsInVehicle( ) || MountExitBlocked( *vehicleController.GetVehicle( ), force || health <= 0 ) ) {
		return;
	}

	// call the script func regardless of the fact that we may not be getting out just yet.
	// this allows things in the script to happen before ejection actually occurs (such as screen fades).
	vehicleController.GetVehicle()->OnExit();

	// this is done because having an exit delay when the player is dead was causing bustedness if you died in the walker
	//	specifically the restart menu would not appear if you were still in the walker
	if ( health > 0 ) {
		PostEventMS( &AI_PostExitVehicle, vehicleController.GetVehicle()->spawnArgs.GetInt( "exit_vehicle_delay" ), force );
	}
	else {
		ExitVehicle(true);
	}
}

/*
=====================
idActor::Event_Flashlight
=====================
*/
void idActor::Event_Flashlight( bool on ) {	
	if ( on ) {
		FlashlightUpdate(true);
	} else {
		if ( flashlightHandle != -1 ) {
			gameRenderWorld->FreeLightDef ( flashlightHandle );
			flashlightHandle = -1;
		}

		if ( spawnArgs.GetString( "flashlight_flaresurf", NULL ) ) {
			HideSurface( spawnArgs.GetString( "flashlight_flaresurf", NULL ) );
		}
		if ( spawnArgs.GetString( "fx_flashlight", NULL ) ) {
			StopEffect( "fx_flashlight", true );
		}
		FreeFlashlightBeam();
		flashlightBeamMode = FLASHLIGHT_BEAM_NONE;
	}
}

/*
=====================
openQ4_FindFlashlightLens

Where a flashlight's lens sits on its gun. Quake 4 places a marine's
flashlight at the gun's muzzle-flash joint, but the flashlight itself, drawn by
the flashlight_flaresurf surface, is mounted behind it and under the barrel:
3.5 units back and 2 down on the machinegun, 11 back on the shotgun, whose
joint is the longer gun's muzzle. A rigid attachment keeps the surface at one
offset in the joint's frame in every pose, so its bind pose answers for all of
them. The base model holds no posed surfaces and GPU skinning leaves an
instantiated copy unposed, so the bind pose is read from the md5mesh text,
once per model, surface and joint.
=====================
*/
static bool openQ4_ReadFlashlightLens( const char *meshFile, const char *surface, const char *jointName, idVec3 &offset ) {
	idStr extension;
	idStr( meshFile ).ExtractFileExtension( extension );
	if ( extension.Icmp( "md5mesh" ) != 0 ) {
		return false;
	}

	idLexer parser( LEXFL_ALLOWPATHNAMES | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOERRORS | LEXFL_NOFATALERRORS );
	if ( !parser.LoadFile( meshFile ) ) {
		return false;
	}

	idToken token;
	int numJoints = 0;
	while ( parser.ReadToken( &token ) && token != "joints" ) {
		if ( token == "numJoints" ) {
			numJoints = parser.ParseInt();
		}
	}
	if ( numJoints <= 0 || numJoints > 4096 || !parser.ExpectTokenString( "{" ) ) {
		return false;
	}

	idList<idVec3> jointOrigins;
	idList<idMat3> jointAxes;
	jointOrigins.SetNum( numJoints );
	jointAxes.SetNum( numJoints );
	int lensJoint = -1;
	for ( int i = 0; i < numJoints; i++ ) {
		idQuat q;
		parser.ReadToken( &token );
		if ( token.Icmp( jointName ) == 0 ) {
			lensJoint = i;
		}
		parser.ParseInt();
		parser.Parse1DMatrix( 3, jointOrigins[i].ToFloatPtr() );
		parser.Parse1DMatrix( 3, q.ToFloatPtr() );
		q.w = q.CalcW();
		jointAxes[i] = q.ToMat3();
	}
	if ( lensJoint < 0 || parser.HadError() || !parser.ExpectTokenString( "}" ) ) {
		return false;
	}

	while ( parser.ReadToken( &token ) ) {
		if ( token != "mesh" || !parser.ExpectTokenString( "{" ) || !parser.ExpectTokenString( "shader" ) || !parser.ReadToken( &token ) ) {
			continue;
		}
		if ( token.Icmp( surface ) != 0 ) {
			parser.SkipBracedSection( false );
			continue;
		}

		parser.ExpectTokenString( "numverts" );
		const int numVerts = parser.ParseInt();
		if ( numVerts <= 0 || numVerts > 65536 ) {
			return false;
		}
		idList<int> firstWeight, weightCount;
		firstWeight.SetNum( numVerts );
		weightCount.SetNum( numVerts );
		for ( int i = 0; i < numVerts; i++ ) {
			float st[2];
			parser.ExpectTokenString( "vert" );
			parser.ParseInt();
			parser.Parse1DMatrix( 2, st );
			firstWeight[i] = parser.ParseInt();
			weightCount[i] = parser.ParseInt();
		}

		parser.ExpectTokenString( "numtris" );
		const int numTris = parser.ParseInt();
		for ( int i = 0; i < numTris && !parser.HadError(); i++ ) {
			parser.ExpectTokenString( "tri" );
			parser.ParseInt();
			parser.ParseInt();
			parser.ParseInt();
			parser.ParseInt();
		}

		parser.ExpectTokenString( "numweights" );
		const int numWeights = parser.ParseInt();
		if ( numWeights <= 0 || numWeights > 262144 || parser.HadError() ) {
			return false;
		}
		idList<idVec3> weightPoints;	// bias * the offset in model space
		weightPoints.SetNum( numWeights );
		for ( int i = 0; i < numWeights; i++ ) {
			idVec3 weightOffset;
			parser.ExpectTokenString( "weight" );
			parser.ParseInt();
			const int joint = parser.ParseInt();
			const float bias = parser.ParseFloat();
			parser.Parse1DMatrix( 3, weightOffset.ToFloatPtr() );
			if ( joint < 0 || joint >= numJoints ) {
				return false;
			}
			weightPoints[i] = ( jointOrigins[joint] + weightOffset * jointAxes[joint] ) * bias;
		}
		if ( parser.HadError() ) {
			return false;
		}

		idVec3 centre = vec3_origin;
		for ( int i = 0; i < numVerts; i++ ) {
			if ( firstWeight[i] < 0 || weightCount[i] <= 0 || firstWeight[i] + weightCount[i] > numWeights ) {
				return false;
			}
			for ( int j = 0; j < weightCount[i]; j++ ) {
				centre += weightPoints[ firstWeight[i] + j ];
			}
		}
		centre /= static_cast<float>( numVerts );

		// world = origin + offset * axis, so offset = ( world - origin ) * axis^T
		offset = ( centre - jointOrigins[lensJoint] ) * jointAxes[lensJoint].Transpose();
		// a surface this far from the joint is not a lens mounted on that gun
		return offset.LengthSqr() <= Square( 24.0f );
	}
	return false;
}

typedef struct openQ4FlashlightLens_s {
	char	key[ MAX_STRING_CHARS ];
	idVec3	offset;
	bool	found;
} openQ4FlashlightLens_t;

static const int OPENQ4_FLASHLIGHT_LENS_CACHE = 16;
static openQ4FlashlightLens_t s_flashlightLenses[ OPENQ4_FLASHLIGHT_LENS_CACHE ];
static int s_numFlashlightLenses;

static bool openQ4_FindFlashlightLens( const char *meshFile, const char *surface, const char *jointName, idVec3 &offset ) {
	const char *key = va( "%s|%s|%s", meshFile, surface, jointName );
	const int cached = Min( s_numFlashlightLenses, OPENQ4_FLASHLIGHT_LENS_CACHE );
	for ( int i = 0; i < cached; i++ ) {
		if ( idStr::Icmp( s_flashlightLenses[i].key, key ) == 0 ) {
			offset = s_flashlightLenses[i].offset;
			return s_flashlightLenses[i].found;
		}
	}

	openQ4FlashlightLens_t &entry = s_flashlightLenses[ s_numFlashlightLenses++ % OPENQ4_FLASHLIGHT_LENS_CACHE ];
	idStr::Copynz( entry.key, key, sizeof( entry.key ) );
	entry.offset.Zero();
	entry.found = openQ4_ReadFlashlightLens( meshFile, surface, jointName, entry.offset );
	if ( !entry.found ) {
		entry.offset.Zero();
	}
	offset = entry.offset;
	return entry.found;
}

/*
=====================
idActor::UpdateFlashlightLens

openQ4: finds the visible flashlight on the current gun for the beam to leave
from. An authored flashlightOffset already moves the light where its author
wanted it, so the beam then starts with the light.
=====================
*/
void idActor::UpdateFlashlightLens( void ) {
	flashlightLensJoint = flashlightJoint;
	flashlightLensOffset.Zero();

	const char *surface = spawnArgs.GetString( "flashlight_flaresurf", "" );
	if ( !surface[0] || flashlightJoint == INVALID_JOINT || renderEntity.hModel == NULL || spawnArgs.FindKey( "flashlightOffset" ) != NULL ) {
		return;
	}
	const char *jointName = animator.GetJointName( flashlightJoint );
	if ( jointName == NULL || !jointName[0] ) {
		return;
	}
	openQ4_FindFlashlightLens( renderEntity.hModel->Name(), surface, jointName, flashlightLensOffset );
}

/*
=====================
idActor::FlashlightUpdate
=====================
*/
void idActor::FlashlightUpdate ( bool forceOn ) {

	// Dont do anything if flashlight is off and its not being forced on
	if ( !forceOn && flashlightHandle == -1 ) {
		return;
	}

	if ( !flashlight.lightRadius[0] || flashlightJoint == INVALID_JOINT ) {
		return;
	}

	const bool firstOn = forceOn && flashlightHandle == -1;
	if ( firstOn ) {
		//first time turning it on
		if ( spawnArgs.GetString( "flashlight_flaresurf", NULL ) ) {
			ShowSurface( spawnArgs.GetString( "flashlight_flaresurf", NULL ) );
		}
	}

	// the flash has an explicit joint for locating it
	GetJointWorldTransform ( flashlightJoint, gameLocal.time, flashlight.origin, flashlight.axis );
	flashlight.origin += flashlightOffset * flashlight.axis;

	// openQ4: a gun held against a wall reaches through it; keep the light on
	// this side, as the player's flashlight does. Trace once per game frame and
	// carry that frame's back-off on any other presentation of it.
	const bool traced = firstOn || flashlightTraceTime != gameLocal.time;
	if ( traced ) {
		flashlightTraceTime = gameLocal.time;
		const idVec3 jointOrigin = flashlight.origin;
		flashlight.origin = rvKeepCarriedLightOnHolderSide( this, GetEyePosition(), jointOrigin, flashlight.axis[0], 4.0f, CONTENTS_OPAQUE );
		flashlightBackoff = flashlight.origin - jointOrigin;
	} else {
		flashlight.origin += flashlightBackoff;
	}

	if ( flashlightHandle != -1 ) {
		gameRenderWorld->UpdateLightDef( flashlightHandle, &flashlight );
	} else {
		flashlightHandle = gameRenderWorld->AddLightDef( &flashlight );
	}

	FlashlightBeamUpdate( firstOn, traced );
}

/*
=====================
idActor::FlashlightBeamUpdate

openQ4: the visible beam (fx_flashlight). Retail drew a fixed bundle of lines
about a hundred units long, as thin as a gun barrel, through any wall in front
of it. With g_flashlightBeam on it is a sheet from the light that widens at the
flashlight's angle out to its reach and stops at the first opaque surface or
character in its way, one point trace per game frame. Off keeps the retail
effect.
=====================
*/
void idActor::FlashlightBeamUpdate( bool firstOn, bool traced ) {
	const char *beamEffect = spawnArgs.GetString( "fx_flashlight", "" );
	if ( !beamEffect[0] ) {
		return;
	}

	const int wanted = ( g_flashlightBeam.GetBool() && flashlightBeamReach > 0.0f ) ? FLASHLIGHT_BEAM_CONE : FLASHLIGHT_BEAM_EFFECT;
	if ( wanted != flashlightBeamMode ) {
		if ( wanted == FLASHLIGHT_BEAM_CONE ) {
			// also stops a retail beam a saved game brought back
			StopEffect( "fx_flashlight", true );
			traced = true;
		} else {
			FreeFlashlightBeam();
			// a restored game brings its own playing effect back
			if ( firstOn || flashlightBeamMode == FLASHLIGHT_BEAM_CONE ) {
				PlayEffect( "fx_flashlight", flashlightJoint, true );
			}
		}
		flashlightBeamMode = wanted;
	}
	if ( flashlightBeamMode != FLASHLIGHT_BEAM_CONE ) {
		return;
	}

	// the beam leaves the flashlight's lens, not the muzzle joint that places
	// the light; it keeps that joint's back-off from walls. The light stays at
	// the joint, as in retail, so the gun never shadows it.
	if ( flashlightLensJoint != flashlightJoint ) {
		UpdateFlashlightLens();
		traced = true;
	}
	const idVec3 direction = flashlight.axis[0];
	const idVec3 beamOrigin = flashlight.origin + flashlightLensOffset * flashlight.axis;
	if ( traced ) {
		trace_t tr;
		gameLocal.TracePoint( this, tr, beamOrigin, beamOrigin + direction * flashlightBeamReach, CONTENTS_OPAQUE | CONTENTS_RENDERMODEL, this );
		flashlightBeamLength = flashlightBeamReach * tr.fraction;
	}
	if ( flashlightBeamLength < 1.0f ) {
		FreeFlashlightBeam();
		return;
	}

	if ( flashlightBeamHandle == -1 ) {
		memset( &flashlightBeam, 0, sizeof( flashlightBeam ) );
		flashlightBeam.hModel = renderModelManager->FindModel( "_CONEBEAM" );
		if ( flashlightBeam.hModel == NULL ) {
			return;
		}
		// Quake 4's smooth additive glow, drawn across the beam: the streaky
		// lightbeam texture is made for thin line particles and stretched into
		// long lines over a wide beam
		flashlightBeam.customShader = declManager->FindMaterial( "gfx/effects/particles_shapes/add_sphere" );
		flashlightBeam.axis = mat3_identity;
		flashlightBeam.noShadow = true;
		flashlightBeam.noSelfShadow = true;
		flashlightBeam.entityNum = entityNumber;
	}

	static const float FLASHLIGHT_BEAM_APEX_WIDTH = 3.0f;	// about the lens
	static const float FLASHLIGHT_BEAM_INTENSITY = 0.3f;
	const idVec3 end = beamOrigin + direction * flashlightBeamLength;
	flashlightBeam.origin = beamOrigin;
	flashlightBeam.shaderParms[ SHADERPARM_RED ] = flashlight.shaderParms[ SHADERPARM_RED ] * FLASHLIGHT_BEAM_INTENSITY;
	flashlightBeam.shaderParms[ SHADERPARM_GREEN ] = flashlight.shaderParms[ SHADERPARM_GREEN ] * FLASHLIGHT_BEAM_INTENSITY;
	flashlightBeam.shaderParms[ SHADERPARM_BLUE ] = flashlight.shaderParms[ SHADERPARM_BLUE ] * FLASHLIGHT_BEAM_INTENSITY;
	flashlightBeam.shaderParms[ SHADERPARM_ALPHA ] = 1.0f;
	flashlightBeam.shaderParms[ SHADERPARM_CONEBEAM_START_WIDTH ] = FLASHLIGHT_BEAM_APEX_WIDTH;
	flashlightBeam.shaderParms[ SHADERPARM_CONEBEAM_REACH ] = flashlightBeamLength / flashlightBeamReach;
	flashlightBeam.shaderParms[ SHADERPARM_BEAM_END_X ] = end.x;
	flashlightBeam.shaderParms[ SHADERPARM_BEAM_END_Y ] = end.y;
	flashlightBeam.shaderParms[ SHADERPARM_BEAM_END_Z ] = end.z;
	flashlightBeam.shaderParms[ SHADERPARM_BEAM_WIDTH ] = FLASHLIGHT_BEAM_APEX_WIDTH + 2.0f * flashlightBeamLength * flashlightBeamSpread;
	flashlightBeam.bounds = flashlightBeam.hModel->Bounds( &flashlightBeam );

	if ( flashlightBeamHandle != -1 ) {
		gameRenderWorld->UpdateEntityDef( flashlightBeamHandle, &flashlightBeam );
	} else {
		flashlightBeamHandle = gameRenderWorld->AddEntityDef( &flashlightBeam );
	}
}

/*
=====================
idActor::FreeFlashlightBeam
=====================
*/
void idActor::FreeFlashlightBeam( void ) {
	if ( flashlightBeamHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( flashlightBeamHandle );
		flashlightBeamHandle = -1;
	}
}

// RAVEN END

/*
=====================
idActor::GetViewPos
=====================
*/
void idActor::GetViewPos( idVec3 &origin, idMat3 &axis ) const {
	origin = GetEyePosition();
	axis = viewAxis;
}

/*
=====================
idActor::CheckFOV
=====================
*/
bool idActor::CheckFOV( const idVec3 &pos, float ang ) const {
	float testAng = ( ang != -1.0f ) ? idMath::Cos( DEG2RAD( ang * 0.5f ) ) : fovDot;
	if ( testAng == 1.0f ) {
		return true;
	}

	if(!GetPhysics()) {
		return false;
	}
	
	float	dot;
	float	dist;
	idVec3	delta;
	
	delta = pos - GetEyePosition();
	dist = delta.LengthFast();

	//NOTE!!!
	//This logic is BACKWARDS, but it's too late in the project
	//for me to feel comfortable fixing this.  It SHOULD be:
	//if ( ang == -1.0f )
	// - MCG
	if ( ang == -1.0f )
	{//not overriding dot test value
		if (dist<fovCloseRange) {
			testAng = fovCloseDot;	// allow a wider FOV if close enough
		}
	}

	// get our gravity normal
	const idVec3 &gravityDir = GetPhysics()->GetGravityNormal();

	// infinite vertical vision, so project it onto our orientation plane
	delta -= gravityDir * ( gravityDir * delta );

	delta.Normalize();
	dot = viewAxis[ 0 ] * delta;

	return ( dot >= testAng );
}

/*
=====================
idActor::HasFOV
=====================
*/

bool idActor::HasFOV( idEntity *ent )
{
	// Fixme: Make this do something, anything.
	return true;
}
// RAVEN END

/*
=====================
idActor::CanSee
=====================
*/
bool idActor::CanSee( const idEntity *ent, bool useFov ) const {
	return CanSeeFrom ( GetEyePosition ( ), ent, useFov );
}

/*
=====================
idActor::CanSeeFrom
=====================
*/
bool idActor::CanSeeFrom ( const idVec3& from, const idEntity *ent, bool useFov ) const {
	idVec3 toPos;

	if ( !ent || ent->IsHidden() ) {
		return false;
	}

	// openQ4 MP-26: an invisible fighter is unseen by monsters (idPlayer::HiddenFromMonsters)
	if ( gameLocal.isMultiplayer && IsType( idAI::GetClassType() ) && ent->IsType( idPlayer::GetClassType() ) &&
		static_cast< const idPlayer * >( ent )->HiddenFromMonsters( from ) ) {
		return false;
	}

	if ( ent->IsType( idActor::Type ) ) {
		toPos  = ((idActor*)ent)->GetEyePosition();
	} else {
		toPos = ent->GetPhysics()->GetAbsBounds().GetCenter ( );
	}

	return CanSeeFrom ( from, toPos, useFov );
}

bool idActor::CanSeeFrom ( const idVec3& from, const idVec3& toPos, bool useFov ) const {
	trace_t tr;

	if ( useFov && !CheckFOV( toPos ) ) {
		return false;
	}
	if ( g_perfTest_aiNoVisTrace.GetBool() ) {
		return true;
	}
	gameLocal.TracePoint( this, tr, from, toPos, MASK_OPAQUE, this );
	if ( tr.fraction >= 1.0f ) { // || ( gameLocal.GetTraceEntity( tr ) == ent ) ) {
		return true;
	}

	return false;
}

/*
=====================
idActor::GetRenderView
=====================
*/
renderView_t *idActor::GetRenderView() {
	renderView_t *rv = idEntity::GetRenderView();
	rv->viewaxis = viewAxis;
	rv->vieworg = GetEyePosition();
	return rv;
}

/***********************************************************************

	Model/Ragdoll

***********************************************************************/

/*
================
idActor::SetCombatModel
================
*/
void idActor::SetCombatModel( void ) {
	idAFAttachment *headEnt;

// RAVEN BEGIN
// bdube: set the combat model reguardless
	if ( 1 ) { // !use_combat_bbox ) {
// RAVEN END
		if ( combatModel ) {
			combatModel->Unlink();
			combatModel->LoadModel( modelDefHandle );
		} else {
// RAVEN BEGIN
// mwhitlock: Dynamic memory consolidation
			RV_PUSH_HEAP_MEM(this);
// RAVEN END
			combatModel = new idClipModel( modelDefHandle );
// RAVEN BEGIN
// mwhitlock: Dynamic memory consolidation
			RV_POP_HEAP();
// RAVEN END
		}

		headEnt = head.GetEntity();
		if ( headEnt ) {
			headEnt->SetCombatModel();
		}
	}
}

/*
================
idActor::GetCombatModel
================
*/
idClipModel *idActor::GetCombatModel( void ) const {
	return combatModel;
}

/*
================
idActor::LinkCombat
================
*/
void idActor::LinkCombat( void ) {
	idAFAttachment *headEnt;

	if ( fl.hidden || use_combat_bbox ) {
		return;
	}

	if ( combatModel ) {
// RAVEN BEGIN
// ddynerman: multiple clip worlds
		combatModel->Link( this, 0, renderEntity.origin, renderEntity.axis, modelDefHandle );
// RAVEN END
	}
	headEnt = head.GetEntity();
	if ( headEnt ) {
		headEnt->LinkCombat();
	}
}

/*
================
idActor::UnlinkCombat
================
*/
void idActor::UnlinkCombat( void ) {
	idAFAttachment *headEnt;

	if ( combatModel ) {
		combatModel->Unlink();
	}
	headEnt = head.GetEntity();
	if ( headEnt ) {
		headEnt->UnlinkCombat();
	}
}

/*
================
idActor::StartRagdoll
================
*/
bool idActor::StartRagdoll( void ) {
	float slomoStart, slomoEnd;
	float jointFrictionDent, jointFrictionDentStart, jointFrictionDentEnd;
	float contactFrictionDent, contactFrictionDentStart, contactFrictionDentEnd;

	// if no AF loaded
	if ( !af.IsLoaded() ) {
		return false;
	}

	// if the AF is already active
	if ( af.IsActive() ) {
		return true;
	}

	// openQ4: the motion a ragdoll inherits in enhanced physics (PHYS-03)
	const idVec3 inheritedVelocity = GetPhysics()->GetLinearVelocity();

		const bool exact = af.HasExactReferencePose( );
	if ( !exact ) {
		// Preserve the standard clearance for immediate ragdolls.
		GetPhysics( )->SetOrigin( GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetGravityNormal( ) * 5.0f );
	}
	UpdateModelTransform( );

	// disable the monster bounding box
	GetPhysics()->DisableClip();

	if ( exact ) {
		af.StartFromCurrentPose( 0 );
	} else {
		af.StartFromCurrentPoseForDeath( spawnArgs.GetInt( "velocityTime", "0" ), inheritedVelocity );
	}

	slomoStart = MS2SEC( gameLocal.time ) + spawnArgs.GetFloat( "ragdoll_slomoStart", "-1.6" );
	slomoEnd = MS2SEC( gameLocal.time ) + spawnArgs.GetFloat( "ragdoll_slomoEnd", "0.8" );

	// do the first part of the death in slow motion
	af.GetPhysics()->SetTimeScaleRamp( slomoStart, slomoEnd );

	jointFrictionDent = spawnArgs.GetFloat( "ragdoll_jointFrictionDent", "0.1" );
	jointFrictionDentStart = MS2SEC( gameLocal.time ) + spawnArgs.GetFloat( "ragdoll_jointFrictionStart", "0.2" );
	jointFrictionDentEnd = MS2SEC( gameLocal.time ) + spawnArgs.GetFloat( "ragdoll_jointFrictionEnd", "1.2" );

	// set joint friction dent
	af.GetPhysics()->SetJointFrictionDent( jointFrictionDent, jointFrictionDentStart, jointFrictionDentEnd );

	contactFrictionDent = spawnArgs.GetFloat( "ragdoll_contactFrictionDent", "0.1" );
	contactFrictionDentStart = MS2SEC( gameLocal.time ) + spawnArgs.GetFloat( "ragdoll_contactFrictionStart", "1.0" );
	contactFrictionDentEnd = MS2SEC( gameLocal.time ) + spawnArgs.GetFloat( "ragdoll_contactFrictionEnd", "2.0" );

	// set contact friction dent
	af.GetPhysics()->SetContactFrictionDent( contactFrictionDent, contactFrictionDentStart, contactFrictionDentEnd );

	// drop any items the actor is holding.  openQ4 MP-26: never in multiplayer:
	// a client's ragdoll is presentation and must not spawn entities of its own,
	// and Horde drops multiplayer items for kills itself
	idList<idEntity *> list;
	if ( !gameLocal.isMultiplayer ) {
		idMoveableItem::DropItems( this, "death", &list );
	}
	for ( int i = 0; i < list.Num(); i++ ) {
		if ( list[i] && list[i]->GetPhysics() )
		{
			idVec3 velocity;
			float pitchDir = gameLocal.random.CRandomFloat()>0.0f?1.0f:-1.0f;
			float yawDir = gameLocal.random.CRandomFloat()>0.0f?1.0f:-1.0f;
			float rollDir = gameLocal.random.CRandomFloat()>0.0f?1.0f:-1.0f;
			velocity.Set( pitchDir*((gameLocal.random.RandomFloat() * 200.0f) + 50.0f),
							yawDir*((gameLocal.random.RandomFloat() * 200.0f) + 50.0f),
							(gameLocal.random.RandomFloat() * 300.0f) + 100.0f );
			list[i]->GetPhysics()->SetAngularVelocity( idVec3( pitchDir*((gameLocal.random.RandomFloat() * 6.0f) + 2.0f),
															yawDir*((gameLocal.random.RandomFloat() * 6.0f) + 2.0f),
															rollDir*((gameLocal.random.RandomFloat() * 10.0f) + 3.0f)));
			if ( gibbed ) {
				//only throw them if we end up gibbed?
				list[i]->GetPhysics()->SetLinearVelocity( velocity );
			}
		}
	}

	// drop any articulated figures the actor is holding
	if ( !gameLocal.isClient ) {
		idAFEntity_Base::DropAFs( this, "death", NULL );
	}

	RemoveAttachments();

// RAVEN BEGIN
// bdube: evaluate one ragdoll frame
	if ( !exact ) {
		RunPhysics( );
	}
// RAVEN END

	return true;
}

static idModeCVar g_broadsword( "broadsword", "1", CVAR_GAME | CVAR_INTEGER | CVAR_NOCHEAT, "0",
								CVAR_GAME | CVAR_INTEGER | CVAR_NOCHEAT,
								"Academy humanoid ragdolls: 0 off, 1 motion or contact, 2 immediate" );

static const char *const ragBonesJK3[] = { "rhand", "lhand", "cranium", "rtalus", "ltalus" };

static bool RagDollJointsJK3( const idAnimator &animator ) {
	for ( const char *name : ragBonesJK3 ) {
		if ( animator.GetJointHandle( name ) == INVALID_JOINT ) {
			return false;
		}
	}
	return true;
}

static bool RagDollContactJK3( idActor &actor ) {
	// G_RagDoll always checks the hands, even before the death animation
	// finishes. The hand traces run to the head rather than the origin.
	idVec3 points[ 5 ];
	for ( int i = 0; i < 5; ++i ) {
		const jointHandle_t joint = actor.GetAnimator( )->GetJointHandle( ragBonesJK3[ i ] );
		idMat3				axis;
		if ( joint == INVALID_JOINT || !actor.GetJointWorldTransform( joint, gameLocal.time, points[ i ], axis ) ) {
			return false;
		}
	}
	idVec3 origin = actor.GetPhysics( )->GetOrigin( );
	origin.z += actor.GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
	for ( int i = 0; i < 5; ++i ) {
		trace_t trace;
		gameLocal.TracePoint( &actor, trace, points[ i ], i < 2 ? points[ 2 ] : origin, MASK_SOLID, &actor );
		if ( trace.fraction != 1.0f ||
			 gameLocal.Contents( &actor, points[ i ], NULL, mat3_identity, MASK_SOLID, &actor ) ) {
			return true;
		}
	}
	return false;
}

void idActor::CaptureDeathVelocity( ) {
	// G_RagDoll samples the dying actor in flight. Preserve that input
	// before the native death state takes over movement.
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 &&
		 !idStr::Icmp( spawnArgs.GetString( "death_af" ), "jk3_humanoid" ) ) {
		spawnArgs.Delete( "deathAirVelocity" );
		if ( !GetPhysics( )->HasGroundContacts( ) ) {
			spawnArgs.Set( "deathAirVelocity", GetPhysics( )->GetLinearVelocity( ).ToString( 9 ) );
		}
	}
}

bool idActor::FinishAuthoredDeath( int deathAnim ) {
	const idAnimBlend *fall	   = animator.CurrentAnim( ANIMCHANNEL_ALL );
	const bool		   playing = fall != NULL && fall->AnimNum( ) == deathAnim && gameLocal.time < fall->GetEndTime( );
	const idAnim	  *clip	   = animator.GetAnim( deathAnim );
	if ( clip != NULL && clip->NumFrames( ) > 0 ) {
		const char			 *ragdollModel = spawnArgs.GetString( "death_af_model" );
		const idDeclModelDef *deathModel   = animator.ModelDef( );
		const bool	supportedModel = ragdollModel[ 0 ] == '\0' ||
									 ( deathModel != NULL && idStr::Icmp( deathModel->GetName( ), ragdollModel ) == 0 );
		const char *figure		   = spawnArgs.GetString( "death_af" );
		const bool	academy =
			!gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( figure, "jk3_humanoid" );
		const int  mode	 = g_broadsword.GetInteger( );
		const bool eligible =
			jkx::AuthoredDeathFigure( academy, spawnArgs.GetBool( "authored_kill" ), supportedModel && figure[ 0 ],
									  spawnArgs.GetBool( "remove_on_death" ) ) &&
			( !academy || jkx::RagDollEligibleJK3( mode, spawnArgs.GetInt( "noRagTime" ), gameLocal.time,
												   spawnArgs.GetBool( "disintegrated" ) ) );
		idActor *holder	  = academy && eligible ? jkx::DeathHolder( *this ) : NULL;
		bool	 admitted = false;
		if ( academy && eligible ) {
			idVec3	   velocity;
			const bool airborne	 = spawnArgs.GetVector( "deathAirVelocity", "0 0 0", velocity );
			const bool immediate = jkx::RagDollImmediateJK3( mode, airborne, velocity.Length( ), holder != NULL );
			admitted			 = animator.GetJointHandle( "pelvis" ) != INVALID_JOINT &&
								   ( immediate ? RagDollJointsJK3( animator ) : RagDollContactJK3( *this ) );
		}
		const jkx::deathHandoffSP_t action = jkx::DeathHandoffSP( playing, eligible, academy, admitted );
		if ( action == jkx::deathHandoffSP_t::Wait ) {
			return false;
		}
		const bool allow = action == jkx::deathHandoffSP_t::Start;
		if ( !allow ) {
			holder = NULL;
		}
		// Raven locks the current model_root frame for an early handoff.
		// Outcast and unobstructed deaths retain JKX's exact final pose.
		const int		   last		 = clip->NumFrames( ) - 1;
		const int reference = playing ? idMath::ClampInt( 0, last, fall->GetFrameNumber( gameLocal.time ) - 1 ) : last;
		const frameBlend_t frame = { 0, reference, reference, 1.0f, 0.0f };
		animator.SetFrame( ANIMCHANNEL_ALL, deathAnim, frame );
		if ( holder ) {
			// Transfer collision exclusion from the old hull to the new AF
			// before the first physics tick. Both saved handles stay intact.
			jkx::SetGrabOwner( *this, *holder, false );
		}
		if ( allow && !StartAuthoredDeathRagdoll( deathAnim, reference ) ) {
			gameLocal.Warning( "JKX could not start authored death ragdoll on '%s'", GetName( ) );
		}
		if ( holder ) {
			jkx::SetGrabOwner( *this, *holder, true );
		}
		if ( academy && !allow && jkx::LogEnabled( d_animation, 2 ) ) {
			gameLocal.Printf( "JKX_DEATH_FRAME_HELD name=%s clip=%s frame=%d joints=%d noRagTime=%d active=%d\n",
							  GetName( ), clip->FullName( ), reference, animator.NumJoints( ),
							  spawnArgs.GetInt( "noRagTime" ), int( af.IsActive( ) ) );
		}
		spawnArgs.Delete( "deathAirVelocity" );
	}
	return true;
}

bool idActor::StartAuthoredDeathRagdoll( int animation, int frame ) {
	const char	 *figure = spawnArgs.GetString( "death_af" );
	const idAnim *clip	 = animator.GetAnim( animation );
	if ( figure[ 0 ] == '\0' || health > 0 || af.IsActive( ) || clip == NULL || frame < 0 ||
		 frame >= clip->NumFrames( ) ) {
		return false;
	}

	// Choose the settling base that faces the same way as the pelvis, so
	// the arms do not reach across the body. Keep the actual fall pose
	// on the animator for StartFromCurrentPose.
	const char *reference	   = clip->FullName( );
	int			referenceFrame = frame;
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( figure, "jk3_humanoid" ) ) {
		idVec3 origin;
		idMat3 axis;
		animator.CreateFrame( gameLocal.time, true );
		if ( GetJointWorldTransform( animator.GetJointHandle( "pelvis" ), gameLocal.time, origin, axis ) ) {
			const char *base = jkx::RagAnimForPositioningJK3( -axis[ 2 ].z, false );
			if ( animator.GetAnim( base ) ) {
				reference	   = base;
				referenceFrame = 0;
			}
		}
	}
	// These keys are serialized with the entity, so native AF restore can reconstruct
	// its declaration from the same reference without another save format field.
	spawnArgs.Set( "af_reference_anim", reference );
	spawnArgs.SetInt( "af_reference_frame", referenceFrame );
	af.SetAnimator( &animator );
	if ( !af.Load( this, figure, true ) ) {
		spawnArgs.Delete( "af_reference_anim" );
		spawnArgs.Delete( "af_reference_frame" );
		return false;
	}

	animator.ClearAllJoints( );
	animator.ForceUpdate( );
	UpdateModelTransform( );
	idList<idJointMat> previous;
	if ( jkx::LogEnabled( d_physics, 3 ) ) {
		previous.SetNum( animator.NumJoints( ) );
		for ( int i = 0; i < previous.Num( ); ++i ) {
			idVec3 origin;
			idMat3 axis;
			if ( !GetJointWorldTransform( jointHandle_t( i ), gameLocal.time, origin, axis ) ) {
				previous.Clear( );
				break;
			}
			previous[ i ].SetTranslation( origin );
			previous[ i ].SetRotation( axis );
		}
	}
	if ( !StartRagdoll( ) ) {
		return false;
	}
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( figure, "jk3_humanoid" ) ) {
		// Academy passes an airborne fraction to the ragdoll solver.
		// Q4 requires the same translation on every body, not just the root.
		idVec3	   velocity;
		const bool airborne = spawnArgs.GetVector( "deathAirVelocity", "0 0 0", velocity );
		for ( int i = 0; i < 3; ++i ) {
			velocity[ i ] = jkx::RagDollVelocityJK3SP( airborne, velocity[ i ], i == 2, g_broadsword.GetInteger( ) );
		}
		for ( int i = 0; i < af.GetPhysics( )->GetNumBodies( ); ++i ) {
			af.GetPhysics( )->SetLinearVelocity( velocity, i );
		}
	}
	spawnArgs.SetInt( "death_af_start", gameLocal.time );
	UpdateModelTransform( );
	if ( previous.Num( ) > 0 ) {
		float positionError = 0.0f;
		float axisError		= 0.0f;
		for ( int i = 0; i < previous.Num( ); ++i ) {
			idVec3 origin;
			idMat3 axis;
			if ( !GetJointWorldTransform( jointHandle_t( i ), gameLocal.time, origin, axis ) ) {
				gameLocal.Warning( "JKX ragdoll pose receipt missing joint %d on '%s'", i, GetName( ) );
				return true;
			}
			positionError		 = Max( positionError, ( origin - previous[ i ].ToVec3( ) ).Length( ) );
			const idMat3 oldAxis = previous[ i ].ToMat3( );
			for ( int row = 0; row < 3; ++row ) {
				axisError = Max( axisError, ( axis[ row ] - oldAxis[ row ] ).Length( ) );
			}
		}
		gameLocal.Printf(
			"JKX_RAGDOLL_FINAL_FRAME name=%s clip=%s frame=%d joints=%d position_error=%.6f axis_error=%.6f\n",
			GetName( ), clip->FullName( ), frame, previous.Num( ), positionError, axisError );
	}
	return true;
}

/*
================
idActor::StopRagdoll
================
*/
void idActor::StopRagdoll( void ) {
	if ( af.IsActive() ) {
		af.Stop();
	}
}

/*
================
idActor::UpdateAnimationControllers
================
*/
static bool UsesGroundGait( const idAnimBlend *blend ) {
	const char		 *pose	  = blend->AnimFullName( );
	const char *const gaits[] = { "idle",
								  "walk",
								  "run",
								  "crouch",
								  "stand",
								  "BOTH_STAND",
								  "BOTH_WALK",
								  "BOTH_RUN",
								  "BOTH_STRAFE",
								  "BOTH_TURN",
								  "BOTH_CROUCH",
								  "BOTH_SABERFAST_STANCE",
								  "BOTH_SABERSLOW_STANCE" };
	for ( const char *gait : gaits ) {
		if ( !idStr::Icmpn( pose, gait, idStr::Length( gait ) ) ) {
			return true;
		}
	}
	return false;
}

static idCVar cg_turnAnims( "cg_turnAnims", "0", CVAR_GAME | CVAR_BOOL,
							"Play standing turn animations in JKX campaigns" );

void idActor::UpdateTurnPose( ) {
	if ( !cg_turnAnims.GetBool( ) || gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET || health <= 0 ||
		 af.IsActive( ) || gameLocal.inCinematic || gameLocal.GetCamera( ) || GetBindMaster( ) ||
		 vehicleController.GetVehicle( ) ) {
		if ( turnSampleTime >= 0 ) {
			turnSampleTime = -1;
			animator.SetLegOverlay( 0, INVALID_JOINT, gameLocal.time );
		}
		return;
	}
	if ( turnSampleTime == gameLocal.time ) {
		return;
	}

	const float yaw =
		IsType( idPlayer::Type ) ? static_cast<idPlayer *>( this )->viewAngles.yaw : viewAxis[ 0 ].ToYaw( );
	const bool turning = turnSampleTime >= 0 && turnSampleTime < gameLocal.time && yaw != turnSampleYaw;
	turnSampleTime	   = gameLocal.time;
	turnSampleYaw	   = yaw;

	int			  turn = 0;
	jointHandle_t hips = INVALID_JOINT;
	if ( turning && GetPhysics( )->GetLinearVelocity( ) == vec3_origin ) {
		const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_ALL );
		if ( !legs->AnimNum( ) ) {
			legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
		}
		if ( legs->AnimNum( ) ) {
			const char *pose = legs->AnimFullName( );
			if ( !idStr::Icmp( pose, "idle" ) ) {
				const idAnim *stand = animator.GetAnim( animator.GetAnim( "BOTH_STAND1" ) );
				if ( stand && legs->Anim( ) && stand->MD5Anim( 0 ) == legs->Anim( )->MD5Anim( 0 ) ) {
					pose = "BOTH_STAND1";
				}
			}
			const char *clip = jkx::TurnAnimForLegsAnim( pose, GetGameTitle( ) == jkx::GAME_JK3 );
			if ( clip ) {
				hips = animator.GetJointHandle( "pelvis" );
				if ( hips != INVALID_JOINT ) {
					turn = animator.GetAnim( clip );
				}
			}
		}
	}
	// Raven's CG_PlayerAnimation leaves the real leg timer alone. A local
	// foot shuffle must never strand a script waiting for that animation.
	animator.SetLegOverlay( turn, hips, gameLocal.time );
}

bool idActor::UpdateAnimationControllers( void ) {
	if ( !gameLocal.isMultiplayer && gameLocal.isNewFrame && spawnArgs.FindKey( "heldClient" ) ) {
		jkx::BodyDragUpdate( *this );
	}
	UpdateTurnPose( );

	const bool terrain = spawnArgs.GetBool( "terrain_foot_placement" );
	bool	   placed  = false;
	if ( terrain && !walkIK.IsInitialized( ) ) {
		walkIK.ClearJointMods( );
	} else if ( terrain ) {
		const idAnimBlend *legs = animator.CurrentAnim( ANIMCHANNEL_LEGS );
		const idAnimBlend *full = animator.CurrentAnim( ANIMCHANNEL_ALL );
		const bool		   gait = full->AnimNum( ) ? UsesGroundGait( full ) : UsesGroundGait( legs );
		if ( health > 0 && !af.IsActive( ) && !gameLocal.inCinematic && !gameLocal.GetCamera( ) && !GetBindMaster( ) &&
			 !vehicleController.GetVehicle( ) && gait &&
			 ( GetPhysics( )->HasGroundContacts( ) || spawnArgs.GetBool( "shallow_step" ) ) ) {
			walkIK.Evaluate( );
			placed = true;
		} else {
			walkIK.ClearJointMods( );
		}
	}

	if ( af.IsActive() ) {
		return idAFEntity_Gibbable::UpdateAnimationControllers();
	} else {
		animator.ClearAFPose();
	}

	if ( !terrain && walkIK.IsInitialized( ) ) {
		walkIK.Evaluate();
		return true;
	}

	idMat3			  axis;
	idAnimatedEntity* headEnt = head.GetEntity( );
	if ( !headEnt ) {
		headEnt = this;
	}
	
	// Dynamically update the eye offset if a joint was specified
	if ( eyeOffsetJoint != INVALID_JOINT ) {
		headEnt->GetJointWorldTransform( eyeOffsetJoint, gameLocal.time, eyeOffset, axis );
		eyeOffset = (eyeOffset - GetPhysics()->GetOrigin()) * viewAxis.Transpose( );
	}

	if ( DebugFilter( ai_debugMove ) ) { // RED = Eye Pos & orientation
		gameRenderWorld->DebugArrow( colorRed, GetEyePosition(), GetEyePosition() + viewAxis[ 0 ] * 32.0f, 4, gameLocal.msec );
	}

	// Dynamically update the chest offset if a joint was specified
	if ( chestOffsetJoint != INVALID_JOINT ) {
		GetJointWorldTransform( chestOffsetJoint, gameLocal.time, chestOffset, axis );
		chestOffset = ( chestOffset - GetPhysics()->GetOrigin() ) * viewAxis.Transpose();
	}

	if ( DebugFilter( ai_debugMove ) ) { // RED = Eye Pos & orientation
		gameRenderWorld->DebugArrow( colorPink, GetChestPosition(), GetChestPosition() + viewAxis[ 0 ] * 32.0f, 4, gameLocal.msec );
	}

	return placed;
}

/*
================
idActor::RemoveAttachments
================
*/
void idActor::RemoveAttachments( void ) {
	int i;
	idEntity *ent;

	// remove any attached entities
	for( i = 0; i < attachments.Num(); i++ ) {
		ent = attachments[ i ].ent.GetEntity();
		if ( ent && ent->spawnArgs.GetBool( "remove" ) ) {
			ent->PostEventMS( &EV_Remove, 0 );
		}
	}
}

/*
================
idActor::Attach
================
*/
void idActor::Attach( idEntity *ent ) {
	idVec3			origin;
	idMat3			axis;
	jointHandle_t	joint;
	idStr			jointName;
	idAttachInfo	&attach = attachments.Alloc();
	idAngles		angleOffset;
	idVec3			originOffset;

	jointName = ent->spawnArgs.GetString( "joint" );
	joint = animator.GetJointHandle( jointName );
	if ( joint == INVALID_JOINT ) {
		gameLocal.Error( "Joint '%s' not found for attaching '%s' on '%s'", jointName.c_str(), ent->GetClassname(), name.c_str() );
	}

	angleOffset = ent->spawnArgs.GetAngles( "angles" );
	originOffset = ent->spawnArgs.GetVector( "origin" );

	attach.channel = animator.GetChannelForJoint( joint );
	GetJointWorldTransform( joint, gameLocal.time, origin, axis );
	attach.ent = ent;

	idVec3 jointOffset;
	if ( ent->spawnArgs.GetVector( "joint_local_offset", NULL, jointOffset ) ) {
		origin += jointOffset * axis;
	}
	ent->SetOrigin( origin + originOffset * renderEntity.axis );
	idMat3 rotate = angleOffset.ToMat3();
	idMat3 newAxis = rotate * axis;
	ent->SetAxis( newAxis );
	ent->BindToJoint( this, joint, true );
	ent->cinematic = cinematic;
}

static bool ReadCinematicPropVector( const idDict &args, const char *key, idVec3 &result ) {
	const char *text = args.GetString( key );
	char		extra;
	if ( sscanf( text, "%f %f %f %c", &result.x, &result.y, &result.z, &extra ) != 3 ) {
		return false;
	}
	for ( int i = 0; i < 3; ++i ) {
		if ( !( result[ i ] >= -4096.0f && result[ i ] <= 4096.0f ) ) {
			return false;
		}
	}
	return true;
}

void idActor::Event_CinematicHandProp( int hand, const char *prop ) {
	const bool remove  = !idStr::Icmp( prop, "none" );
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;

	// Q3_AddLHandModel / Q3_AddRHandModel bind the exact GLM specified by SET.
	// The separate scepter is not the equipped hilt and staff mesh.
	static const struct cinematicProp_t {
		const char *name;
		const char *model;
	} props[] = {
		{ "datapad", "cin_datapad_model" },
		{ "crystal", "cinematic_crystal_prop_model" },
		{ "scepter", "cin_scepter_model" },
		{ "scepter_only", "cin_scepter_only_model" },
		{ "beerglass", "cinematic_beerglass_prop_model" },
	};

	const char *fallback = NULL;
	if ( !idStr::Icmp( prop, "comlink" ) ) {
		fallback = academy ? "cin_comlink_model" : "cinematic_comlink_prop_model";
	} else {
		for ( const cinematicProp_t &entry : props ) {
			if ( !idStr::Icmp( prop, entry.name ) ) {
				fallback = entry.model;
				break;
			}
		}
	}
	const bool saber = hand == 1 && !idStr::Icmp( prop, "saber" ) && academy;
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ||
		 ( hand != 0 && hand != 1 ) || ( !remove && !fallback && !saber ) ) {
		gameLocal.Warning( "JKX_CINEMATIC_PROP_INVALID on '%s' (hand %d, prop '%s')", GetName( ), hand, prop );
		idThread::ReturnInt( 0 );
		return;
	}
	idEntity *previous		= NULL;
	int		  previousIndex = -1;
	// Raven retains one cinematicModel index for both hands. Either
	// remove command addresses the last prop, never the equipped hilt.
	for ( int i = attachments.Num( ) - 1; i >= 0; --i ) {
		idEntity *attachment = attachments[ i ].ent.GetEntity( );
		if ( !attachment || attachment->GetBindMaster( ) != this ||
			 !attachment->spawnArgs.FindKey( "cinematic_prop_hand" ) ) {
			continue;
		}
		const bool hilt = attachment->spawnArgs.GetBool( "weapon_attachment" );
		if ( remove && spawnArgs.FindKey( "cinematicModelId" ) &&
			 spawnArgs.GetInt( "cinematicModelId" ) != gameLocal.GetSpawnId( attachment ) ) {
			continue;
		}
		// A prop add allocates a fresh model, even on the same hand.
		// Only the separate equipped saber path replaces its own binding.
		if ( ( remove && !hilt ) ||
			 ( saber && hilt && attachment->spawnArgs.GetInt( "cinematic_prop_hand" ) == hand ) ) {
			previous	  = attachment;
			previousIndex = i;
			break;
		}
	}
	if ( !remove ) {
		const char *model	  = saber ? NULL : spawnArgs.GetString( va( "cinematic_%s_model", prop ), fallback );
		const char *side  = hand == 0 ? "left" : "right";
		const char *jointName = spawnArgs.GetString( va( "cinematic_hand_%s_joint", side ) );
		const bool	authored  = *jointName != '\0';
		if ( !authored ) {
			jointName = hand == 0 ? "lhang_tag_bone" : "rhang_tag_bone";
		}
		if ( saber ) {
			const idPlayer *player = gameLocal.GetLocalPlayer( );
			const idDict   &actor =
				spawnArgs.GetBool( "custom_character" ) && player && player->GetGameTitle( ) == jkx::GAME_JK3
					? player->spawnArgs
					: spawnArgs;
			const char	 *name		 = actor.GetString( "sab_primary", actor.GetString( "saber", "single_1" ) );
			const idDict *definition = gameLocal.FindEntityDefDict( va( "jk3_saber_%s", name ), false );
			model					 = definition ? definition->GetString( "hilt" ) : "";
			jointName				 = spawnArgs.GetString( "saber_hand", "rhang_tag_bone" );
		}
		const jointHandle_t joint	  = animator.GetJointHandle( jointName );
		idVec3				offset;
		idVec3				angles;
		idVec3				worldOrigin;
		idMat3				worldAxis;
		if ( saber ) {
			offset = spawnArgs.GetVector( "saber_hand_origin" );
			idMat3 handAxis;
			spawnArgs.GetMatrix( "saber_hand_axis", "1 0 0 0 1 0 0 0 1", handAxis );
			const idAngles orientation = handAxis.ToAngles( );
			angles.Set( orientation.pitch, orientation.yaw, orientation.roll );
		} else if ( !authored ) {
			// Converted humanoid tag bones carry the position directly.
			offset.Zero( );
			angles.Set( 0, -90, hand == 0 ? 0 : 180 );
		}
		if ( joint == INVALID_JOINT ||
			 ( !saber && authored &&
			   ( !ReadCinematicPropVector( spawnArgs, va( "cinematic_hand_%s_offset", side ), offset ) ||
				 !ReadCinematicPropVector( spawnArgs, va( "cinematic_hand_%s_angles", side ), angles ) ) ) ||
			 !GetJointWorldTransform( joint, gameLocal.time, worldOrigin, worldAxis ) ) {
			gameLocal.Warning( "JKX_CINEMATIC_PROP_BOLT_MISSING '%s' on '%s' (%s hand)", prop, GetName( ), side );
			idThread::ReturnInt( 0 );
			return;
		}
		if ( !CinematicPropModelAvailable( model ) ) {
			gameLocal.Warning( "JKX_CINEMATIC_PROP_ASSET_MISSING '%s' on '%s'", model, GetName( ) );
			idThread::ReturnInt( 0 );
			return;
		}
		if ( saber && previous != NULL && idStr::Icmp( previous->spawnArgs.GetString( "model" ), model ) == 0 ) {
			spawnArgs.SetBool( "weapon_none", false );
			spawnArgs.SetBool( "saber_active", false );
			spawnArgs.SetInt( "sab_mask1", 0 );
			idThread::ReturnInt( 1 );
			return;
		}
		idDict args;
		args.Set( "classname", "cinematic_hand_prop" );
		args.Set( "model", model );
		args.Set( "remove", "1" );
		args.Set( "joint", jointName );
		if ( saber ) {
			args.SetBool( "weapon_attachment", true );
		}
		args.SetInt( "cinematic_prop_hand", hand );
		args.SetVector( "joint_local_offset", offset );
		args.SetAngles( "angles", idAngles( angles.x, angles.y, angles.z ) );
		idEntity *attachment = NULL;
		if ( !gameLocal.SpawnEntityDef( args, &attachment ) || attachment == NULL ) {
			gameLocal.Warning( "JKX_CINEMATIC_PROP_SPAWN_FAILED '%s' on '%s'", prop, GetName( ) );
			idThread::ReturnInt( 0 );
			return;
		}
		const int added = attachments.Num( );
		Attach( attachment );
		if ( attachment->GetBindMaster( ) != this ) {
			attachments.RemoveIndex( added );
			attachment->Hide( );
			attachment->PostEventMS( &EV_Remove, 0 );
			gameLocal.Warning( "JKX_CINEMATIC_PROP_BIND_FAILED '%s' on '%s'", prop, GetName( ) );
			idThread::ReturnInt( 0 );
			return;
		}
		if ( saber ) {
			spawnArgs.SetBool( "weapon_none", false );
			spawnArgs.SetBool( "saber_active", false );
			spawnArgs.SetInt( "sab_mask1", 0 );
		} else {
			spawnArgs.SetInt( "cinematicModelId", gameLocal.GetSpawnId( attachment ) );
		}
		if ( IsHidden( ) ) {
			attachment->Hide( );
		}
	}
	if ( previous != NULL ) {
		previous->Hide( );
		previous->Unbind( );
		previous->PostEventMS( &EV_Remove, 0 );
		attachments.RemoveIndex( previousIndex );
	}
	idThread::ReturnInt( 1 );
}

idEntity* idActor::FindAttachment( const char* attachmentName )
{
	idEntity *ent = NULL;
	const char* fullName = va("idAFAttachment_%s",attachmentName);
	// find the specified attachment
	for( int i = 0; i < attachments.Num(); i++ ) {
		ent = attachments[ i ].ent.GetEntity();
		if ( ent && !ent->name.CmpPrefix(fullName) ) {
			return ent;
		}
	}
	return NULL;
}

void idActor::HideAttachment( const char* attachmentName )
{
	idEntity *ent = FindAttachment( attachmentName );
	if ( ent )
	{
		ent->Hide();
	}
}

void idActor::ShowAttachment( const char* attachmentName )
{
	idEntity *ent = FindAttachment( attachmentName );
	if ( ent )
	{
		ent->Show();
	}
}

/*
================
idActor::Teleport
================
*/
void idActor::Teleport( const idVec3 &origin, const idAngles &angles, idEntity *destination ) {
	jkxSaberMoveController::Discontinuity( *this );
	jkx::ResetActorHistorySP( *this );
	GetPhysics()->SetOrigin( origin + idVec3( 0, 0, CM_CLIP_EPSILON ) );
	GetPhysics()->SetLinearVelocity( vec3_origin );

	viewAxis = angles.ToMat3();

	UpdateVisuals();

	if ( !IsHidden() ) {
		// kill anything at the new position
		gameLocal.KillBox( this );
	}
}

/*
================
idActor::GetDeltaViewAngles
================
*/
const idAngles &idActor::GetDeltaViewAngles( void ) const {
	return deltaViewAngles;
}

/*
================
idActor::SetDeltaViewAngles
================
*/
void idActor::SetDeltaViewAngles( const idAngles &delta ) {
	deltaViewAngles = delta;
}

/*
================
idActor::HasEnemies
================
*/
bool idActor::HasEnemies( void ) const {
	idActor *ent;

	for( ent = enemyList.Next(); ent != NULL; ent = ent->enemyNode.Next() ) {
		if ( !ent->fl.hidden ) {
			return true;
		}
	}

	return false;
}

/*
================
idActor::ClosestEnemyToPoint
================
*/
idActor *idActor::ClosestEnemyToPoint( const idVec3 &pos, float maxRange, bool returnFirst, bool checkPVS ) {
	idActor		*ent;
	idActor		*bestEnt;
	float		bestDistSquared;
	float		distSquared;
	idVec3		delta;
	pvsHandle_t pvs;
	
	//just to supress the compiler warning
    pvs.i = 0;

	if ( checkPVS ) {
		// Setup our local variables used in the search
		pvs	 = gameLocal.pvs.SetupCurrentPVS( GetPVSAreas(), GetNumPVSAreas() );
	}

	bestDistSquared = maxRange?(maxRange*maxRange):idMath::INFINITY;
	bestEnt = NULL;
	for( ent = enemyList.Next(); ent != NULL; ent = ent->enemyNode.Next() ) {
		if ( ent->fl.hidden ) {
			continue;
		}
		delta = ent->GetPhysics()->GetOrigin() - pos;
		distSquared = delta.LengthSqr();
		if ( distSquared < bestDistSquared ) {
			if ( checkPVS ) {
				// If this enemy isnt in the same pvps then use them as a backup
				if ( pvs.i >= 0 
					&& pvs.i < MAX_CURRENT_PVS
					&& !gameLocal.pvs.InCurrentPVS( pvs, ent->GetPVSAreas(), ent->GetNumPVSAreas() ) ) {
					continue;
				}
			}
			bestEnt = ent;
			bestDistSquared = distSquared;
			if ( returnFirst ) {
				break;
			}
		}
	}

	if ( checkPVS ) {
		gameLocal.pvs.FreeCurrentPVS( pvs );
	}
	return bestEnt;
}

/*
================
idActor::EnemyWithMostHealth
================
*/
idActor *idActor::EnemyWithMostHealth() {
	idActor		*ent;
	idActor		*bestEnt;

	int most = -9999;
	bestEnt = NULL;
	for( ent = enemyList.Next(); ent != NULL; ent = ent->enemyNode.Next() ) {
		if ( !ent->fl.hidden && ( ent->health > most ) ) {
			bestEnt = ent;
			most = ent->health;
		}
	}
	return bestEnt;
}

/*
================
idActor::OnLadder
================
*/
bool idActor::OnLadder( void ) const {
	return false;
}

/*
==============
idActor::GetAASLocation
==============
*/
void idActor::GetAASLocation( idAAS *aas, idVec3 &pos, int &areaNum ) const {
	idVec3		size;
	idBounds	bounds;

	GetFloorPos( 64.0f, pos );
	if ( !aas ) {
		areaNum = 0;
		return;
	}
	
	size = aas->GetSettings()->boundingBoxes[0][1];
	bounds[0] = -size;
	size.z = 32.0f;
	bounds[1] = size;

	areaNum = aas->PointReachableAreaNum( pos, bounds, AREA_REACHABLE_WALK );
	if ( areaNum ) {
		aas->PushPointIntoAreaNum( areaNum, pos );
	}
}

/***********************************************************************

	animation state

***********************************************************************/

/*
=====================
idActor::StopAnimState
=====================
*/
void idActor::StopAnimState( int channel ) {
	GetAnimState( channel ).Shutdown ( );
}

/*
=====================
idActor::PostAnimState
=====================
*/
void idActor::PostAnimState( int channel, const char* statename, int blendFrames, int delay, int flags ) {
	GetAnimState( channel ).PostState( statename, blendFrames, delay, flags );
}

/*
=====================
idActor::SetAnimState
=====================
*/
void idActor::SetAnimState( int channel, const char *statename, int blendFrames, int flags ) {
	switch ( channel ) {
		case ANIMCHANNEL_HEAD :
			headAnim.GetStateThread().Clear();
			break;
			
		case ANIMCHANNEL_TORSO :
			torsoAnim.GetStateThread().Clear();
			legsAnim.Enable( blendFrames );
			break;

		case ANIMCHANNEL_LEGS :
			legsAnim.GetStateThread().Clear();
			torsoAnim.Enable( blendFrames );
			break;
	}		

	OnStateChange( channel );
	
	PostAnimState( channel, statename, blendFrames, 0, flags );
}

/*
=====================
idActor::OnStateChange
=====================
*/
void idActor::OnStateChange ( int channel ) {
	allowEyeFocus = true;

	// Only clear eye focus on head channel change
	if ( channel == ANIMCHANNEL_HEAD ) {
		return;
	}

	disablePain = false;
}

/*
=====================
idActor::OnFriendlyFire
=====================
*/
void idActor::OnFriendlyFire ( idActor* attacker ) {
}

/*
=====================
idActor::UpdateAnimState
=====================
*/
void idActor::UpdateAnimState( void ) {
// RAVEN BEGIN
// jnewquist: Tag scope and callees to track allocations using "new".
	MEM_SCOPED_TAG(tag,MA_ANIM);
// RAVEN END
	headAnim.UpdateState();
	if ( health > 0 && jkxSaberMoveController::IsPaired( this ) ) {
		return;
	}
	// Wampa_DropVictim resumes NPC thinking immediately, but the idle
	// controllers must not take back either protected body channel early.
	if ( GetGameTitle( ) == jkx::GAME_JK3 && health > 0 && spawnArgs.FindKey( "anim_hold_until" ) &&
		 ( gameLocal.isMultiplayer || spawnArgs.GetInt( "monsterReleaseEnd" ) > gameLocal.time ) ) {
		const jkx::animationHold_t hold = jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time );
		if ( !hold.upper ) {
			torsoAnim.UpdateState( );
		}
		if ( !hold.lower ) {
			legsAnim.UpdateState( );
		}
		return;
	}
	torsoAnim.UpdateState();
	legsAnim.UpdateState();
}

/*
=====================
idActor::GetAnim
=====================
*/
int idActor::GetAnim( int channel, const char *animname, bool forcePrefix ) {
	int			anim;
	const char *temp;
	idAnimator *animatorPtr;

	if ( channel == ANIMCHANNEL_HEAD ) {
		if ( !head.GetEntity() ) {
			return 0;
		}
		animatorPtr = head.GetEntity()->GetAnimator();
	} else {
		animatorPtr = &animator;
	}

	// Allow for anim substitution
	animname = spawnArgs.GetString ( va("anim %s", animname ), animname );

	if ( animPrefix.Length() ) {
		temp = va( "%s_%s", animPrefix.c_str(), animname );
		anim = animatorPtr->GetAnim( temp );
		if ( anim ) {
			return anim;
		} else if ( forcePrefix ) {
			return NULL;
		}
	}

	anim = animatorPtr->GetAnim( animname );

	return anim;
}

/*
===============
idActor::SyncAnimChannels
===============
*/
void idActor::SyncAnimChannels( int channel, int syncToChannel, int blendFrames ) {
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && health > 0 &&
		 spawnArgs.FindKey( "anim_hold_until" ) ) {
		const jkx::animationHold_t hold = jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time );
		if ( ( channel == ANIMCHANNEL_TORSO && hold.upper ) || ( channel == ANIMCHANNEL_LEGS && hold.lower ) ) {
			return;
		}
	}
	idAnimator		*headAnimator;
	idAFAttachment	*headEnt;
	int				anim;
	idAnimBlend		*syncAnim;
	int				starttime;
	int				blendTime;
	int				cycle;

	blendTime = FRAME2MS( blendFrames );
	if ( syncToChannel == ANIMCHANNEL_LEGS && channel == ANIMCHANNEL_TORSO && IsType( jkxNPC::Type ) ) {
		blendTime = static_cast<jkxNPC *>( this )->GaitBlendTime(
			channel, animator.CurrentAnim( syncToChannel )->Anim( ), blendTime );
	}
	if ( channel == ANIMCHANNEL_HEAD ) {
		headEnt = head.GetEntity();
		if ( headEnt ) {
			headAnimator = headEnt->GetAnimator();
			syncAnim = animator.CurrentAnim( syncToChannel );
			if ( syncAnim ) {
				anim = headAnimator->GetAnim( syncAnim->AnimFullName() );
				if ( !anim ) {
					anim = headAnimator->GetAnim( syncAnim->AnimName() );
				}
				if ( anim ) {
					cycle = animator.CurrentAnim( syncToChannel )->GetCycleCount();
					starttime = animator.CurrentAnim( syncToChannel )->GetStartTime();
					headAnimator->PlayAnim( ANIMCHANNEL_LEGS, anim, gameLocal.time, blendTime );
					headAnimator->CurrentAnim( ANIMCHANNEL_LEGS )->SetCycleCount( cycle );
					headAnimator->CurrentAnim( ANIMCHANNEL_LEGS )->SetStartTime( starttime );
				} else {
					headEnt->PlayIdleAnim( ANIMCHANNEL_LEGS, blendTime );
				}
			}
		}
	} else if ( syncToChannel == ANIMCHANNEL_HEAD ) {
		headEnt = head.GetEntity();
		if ( headEnt ) {
			headAnimator = headEnt->GetAnimator();
			syncAnim = headAnimator->CurrentAnim( ANIMCHANNEL_LEGS );
			if ( syncAnim ) {
				anim = GetAnim( channel, syncAnim->AnimFullName() );
				if ( !anim ) {
					anim = GetAnim( channel, syncAnim->AnimName() );
				}
				if ( anim ) {
					cycle = headAnimator->CurrentAnim( ANIMCHANNEL_LEGS )->GetCycleCount();
					starttime = headAnimator->CurrentAnim( ANIMCHANNEL_LEGS )->GetStartTime();
					animator.PlayAnim( channel, anim, gameLocal.time, blendTime );
					animator.CurrentAnim( channel )->SetCycleCount( cycle );
					animator.CurrentAnim( channel )->SetStartTime( starttime );
				}
			}
		}
	} else {
		animator.SyncAnimChannels( channel, syncToChannel, gameLocal.time, blendTime );
	}
}

/***********************************************************************

	Damage

***********************************************************************/

/*
============
idActor::Gib
============
*/
void idActor::Gib( const idVec3 &dir, const char *damageDefName ) {
	// for multiplayer we use client-side models
	if ( gameLocal.isMultiplayer ) {
		return;
	}
	// only gib once
	if ( gibbed ) {
		return;
	}
	idAFEntity_Gibbable::Gib( dir, damageDefName );
	if ( head.GetEntity() ) {
		head.GetEntity()->Hide();
	}
	StopSound( SND_CHANNEL_VOICE, false );
	
	// an actor frozen solid shatters instead ("freezegib" damage)
	const idDict *damageDef = gameLocal.FindEntityDefDict( damageDefName, false );
	const char *gibEffect = ( damageDef != NULL && damageDef->GetBool( "freezegib" ) ) ? "fx_freezegib" : "fx_gib";
	gameLocal.PlayEffect ( spawnArgs, gibEffect, GetPhysics()->GetOrigin(), GetPhysics()->GetAxis() );
}

void idActor::CheckDeathObjectives( void )
{
	idPlayer *player = gameLocal.GetLocalPlayer();

	if ( !player || !player->GetObjectiveHud() ) {
		return;
	}

	if ( spawnArgs.GetString( "objectivetitle_failed", NULL ) ) {
		player->GetObjectiveHud()->SetStateString( "objective", "2" );
		player->GetObjectiveHud()->SetStateString( "objectivetext", common->GetLocalizedString( spawnArgs.GetString( "objectivetext_failed" ) ) );
		player->GetObjectiveHud()->SetStateString( "objectivetitle", common->GetLocalizedString( spawnArgs.GetString( "objectivetitle_failed" ) ) );

		player->FailObjective( spawnArgs.GetString( "objectivetitle_failed" ) );
	}

	if ( spawnArgs.GetString( "objectivetitle_completed", NULL ) ) {
		player->GetObjectiveHud()->SetStateString( "objective", "2" );
		player->GetObjectiveHud()->SetStateString( "objectivetext", common->GetLocalizedString( spawnArgs.GetString( "objectivetext_completed" ) ) );
		player->GetObjectiveHud()->SetStateString( "objectivetitle", common->GetLocalizedString( spawnArgs.GetString( "objectivetitle_completed" ) ) );

		player->CompleteObjective( spawnArgs.GetString( "objectivetitle_completed" ) );
	}
}

static void CheckScriptDeath( idActor &actor, const idEntity *attacker, int before, bool bypass, bool noKill ) {
	if ( actor.health > 0 || before <= 0 ||
		 jkx::CampaignTitle( actor.GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ||
		 !actor.IsType( jkxNPC::Type ) ) {
		return;
	}
	jkxNPC	  &npc			 = static_cast<jkxNPC &>( actor );
	const bool playerHitAlly = attacker == gameLocal.GetLocalPlayer( ) && npc.ReceivesAlliedHit( attacker );
	if ( !jkx::ScriptSurvives( before, actor.health, actor.spawnArgs.GetBool( "script_undying" ), bypass, playerHitAlly,
							   noKill ) ) {
		return;
	}
	const bool opposingClient =
		attacker && attacker->IsType( idActor::Type ) && static_cast<const idActor *>( attacker )->team != actor.team;
	const bool twin = actor.IsType( jkxJedi::Type ) && static_cast<jkxJedi &>( actor ).RoshTwinPresentJK3SP( );
	if ( jkx::ScriptDeathCallbackSP( opposingClient, twin ) ) {
		npc.ActivateBehaviorSlot( "death_function" );
	}
	actor.health = 1;
}

bool idActor::UsesDamageImpulse( const idEntity &victim ) {
	if ( victim.health <= 0 || !victim.fl.takedamage || victim.GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return false;
	}
	return victim.IsType( idPlayer::Type ) || ( !gameLocal.isMultiplayer && victim.IsType( jkxNPC::Type ) );
}

/*
============
idActor::Damage

this		entity that is being damaged
inflictor	entity that is causing the damage
attacker	entity that caused the inflictor to damage targ
	example: this=monster, inflictor=rocket, attacker=player

dir			direction of the attack for knockback in global space
point		point at which the damage is being inflicted, used for headshots
damage		amount of damage being inflicted

inflictor, attacker, dir, and point can be NULL for environmental effects

Bleeding wounds and surface overlays are applied in the collision code that
calls Damage()
============
*/
void idActor::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, 
					  const char *damageDefName, const float damageScale, const int location ) {
	if ( !fl.takedamage ) {
		return;
	}

	if ( !inflictor ) {
		inflictor = gameLocal.world;
	}
	if ( !attacker ) {
		attacker = gameLocal.world;
	}

	const idDict *damageDef = gameLocal.FindEntityDefDict( damageDefName, false );
	if ( !damageDef ) {
		gameLocal.Error( "Unknown damageDef '%s'", damageDefName );
	}

	const jkx::gameTitle_t campaign = jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( jkx::ActorDamageGuard( spawnArgs, campaign, gameLocal.time, damageDef->GetBool( "noProtection" ) ) &&
		 !( inflictor && inflictor->spawnArgs.GetBool( "walkway_hurt" ) &&
			!idStr::Icmp( damageDefName, "damage_walkway" ) ) ) {
		return;
	}
	if ( campaign != jkx::TITLE_UNSET &&
		 !jkx::ScriptWeaponDamageSP( true, false, spawnArgs.GetBool( "heavy_weapon_only" ), false,
									 damageDef->GetBool( "filter_heavy" ) ) ) {
		return;
	}
	if ( SpawnDamageEntity( damageDef, attacker, location ) ) {
		return;
	}

	// openQ4 MP-26: multiplayer monsters (Horde's) fight on one side and do not
	// hurt each other. Check this BEFORE GetDamageForLocation so friendly crossfire
	// and unowned hazards cannot strip stateful armor/weakpoints (Tank/PainLord).
	if ( gameLocal.isMultiplayer && attacker != this && IsType( idAI::GetClassType() ) ) {
		const bool fromMonster = attacker->IsType( idAI::GetClassType() ) && static_cast< idActor * >( attacker )->team == team;
		const bool unownedShot = inflictor->IsType( idProjectile::GetClassType() ) && !attacker->IsType( idPlayer::GetClassType() );
		// Academy's OnSameTeam excludes ordinary free-team NPCs. Fett
		// explicitly requests DAMAGE_IGNORE_TEAM on his direct flame trace.
		const bool arenaFlame = fromMonster && inflictor == attacker && damageDef->GetBool( "noTeam" ) &&
								GetGameTitle( ) == jkx::GAME_JK3 && attacker->GetGameTitle( ) == jkx::GAME_JK3 &&
								IsType( jkxNPC::Type ) && attacker->IsType( jkxNPC::Type ) &&
								!idStr::Icmp( damageDefName, "damage_boba_flame_mp" );
		if ( ( fromMonster && !arenaFlame ) || unownedShot ) {
			return;
		}
	}

	float scale = damageScale * GetDamageTakenScale();
	if ( attacker->IsType( idActor::GetClassType() ) ) {
		scale *= static_cast<idActor *>( attacker )->GetDamageDealtScale();
	}
	int	damage = damageDef->GetInt( "damage" ) * scale;
	const bool arenaNPC	 = gameLocal.isMultiplayer && gameLocal.isServer && health > 0 &&
						   GetGameTitle( ) == jkx::GAME_JK3 && IsType( jkxNPC::Type );
	if ( arenaNPC ) {
		static_cast<jkxNPC *>( this )->DamageShockJK3MP( !idStr::Icmp( damageDefName, "demp2_damage" ),
														 inflictor->IsType( idProjectile::Type ) );
	}
	jkxNPC	  *arenaJedi = arenaNPC && ( spawnArgs.GetBool( "force_protect" ) || spawnArgs.GetBool( "force_rage" ) ) &&
								   !damageDef->GetBool( "noProtection" )
							   ? static_cast<jkxNPC *>( this )
							   : NULL;
	if ( arenaJedi && spawnArgs.GetBool( "force_rage" ) ) {
		// G_Damage halves the original hit independently of the later
		// client-only reduction, before armor and location handling.
		damage /= 2;
	}

	// openQ4 MP-26: apply Horde modifiers (Instagib, Wildcard Gauntlet Storm) before
	// GetDamageForLocation so modified player damage scales armor/weakpoint pools too.
	const bool hordeMonsterHit = gameLocal.isMultiplayer && !gameLocal.isClient &&
		IsType( idAI::GetClassType() ) && static_cast< idAI * >( this )->HordeTargeting();
	if ( hordeMonsterHit ) {
		idAI *hordeAi = static_cast< idAI * >( this );
		if ( damage > 0 && health > 0 && attacker->IsType( idPlayer::GetClassType() ) ) {
			if ( gameLocal.mpGame.IsInstagib() ) {
				damage = hordeAi->GetHordeMarker() == idAI::HORDE_MARKER_NONE ? Max( damage, health ) : Max( damage, 300 );
			}
			damage = gameLocal.mpGame.HordeModifyMonsterDamage( hordeAi, inflictor, attacker, damage, damageDefName );
		}
	}

	jkx::damageImpulse_t impulse	 = { };
	int					 armorSaved	 = 0;
	const bool			 campaignNPC = campaign != jkx::TITLE_UNSET && IsType( jkxNPC::Type );
	const bool			 acid =
		campaignNPC && GetGameTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( damageDefName, "damage_openq4_slime" );
	if ( campaignNPC ) {
		jkxNPC &npc			  = *static_cast<jkxNPC *>( this );
		damage				  = npc.ClassDamage( damage, *damageDef, damageDefName );
		damage				  = jkx::ForceDamage( *this, attacker, *damageDef, damage );
		impulse				  = jkx::DamageImpulse( *this, inflictor, attacker, *damageDef, dir, damage );
		const int beforeArmor = damage;
		damage				  = jkx::CheckArmorNPC( *this, *damageDef, damage );
		armorSaved			  = beforeArmor - damage;
		npc.ShieldHit( armorSaved, dir, location, inflictor, *damageDef );
		if ( acid ) {
			jkx::AcidDamage( *this );
		}
		damage =
			jkx::LocationDamage( *this, inflictor, *damageDef, damage, location, NULL,
								 acid ? jkx::HitWeight( jkx::HL_CHEST ).damageQuarters : npc.SaberDamageQuarters( ) );
	} else {
		damage = !gameLocal.isMultiplayer && jk2::UsesBlasterImpact( inflictor )
					 ? static_cast<jkxBoltProjectile *>( inflictor )->BlasterDamage( damage, animator, location )
					 : GetDamageForLocation( damage, location );
		damage = jkx::ForceDamage( *this, attacker, *damageDef, damage );
	}

	if ( g_debugDamage.GetBool() ) {
		gameLocal.Printf( "Damage: %d %s takes %d from %s (%s) via %s, health %d\n", gameLocal.time, GetName(), damage,
			attacker ? attacker->GetName() : "-", attacker ? attacker->GetClassname() : "-",
			damageDefName ? damageDefName : "-", health );
	}

	// friendly fire damage
	bool noDmgFeedback = false;
	const bool sameTeam		 = attacker->IsType( idActor::Type ) && static_cast<idActor *>( attacker )->team == team;
	if ( sameTeam && !campaignNPC &&
		 !( IsType( jkxJedi::Type ) && static_cast<jkxJedi *>( this )->ReceivesAlliedHit( attacker ) ) ) {

		OnFriendlyFire ( static_cast<idActor*>(attacker) );
		
		// jshepard:
		// if the player deals friendly fire damage it is reduced to 0. If the damage is splash damage,
		// then the victim should use a pain anim.
		if( static_cast<idPlayer*>( attacker ) == gameLocal.GetLocalPlayer() )	{
			
			//play pain (maybe one day a special anim?) for damages that have the cower keyword
			if ( damageDef->GetBool( "cower" ))	{
				Pain( inflictor, attacker, damage, dir, location );
			}
			
			//reduce the damage
			damage = 0;
			noDmgFeedback = true;
		}		

		// reduce friendly fire damage by the teamscale
		damage = floor( damage * damageDef->GetFloat ( "teamScale", "0.5" ) );
	}

	if ( !IsType( idPlayer::GetClassType() ) && attacker->IsType( idAI::GetClassType() ) ) {
		if ( ((idAI*)attacker)->aifl.killerGuard ) {
			//Hard-coded to do lots of damage
			damage = 100;
		}
	}

	if ( arenaNPC && damage > 0 && !damageDef->GetBool( "noArmor" ) ) {
		// In codemp an NPC has client stats too. Spend its current armor
		// after friendly-fire rejection and before Force protection.
		const int armor = spawnArgs.GetInt( "npc_shield" );
		if ( armor > 0 ) {
			const jkx::damageFlagsMP_t flags = jkx::DamageFlagsMP( *damageDef, inflictor );
			const jkx::shieldDamage_t split = jkx::CheckArmorMP( damage, armor, flags.halfAbsorb, flags.halfReduction );
			spawnArgs.SetInt( "npc_shield", armor - split.shieldSpent );
			// G_Damage reports asave, which may exceed the half-reduction debit.
			static_cast<jkxNPC *>( this )->ShieldHit( damage - split.healthDamage, dir, location, inflictor,
													  *damageDef );
			damage = split.healthDamage;
		}
	}
	if ( arenaNPC && damage > 0 &&
		 ( !idStr::Icmp( damageDefName, "demp2_damage" ) || !idStr::Icmp( damageDefName, "demp2_pulse_damage" ) ) &&
		 ( jkx::IsMarkJK3MP( *static_cast<jkxNPC *>( this ) ) ||
		   !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "probe" ) ) ) {
		// Codemp amplifies ion damage after armor. Neither the probe nor the Marks use
		// the campaign-only saber ceiling here.
		damage = jkx::MarkDamage( damage, !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "mark2" ), true, false );
	}
	if ( arenaJedi && damage > 0 ) {
		damage = arenaJedi->JediDefendDamageJK3MP( damage, *attacker, *inflictor );
	}
	if ( !noDmgFeedback ) {
		// inform the attacker that they hit someone
		attacker->DamageFeedback( this, inflictor, damage );
	}

	int debugMethodOfDeath = -1;
	if ( inflictor->IsType( idProjectile::GetClassType() ) ) {
		debugMethodOfDeath = static_cast<idProjectile*>(inflictor)->methodOfDeath;
	} else if ( inflictor->IsType( idPlayer::GetClassType() ) ) {
		debugMethodOfDeath = static_cast<idPlayer*>(inflictor)->GetCurrentWeapon();
	}

	gameDebugLogDamage( "idActor", this, inflictor, attacker, damageDef, damageDefName, dir, damageScale, location,
		damage, -1, health, health - damage, debugMethodOfDeath );

// RAVEN BEGIN
// jnewquist: FIXME - Was this removed from Xenon intentionally?
#ifdef _XENON
	// singleplayer stat reporting.
	if(!gameLocal.isMultiplayer) {
		int methodOfDeath = -1;
		// jnewquist: Use accessor for static class type 
		if ( inflictor->IsType( idProjectile::GetClassType() ) ) {
		// RAVEN END
			methodOfDeath = static_cast<idProjectile*>(inflictor)->methodOfDeath;
		} else if ( inflictor->IsType( idPlayer::GetClassType() ) ) {
			// hitscan weapon
			methodOfDeath = static_cast<idPlayer*>(inflictor)->GetCurrentWeapon();
		}
		if( methodOfDeath != -1 && attacker && attacker->IsType( idActor::Type ) ) {
// jnewquist: Fix Xenon compile warning
			statManager->WeaponHit( static_cast<idActor*> (attacker) , this, methodOfDeath, !!damage );
		}
	}
#endif
// RAVEN END

// RAVEN BEGIN
// MCG - added damage over time
	if ( !inDamageEvent ) {
		if ( damageDef->GetFloat( "dot_duration" ) ) {
			int endTime;
			if ( damageDef->GetFloat( "dot_duration" ) == -1 ) {
				endTime = -1;
			} else {
				endTime = gameLocal.GetTime() + SEC2MS(damageDef->GetFloat( "dot_duration" ));
			}
			int interval = SEC2MS(damageDef->GetFloat( "dot_interval", "0" ));
			if ( interval > 0 ) {
				if ( endTime == -1 || gameLocal.GetTime() + interval <= endTime ) {//post it again
					PostEventMS( &EV_DamageOverTime, interval, endTime, interval, inflictor, attacker, dir, damageDefName, damageScale, location );
				}
				if ( damageDef->GetString( "fx_dot", NULL ) ) {
					ProcessEvent( &EV_DamageOverTimeEffect, endTime, interval, damageDefName );
				}
			}
			if ( damageDef->GetString( "snd_dot_start", NULL ) ) {
				StartSound ( "snd_dot_start", SND_CHANNEL_ANY, 0, false, NULL );
			}
		}
	}
// RAVEN END

	if ( campaignNPC ) {
		jkx::TrackWeaponUsageSP( attacker, inflictor, *this, damageDefName,
								 jkx::WeaponDamageScoreSP( health, damage, armorSaved ) );
	}
	if ( damage > 0 ) {
		int oldHealth = health;
		// Keep the full pain reaction even if the shooter's team protected health.
		const bool alliedSplash =
			( campaignNPC || IsType( jkxJedi::Type ) ) && static_cast<jkxNPC *>( this )->IsAlliedSplash( );
		if ( campaignNPC
				 ? jkx::TeamHealthDamage( sameTeam, team == TEAM_MARINE, false, attacker == this, false, alliedSplash )
				 : !alliedSplash ) {
			AdjustHealthByDamage( damage );
			CheckScriptDeath( *this, attacker, oldHealth, inflictor->spawnArgs.GetBool( "walkway_hurt" ),
							  damageDef->GetBool( "saberNoKill" ) );
		}
		// openQ4 MP-26: hit feedback (hitmarkers, hit sounds, damage numbers)
		// and Vampiric Damage when a fighter hits a living Horde monster
		if ( hordeMonsterHit && oldHealth > 0 && health < oldHealth ) {
			const int appliedDamage = oldHealth - Max( 0, health );
			gameLocal.mpGame.MonsterDamaged( static_cast< idAI * >( this ), attacker, appliedDamage, damageDefName );
			if ( attacker->IsType( idPlayer::GetClassType() ) ) {
				idPlayer *attackingPlayer = static_cast< idPlayer * >( attacker );
				int hitFlags = 0;
				if ( health <= 0 ) {
					hitFlags |= HITFLAG_KILL;
				}
				attackingPlayer->AccumulateHitFeedback( this, debugMethodOfDeath, appliedDamage, hitFlags );
				gameLocal.mpGame.ApplyVampiricDamage( attackingPlayer, this, appliedDamage, oldHealth );
			}
		}
		if ( oldHealth > 0 && health <= 0 && IsType( jkxNPC::Type ) && damageDef->GetBool( "saberNoKill" ) ) {
			health = 1;
		}
		if ( oldHealth > 0 && health < oldHealth ) {
			jkxNPC::RecordPlayerOpponent( attacker, *this, damageDefName );
		}
		// Honor the actor's damage gate before converting an accepted lethal hit
		// to ice. A living one-HP AI still needs to enter the frozen state.
		if ( oldHealth > 0 && health < oldHealth && health <= 1 &&
			 damageDef->GetBool( "filter_freeze" ) && IsType( idAI::GetClassType() ) &&
			 !g_perfTest_aiUndying.GetBool() ) {
			idAI *ai = static_cast<idAI *>( this );
			health = 1;
			if ( !ai->IsFrozenSolid() ) {
				ai->FreezeSolid( location );
		}
		return;
	}
		if ( health <= 0 ) {

			//allow for quick burning
			if (damageDef->GetFloat( "quickburn", "0" ) && !spawnArgs.GetFloat("no_quickburn", "0"))	{
				fl.quickBurn = true;
			}

			if ( health < -999 ) {
				health = -999;
			}
			//annoying hack for StartRagdoll
			bool saveGibbed = gibbed;
			bool canDMG_Gib = (spawnArgs.GetBool( "gib" ) | spawnArgs.GetBool( "DMG_gib" ));
			if ( health < -20 )
			{
				if ( (spawnArgs.GetBool( "gib" ) && damageDef->GetBool( "gib" )) || 
					 (canDMG_Gib && damageDef->GetBool( "DMG_gib"))) 
				{
					gibbed = true;
				}
			}
			if ( campaignNPC && oldHealth > 0 ) {
				spawnArgs.Delete( "script_vampire" );
				jkx::ClearForceInvincibleSP( spawnArgs );
				jkx::TrackWeaponUsageSP( attacker, inflictor, *this, damageDefName, 30 );
				jkx::DeathKnockback( *this, impulse );
			}
			jkx::deathReaction_t reaction;
			if ( campaignNPC && oldHealth > 0 && !gibbed && !fl.quickBurn ) {
				const jkx::hitLoc_t hit = jkx::PainLocation( *this, inflictor, location );
				jkx::TossClientItems( *this, inflictor, hit, damageDefName );
				reaction = jkx::DeathReaction( *this, hit, damage, damageDefName );
				jkx::DeathAlert( *this, attacker, damageDefName, hit == jkx::HL_HEAD, reaction.launch.level == 2 );
			}
			Killed( inflictor, attacker, damage, dir, location );
			jkx::ApplyDeathReaction( *this, reaction );
			gibbed = saveGibbed;
			if ( health < -20 )
			{
				if ( (spawnArgs.GetBool( "gib" ) && damageDef->GetBool( "gib" )) || 
					 (canDMG_Gib && damageDef->GetBool( "DMG_gib"))) 
				{
					Gib( dir, damageDefName );
				}
			}

			if ( oldHealth > 0 && !gibbed && !fl.quickBurn && !campaignNPC ) {
				float pushScale = 1.0f;
				if ( inflictor && inflictor->IsType( idPlayer::GetClassType( ) ) ) {
					pushScale = static_cast<idPlayer*>(inflictor)->PowerUpModifier ( PMOD_PROJECTILE_DEATHPUSH );
				}
				InitDeathPush ( dir, location, damageDef, pushScale );
			}
		} else {
			painType = damageDef->GetString ( "pain" );
			// Pain is virtual and may itself cause damage through a target.
			// Limit the means of death to this callback, including on nested hits.
			jkxNPC	   *victim	 = IsType( jkxNPC::Type ) ? static_cast<jkxNPC *>( this ) : NULL;
			const char *previous = victim ? victim->painDamageName : NULL;
			if ( victim ) {
				victim->painDamageName = damageDef->GetString( "classname", damageDefName );
			}
			const bool flinched = Pain( inflictor, attacker, damage, dir, location );
			if ( victim ) {
				victim->painDamageName = previous;
			}
			if ( flinched && campaignNPC ) {
				jkx::ChoosePainAnimation( *this, painAnim, damageDefName,
										  acid ? jkx::HL_CHEST : jkx::PainLocation( *this, inflictor, location ) );
			}
		}
	} else {
		// don't accumulate knockback
		/*
		if ( af.IsLoaded() ) {
			// clear impacts
			af.Rest();

			// physics is turned off by calli/ng af.Rest()
			BecomeActive( TH_PHYSICS );
		}
		*/
	}
}

/*
============
idActor::ApplyDamage

Raw damage still goes through AdjustHealthByDamage, so undying AI stay alive,
and picks its pain animation from whatever SetPainType last chose.
============
*/
void idActor::ApplyDamage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, int damage, int location ) {
	const jkx::gameTitle_t campaign = jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( !fl.takedamage || damage <= 0 || jkx::ActorDamageGuard( spawnArgs, campaign, gameLocal.time ) ) {
		return;
	}

	if ( !inflictor ) {
		inflictor = gameLocal.world;
	}
	if ( !attacker ) {
		attacker = gameLocal.world;
	}

	const int oldHealth = health;
	AdjustHealthByDamage( damage );
	CheckScriptDeath( *this, attacker, oldHealth, false, false );
	if ( health <= 0 ) {
		if ( campaign != jkx::TITLE_UNSET && oldHealth > 0 ) {
			spawnArgs.Delete( "script_vampire" );
			jkx::ClearForceInvincibleSP( spawnArgs );
		}
		if ( health < -999 ) {
			health = -999;
		}
		Killed( inflictor, attacker, damage, dir, location );
	} else {
		Pain( inflictor, attacker, damage, dir, location );
	}
}

/*
=====================
idActor::InitDeathPush
=====================
*/
void idActor::InitDeathPush ( const idVec3& dir, int location, const idDict* damageDict, float pushScale ) {
	idVec2	forceMin;
	idVec2	forceMax;

	if( !af.IsActive() ) {
		return;
	}
	
	if ( deathPushTime > gameLocal.time ) { 
		return;
	}
	
	if ( !damageDict->GetInt ( "deathPush", "0", deathPushTime ) || deathPushTime <= 0 ) {
		return;
	}
	
	damageDict->GetVec2( "deathPushMin", "", forceMin );	
	damageDict->GetVec2( "deathPushMax", "", forceMax );	

/*
	forceMin *= (pushScale * GetPhysics()->GetMass());
	forceMax *= (pushScale * GetPhysics()->GetMass());
*/
	forceMin *= (pushScale);
	forceMax *= (pushScale);

	deathPushForce = dir;
	deathPushForce.Normalize ( );
	deathPushForce = rvRandom::flrand ( forceMin.x, forceMax.x ) * deathPushForce + 
		    -rvRandom::flrand ( forceMin.y, forceMax.y ) * GetPhysics()->GetGravityNormal ( );
	
	deathPushTime += gameLocal.time;
	deathPushJoint = (jointHandle_t) location;
}

/*
=====================
idActor::DeathPush
=====================
*/
void idActor::DeathPush ( void ) {
	if ( deathPushTime <= gameLocal.time ) {
		return;
	}

	idVec3 center;
	center = GetPhysics()->GetAbsBounds ( ).GetCenter();

	GetPhysics()->ApplyImpulse ( 0, center, -0.5f * GetPhysics()->GetMass () * MS2SEC(gameLocal.GetMSec()) * GetPhysics()->GetGravity ( ) );
	
	if ( deathPushJoint != INVALID_JOINT ) {
		idVec3 origin;
		idMat3 axis;
		GetJointWorldTransform ( deathPushJoint, gameLocal.time, origin, axis );
		GetPhysics()->ApplyImpulse ( 0, origin, deathPushForce );
	} else {
		GetPhysics()->ApplyImpulse ( 0, center, deathPushForce );
	}
}

/*
=====================
idActor::SkipImpulse
=====================
*/
bool idActor::SkipImpulse( idEntity* ent, int id ) {	
	return idAFEntity_Gibbable::SkipImpulse( ent, id ) || health <= 0 || gibbed || ent->IsType( idActor::GetClassType() ) || ent->IsType( idProjectile::GetClassType() );
}

/*
=====================
idActor::AddDamageEffect
=====================
*/
void idActor::AddDamageEffect( const trace_t &collision, const idVec3 &velocity, const char *damageDefName, idEntity* inflictor ) {
	if ( !gameLocal.isMultiplayer && inflictor && inflictor->IsType ( idActor::GetClassType ( ) ) ) {
		if ( static_cast<idActor*>(inflictor)->team == team ) {
			return;
		}
	}
	idAFEntity_Gibbable::AddDamageEffect( collision, velocity, damageDefName, inflictor );
}

/*
=====================
idActor::ClearPain
=====================
*/
void idActor::ClearPain( void ) {
	pain_debounce_time = 0;
}

void idActor::PlayPainSound( int damage ) {
	if ( IsType( jkxNPC::Type ) && GetGameTitle( ) != jkx::TITLE_UNSET &&
		 ( !gameLocal.isMultiplayer || GetGameTitle( ) == jkx::GAME_JK3 ) ) {
		const int  maximum	  = spawnArgs.GetInt( "max_health", spawnArgs.GetString( "health", "1" ) );
		const bool impact	  = spawnArgs.GetBool( "die_on_impact" ) || spawnArgs.GetBool( "falling_to_death" );
		int		   voiceUntil = spawnArgs.GetInt( "voiceTaskUntil" );
		if ( voiceUntil > gameLocal.time ) {
			// G_CheckTasksCompleted also releases a pending voice when
			// playback ends early. Ordinary AI chatter never owns a task.
			const int			  emitterIndex = GetSoundEmitter( );
			const idSoundEmitter *emitter =
				emitterIndex > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, emitterIndex ) : NULL;
			if ( !emitter || !emitter->CurrentlyPlaying( SND_CHANNEL_VOICE ) ) {
				spawnArgs.Delete( "voiceTaskUntil" );
				voiceUntil = 0;
			}
		}
		const int sample =
			jkx::NPCPainVoice( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ), health, maximum, impact,
							   voiceUntil, spawnArgs.GetInt( "painVoiceUntil", "500" ), gameLocal.time );
		if ( sample ) {
			static const char *const aliases[] = { "snd_pain_small", "snd_pain_medium", "snd_pain_large",
												   "snd_pain_huge" };
			const char				*key	   = va( "snd_pain%d", sample );
			if ( !*spawnArgs.GetString( key ) ) {
				key = aliases[ jkx::NPCPainAlias( sample, spawnArgs.GetBool( "voice_ready" ) ) ];
			}
			StartSound( key, SND_CHANNEL_VOICE, 0, gameLocal.isMultiplayer, NULL );
			spawnArgs.SetInt( "painVoiceUntil", gameLocal.time + 500 );
		}
		return;
	}
	float f;
	// RAVEN BEGIN
	// mekberg: fixed divide by zero
	float spawnHealth = spawnArgs.GetFloat( "health", "1" );
	if ( spawnHealth < 1.0f ) {
		spawnHealth = 1.0f; // more devide by zero nonsense
	}
	f = ( float )damage / spawnHealth;
	// RAVEN END
	if ( gameLocal.isMultiplayer && IsType( idPlayer::GetClassType( ) ) &&
		 ( health < 0.25f * ( ( idPlayer * )this )->inventory.maxHealth ) ) {
		StartSound( "snd_pain_low_health", SND_CHANNEL_VOICE, 0, false, NULL );
	} else {
		if ( f > 0.75f ) {
			StartSound( "snd_pain_huge", SND_CHANNEL_VOICE, 0, false, NULL );
		} else if ( f > 0.5f ) {
			StartSound( "snd_pain_large", SND_CHANNEL_VOICE, 0, false, NULL );
		} else if ( f > 0.25f ) {
			StartSound( "snd_pain_medium", SND_CHANNEL_VOICE, 0, false, NULL );
		} else {
			StartSound( "snd_pain_small", SND_CHANNEL_VOICE, 0, false, NULL );
		}
	}
}

/*
=====================
idActor::Pain
=====================
*/
bool idActor::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( af.IsLoaded() ) {
		// clear impacts
		af.Rest();

		// physics is turned off by calling af.Rest()
		BecomeActive( TH_PHYSICS );
	}

	if ( gameLocal.time < pain_debounce_time ) {
		return false;
	}
	
	// No pain if being hit by a friendly target
	// jshepard: friendly targets can now cause pain
/*
	if ( attacker && attacker->IsType ( idActor::GetClassType ( ) ) ) {
		if ( static_cast<idActor*>( attacker )->team == team ) {
			return false;
		}
	}
*/

	// don't play pain sounds more than necessary
	pain_debounce_time = gameLocal.time + pain_delay;

	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET || !IsType( idPlayer::Type ) ) {
		PlayPainSound( damage );
	}

	if ( disablePain || ( gameLocal.time < painTime ) ) {
		// don't play a pain anim
		return false;
	}

	// set the pain anim
	idStr damageGroup = GetDamageGroup( location );

	painAnim.Clear ( );

	// If we have both a damage group and a pain type then check that combination first
	if ( damageGroup.Length ( ) && painType.Length ( ) ) {
		painAnim = va ( "pain_%s_%s", painType.c_str(), damageGroup.c_str() );
		if ( !animator.HasAnim ( painAnim ) ) {
			painAnim.Clear ( );
		}
	}
	
	// Do we have a pain anim for just the pain type?
	if ( !painAnim.Length ( ) && painType.Length ( ) ) {
		painAnim = va ( "pain_%s", painType.c_str() );
		if ( !animator.HasAnim ( painAnim ) ) {
			painAnim.Clear ( );
		}
	}

	// Do we have a pain anim for just the damage group?
	if ( !painAnim.Length ( ) && damageGroup.Length ( ) ) {
		painAnim = va ( "pain_%s", damageGroup.c_str() );
		if ( !animator.HasAnim ( painAnim ) ) {
			painAnim.Clear ( );
		}
	}	

	if ( !painAnim.Length() ) {
		painAnim = "pain";
	}

	if ( g_debugDamage.GetBool() ) {
		gameLocal.Printf( "Damage: joint: '%s', zone '%s', anim '%s'\n", animator.GetJointName( ( jointHandle_t )location ), 
			damageGroup.c_str(), painAnim.c_str() );
	}

	return true;
}

/*
=====================
idActor::SpawnGibs
=====================
*/
void idActor::SpawnGibs( const idVec3 &dir, const char *damageDefName ) {
	idAFEntity_Gibbable::SpawnGibs( dir, damageDefName );
	RemoveAttachments();
}

/*
=====================
idActor::SetupDamageGroups

FIXME: only store group names once and store an index for each joint
=====================
*/
void idActor::SetupDamageGroups( void ) {
	int						i;
	const idKeyValue		*arg;
	idStr					groupname;
	idList<jointHandle_t>	jointList;
	int						jointnum;
	float					scale;

	// create damage zones
	damageGroups.SetNum( animator.NumJoints() );
	arg = spawnArgs.MatchPrefix( "damage_zone ", NULL );
	while ( arg ) {
		groupname = arg->GetKey();
		groupname.Strip( "damage_zone " );
		animator.GetJointList( arg->GetValue(), jointList );
		for( i = 0; i < jointList.Num(); i++ ) {
			jointnum = jointList[ i ];
			damageGroups[ jointnum ] = groupname;
		}
		jointList.Clear();
		arg = spawnArgs.MatchPrefix( "damage_zone ", arg );
	}

	// initilize the damage zones to normal damage
	damageScale.SetNum( animator.NumJoints() );
	for( i = 0; i < damageScale.Num(); i++ ) {
		damageScale[ i ] = 1.0f;
	}

	// set the percentage on damage zones
	arg = spawnArgs.MatchPrefix( "damage_scale ", NULL );
	while ( arg ) {
		scale = atof( arg->GetValue() );
		groupname = arg->GetKey();
		groupname.Strip( "damage_scale " );
		for( i = 0; i < damageScale.Num(); i++ ) {
			if ( damageGroups[ i ] == groupname ) {
				damageScale[ i ] = scale;
			}
		}
		arg = spawnArgs.MatchPrefix( "damage_scale ", arg );
	}
}

/*
=====================
idActor::GetDamageForLocation
=====================
*/
int idActor::GetDamageForLocation( int damage, int location ) {
	if ( ( location < 0 ) || ( location >= damageScale.Num() ) ) {
		return damage;
	}

	return (int)ceil( damage * damageScale[ location ] );
}

/*
=====================
idActor::GetDamageGroup
=====================
*/
const char *idActor::GetDamageGroup( int location ) {
	if ( ( location < 0 ) || ( location >= damageGroups.Num() ) ) {
		return "";
	}

	return damageGroups[ location ];
}

void idActor::ReleaseMountMP( rvVehicle *mount ) {
	if ( !gameLocal.isClient || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || !mount ||
		 !mount->IsType( jkxMount::Type ) || vehicleController.GetVehicle( ) != mount ) {
		return;
	}
	const int position = vehicleController.GetPosition( );
	if ( position >= 0 && position < mount->GetNumPositions( ) &&
		 mount->GetPosition( position )->GetDriver( ) == this ) {
		vehicleController.SetMountReplica( *mount, NULL, position );
	} else {
		vehicleController.mVehicle	= NULL;
		vehicleController.mPosition = 0;
	}
	if ( hiddenByMountMP ) {
		hiddenByMountMP = false;
		if ( !fl.networkStale && !( IsType( idPlayer::Type ) && static_cast<idPlayer *>( this )->spectating ) ) {
			Show( );
		}
	}
}

void idActor::ResolveMountMP( ) {
	if ( !gameLocal.isClient || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	rvVehicle *previous = vehicleController.GetVehicle( );
	if ( previous && !previous->IsType( jkxMount::Type ) ) {
		return;
	}
	idEntity *master = GetBindMaster( );
	jkxMount *mount	 = master && master->IsType( jkxMount::Type ) ? static_cast<jkxMount *>( master ) : NULL;
	const int position = mount ? mount->ReplicaSeatMP( *this ) : -1;
	if ( position < 0 || fl.networkStale || mount->fl.networkStale || mount->GetInstance( ) != GetInstance( ) ||
		 !mount->GetPosition( position )->fl.bindDriver || GetBindBody( ) != -1 ||
		 GetBindJoint( ) != mount->GetPosition( position )->mDriverJoint ) {
		ReleaseMountMP( previous );
		return;
	}
	if ( previous != mount || vehicleController.GetPosition( ) != position ) {
		ReleaseMountMP( previous );
	}
	idActor *oldDriver = mount->GetPosition( position )->GetDriver( );
	if ( oldDriver && oldDriver != this ) {
		oldDriver->ReleaseMountMP( mount );
	}
	vehicleController.SetMountReplica( *mount, this, position );
	if ( !mount->GetPosition( position )->fl.driverVisible && !IsHidden( ) ) {
		hiddenByMountMP = true;
		Hide( );
	}
}

// RAVEN BEGIN
// bdube: added for vehicle
/*
==============
idActor::ExitVehicle
==============
*/
bool idActor::ExitVehicle ( bool force ) {
	idMat3	axis;			
	idVec3	origin;

	if ( !IsInVehicle ( ) ) {
		return false;
	}

	if ( MountExitBlocked( *vehicleController.GetVehicle( ), force ) ) {
		return false;
	}
	if ( vehicleController.GetVehicle()->IsLocked() ) {
		if ( force ) {
			vehicleController.GetVehicle()->Unlock();
		} else {
			return false;
		}
	}

	if( !vehicleController.FindClearExitPoint(origin, axis) ) {
		if ( force ) {
			origin = GetPhysics()->GetOrigin() + idVec3( spawnArgs.GetVector( "forced_exit_offset", "-100 0 0" ) );
			axis = GetPhysics()->GetAxis();
		} else {
			return false;
		}
	}

	const bool mounted = vehicleController.GetVehicle( )->IsType( jkxMount::Type );
	if ( !vehicleController.Eject( force ) && mounted ) {
		return false;
	}

	GetPhysics()->SetOrigin( origin );
	viewAxis = axis[0].ToMat3();
	GetPhysics()->SetAxis( mat3_identity );
	GetPhysics()->SetLinearVelocity( vec3_origin );
	
	return true;
}

/*
=====================
idActor::EnterVehicle
=====================
*/
bool idActor::EnterVehicle ( idEntity* ent ) {
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
	if ( IsInVehicle ( ) || !ent || !ent->IsType ( rvVehicle::GetClassType() ) ) {
// RAVEN END
		return false ;
	}	

	// Get in the vehicle	
	if ( !vehicleController.Drive ( static_cast<rvVehicle*>(ent), this ) ) {
		return false;
	}
	
	return true;
}

// RAVEN END


/***********************************************************************

	Events

***********************************************************************/

#include "jkx/gamesys/Footstep.inl"

#include "jkx/jk3/gamesys/BladeEffects.inl"

// Academy CG_PlayerAnimEventDo samples the bolt at each event. The
// particle burst stays in world space after the hand moves on.
void idActor::Event_PushBlur( ) {
	if ( gameLocal.localClientNum == -1 || GetGameTitle( ) != jkx::GAME_JK3 || !gameLocal.isNewFrame ) {
		return;
	}
	const idRenderModel *model = animator.ModelHandle( );
	const idDict *markers = model ? gameLocal.FindEntityDefDict( va( "hitMarkers/%s", model->Name( ) ), false ) : NULL;
	idVec3		  offset;
	if ( !markers || markers->GetInt( "*r_hand" ) != 1 || markers->GetFloat( "*r_hand_weight0" ) != 1.0f ||
		 !markers->GetVector( "*r_hand_offset0", NULL, offset ) ) {
		return;
	}
	const jointHandle_t hand = animator.GetJointHandle( markers->GetString( "*r_hand_joint0" ) );
	idVec3				origin;
	idMat3				axis;
	if ( hand == INVALID_JOINT || !GetJointWorldTransform( hand, gameLocal.time, origin, axis ) ) {
		return;
	}
	const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/jk3/force/pushblur", false );
	if ( effect && gameLocal.PlayEffect( effect, origin + offset * axis, idVec3( 0, 1, 0 ).ToMat3( ) ) &&
		 g_showFrameCmds.GetBool( ) ) {
		gameLocal.Printf( "JKX_PUSH_BLUR actor=%s time=%d\n", GetName( ), gameLocal.time );
	}
}

/*
=====================
idActor::FootStep
=====================
*/
void idActor::FootStep( void ) {
	if ( jkx::PlayerFootsteps( *this, footstepCommand ) ) {
		return;
	}

	const char*				sound;
	const rvDeclMatType*	materialType;

	if ( !GetPhysics()->HasGroundContacts() ) {
		return;
	}

// openQ4 BEGIN
	// Wading. Retail player.def has carried snd_water_wade since 2005 and nothing has ever read it.
	// Quake 3 swaps the footstep for a splash whenever the feet are in liquid, whatever the floor
	// underneath happens to be made of.
	if ( GetPhysics()->IsInWater() ) {
		const char *wadeSound = spawnArgs.GetString( "snd_water_wade" );
		if ( !wadeSound || !*wadeSound ) {
			const idDict *liquidDict = gameLocal.FindEntityDefDict( "liquid_openq4", false );
			if ( liquidDict ) {
				wadeSound = liquidDict->GetString( "snd_wade" );
			}
		}
		if ( wadeSound && *wadeSound ) {
			const idSoundShader *wadeShader = declManager->FindSound( wadeSound, false );
			if ( wadeShader ) {
				if ( g_debugLiquid.GetBool() ) {
					gameLocal.Printf( "liquid: wade footstep %s, sound %s\n", name.c_str(), wadeShader->GetName() );
				}
				StartSoundShader( wadeShader, SND_CHANNEL_BODY, 0, false, NULL );
				return;
			}
		}
	}
// openQ4 END

	// start footstep sound based on material type
	materialType = GetPhysics()->GetContact( 0 ).materialType;
	sound		 = NULL;
	
	// Sound based on material type?
	if ( materialType ) {
		sound = spawnArgs.GetString( va( "snd_footstep_%s", materialType->GetName() ) );
	}
	if ( !sound || !*sound ) {
		sound = spawnArgs.GetString( "snd_footstep" );
	}
	
	// If we have a sound then play it
	if ( sound && *sound ) {
		StartSoundShader( declManager->FindSound( sound ), SND_CHANNEL_BODY, 0, false, NULL );
	}
}

/*
=====================
idActor::Event_EnableEyeFocus
=====================
*/
void idActor::Event_EnableEyeFocus( void ) {
	allowEyeFocus = true;
	blink_time = gameLocal.time + blink_min + gameLocal.random.RandomFloat() * ( blink_max - blink_min );
}

/*
=====================
idActor::Event_DisableEyeFocus
=====================
*/
void idActor::Event_DisableEyeFocus( void ) {
	allowEyeFocus = false;
	
	idEntity *headEnt = head.GetEntity();
	if ( headEnt ) {
		headEnt->GetAnimator()->Clear( ANIMCHANNEL_EYELIDS, gameLocal.time, FRAME2MS( 2 ) );
	} else {
		animator.Clear( ANIMCHANNEL_EYELIDS, gameLocal.time, FRAME2MS( 2 ) );
	}
}

/*
=====================
idActor::Event_EnableBlink
=====================
*/
void idActor::Event_EnableBlink( void ) {
	blink_time = gameLocal.time + blink_min + gameLocal.random.RandomFloat() * ( blink_max - blink_min );
}

/*
=====================
idActor::Event_DisableBlink
=====================
*/
void idActor::Event_DisableBlink( void ) {
	blink_time = 0x7FFFFFFF;
}

/*
===============
idActor::Event_Footstep
===============
*/
void idActor::Event_Footstep( void ) {
	FootstepCommand( EV_Footstep );
}

/*
=====================
idActor::Event_EnableWalkIK
=====================
*/
void idActor::Event_EnableWalkIK( void ) {
	walkIK.EnableAll();
}

/*
=====================
idActor::Event_DisableWalkIK
=====================
*/
void idActor::Event_DisableWalkIK( void ) {
	walkIK.DisableAll();
}

/*
=====================
idActor::Event_EnableLegIK
=====================
*/
void idActor::Event_EnableLegIK( int num ) {
	walkIK.EnableLeg( num );
}

/*
=====================
idActor::Event_DisableLegIK
=====================
*/
void idActor::Event_DisableLegIK( int num ) {
	walkIK.DisableLeg( num );
}

/*
=====================
idActor::Event_PreventPain
=====================
*/
void idActor::Event_PreventPain( float duration ) {
	painTime = gameLocal.time + SEC2MS( duration );
}

/*
===============
idActor::Event_DisablePain
===============
*/
void idActor::Event_DisablePain( void ) {
// RAVEN BEGIN
// bdube: reversed var
	disablePain = true;
// RAVEN END
}

/*
===============
idActor::Event_EnablePain
===============
*/
void idActor::Event_EnablePain( void ) {
// RAVEN BEGIN
// bdube: reversed var
	disablePain = false;
// RAVEN END
}

/*
=====================
idActor::Event_SetAnimPrefix
=====================
*/
void idActor::Event_SetAnimPrefix( const char *prefix ) {
	animPrefix = prefix;
}

/*
===============
idActor::Event_StopAnim
===============
*/
void idActor::Event_StopAnim( int channel, int frames ) {
	switch( channel ) {
	case ANIMCHANNEL_HEAD :
		headAnim.StopAnim( frames );
		break;

	case ANIMCHANNEL_TORSO :
		torsoAnim.StopAnim( frames );
		break;

	case ANIMCHANNEL_LEGS :
		legsAnim.StopAnim( frames );
		break;

	default:
		gameLocal.Error( "Unknown anim group" );
		break;
	}
}

/*
===============
idActor::Event_PlayAnim
===============
*/
void idActor::Event_PlayAnim( int channel, const char *animname ) {
	idThread::ReturnFloat( MS2SEC(PlayAnim(channel, animname, -1)) );
}

/*
===============
idActor::Event_PlayCycle
===============
*/
void idActor::Event_PlayCycle( int channel, const char *animname ) {
	PlayCycle ( channel, animname, -1 );
	idThread::ReturnInt( true );
}

/*
=====================
idAI::DebugFilter
=====================
*/
bool idActor::DebugFilter ( const idCVar& test )  const {
	return ( health>0 && (test.GetBool() || test.GetInteger()>0) && (!ai_debugFilterString.GetString()[0] || !stricmp( name.c_str(), ai_debugFilterString.GetString() )));
}
 
/*
===============
idActor::Event_IdleAnim
===============
*/
void idActor::Event_IdleAnim( int channel, const char *animname ) {
	int anim;
	
	anim = GetAnim( channel, animname );	
	if ( !anim ) {
		if ( ( channel == ANIMCHANNEL_HEAD ) && head.GetEntity() ) {
			gameLocal.Warning( "missing '%s' animation on '%s' (%s)", animname, name.c_str(), spawnArgs.GetString( "def_head", "" ) );
		} else {
			gameLocal.Warning( "missing '%s' animation on '%s' (%s)", animname, name.c_str(), GetEntityDefName() );
		}

		switch( channel ) {
		case ANIMCHANNEL_HEAD :
			headAnim.BecomeIdle();
			break;

		case ANIMCHANNEL_TORSO :
			torsoAnim.BecomeIdle();
			break;

		case ANIMCHANNEL_LEGS :
			legsAnim.BecomeIdle();
			break;

		default:
			gameLocal.Error( "Unknown anim group" );
		}

		idThread::ReturnInt( false );
		return;
	}

	switch( channel ) {
	case ANIMCHANNEL_HEAD :
		headAnim.BecomeIdle();
		if ( torsoAnim.GetAnimFlags().prevent_idle_override ) {
			// don't sync to torso body if it doesn't override idle anims
			headAnim.CycleAnim( anim );
		} else if ( torsoAnim.IsIdle() && legsAnim.IsIdle() ) {
			// everything is idle, so play the anim on the head and copy it to the torso and legs
			headAnim.CycleAnim( anim );
			torsoAnim.animBlendFrames = headAnim.lastAnimBlendFrames;
			SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_HEAD, headAnim.lastAnimBlendFrames );
			legsAnim.animBlendFrames = headAnim.lastAnimBlendFrames;
			SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_HEAD, headAnim.lastAnimBlendFrames );
		} else if ( torsoAnim.IsIdle() ) {
			// sync the head and torso to the legs
			SyncAnimChannels( ANIMCHANNEL_HEAD, ANIMCHANNEL_LEGS, headAnim.animBlendFrames );
			torsoAnim.animBlendFrames = headAnim.lastAnimBlendFrames;
			SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, torsoAnim.animBlendFrames );
		} else {
			// sync the head to the torso
			SyncAnimChannels( ANIMCHANNEL_HEAD, ANIMCHANNEL_TORSO, headAnim.animBlendFrames );
		}
		break;

	case ANIMCHANNEL_TORSO :
		torsoAnim.BecomeIdle();
		if ( legsAnim.GetAnimFlags().prevent_idle_override ) {
			// don't sync to legs if legs anim doesn't override idle anims
			torsoAnim.CycleAnim( anim );
		} else if ( legsAnim.IsIdle() ) {
			// play the anim in both legs and torso
			torsoAnim.CycleAnim( anim );
			legsAnim.animBlendFrames = torsoAnim.lastAnimBlendFrames;
			SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, torsoAnim.lastAnimBlendFrames );
		} else {
			// sync the anim to the legs
			SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, torsoAnim.animBlendFrames );
		}

		if ( headAnim.IsIdle() ) {
			SyncAnimChannels( ANIMCHANNEL_HEAD, ANIMCHANNEL_TORSO, torsoAnim.lastAnimBlendFrames );
		}
		break;

	case ANIMCHANNEL_LEGS :
		legsAnim.BecomeIdle();
		if ( torsoAnim.GetAnimFlags().prevent_idle_override ) {
			// don't sync to torso if torso anim doesn't override idle anims
			legsAnim.CycleAnim( anim );
		} else if ( torsoAnim.IsIdle() ) {
			// play the anim in both legs and torso
			legsAnim.CycleAnim( anim );
			torsoAnim.animBlendFrames = legsAnim.lastAnimBlendFrames;
			SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, legsAnim.lastAnimBlendFrames );
			if ( headAnim.IsIdle() ) {
				SyncAnimChannels( ANIMCHANNEL_HEAD, ANIMCHANNEL_LEGS, legsAnim.lastAnimBlendFrames );
			}
		} else {
			// sync the anim to the torso
			SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, legsAnim.animBlendFrames );
		}
		break;

	default:
		gameLocal.Error( "Unknown anim group" );
	}

	idThread::ReturnInt( true );
}

/*
================
idActor::Event_SetSyncedAnimWeight
================
*/
void idActor::Event_SetSyncedAnimWeight( int channel, int anim, float weight ) {
	idEntity *headEnt;

	headEnt = head.GetEntity();
	switch( channel ) {
	case ANIMCHANNEL_HEAD :
		if ( headEnt ) {
			animator.CurrentAnim( ANIMCHANNEL_LEGS )->SetSyncedAnimWeight( anim, weight );
		} else {
			animator.CurrentAnim( ANIMCHANNEL_HEAD )->SetSyncedAnimWeight( anim, weight );
		}
		if ( torsoAnim.IsIdle() ) {
			animator.CurrentAnim( ANIMCHANNEL_TORSO )->SetSyncedAnimWeight( anim, weight );
			if ( legsAnim.IsIdle() ) {
				animator.CurrentAnim( ANIMCHANNEL_LEGS )->SetSyncedAnimWeight( anim, weight );
			}
		}
		break;

	case ANIMCHANNEL_TORSO :
		animator.CurrentAnim( ANIMCHANNEL_TORSO )->SetSyncedAnimWeight( anim, weight );
		if ( legsAnim.IsIdle() ) {
			animator.CurrentAnim( ANIMCHANNEL_LEGS )->SetSyncedAnimWeight( anim, weight );
		}
		if ( headEnt && headAnim.IsIdle() ) {
			headEnt->GetAnimator()->CurrentAnim( ANIMCHANNEL_LEGS )->SetSyncedAnimWeight( anim, weight );
		}
		break;

	case ANIMCHANNEL_LEGS :
		animator.CurrentAnim( ANIMCHANNEL_LEGS )->SetSyncedAnimWeight( anim, weight );
		if ( torsoAnim.IsIdle() ) {
			animator.CurrentAnim( ANIMCHANNEL_TORSO )->SetSyncedAnimWeight( anim, weight );
			if ( headEnt && headAnim.IsIdle() ) {
				headEnt->GetAnimator()->CurrentAnim( ANIMCHANNEL_LEGS )->SetSyncedAnimWeight( anim, weight );
			}
		}
		break;

	default:
		gameLocal.Error( "Unknown anim group" );
	}
}

/*
===============
idActor::Event_OverrideAnim
===============
*/
void idActor::Event_OverrideAnim( int channel ) {
	switch( channel ) {
	case ANIMCHANNEL_HEAD :
		headAnim.Disable();
		if ( !torsoAnim.IsIdle() ) {
			SyncAnimChannels( ANIMCHANNEL_HEAD, ANIMCHANNEL_TORSO, torsoAnim.lastAnimBlendFrames );
		} else {
			SyncAnimChannels( ANIMCHANNEL_HEAD, ANIMCHANNEL_LEGS, legsAnim.lastAnimBlendFrames );
		}
		break;

	case ANIMCHANNEL_TORSO :
		torsoAnim.Disable();
		SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, legsAnim.lastAnimBlendFrames );
		if ( headAnim.IsIdle() ) {
			SyncAnimChannels( ANIMCHANNEL_HEAD, ANIMCHANNEL_TORSO, torsoAnim.lastAnimBlendFrames );
		}
		break;

	case ANIMCHANNEL_LEGS :
		legsAnim.Disable();
		SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, torsoAnim.lastAnimBlendFrames );
		break;

	default:
		gameLocal.Error( "Unknown anim group" );
		break;
	}
}

/*
===============
idActor::Event_EnableAnim
===============
*/
void idActor::Event_EnableAnim( int channel, int blendFrames ) {
	switch( channel ) {
	case ANIMCHANNEL_HEAD :
		headAnim.Enable( blendFrames );
		break;

	case ANIMCHANNEL_TORSO :
		torsoAnim.Enable( blendFrames );
		break;

	case ANIMCHANNEL_LEGS :
		legsAnim.Enable( blendFrames );
		break;

	default:
		gameLocal.Error( "Unknown anim group" );
		break;
	}
}

/*
===============
idActor::Event_SetBlendFrames
===============
*/
void idActor::Event_SetBlendFrames( int channel, int blendFrames ) {
	switch( channel ) {
	case ANIMCHANNEL_HEAD :
		headAnim.animBlendFrames = blendFrames;
		headAnim.lastAnimBlendFrames = blendFrames;
		break;

	case ANIMCHANNEL_TORSO :
		torsoAnim.animBlendFrames = blendFrames;
		torsoAnim.lastAnimBlendFrames = blendFrames;
		break;

	case ANIMCHANNEL_LEGS :
		legsAnim.animBlendFrames = blendFrames;
		legsAnim.lastAnimBlendFrames = blendFrames;
		break;

	default:
		gameLocal.Error( "Unknown anim group" );
		break;
	}
}

/*
===============
idActor::Event_GetBlendFrames
===============
*/
void idActor::Event_GetBlendFrames( int channel ) {
	switch( channel ) {
	case ANIMCHANNEL_HEAD :
		idThread::ReturnInt( headAnim.animBlendFrames );
		break;

	case ANIMCHANNEL_TORSO :
		idThread::ReturnInt( torsoAnim.animBlendFrames );
		break;

	case ANIMCHANNEL_LEGS :
		idThread::ReturnInt( legsAnim.animBlendFrames );
		break;

	default:
		gameLocal.Error( "Unknown anim group" );
		break;
	}
}

/*
================
idActor::Event_HasEnemies
================
*/
void idActor::Event_HasEnemies( void ) {
	bool hasEnemy;

	hasEnemy = HasEnemies();
	idThread::ReturnInt( hasEnemy );
}

/*
================
idActor::Event_NextEnemy
================
*/
void idActor::Event_NextEnemy( idEntity *ent ) {
	idActor *actor;

	if ( !ent || ( ent == this ) ) {
		actor = enemyList.Next();
	} else {
		if ( !ent->IsType( idActor::Type ) ) {
			gameLocal.Error( "'%s' cannot be an enemy", ent->name.c_str() );
		}

		actor = static_cast<idActor *>( ent );
		if ( actor->enemyNode.ListHead() != &enemyList ) {
			gameLocal.Error( "'%s' is not in '%s' enemy list", actor->name.c_str(), name.c_str() );
		}
	}

	for( ; actor != NULL; actor = actor->enemyNode.Next() ) {
		if ( !actor->fl.hidden ) {
			idThread::ReturnEntity( actor );
			return;
		}
	}

    idThread::ReturnEntity( NULL );
}

/*
================
idActor::Event_ClosestEnemyToPoint
================
*/
void idActor::Event_ClosestEnemyToPoint( const idVec3 &pos ) {
	idActor *bestEnt = ClosestEnemyToPoint( pos );
	idThread::ReturnEntity( bestEnt );
}

/*
================
idActor::Event_StopSound
================
*/
void idActor::Event_StopSound( int channel, int netSync ) {
	if ( channel == SND_CHANNEL_VOICE ) {
		idEntity *headEnt = head.GetEntity();
		if ( headEnt ) {
			headEnt->StopSound( channel, ( netSync != 0 ) );
		}
	}
	StopSound( channel, ( netSync != 0 ) );
}

/*
=====================
idActor::Event_GetHead
=====================
*/
void idActor::Event_GetHead( void ) {
	idThread::ReturnEntity( head.GetEntity() );
}

// RAVEN BEGIN
// jshepard: added
/*
=====================
idActor::Event_SetAnimRate
=====================
*/
void idActor::Event_SetAnimRate( float multiplier ) {
	animator.SetPlaybackRate(multiplier);
}


/*
===============================================================================

	Wait States 

===============================================================================
*/

/*
================
idActor::State_Wait_Frame

Stop a state thread for a single frame
================
*/
stateResult_t idActor::State_Wait_Frame ( const stateParms_t& parms ) {
	return SRESULT_DONE_WAIT;
}

/*
================
idActor::State_Wait_LegsAnim

Stop a state thread until the animation running on the legs channel is finished
================
*/
stateResult_t idActor::State_Wait_LegsAnim ( const stateParms_t& parms ) {
	if ( !AnimDone ( ANIMCHANNEL_LEGS, parms.blendFrames ) ) {
		return SRESULT_WAIT;
	}
	return SRESULT_DONE;
}

/*
================
idActor::State_Wait_TorsoAnim

Stop a state thread until the animation running on the torso channel is finished
================
*/
stateResult_t idActor::State_Wait_TorsoAnim ( const stateParms_t& parms ) {
	if ( !AnimDone ( ANIMCHANNEL_TORSO, parms.blendFrames ) ) {
		return SRESULT_WAIT;
	}
	return SRESULT_DONE;
}

/*
================
idActor::PlayAnim
================
*/
int idActor::PlayAnim ( int channel, const char *animname, int blendFrames ) {
	animFlags_t	flags;
	idEntity *headEnt;
	int	anim;

	if ( blendFrames != -1 ) {
		Event_SetBlendFrames ( channel, blendFrames );
	}
	
	anim = GetAnim( channel, animname );

	if( ai_animShow.GetBool() ){
		gameLocal.DPrintf( "Playing animation '%s' on '%s' (%s)\n", animname, name.c_str(), spawnArgs.GetString( "head", "" ) );
	}

	if ( !anim ) {
		if ( ( channel == ANIMCHANNEL_HEAD ) && head.GetEntity() ) {
			gameLocal.Warning( "missing '%s' animation on '%s' (%s)", animname, name.c_str(), spawnArgs.GetString( "def_head", "" ) );
		} else {
			gameLocal.Warning( "missing '%s' animation on '%s' (%s)", animname, name.c_str(), GetEntityDefName() );
		}
		return 0;
	}

	switch( channel ) {
	case ANIMCHANNEL_HEAD :
		headEnt = head.GetEntity();
		if ( headEnt ) {
			headAnim.idleAnim = false;
			headAnim.PlayAnim( anim );
			flags = headAnim.GetAnimFlags();
			if ( !flags.prevent_idle_override ) {
				if ( torsoAnim.IsIdle() ) {
					torsoAnim.animBlendFrames = headAnim.lastAnimBlendFrames;
					SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_HEAD, headAnim.lastAnimBlendFrames );
					if ( legsAnim.IsIdle() ) {
						legsAnim.animBlendFrames = headAnim.lastAnimBlendFrames;
						SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_HEAD, headAnim.lastAnimBlendFrames );
					}
				}
			}
		}
		break;

	case ANIMCHANNEL_TORSO :
		torsoAnim.idleAnim = false;
		torsoAnim.PlayAnim( anim );
		flags = torsoAnim.GetAnimFlags();
		if ( !flags.prevent_idle_override ) {
			if ( headAnim.IsIdle() ) {
				headAnim.animBlendFrames = torsoAnim.lastAnimBlendFrames;
				SyncAnimChannels( ANIMCHANNEL_HEAD, ANIMCHANNEL_TORSO, torsoAnim.lastAnimBlendFrames );
			}
			if ( legsAnim.IsIdle() ) {
				legsAnim.animBlendFrames = torsoAnim.lastAnimBlendFrames;
				SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, torsoAnim.lastAnimBlendFrames );
			}
		}
		break;

	case ANIMCHANNEL_LEGS :
		legsAnim.idleAnim = false;
		legsAnim.PlayAnim( anim );
		flags = legsAnim.GetAnimFlags();
		if ( !flags.prevent_idle_override ) {
			if ( torsoAnim.IsIdle() ) {
				torsoAnim.animBlendFrames = legsAnim.lastAnimBlendFrames;
				SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, legsAnim.lastAnimBlendFrames );
				if ( headAnim.IsIdle() ) {
					headAnim.animBlendFrames = legsAnim.lastAnimBlendFrames;
					SyncAnimChannels( ANIMCHANNEL_HEAD, ANIMCHANNEL_LEGS, legsAnim.lastAnimBlendFrames );
				}
			}
		}
		break;

	default :
		gameLocal.Error( "Unknown anim group" );
		break;
	}
	
	return animator.CurrentAnim( channel )->Length();
}

/*
================
idActor::PlayCycle
================
*/
bool idActor::PlayCycle ( int channel, const char *animname, int blendFrames ) {
	animFlags_t	flags;
	int			anim;

	if ( blendFrames != -1 ) {
		Event_SetBlendFrames ( channel, blendFrames );
	}
	
	anim = GetAnim( channel, animname );
	if ( !anim ) {
		if ( ( channel == ANIMCHANNEL_HEAD ) && head.GetEntity() ) {
			gameLocal.Warning( "missing '%s' animation on '%s' (%s)", animname, name.c_str(), spawnArgs.GetString( "def_head", "" ) );
		} else {
			gameLocal.Warning( "missing '%s' animation on '%s' (%s)", animname, name.c_str(), GetEntityDefName() );
		}
		return false;
	}

	switch( channel ) {
	case ANIMCHANNEL_HEAD :
		headAnim.idleAnim = false;
		headAnim.CycleAnim( anim );
		flags = headAnim.GetAnimFlags();
		if ( !flags.prevent_idle_override ) {
			if ( torsoAnim.IsIdle() && legsAnim.IsIdle() ) {
				torsoAnim.animBlendFrames = headAnim.lastAnimBlendFrames;
				SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_HEAD, headAnim.lastAnimBlendFrames );
				legsAnim.animBlendFrames = headAnim.lastAnimBlendFrames;
				SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_HEAD, headAnim.lastAnimBlendFrames );
			}
		}
		break;

	case ANIMCHANNEL_TORSO :
		torsoAnim.idleAnim = false;
		torsoAnim.CycleAnim( anim );
		flags = torsoAnim.GetAnimFlags();
		if ( !flags.prevent_idle_override ) {
			if ( headAnim.IsIdle() ) {
				headAnim.animBlendFrames = torsoAnim.lastAnimBlendFrames;
				SyncAnimChannels( ANIMCHANNEL_HEAD, ANIMCHANNEL_TORSO, torsoAnim.lastAnimBlendFrames );
			}
			if ( legsAnim.IsIdle() ) {
				legsAnim.animBlendFrames = torsoAnim.lastAnimBlendFrames;
				SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, torsoAnim.lastAnimBlendFrames );
			}
		}
		break;

	case ANIMCHANNEL_LEGS :
		legsAnim.idleAnim = false;
		legsAnim.CycleAnim( anim );
		flags = legsAnim.GetAnimFlags();
		if ( !flags.prevent_idle_override ) {
			if ( torsoAnim.IsIdle() ) {
				torsoAnim.animBlendFrames = legsAnim.lastAnimBlendFrames;
				SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, legsAnim.lastAnimBlendFrames );
				if ( headAnim.IsIdle() ) {
					headAnim.animBlendFrames = legsAnim.lastAnimBlendFrames;
					SyncAnimChannels( ANIMCHANNEL_HEAD, ANIMCHANNEL_LEGS, legsAnim.lastAnimBlendFrames );
				}
			}
		}
		break;

	default:
		gameLocal.Error( "Unknown anim group" );
	}
	
	return true;
}

void idActor::IdleAnim ( int channel, const char *name, int blendFrames ) {
	Event_SetBlendFrames ( channel, blendFrames );
	Event_IdleAnim ( channel, name );
}

void idActor::OverrideAnim ( int channel ) {
	Event_OverrideAnim ( channel );
}

idAnimState& idActor::GetAnimState ( int channel ) {
	switch ( channel ) {
		case ANIMCHANNEL_LEGS:		return legsAnim;
		case ANIMCHANNEL_TORSO:		return torsoAnim;
		case ANIMCHANNEL_HEAD:		return headAnim;
		default:
			gameLocal.Error( "idActor::GetAnimState: Unknown anim channel" );
			return torsoAnim;
	}
}

void idActor::DisableAnimState ( int channel ) {
	Event_OverrideAnim ( channel );
//	GetAnimState ( channel ).Disable ( );
}

void idActor::EnableAnimState ( int channel ) {
	GetAnimState ( channel ).Enable ( 4 );
}

bool idActor::HasAnim ( int channel, const char* animname, bool forcePrefix ) {
	return GetAnim( channel, animname, forcePrefix ) != NULL;
}

bool idActor::AnimDone ( int channel, int blendFrames ) {
	return GetAnimState( channel ).AnimDone ( blendFrames );
}

/*
=====================
idActor::GetDebugInfo
=====================
*/
void idActor::GetDebugInfo ( debugInfoProc_t proc, void* userData ) {
	// Base class first
	idAFEntity_Gibbable::GetDebugInfo ( proc, userData );

	proc ( "idActor", "state",			stateThread.GetState()?stateThread.GetState()->state->name : "<none>", userData );

	proc ( "idActor", "legs_state",		legsAnim.GetStateThread().GetState()?legsAnim.GetStateThread().GetState()->state->name:"<none>", userData );
	proc ( "idActor", "legs_disable",	legsAnim.Disabled()?"true":"false", userData );
	proc ( "idActor", "legs_anim",		GetAnimator()->CurrentAnim ( ANIMCHANNEL_LEGS ) ? GetAnimator()->CurrentAnim ( ANIMCHANNEL_LEGS )->AnimName ( ) : "<none>", userData );
	const idAnimBlend *legCycle = GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	if ( legCycle != NULL ) {
		proc( "idActor", "legs_frame", va( "%d", legCycle->GetFrameNumber( gameLocal.time ) ), userData );
		proc( "idActor", "legs_start", va( "%d", legCycle->GetStartTime( ) ), userData );
	}

	proc ( "idActor", "torso_state",	torsoAnim.GetStateThread().GetState()?torsoAnim.GetStateThread().GetState()->state->name:"<none>", userData );
	proc ( "idActor", "torso_disabled",	torsoAnim.Disabled()?"true":"false", userData );
	proc ( "idActor", "torso_anim",		GetAnimator()->CurrentAnim ( ANIMCHANNEL_TORSO ) ? GetAnimator()->CurrentAnim ( ANIMCHANNEL_TORSO )->AnimName ( ) : "<none>", userData );

	proc ( "idActor", "head_state",		headAnim.GetStateThread().GetState()?headAnim.GetStateThread().GetState()->state->name:"<none>", userData );
	proc ( "idActor", "head_disabled",	headAnim.Disabled()?"true":"false", userData );
	proc ( "idActor", "head_anim",		GetAnimator()->CurrentAnim ( ANIMCHANNEL_HEAD ) ? GetAnimator()->CurrentAnim ( ANIMCHANNEL_HEAD )->AnimName ( ) : "<none>", userData );	

	proc ( "idActor", "painAnim",		painAnim.c_str(), userData );
	proc ( "idActor", "animPrefix",		animPrefix.c_str(), userData );
}

//MCG: damage over time
void idActor::Event_DamageOverTime ( int endTime, int interval, idEntity *inflictor, idEntity *attacker, idVec3 &dir,
					   const char *damageDefName, const float damageScale, int location ) {
	const idDeclEntityDef* damageDef = gameLocal.FindEntityDef( damageDefName, false );
	if ( damageDef ) {
		inDamageEvent = true;
		Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
		inDamageEvent = false;
		if ( interval > 0 && ( endTime == -1 || gameLocal.GetTime() + interval <= endTime ) ) {
			//post it again
			PostEventMS( &EV_DamageOverTime, interval, endTime, interval, inflictor, attacker, dir, damageDefName, damageScale, location );
		}
	}
}

void idActor::Event_DamageOverTimeEffect ( int endTime, int interval, const char *damageDefName ) {
	const idDeclEntityDef* damageDef = gameLocal.FindEntityDef( damageDefName, false );
	if ( damageDef ) {
		rvClientCrawlEffect* effect;
		effect = new rvClientCrawlEffect ( gameLocal.GetEffect ( damageDef->dict, "fx_dot" ), this, interval );
		effect->Play ( gameLocal.time, false );
		if ( interval > 0 && ( endTime == -1 || gameLocal.GetTime() + interval <= endTime ) ) {
			//post it again
			PostEventMS( &EV_DamageOverTimeEffect, interval, endTime, interval, damageDefName );
		}
	}
}

// MCG: script-callable joint crawl effect
void idActor::Event_JointCrawlEffect ( const char *effectKeyName, float crawlSecs ) {
	if ( effectKeyName ) {
		rvClientCrawlEffect* effect;
		effect = new rvClientCrawlEffect( gameLocal.GetEffect ( spawnArgs, effectKeyName ), this, 100 );
		effect->Play ( gameLocal.GetTime(), false );
		crawlSecs -= 0.1f;
		if ( crawlSecs >= 0.1f ) {
			PostEventMS( &EV_JointCrawlEffect, 100, effectKeyName, crawlSecs );
		}
	}
}

idEntity* idActor::GetGroundElevator( idEntity* testElevator ) const {
	idEntity* groundEnt = GetGroundEntity();
	if ( !groundEnt ) {
		return NULL;
	}
	while ( groundEnt->GetBindMaster() ) {
		groundEnt = groundEnt->GetBindMaster();
	}

	if ( !groundEnt->IsType( idElevator::GetClassType() ) ) {
		return NULL;
	}

	if ( testElevator && groundEnt != testElevator ) {
		return groundEnt;
	}

	idEntity* traceEnt;
	idVec3 testPoint = GetPhysics()->GetOrigin();
	idVec3 testBottom;
	testPoint.z += 1.0f;

	for ( int x = 0; x < 2; x++ ) {
		testPoint.x = GetPhysics()->GetAbsBounds()[x].x;
		for ( int y = 0; y < 2; y++ ) {
			testPoint.y = GetPhysics()->GetAbsBounds()[y].y;
			testBottom = testPoint;
			testBottom.z -= 65.0f;

			trace_t tr;
			gameLocal.TracePoint( this, tr, testPoint, testBottom, GetPhysics()->GetClipMask(), this );
			traceEnt = gameLocal.FindEntity( tr.c.entityNum );
			if ( !traceEnt ) {
				return NULL;
			}
			while ( traceEnt->GetBindMaster() ) {
				traceEnt = traceEnt->GetBindMaster();
			}
			if ( traceEnt != groundEnt ) {
				return traceEnt;
			}
			if ( testElevator && traceEnt != testElevator ) {
				return traceEnt;
			}
		}
	}

	return groundEnt;
}

void idActor::GuidedProjectileIncoming( idGuidedProjectile *projectile )
{
	if ( IsInVehicle() )
	{
		if ( vehicleController.GetVehicle() )
		{
			vehicleController.GetVehicle()->GuidedProjectileIncoming( projectile );
		}
	}
}
// RAVEN END
