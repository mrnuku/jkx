// Copyright (C) 2026 DarkMatter Productions
#include "../Game_local.h"
#include "../Projectile.h"

class idJKXSentry : public idAI {
public:
	CLASS_PROTOTYPE( idJKXSentry );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;

protected:
	bool CheckActions( ) override {
		return false;
	}

	void OnDeath( ) override;

private:
	enum phase_t {
		SHIELDED,
		POWERUP,
		BURST,
		EXPOSED
	};

	void SetPhase( phase_t next, int duration );
	void PlayClip( const char *name, bool loop );
	bool FireBolt( idActor &target );
	void ResolveMuzzles( );

	phase_t		  phase		 = SHIELDED;
	int			  nextAction = 0;
	int			  burstShots = 0;
	int			  totalShots = 0;
	int			  skill		 = 1;
	jointHandle_t muzzleJoints[ 3 ];
	idVec3		  muzzleOffsets[ 3 ];
};

CLASS_DECLARATION( idAI, idJKXSentry )
END_CLASS

void idJKXSentry::ResolveMuzzles( ) {
	for ( int i = 0; i < 3; ++i ) {
		muzzleJoints[ i ] =
			GetAnimator( )->GetJointHandle( spawnArgs.GetString( va( "jkx_sentry_muzzle_joint_%d", i + 1 ) ) );
		spawnArgs.GetVector( va( "jkx_sentry_muzzle_offset_%d", i + 1 ), "0 0 0", muzzleOffsets[ i ] );
	}
}

void idJKXSentry::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	// Raven NPC_Begin applies the integer quarter-health increment to NPC.cfg health.
	skill				 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const int baseHealth = spawnArgs.GetInt( "health", "150" );
	health				 = baseHealth + ( baseHealth / 4 ) * skill;
	ResolveMuzzles( );
	SetPhase( SHIELDED, 0 );
	PlayClip( "sleep", true );
	StartSound( "snd_hover_idle", SND_CHANNEL_BODY, 0, false, NULL );
}

void idJKXSentry::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( phase );
	savefile->WriteInt( nextAction );
	savefile->WriteInt( burstShots );
	savefile->WriteInt( totalShots );
	savefile->WriteInt( skill );
}

void idJKXSentry::Restore( idRestoreGame *savefile ) {
	int savedPhase;
	savefile->ReadInt( savedPhase );
	phase = static_cast<phase_t>( savedPhase );
	savefile->ReadInt( nextAction );
	savefile->ReadInt( burstShots );
	savefile->ReadInt( totalShots );
	savefile->ReadInt( skill );
	ResolveMuzzles( );
}

void idJKXSentry::PlayClip( const char *name, bool loop ) {
	idAnimator *animator = GetAnimator( );
	const int	clip	 = animator->GetAnim( name );
	if ( loop ) {
		animator->CycleAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	} else {
		animator->PlayAnim( ANIMCHANNEL_ALL, clip, gameLocal.time, 0 );
	}
}

void idJKXSentry::SetPhase( phase_t next, int duration ) {
	phase	   = next;
	nextAction = gameLocal.time + duration;
	spawnArgs.SetInt( "jkx_sentry_phase", phase );
	spawnArgs.SetBool( "jkx_sentry_shielded", phase == SHIELDED );
}

