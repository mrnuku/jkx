#include "Game_local.h"
#include "ai/AI.h"
#include "FixedBeam.h"
#include "MovingBeamTarget.h"


CLASS_DECLARATION( idBeam, idJKXFixedBeam )
EVENT( EV_Activate, idJKXFixedBeam::Event_Toggle )
END_CLASS

void idJKXFixedBeam::Spawn( ) {
	enabled		 = spawnArgs.GetBool( "jkx_beam_start_on" );
	nextFire	 = gameLocal.time + spawnArgs.GetInt( "jkx_beam_wait_ms" );
	visibleUntil = 0;
	if ( enabled ) {
		BecomeActive( TH_THINK );
	}
	damageOwner = NULL;
	if ( spawnArgs.GetString( "jkx_beam_target_alias" )[ 0 ] != '\0' ) {
		fl.neverDormant = true;
		cinematic		= true;
	}
}

void idJKXFixedBeam::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( enabled );
	savefile->WriteInt( nextFire );
	savefile->WriteInt( visibleUntil );
	damageOwner.Save( savefile );
}

void idJKXFixedBeam::Restore( idRestoreGame *savefile ) {
	savefile->ReadBool( enabled );
	savefile->ReadInt( nextFire );
	savefile->ReadInt( visibleUntil );
	damageOwner.Restore( savefile );
}

void idJKXFixedBeam::Event_Toggle( idEntity *activator ) {
	if ( gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return;
	}
	enabled				 = !enabled;
	const bool mouseBolt = spawnArgs.GetBool( "jkx_mouse_bolt" );
	if ( enabled ) {
		damageOwner = activator;
		nextFire	= gameLocal.time + ( mouseBolt || spawnArgs.GetBool( "jkx_beam_visual_trace" ) ? 0 : 50 );
		BecomeActive( TH_THINK );
	} else if ( !mouseBolt || IsHidden( ) ) {
		Hide( );
		BecomeInactive( TH_THINK );
	}
}

