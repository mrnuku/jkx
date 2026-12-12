#include "../../Game_local.h"
#include "Player.h"
#include "../jk2mp/Movement.h"

static idCVar d_predictionLog( "d_predictionLog", "0", CVAR_GAME | CVAR_BOOL, "Trace JKX multiplayer prediction" );

CLASS_DECLARATION( idPlayer, jkxMultiplayerPlayer )
END_CLASS

void jkx::predictionState_t::Write( idBitMsgDelta &msg ) const {
	msg.WriteLong( life );
	msg.WriteBits( forcePower, 7 );
	msg.WriteLong( forceRegenTime );
	msg.WriteLong( jumpDrainTime );
	msg.WriteFloat( jumpStart );
	msg.WriteBits( jumping, 1 );
	msg.WriteBits( levitating, 1 );
	msg.WriteBits( impulseSequence, 1 );
}

void jkx::predictionState_t::Read( const idBitMsgDelta &msg ) {
	life			= msg.ReadLong( );
	forcePower		= msg.ReadBits( 7 );
	forceRegenTime	= msg.ReadLong( );
	jumpDrainTime	= msg.ReadLong( );
	jumpStart		= msg.ReadFloat( );
	jumping			= msg.ReadBits( 1 ) != 0;
	levitating		= msg.ReadBits( 1 ) != 0;
	impulseSequence = msg.ReadBits( 1 );
}

void jkxMultiplayerPlayer::SpawnToPoint( const idVec3 &origin, const idAngles &angles ) {
	const int nextLife		  = predicted.life + 1;
	predicted				  = jkx::predictionState_t( );
	predicted.life			  = nextLife;
	predicted.impulseSequence = ( gameLocal.usercmds[ entityNumber ].flags & UCF_IMPULSE_SEQUENCE ) != 0;
	idPlayer::SpawnToPoint( origin, angles );
}

void jkxMultiplayerPlayer::WriteToSnapshot( idBitMsgDelta &msg ) const {
	idPlayer::WriteToSnapshot( msg );
	predicted.Write( msg );
}

void jkxMultiplayerPlayer::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	idPlayer::ReadFromSnapshot( msg );
	predicted.Read( msg );
}

void jkxMultiplayerPlayer::BeginMove( idPhysics_Player &physics, const usercmd_t &cmd ) {
	if ( health <= 0 || spectating || noclip || gameLocal.mpGame.ArenaCampaignLocksPlayers( ) ) {
		predicted.jumping	 = false;
		predicted.levitating = false;
		return;
	}
	const float gravity = physics.GetGravity( ).Length( );
	if ( gravity <= 0 ) {
		return;
	}
	physics.SetMaxJumpHeight( jkx::normalJumpVelocity * jkx::normalJumpVelocity / ( 2 * gravity ) );
	physics.SetMaxStepHeight( 18.0f );
	if ( gameLocal.isClient && !IsLocalClient( ) ) {
		return;
	}
	if ( !predicted.levitating && predicted.forcePower < 100 && predicted.forceRegenTime < gameLocal.time ) {
		predicted.forcePower++;
		predicted.forceRegenTime = gameLocal.time + 200;
	}
	if ( !predicted.jumping || physics.OnLadder( ) || physics.GetWaterLevel( ) >= WATERLEVEL_WAIST ) {
		return;
	}
	const idVec3 up		  = -physics.GetGravityNormal( );
	const float	 height	  = physics.GetOrigin( ) * up - predicted.jumpStart;
	const idVec3 velocity = physics.GetLinearVelocity( );
	const float	 speed	  = velocity * up;
	const int	 rank	  = spawnArgs.GetInt( "force_jump_level" );
	const float	 next = jkx::ForceJumpVelocity( rank, height, speed, cmd.upmove >= 10, gameLocal.time,
												predicted.forcePower, predicted.jumpDrainTime, predicted.levitating );
	if ( next != speed ) {
		physics.SetLinearVelocity( velocity + up * ( next - speed ) );
	}
	if ( cmd.upmove < 10 || speed <= 0 || height < 0 ) {
		predicted.jumping = false;
	}
}

void jkxMultiplayerPlayer::EndMove( idPhysics_Player &physics, const idVec3 &origin ) {
	if ( gameLocal.isClient && !IsLocalClient( ) ) {
		return;
	}
	if ( physics.HasJumped( ) && health > 0 && !spectating && !noclip ) {
		predicted.jumpStart = origin * -physics.GetGravityNormal( );
		predicted.jumping	= true;
	} else if ( physics.HasWalkableSupport( ) ) {
		predicted.jumping	 = false;
		predicted.levitating = false;
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_MOVE client=%d life=%d frame=%d replay=%d up=%d z=%.2f jump=%d force=%d energy=%d\n",
						  entityNumber, predicted.life, gameLocal.framenum, !gameLocal.isNewFrame, usercmd.upmove,
						  physics.GetOrigin( ).z, predicted.jumping, predicted.levitating, predicted.forcePower );
	}
}
