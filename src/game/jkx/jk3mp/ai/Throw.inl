// Copyright (C) 2026 JKX
#include "Throw.h"
#include "../Knockdown.h"
#include "../../ai/Locomotion.h"

// NPC forceHandExtend follows codemp's hand values. The player movement
// snapshot packs knockdown and its get-up variants into a separate enum.
static constexpr int handKnockdownJK3MP = 8;

void jkxNPC::ApplyThrowJK3MP( int hold, bool fall, int grappleHold ) {
	if ( !gameLocal.isServer || !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 ) {
		return;
	}
	throwUntilJK3MP = jkx::ThrowDeadlineJK3MP( gameLocal.time, throwUntilJK3MP, hold );
	// The grab punch directly assigns HANDEXTEND_KNOCKDOWN, bypassing
	// the Force-specific defense roll and its shorter prone interval.
	if ( !fall || ( !grappleHold && !jkx::ArenaKnockDownableJK3MP( *this ) ) ) {
		return;
	}
	getupUntilJK3MP = 0;
	// Invalidate an attack submitted earlier this frame before the blade
	// resolver sees it. The flight guard belongs to a separate thrown hilt.
	if ( arenaSaberMoves.get( ) ) {
		if ( arenaSaberMoves->Paired( ) || spawnArgs.FindKey( "saberLockRelease" ) ) {
			arenaSaberMoves->UpdateSaberLock( *this, true );
		}
		arenaSaberMoves->ClearBladeHistory( );
		arenaSaberMoves->RestoreMove( jkx::LS_READY, 0, 0, 0 );
	}
	jediAttackJK3MP	   = false;
	jediAltAttackJK3MP = false;
	jediCounterJK3MP   = jkx::LS_NONE;
	jediParriedJK3MP   = jkx::LS_NONE;
	spawnArgs.Delete( "saberBlocking" );
	spawnArgs.Delete( "saberBlocked" );
	spawnArgs.SetInt( "saberMove", jkx::LS_NONE );
	spawnArgs.SetInt( "weaponUntil", 0 );
	spawnArgs.SetInt( "forceHandExtend", handKnockdownJK3MP );
	spawnArgs.SetInt( "forceDodgeAnim", 0 );
	spawnArgs.SetInt( "forceHandExtendTime", gameLocal.time + ( grappleHold ? grappleHold : 1100 ) );
	spawnArgs.SetBool( "quickerGetup", false );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_NPC_KNOCKDOWN entity=%d time=%d hold=%d until=%d\n", entityNumber, gameLocal.time, hold,
						  spawnArgs.GetInt( "forceHandExtendTime" ) );
	}
	if ( jkx::PlayClipJK3MP( animator, "BOTH_KNOCKDOWN1" ) ) {
		animator.Clear( ANIMCHANNEL_TORSO, gameLocal.time, 0 );
		animator.Clear( ANIMCHANNEL_LEGS, gameLocal.time, 0 );
	}
}

