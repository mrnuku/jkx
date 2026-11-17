// Copyright (C) 2026 DarkMatter Productions
#include "../Game_local.h"
#include "../Projectile.h"

// Raven/OpenJK AI_ImperialProbe.cpp and NPC_spawn.cpp at 260c59c2907187af555a676fe0cc798893bf7757.
// Source behavior attribution: Raven Software, Activision and OpenJK contributors.
class idJKXProbe : public idAI {
public:
	CLASS_PROTOTYPE( idJKXProbe );

	void Spawn( );
	void Think( ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) override;

protected:
	bool CheckActions( ) override;
	void OnEnemyChange( idEntity *oldEnemy ) override;
	void OnDeath( ) override;

private:
	void SetFlightClip( const char *clip );
	bool FireBolt( idActor &target, int skill );
};

CLASS_DECLARATION( idAI, idJKXProbe )
END_CLASS

void idJKXProbe::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int skill		 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const int baseHealth = spawnArgs.GetInt( "health", "200" );
	health				 = baseHealth + baseHealth / 4 * skill;
	SetMoveType( MOVETYPE_FLY );
	SetFlightClip( "idle" );
	StartSound( "snd_probe_hover", SND_CHANNEL_BODY, 0, false, NULL );
}

bool idJKXProbe::CheckActions( ) {
	return false;
}

bool idJKXProbe::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) {
	const bool reacted = idAI::Pain( inflictor, attacker, damage, direction, location );
	if ( reacted && health > 0 && !aifl.scripted ) {
		idAnimator *animator  = GetAnimator( );
		const int	animation = animator->GetAnim( "pain" );
		if ( animation != 0 ) {
			animator->PlayAnim( ANIMCHANNEL_ALL, animation, gameLocal.time, 0 );
			spawnArgs.SetInt( "jkx_probe_pain_until", gameLocal.time + animator->AnimLength( animation ) );
			spawnArgs.Delete( "jkx_probe_clip" );
		}
	}
	return reacted;
}

void idJKXProbe::SetFlightClip( const char *clip ) {
	if ( idStr::Cmp( spawnArgs.GetString( "jkx_probe_clip" ), clip ) == 0 ) {
		return;
	}
	idAnimator *animator = GetAnimator( );
	const int	anim	 = animator->GetAnim( clip );
	if ( anim != 0 ) {
		animator->CycleAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, 0 );
		spawnArgs.Set( "jkx_probe_clip", clip );
	}
}

void idJKXProbe::OnEnemyChange( idEntity *oldEnemy ) {
	idAI::OnEnemyChange( oldEnemy );
	if ( GetEnemy( ) != NULL && GetEnemy( ) != oldEnemy ) {
		StartSound( "snd_probe_anger", SND_CHANNEL_VOICE, 0, false, NULL );
		spawnArgs.SetInt( "jkx_probe_chatter_at", gameLocal.time + 2000 + gameLocal.random.RandomInt( 2001 ) );
	}
}

