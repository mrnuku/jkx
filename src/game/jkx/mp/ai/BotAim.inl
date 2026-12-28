// Copyright (C) 2026 JKX
#include "BotAim.h"

// Both retail arena games use this same deliberately approximate lead.
static void BotAimLeading( idVec3 &aim, const idPlayer &enemy, float distance, float leadAmount ) {
	if ( !distance || !leadAmount ) {
		return;
	}
	idVec3		velocity = enemy.GetPhysics( )->GetLinearVelocity( );
	const float speed	 = idMath::Fabs( velocity.x ) + idMath::Fabs( velocity.y ) + idMath::Fabs( velocity.z );
	if ( velocity.Normalize( ) > 0 ) {
		aim += velocity * jkx::BotLeadUnits( distance, leadAmount, speed );
	}
}

static int BotAimOffset( int range ) {
	const int sign = gameLocal.random.RandomInt( 10 ) <= 5 ? 1 : -1;
	return sign * gameLocal.random.RandomInt( range );
}

static void BotAimOffsetGoalAngles( jkxBot &state, jkxMultiplayerPlayer &self, jkxMultiplayerPlayer &enemy,
									const idDict &profile, float skill, idAngles &goal ) {
	if ( profile.GetBool( "perfectaim" ) ) {
		return;
	}
	if ( state.aimOffsetTime > gameLocal.time ) {
		goal += state.aimOffset;
		goal.Normalize360( );
		return;
	}
	const int revenge = jkxBotPersonality::ForClient( self.entityNumber ).AimDivisor( enemy.entityNumber );
	const int range =
		jkx::BotAimError( profile.GetFloat( "accuracy", "10" ), skill, BotMindTrickedMP( self, enemy ), revenge,
						  state.enemyVisible, enemy.GetPhysics( )->GetLinearVelocity( ) != vec3_origin,
						  self.GetPhysics( )->GetLinearVelocity( ) != vec3_origin );
	if ( !range ) {
		state.aimOffset = ang_zero;
		return;
	}
	// The refresh frame aims straight. Only subsequent frames use the
	// stored error, even if the target has stopped moving in the meantime.
	state.aimOffset.yaw	  = BotAimOffset( range );
	state.aimOffset.pitch = BotAimOffset( range );
	state.aimOffsetTime	  = gameLocal.time + 200 + gameLocal.random.RandomInt( 500 );
}

void BotChangeViewAngles( jkxBot &state, idPlayer &self, const idDict &profile, float skill, const idAngles &goal,
						  idAngles &angles, usercmd_t &cmd ) {
	const bool	combat = state.targetId != -1 && state.enemyVisible;
	const float speed =
		combat ? profile.GetFloat( "turnspeed_combat", "0.05" ) : profile.GetFloat( "turnspeed", "0.01" );
	const float factor =
		jkx::BotTurnFactor( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP, combat, speed, skill );
	const float limit = profile.GetFloat( "maxturn", "360" ) * ( gameLocal.msec / 1000.0f );
	for ( int i = 0; i < 2; i++ ) {
		const float ideal = i == 0 && goal[ i ] > 180 ? goal[ i ] - 360 : goal[ i ];
		angles[ i ]		  = jkx::BotTurnAxis( angles[ i ], ideal, state.viewAngleSpeed[ i ], factor, limit );
		if ( i == 0 && angles[ i ] > 180 ) {
			angles[ i ] -= 360;
		}
		cmd.angles[ i ] = ANGLE2SHORT( angles[ i ] - self.GetDeltaViewAngles( )[ i ] );
	}
}