bool jkxNPC::UpdateKnockdownJK3MP( ) {
	const int now = gameLocal.time;
	if ( getupUntilJK3MP > now ) {
		// A replacement model can reuse an index for an unrelated clip.
		const idAnimBlend *current = animator.CurrentAnim( ANIMCHANNEL_ALL );
		if ( health <= 0 || !current || current->GetStartTime( ) != getupStartJK3MP ||
			 idStr::Icmp( current->AnimFullName( ), getupRollJK3MP ) ) {
			getupUntilJK3MP = 0;
		}
	}
	if ( spawnArgs.GetInt( "forceHandExtend" ) != handKnockdownJK3MP ) {
		return getupUntilJK3MP > now;
	}
	const int		  dodge = spawnArgs.GetInt( "forceDodgeAnim" );
	jkx::handExtend_t hand	= dodge == 2 ? jkx::handExtend_t::ForceGetup
							  : dodge	 ? jkx::handExtend_t::Getup
										 : jkx::handExtend_t::Knockdown;
	int				  until = spawnArgs.GetInt( "forceHandExtendTime" );
	if ( health <= 0 ) {
		hand = jkx::handExtend_t::None;
	} else if ( now > until ) {
		// WP_ForcePowersUpdate reads the previous command before NPC_Think.
		// BG_AdjustClientSpeed zeroes speed while prone, not the command.
		int forward = jediForwardJK3MP;
		int right	= jediRightJK3MP;
		if ( !forward && !right && move.fl.moving ) {
			idVec3 dir = move.seekPos - physicsObj.GetOrigin( );
			dir.z	   = 0;
			dir.Normalize( );
			const idMat3 yaw = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
			forward			 = jkx::MoveCommandByte( dir * yaw[ 0 ] );
			right			 = jkx::MoveCommandByte( -( dir * yaw[ 1 ] ) );
		}
		const char *clip = jkx::RollGetupClipMP( jkx::SpecialRollGetupMP( forward, right ), true );
		const int	roll = !dodge && clip ? animator.GetAnim( clip ) : 0;
		jkx::UpdateKnockdownJK3MP( hand, until, now, jediUpJK3MP, roll != 0 );
		if ( roll ) {
			getupRollJK3MP	= clip;
			getupStartJK3MP = now;
			getupUntilJK3MP = now + animator.AnimLength( roll );
			animator.PlayAnim( ANIMCHANNEL_ALL, roll, now, 0 );
			StartSound( "snd_jump", SND_CHANNEL_VOICE, 0, true, NULL );
		} else if ( hand == jkx::handExtend_t::ForceGetup ) {
			StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump" ), SND_CHANNEL_BODY, 0, true, NULL );
		}
	}
	if ( hand == jkx::handExtend_t::None ) {
		spawnArgs.Delete( "forceHandExtend" );
		spawnArgs.Delete( "forceHandExtendTime" );
		spawnArgs.Delete( "forceDodgeAnim" );
		if ( health > 0 && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_NPC_RECOVERED entity=%d time=%d\n", entityNumber, now );
		}
		nextSenseJK3MP = now;
		return getupUntilJK3MP > now;
	}
	const bool prone = jkx::ProneMP( hand );
	const bool force = hand == jkx::handExtend_t::ForceGetup;
	spawnArgs.SetInt( "forceDodgeAnim", prone ? 0 : force ? 2 : 1 );
	spawnArgs.SetInt( "forceHandExtendTime", until );
	const char *pose = prone ? "BOTH_KNOCKDOWN1" : force ? "BOTH_FORCE_GETUP_B1" : "BOTH_GETUP1";
	if ( idStr::Icmp( animator.CurrentAnim( ANIMCHANNEL_ALL )->AnimFullName( ), pose ) ) {
		jkx::PlayClipJK3MP( animator, pose );
	}
	if ( now <= until ) {
		spawnArgs.Delete( "saberBlocking" );
		spawnArgs.Delete( "saberBlocked" );
		spawnArgs.SetInt( "saberMove", jkx::LS_NONE );
		spawnArgs.SetInt( "weaponUntil", 0 );
	}
	return true;
}

void jkxNPC::ThrowMoveJK3MP( ) {
	// Native anim movement replaces grounded velocity with root motion.
	// Give the impulse the velocity path until the command hold expires.
	const int  now	   = gameLocal.time;
	const bool sliding = throwUntilJK3MP > now;
	idVec3	   delta   = vec3_origin;
	if ( !sliding && now < getupUntilJK3MP ) {
		const int				   length = getupUntilJK3MP - getupStartJK3MP;
		const jkx::rollCommandMP_t cmd	  = jkx::RollGetupCommandMP( getupRollJK3MP, getupUntilJK3MP - now, length,
																	 spawnArgs.GetFloat( "run_speed", "250" ) );
		const idMat3			   yaw	  = idAngles( 0, move.current_yaw, 0 ).ToMat3( );
		delta =
			( yaw[ 0 ] * cmd.forward - yaw[ 1 ] * cmd.right ) * ( cmd.speed * MS2SEC( gameLocal.GetMSec( ) ) / 127.0f );
	}
	physicsObj.UseVelocityMove( sliding );
	physicsObj.SetDelta( delta );
	RunPhysics( );
	physicsObj.UseVelocityMove( false );
	UpdateAnimation( );
	Present( );
}
