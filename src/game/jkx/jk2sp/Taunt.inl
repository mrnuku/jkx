// Copyright (C) 2026 JKX
#include "../common/gamesys/Animation.h"

void idPlayer::SetTauntAnimJK2( bool victory ) {
	if ( health <= 0 || spectating || gameLocal.inCinematic || IsInVehicle( ) ) {
		return;
	}
	if ( !victory ) {
		// G_Taunt sets a short request window. PM_TorsoAnimation owns
		// acceptance and the gesture itself lasts for the whole clip.
		spawnArgs.SetInt( "taunting", gameLocal.time + 100 );
		return;
	}
	// Outcast G_Victory is a voice line and saber shutdown, independent
	// of the gesture request and of which weapon is currently equipped.
	const idSoundShader *speech = declManager->FindSound( "jk2/anim/0/chars/kyle/misc/taunt1_0_0", false );
	if ( speech ) {
		StartSoundShader( speech, SND_CHANNEL_VOICE, 0, false, NULL );
	} else {
		gameLocal.Warning( "Missing Kyle victory line, refresh jk2-victory" );
	}
	if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
		static_cast<jkxWeaponSaber *>( weapon )->SetSaberActive( false );
	} else {
		spawnArgs.SetBool( "saber_active", false );
	}
}

void idPlayer::UpdateTauntJK2( ) {
	const int now = gameLocal.time;
	if ( now >= spawnArgs.GetInt( "taunting" ) || health <= 0 || gameLocal.inCinematic || spectating ) {
		spawnArgs.Delete( "taunting" );
		return;
	}
	// PM_TorsoAnimation gives knockdowns, rolls and mounted poses priority.
	// OVERRIDE | HOLD lacks RESTART, so repeated requests must not rewind
	// an existing gesture or replay its frame commands.
	if ( IsInVehicle( ) || !animator.ModelDef( ) || jkx::PlayerPosture( *this ) != jkx::playerPosture_t::Free ||
		 !jkx::ReadAnimationHold( spawnArgs ).Pending( now ).Done( ) || jkxSaberMoveController::IsPaired( this ) ) {
		return;
	}
	spawnArgs.Delete( "taunting" );
	const int animation = animator.GetAnim( "BOTH_GESTURE1" );
	if ( !animation ) {
		const int idle = animator.GetAnim( "TORSO_WEAPONIDLE1" );
		if ( idle && animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ) != idle ) {
			animator.CycleAnim( ANIMCHANNEL_TORSO, idle, now, 100 );
			jkx::AlignSplitSP( *this, animator, ANIMCHANNEL_TORSO );
		}
		return;
	}
	const float timeScaleMod = jkx::GetTimeScaleMod( *this );
	if ( PlayScriptAnimation( "BOTH_GESTURE1", true, true ) && timeScaleMod == 1.0f ) {
		// PM_SetAnimFinal counts the last frame for an ordinary HOLD.
		// Speed uses the scaled interval length already installed above.
		SetScriptAnimHold( true, true, jkx::NominalAnimLength( animator, animation ) );
	}
}