bool idJKXProbe::FireBolt( idActor &target, int skill ) {
	idVec3				muzzle;
	idMat3				axis;
	const jointHandle_t joint = GetAnimator( )->GetJointHandle( spawnArgs.GetString( "jkx_probe_muzzle_joint" ) );
	if ( joint == INVALID_JOINT || !GetJointWorldTransform( joint, gameLocal.time, muzzle, axis ) ) {
		return false;
	}
	muzzle += spawnArgs.GetVector( "jkx_probe_muzzle_offset" ) * axis;
	idVec3 aim = target.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	aim.x += gameLocal.random.RandomInt( 11 );
	aim.y += gameLocal.random.RandomInt( 11 );
	idVec3 direction = aim - muzzle;
	if ( direction.Normalize( ) == 0.0f ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, muzzle, aim, MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP, this );
	if ( trace.fraction < 1.0f && trace.c.entityNum != target.entityNumber ) {
		return false;
	}
	const idDict *definition =
		gameLocal.FindEntityDefDict( skill == 2 ? "jkx_probe_bolt_hard" : "jkx_probe_bolt", false );
	idEntity *entity = NULL;
	if ( definition == NULL || !gameLocal.SpawnEntityDef( *definition, &entity ) || entity == NULL ||
		 !entity->IsType( idProjectile::Type ) ) {
		if ( entity != NULL ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		return false;
	}
	idProjectile *bolt = static_cast<idProjectile *>( entity );
	bolt->Create( this, muzzle, direction );
	bolt->Launch( muzzle, direction, vec3_origin );
	StartSound( "snd_probe_fire", SND_CHANNEL_WEAPON, 0, false, NULL );
	return true;
}

void idJKXProbe::Think( ) {
	idAI::Think( );
	if ( health <= 0 || IsHidden( ) || gameLocal.inCinematic || move.moveType != MOVETYPE_FLY ) {
		return;
	}
	idEntity  *target = GetEnemy( );
	const bool engaged =
		target != NULL && target->health > 0 && target->IsType( idActor::Type ) && !combat.fl.ignoreEnemies;
	if ( gameLocal.time >= spawnArgs.GetInt( "jkx_probe_pain_until" ) && !aifl.scripted ) {
		SetFlightClip( move.fl.moving || engaged ? "flight" : "idle" );
	}
	if ( !combat.fl.noChatter && gameLocal.time >= spawnArgs.GetInt( "jkx_probe_chatter_at" ) ) {
		const int cue = 1 + gameLocal.random.RandomInt( 3 );
		StartSound( va( "snd_probe_talk%d", cue ), SND_CHANNEL_VOICE, 0, false, NULL );
		const int minimum = engaged ? 4000 : 2000;
		const int spread  = engaged ? 6001 : 2001;
		spawnArgs.SetInt( "jkx_probe_chatter_at", gameLocal.time + minimum + gameLocal.random.RandomInt( spread ) );
	}
	if ( !engaged || aifl.scripted ) {
		return;
	}
	const idVec3 origin		  = physicsObj.GetOrigin( );
	const idVec3 targetOrigin = target->GetPhysics( )->GetOrigin( );
	const bool	 visible	  = IsEnemyVisible( );
	TurnToward( targetOrigin );
	const idVec3 delta = targetOrigin - origin;
	if ( !spawnArgs.GetBool( "jkx_no_enemy_chase" ) && ( !visible || delta.ToVec2( ).LengthSqr( ) > 16384.0f ) ) {
		MoveToEnemy( );
	} else if ( move.moveCommand == MOVE_TO_ENEMY ) {
		StopMove( MOVE_STATUS_DONE );
	}
	if ( !visible || spawnArgs.GetBool( "jkx_no_ranged_fire" ) ||
		 gameLocal.time < spawnArgs.GetInt( "jkx_probe_attack_at" ) ) {
		return;
	}
	const int skill		= idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const int minimum[] = { 500, 300, 500 };
	const int maximum[] = { 3000, 1500, 2000 };
	if ( FireBolt( *static_cast<idActor *>( target ), skill ) ) {
		spawnArgs.SetInt( "jkx_probe_attack_at",
						  gameLocal.time + minimum[ skill ] +
							  gameLocal.random.RandomInt( maximum[ skill ] - minimum[ skill ] + 1 ) );
	}
}

void idJKXProbe::OnDeath( ) {
	idAI::OnDeath( );
	StopSound( SND_CHANNEL_BODY, false );
	StopSound( SND_CHANNEL_VOICE, false );
	const idVec3 origin = GetPhysics( )->GetAbsBounds( ).GetCenter( );
	gameLocal.PlayEffect( spawnArgs, "fx_probe_death", origin, GetPhysics( )->GetAxis( ) );
	int soundLength = 0;
	StartSound( "snd_probe_death", SND_CHANNEL_ANY, 0, false, &soundLength );
	GetPhysics( )->SetContents( 0 );
	Hide( );
	PostEventMS( &EV_Remove, Max( 1000, soundLength ) );
}