void idJKXFixedBeam::Think( ) {
	if ( spawnArgs.GetBool( "jkx_mouse_bolt" ) ) {
		const int now = gameLocal.time;
		if ( enabled && now >= nextFire ) {
			nextFire			  = now + idMath::ClampInt( 100, 60000, spawnArgs.GetInt( "jkx_beam_wait_ms" ) );
			const bool longSpark  = gameLocal.random.RandomFloat( ) * 0.6f >= 0.5f;
			const bool shortSpark = gameLocal.random.RandomFloat( ) * 0.6f >= 0.5f;
			if ( longSpark || shortSpark ) {
				const idVec3 start = GetPhysics( )->GetOrigin( );
				const idVec3 end   = spawnArgs.GetVector( "jkx_beam_endpoint" );
				trace_t		 trace;
				gameLocal.TracePoint( this, trace, start, end, CONTENTS_SOLID | CONTENTS_PROJECTILECLIP, this );
				SetBeamTarget( trace.endpos );
				SetShaderParm( SHADERPARM_BEAM_WIDTH, 4.0f + gameLocal.random.RandomFloat( ) * 3.0f );
				visibleUntil = now + ( longSpark ? 250 + gameLocal.random.RandomInt( 126 )
												 : 125 + gameLocal.random.RandomInt( 101 ) );
				Show( );
			}
			if ( gameLocal.random.RandomFloat( ) * 0.55f >= 0.5f ) {
				StartSound( va( "snd_jkx_mouse_bolt_%d", gameLocal.random.RandomInt( 3 ) ), SND_CHANNEL_ANY, 0, false,
							NULL );
			}
		}
		if ( now >= visibleUntil ) {
			if ( !IsHidden( ) ) {
				Hide( );
			}
			if ( !enabled ) {
				BecomeInactive( TH_THINK );
			}
		}
		idBeam::Think( );
		return;
	}
	const bool visualTrace = spawnArgs.GetBool( "jkx_beam_visual_trace" );
	const bool electrical  = spawnArgs.GetBool( "jkx_beam_electrical" );
	if ( enabled && gameLocal.time >= nextFire ) {
		const idVec3 start = GetPhysics( )->GetOrigin( );
		idVec3		 end   = spawnArgs.GetVector( "jkx_beam_endpoint" );
		const char	*alias = spawnArgs.GetString( "jkx_beam_target_alias" );
		if ( alias[ 0 ] != '\0' ) {
			const idEntity *endpoint = gameLocal.FindEntity( va( "q3_beam_target_%s", alias ) );
			if ( endpoint == NULL || !endpoint->IsType( idJKXMovingBeamTarget::GetClassType( ) ) ) {
				gameLocal.Warning( "JKX_BEAM_TARGET_MISSING '%s' on '%s'", alias, GetName( ) );
				enabled		= false;
				damageOwner = NULL;
				Hide( );
				BecomeInactive( TH_THINK );
				idBeam::Think( );
				return;
			}
			end = static_cast<const idJKXMovingBeamTarget *>( endpoint )->BeamOrigin( );
		}
		trace_t trace;
		// Raven's electrical arcs trace solid geometry. The generator's shot hull must not clip its own sparks.
		int mask = MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP;
		if ( electrical ) {
			mask = CONTENTS_SOLID;
		} else if ( visualTrace ) {
			mask = CONTENTS_SOLID | CONTENTS_PROJECTILECLIP;
		}
		gameLocal.TracePoint( this, trace, start, end, mask, this );
		if ( electrical && spawnArgs.GetString( "fx_jkx_electrical" )[ 0 ] != '\0' ) {
			idVec3 direction = trace.endpos - start;
			if ( direction.Normalize( ) > VECTOR_EPSILON ) {
				gameLocal.PlayEffect( spawnArgs, "fx_jkx_electrical", start, direction.ToMat3( ), false, trace.endpos );
			}
		} else {
			SetBeamTarget( trace.endpos );
			Show( );
			visibleUntil = gameLocal.time + spawnArgs.GetInt( "jkx_beam_duration_ms", "70" );
		}
		const int damage = visualTrace ? 0 : spawnArgs.GetInt( "jkx_beam_damage" );
		if ( damage > 0 && trace.fraction < 1.0f && trace.c.entityNum >= 0 && trace.c.entityNum < MAX_GENTITIES ) {
			idEntity *victim = gameLocal.entities[ trace.c.entityNum ];
			if ( victim != NULL ) {
				idVec3 direction = end - start;
				direction.Normalize( );
				idEntity *attacker = damageOwner.GetEntity( );
				victim->Damage( this, attacker != NULL ? attacker : this, direction, "jkx_damage_fixed_beam",
								float( damage ) / 20.0f, INVALID_JOINT );
			}
		}
		const int wait	 = spawnArgs.GetInt( "jkx_beam_wait_ms" );
		const int random = spawnArgs.GetInt( "jkx_beam_random_ms" );
		const int delay	 = idMath::ClampInt( 100, 60000, wait ) +
						   ( random > 0 ? idMath::Ftoi( random * ( electrical ? gameLocal.random.RandomFloat( )
																			  : gameLocal.random.CRandomFloat( ) ) )
										: 0 );
		nextFire		 = gameLocal.time + idMath::ClampInt( 1, 60000, delay );
	} else if ( !visualTrace && !IsHidden( ) && gameLocal.time >= visibleUntil ) {
		Hide( );
	}
	const float minimumWidth = spawnArgs.GetFloat( "jkx_beam_min_width" );
	if ( enabled && minimumWidth > 0.0f ) {
		// Raven restarts the cosine wave on each beam pulse. Its wave parameter of 8 is 4 Hz.
		const float maximumWidth = spawnArgs.GetFloat( "width" );
		const int	elapsed		 = Max( 0, gameLocal.time + spawnArgs.GetInt( "jkx_beam_wait_ms" ) - nextFire );
		const float phase		 = MS2SEC( elapsed ) * spawnArgs.GetFloat( "jkx_beam_width_hz", "4" ) * idMath::TWO_PI;
		const float blend		 = 0.5f + 0.5f * idMath::Cos( phase );
		SetShaderParm( SHADERPARM_BEAM_WIDTH, minimumWidth + ( maximumWidth - minimumWidth ) * blend );
	}
	idBeam::Think( );
}