bool idJKXSentry::FireBolt( idActor &target ) {
	const int muzzle = burstShots % 3;
	idVec3	  position;
	idMat3	  axis;
	if ( muzzleJoints[ muzzle ] == INVALID_JOINT ||
		 !GetJointWorldTransform( muzzleJoints[ muzzle ], gameLocal.time, position, axis ) ) {
		return false;
	}
	position += muzzleOffsets[ muzzle ] * axis;
	idVec3 direction = target.GetEyePosition( ) - position;
	if ( direction.Normalize( ) == 0.0f ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, position, target.GetEyePosition( ),
						  MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP, this );
	if ( trace.fraction < 1.0f && trace.c.entityNum != target.entityNumber ) {
		return false;
	}
	const idDict *definition = gameLocal.FindEntityDefDict( va( "jkx_sentry_bolt_%d", skill ), false );
	idEntity	 *entity	 = NULL;
	if ( definition == NULL || !gameLocal.SpawnEntityDef( *definition, &entity ) || entity == NULL ||
		 !entity->IsType( idProjectile::Type ) ) {
		if ( entity != NULL ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		return false;
	}
	idProjectile *bolt = static_cast<idProjectile *>( entity );
	bolt->Create( this, position, direction );
	bolt->Launch( position, direction, vec3_origin );
	spawnArgs.SetInt( "jkx_sentry_shots", ++totalShots );
	return true;
}

void idJKXSentry::Think( ) {
	idAI::Think( );
	if ( health <= 0 || gameLocal.time < nextAction ) {
		return;
	}
	idEntity  *target  = GetEnemy( );
	const bool visible = target != NULL && target->IsType( idActor::Type ) && IsEnemyVisible( );
	switch ( phase ) {
		case SHIELDED:
			if ( visible ) {
				burstShots = 0;
				PlayClip( "powerup", false );
				StartSound( "snd_shield_open", SND_CHANNEL_ANY, 0, false, NULL );
				StartSound( "snd_hover_combat", SND_CHANNEL_BODY, 0, false, NULL );
				SetPhase( POWERUP, 250 );
			}
			break;
		case POWERUP:
			PlayClip( "attack", true );
			SetPhase( BURST, 0 );
			break;
		case BURST:
			if ( !visible ) {
				SetPhase( EXPOSED, 500 + gameLocal.random.RandomInt( 1501 ) );
			} else {
				const int interval = 250 - skill * 100;
				if ( FireBolt( *static_cast<idActor *>( target ) ) && ++burstShots == 7 ) {
					SetPhase( EXPOSED, 500 + gameLocal.random.RandomInt( 1501 ) );
				} else {
					nextAction = gameLocal.time + interval;
				}
			}
			break;
		case EXPOSED:
			PlayClip( "shield", false );
			StartSound( "snd_shield_close", SND_CHANNEL_ANY, 0, false, NULL );
			StartSound( "snd_hover_idle", SND_CHANNEL_BODY, 0, false, NULL );
			SetPhase( SHIELDED, 2000 + gameLocal.random.RandomInt( 1501 ) );
			break;
	}
}

void idJKXSentry::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
						  float damageScale, int location ) {
	const int previousHealth = health;
	idAI::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	if ( health <= 0 || health >= previousHealth ) {
		return;
	}
	const idDict *damage = gameLocal.FindEntityDefDict( damageDefName, false );
	if ( damage == NULL || !damage->GetBool( "jkx_demp" ) ) {
		return;
	}
	burstShots = 0;
	SetPhase( SHIELDED, 9000 + gameLocal.random.RandomInt( 3001 ) );
	PlayClip( "shield", false );
	StartSound( "snd_pain", SND_CHANNEL_ANY, 0, false, NULL );
	StartSound( "snd_hover_idle", SND_CHANNEL_BODY, 0, false, NULL );
}

void idJKXSentry::OnDeath( ) {
	idAI::OnDeath( );
	StopSound( SND_CHANNEL_BODY, false );
	spawnArgs.SetBool( "jkx_sentry_shielded", false );
	const idVec3 center = GetPhysics( )->GetAbsBounds( ).GetCenter( );
	gameLocal.PlayEffect( spawnArgs, "fx_sentry_death", center, GetPhysics( )->GetAxis( ) );
	int soundLength = 0;
	StartSound( "snd_death", SND_CHANNEL_ANY, 0, false, &soundLength );
	Hide( );
	PostEventMS( &EV_Remove, soundLength > 1000 ? soundLength : 1000 );
}
