// Copyright (C) 2026 DarkMatter Productions
#include "../Game_local.h"

// Raven/OpenJK AI_Interrogator.cpp and NPC_spawn.cpp at 260c59c2907187af555a676fe0cc798893bf7757.
// Source behavior attribution: Raven Software, Activision and OpenJK contributors.
class idJKXInterrogator : public idAI {
public:
	CLASS_PROTOTYPE( idJKXInterrogator );

	void Spawn( );
	void Think( ) override;

protected:
	bool CheckActions( ) override;
	void OnEnemyChange( idEntity *oldEnemy ) override;
	void OnDeath( ) override;

private:
	void SeekEnemy( const idVec3 &origin, idEntity &target, const idVec3 &targetOrigin, bool inRange );
};

CLASS_DECLARATION( idAI, idJKXInterrogator )
END_CLASS

static const float JKX_INTERROGATOR_REACH = 64.0f;

void idJKXInterrogator::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int skill		 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const int baseHealth = spawnArgs.GetInt( "health", "100" );
	health				 = baseHealth + baseHealth / 4 * skill;
	SetMoveType( MOVETYPE_FLY );
	idAnimator *animator = GetAnimator( );
	const int	idle	 = animator->GetAnim( "idle" );
	if ( idle != 0 ) {
		animator->CycleAnim( ANIMCHANNEL_ALL, idle, gameLocal.time, 0 );
	}
	StartSound( "snd_interrogator_hover", SND_CHANNEL_BODY, 0, false, NULL );
}

bool idJKXInterrogator::CheckActions( ) {
	return false;
}

void idJKXInterrogator::OnEnemyChange( idEntity *oldEnemy ) {
	idAI::OnEnemyChange( oldEnemy );
	if ( GetEnemy( ) != NULL && GetEnemy( ) != oldEnemy ) {
		StartSound( "snd_interrogator_anger", SND_CHANNEL_VOICE, 0, false, NULL );
		spawnArgs.SetInt( "jkx_interrogator_chatter_at", gameLocal.time + 4000 );
	}
}

void idJKXInterrogator::SeekEnemy( const idVec3 &origin, idEntity &target, const idVec3 &targetOrigin, bool inRange ) {
	idVec3 destination = targetOrigin;
	destination.z += 32.0f;
	if ( inRange ) {
		destination.x = origin.x;
		destination.y = origin.y;
	}
	const float distance = ( destination - origin ).Length( );
	if ( distance > 1024.0f ) {
		destination = origin + ( destination - origin ) * ( 1024.0f / distance );
	}
	trace_t trace;
	gameLocal.Translation( this, trace, origin, destination, physicsObj.GetClipModel( ), mat3_identity,
						   MASK_MONSTERSOLID, this, &target );
	if ( trace.fraction <= 0.0f || ( trace.endpos - origin ).LengthSqr( ) < 16.0f ) {
		if ( move.moveCommand == MOVE_TO_POSITION ) {
			StopMove( MOVE_STATUS_DONE );
		}
		return;
	}
	if ( move.moveCommand != MOVE_TO_POSITION || ( move.moveDest - trace.endpos ).LengthSqr( ) > 16.0f ) {
		StartMove( MOVE_TO_POSITION, trace.endpos, 0, NULL, NULL, 4.0f );
	}
}

void idJKXInterrogator::Think( ) {
	idAI::Think( );
	if ( health <= 0 || IsHidden( ) || gameLocal.inCinematic || aifl.scripted || move.moveType != MOVETYPE_FLY ) {
		return;
	}
	if ( !combat.fl.noChatter && gameLocal.time >= spawnArgs.GetInt( "jkx_interrogator_chatter_at" ) ) {
		const int cue = 1 + gameLocal.random.RandomInt( 3 );
		StartSound( va( "snd_interrogator_talk%d", cue ), SND_CHANNEL_VOICE, 0, false, NULL );
		spawnArgs.SetInt( "jkx_interrogator_chatter_at", gameLocal.time + 4000 + gameLocal.random.RandomInt( 6001 ) );
	}
	idEntity *target = GetEnemy( );
	if ( target == NULL || target->health <= 0 || !target->IsType( idActor::Type ) || combat.fl.ignoreEnemies ) {
		if ( move.moveCommand == MOVE_TO_POSITION ) {
			StopMove( MOVE_STATUS_DONE );
		}
		return;
	}
	const idVec3 origin		  = physicsObj.GetOrigin( );
	const idVec3 targetOrigin = target->GetPhysics( )->GetOrigin( );
	TurnToward( targetOrigin );
	const bool inRange =
		( targetOrigin - origin ).ToVec2( ).LengthSqr( ) <= JKX_INTERROGATOR_REACH * JKX_INTERROGATOR_REACH;
	const idBounds bounds = target->GetPhysics( )->GetAbsBounds( );
	const bool inHeight	  = origin.z >= bounds[ 0 ].z && origin.z + physicsObj.GetBounds( )[ 0 ].z + 8 < bounds[ 1 ].z;
	if ( !spawnArgs.GetBool( "jkx_no_enemy_chase" ) && ( !inRange || !inHeight ) && IsEnemyVisible( ) ) {
		SeekEnemy( origin, *target, targetOrigin, inRange );
	} else if ( move.moveCommand == MOVE_TO_POSITION ) {
		StopMove( MOVE_STATUS_DONE );
	}
	if ( !inRange || !inHeight || spawnArgs.GetBool( "jkx_no_ranged_fire" ) ||
		 gameLocal.time < spawnArgs.GetInt( "jkx_interrogator_attack_at" ) ) {
		return;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, origin, bounds.GetCenter( ), MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP,
						  this );
	if ( trace.fraction < 1.0f && trace.c.entityNum != target->entityNumber ) {
		return;
	}
	spawnArgs.SetInt( "jkx_interrogator_attack_at", gameLocal.time + 500 + gameLocal.random.RandomInt( 2501 ) );
	StartSound( "snd_interrogator_inject", SND_CHANNEL_WEAPON, 0, false, NULL );
	target->JKXApplyInterrogatorInjection( this );
}

void idJKXInterrogator::OnDeath( ) {
	idAI::OnDeath( );
	StopSound( SND_CHANNEL_BODY, false );
	StopSound( SND_CHANNEL_VOICE, false );
	const idVec3 origin = GetPhysics( )->GetAbsBounds( ).GetCenter( );
	gameLocal.PlayEffect( spawnArgs, "fx_interrogator_death", origin, GetPhysics( )->GetAxis( ) );
	int soundLength = 0;
	StartSound( "snd_interrogator_death", SND_CHANNEL_ANY, 0, false, &soundLength );
	GetPhysics( )->SetContents( 0 );
	Hide( );
	PostEventMS( &EV_Remove, Max( 1000, soundLength ) );
}
