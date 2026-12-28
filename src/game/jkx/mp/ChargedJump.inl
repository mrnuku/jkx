// Copyright (C) 2026 JKX
#include "ChargedJump.h"

// METROID_JUMP leaves only an explicitly selected Levitation on BUTTON_FORCEPOWER.
// Neither BG_CycleForce nor an ordinary up command starts this charge.
void jkxMultiplayerPlayer::ChargeJumpMP( const usercmd_t &cmd, bool selected ) {
	const int		  frame	 = gameLocal.framenum;
	rollGait_t		 &sample = rollGaits[ frame & 255 ];
	const rollGait_t &last	 = rollGaits[ ( frame - 1 ) & 255 ];
	// Like the retail command-side charge, this is not on the wire. Restore
	// the preceding command before replay and let snapshots own the launch.
	if ( gameLocal.isClient ) {
		const bool valid	  = OwnsCommandMP( last, frame - 1 );
		predicted.jumpCharge  = valid ? last.jumpCharge : 0.0f;
		predicted.jumpAddTime = valid ? last.jumpAddTime : 0;
	}
	const int  rank		  = ForceRank( "force_jump_level" );
	const bool allowed	  = rank > 0 && !predicted.lifted && !predicted.jetpack.active &&
							CanStartForcePower( jkx::forceLoadout_t::Levitation );
	const bool charged	  = predicted.jumpCharge > 0.0f;
	if ( !allowed || ( charged && !selected && !stepSupported ) ) {
		predicted.jumpCharge  = 0.0f;
		predicted.jumpAddTime = 0;
	} else if ( selected ) {
		if ( ( charged || stepSupported ) && predicted.forcePower >= 10 && predicted.jumpAddTime < gameLocal.time ) {
			if ( !charged && gameLocal.isServer ) {
				jumpSoundTracked = true;
				StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump_build" ),
								  SND_CHANNEL_CUSTOM + jkx::jumpTrackerMP, 0, true, NULL );
			}
			predicted.jumpCharge  = jkx::ChargeJumpStepMP( predicted.jumpCharge, rank );
			predicted.jumpAddTime = gameLocal.time + 500;
		}
	} else if ( charged && !predicted.jumpHeld ) {
		idPhysics_Player &physics  = *static_cast<idPhysics_Player *>( GetPlayerPhysics( ) );
		const idVec3	  up	   = -physics.GetGravityNormal( );
		idVec3			  velocity = physics.GetLinearVelocity( );
		const float		  vertical = velocity * up;
		const float		  speed	   = jkx::ChargedLaunchMP( predicted.jumpCharge, vertical );
		velocity -=
			idAngles( 0, viewAngles.yaw, 0 ).ToMat3( )[ 1 ] * jkx::ChargedJumpRight( cmd.forwardmove, cmd.rightmove );
		velocity += up * ( speed - vertical );
		physics.SetLinearVelocity( velocity );
		predicted.jumpStart	  = physics.GetOrigin( ) * up;
		predicted.jumping	  = false;
		predicted.levitating  = true;
		predicted.jumpCharge  = 0.0f;
		predicted.jumpAddTime = 0;
		jkx::SpendLevitationMP( rank, speed, predicted.forcePower );
		bool flip = cmd.forwardmove || cmd.rightmove;
		if ( flip && GetGameTitle( ) == jkx::GAME_JK3 && weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			flip = !jkx::HiltRestrictsMovementJK3( spawnArgs, "noFlips" );
		}
		const int			  direction = cmd.forwardmove < 0	? 1
										  : cmd.forwardmove > 0 ? 0
										  : cmd.rightmove > 0	? 2
										  : cmd.rightmove < 0	? 3
																: 0;
		const jkx::jumpMove_t first		= flip ? jkx::jumpMove_t::FlipForward : jkx::jumpMove_t::ForceForward;
		StartJumpMove( static_cast<jkx::jumpMove_t>( int( first ) + direction ) );
		chargedLaunch = true;
		if ( gameLocal.isServer ) {
			// WP_ForcePowerStart marks Levitation audible on launch, not while charging.
			jkx::BotForceSoundMP( entityNumber );
			StartSoundShader( declManager->FindSound( "jkx/jk2/force/jump" ), SND_CHANNEL_BODY, 0, true, NULL );
		}
	}
	// ForceJumpCharge mutes the build cue as soon as the charge clamps.
	// It does not restart while the button remains down.
	if ( gameLocal.isServer && jumpSoundTracked &&
		 !jkx::JumpCueActiveMP( predicted.jumpCharge, rank, predicted.forcePower ) ) {
		StopSound( SND_CHANNEL_CUSTOM + jkx::jumpTrackerMP, true );
		jumpSoundTracked = false;
	}
	sample.jumpCharge  = predicted.jumpCharge;
	sample.jumpAddTime = predicted.jumpAddTime;
}
