// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "FixedBeam.h"
#include "MovingBeamTarget.h"
#include "TargetBeam.h"
#include "../../OutcastRandom.h"
#include "../../../Target.h"


CLASS_DECLARATION( idBeam, jkxFixedBeam )
EVENT( EV_Activate, jkxFixedBeam::Event_Toggle )
END_CLASS

bool jkxFixedBeam::IsTargetBeam( ) const {
	// Legacy exports share this native renderer with three fx_runner
	// paths. Those are visual arcs, not fx_target_beam entities.
	return !spawnArgs.GetBool( "mouse_bolt" ) && !spawnArgs.GetBool( "beam_visual_trace" ) &&
		   !spawnArgs.GetBool( "beam_electrical" );
}

// The two authored effects are independent. Retain explicit native
// bindings and never turn a custom effect into the stock red beam.
static void BindTargetEffect( idDict &args, const char *key, const char *source, bool impact, const char *title ) {
	if ( args.FindKey( key ) ) {
		return;
	}
	idStr path = args.GetString( source );
	path.BackSlashesToSlashes( );
	path.ToLower( );
	const char *name   = impact ? "targ_beam_impact" : "targ_beam";
	idStr		effect = va( "effects/%s/", title );
	if ( !path.IsEmpty( ) ) {
		path.StripLeadingOnce( "effects/" );
		if ( path.CheckExtension( ".efx" ) ) {
			path.StripFileExtension( );
		}
		if ( !jkx::TargetBeamIdentifier( path ) ) {
			return;
		}
	}
	if ( path.IsEmpty( ) || path == va( "env/%s", name ) ) {
		effect += name;
	} else {
		// Only profiles with a named beam primitive enter target_beam.
		// The separate impact can be any converted native effect.
		if ( !impact ) {
			effect += "target_beam/";
		}
		effect += path;
	}
	const idDecl *decl = declManager->FindType( DECL_EFFECT, effect, false );
	if ( decl && decl->GetState( ) != DS_DEFAULTED ) {
		args.Set( key, effect );
	}
}

void jkxFixedBeam::Spawn( ) {
	if ( IsTargetBeam( ) ) {
		if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ||
			 TargetExcludedOnSkill( spawnArgs ) ) {
			PostEventMS( &EV_Remove, 0 );
			return;
		}
		if ( !spawnArgs.FindKey( "spawnflags" ) && spawnArgs.FindKey( "beam_wait_ms" ) ) {
			// Pre-generic Kejim exports accepted STARTOFF exclusively.
			spawnArgs.SetInt( "spawnflags", spawnArgs.GetBool( "beam_start_on" ) ? 0 : 1 );
		}
		const char *title = GetGameTitle( ) == jkx::GAME_JK3 ? "jk3" : "jk2";
		BindTargetEffect( spawnArgs, "fx_beam", "source_fx", false, title );
		if ( jkx::TargetBeamImpact( spawnArgs.GetInt( "spawnflags" ) ) ) {
			BindTargetEffect( spawnArgs, "fx_beam_impact", "source_impact", true, title );
		}
		fl.neverDormant = true;
		cinematic		= true;
		damageOwner		= this;
		spawnArgs.SetBool( "beam_link_pending", true );
		nextFire = jkx::TargetBeamNextThink( gameLocal.time, false );
		BecomeActive( TH_THINK );
		return;
	}
	enabled		 = spawnArgs.GetBool( "beam_start_on" );
	nextFire	 = gameLocal.time + spawnArgs.GetInt( "beam_wait_ms" );
	visibleUntil = 0;
	if ( enabled ) {
		BecomeActive( TH_THINK );
	}
	damageOwner = NULL;
	if ( spawnArgs.GetString( "beam_target_alias" )[ 0 ] != '\0' ) {
		fl.neverDormant = true;
		cinematic		= true;
	}
}

void jkxFixedBeam::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( enabled );
	savefile->WriteInt( nextFire );
	savefile->WriteInt( visibleUntil );
	damageOwner.Save( savefile );
}

void jkxFixedBeam::Restore( idRestoreGame *savefile ) {
	savefile->ReadBool( enabled );
	savefile->ReadInt( nextFire );
	savefile->ReadInt( visibleUntil );
	damageOwner.Restore( savefile );
}

void jkxFixedBeam::Event_Toggle( idEntity *activator ) {
	if ( IsTargetBeam( ) ) {
		UseTargetBeam( activator );
		return;
	}
	if ( gameLocal.isMultiplayer || gameLocal.world == NULL || gameLocal.gameTitle != jkx::GAME_JK2 ) {
		return;
	}
	enabled				 = !enabled;
	const bool mouseBolt = spawnArgs.GetBool( "mouse_bolt" );
	if ( enabled ) {
		damageOwner = activator;
		nextFire	= gameLocal.time + ( mouseBolt || spawnArgs.GetBool( "beam_visual_trace" ) ? 0 : 50 );
		BecomeActive( TH_THINK );
	} else if ( !mouseBolt || IsHidden( ) ) {
		Hide( );
		BecomeInactive( TH_THINK );
	}
}

static idVec3 BeamOrigin( idEntity &target ) {
	if ( target.IsType( jkxMovingBeamTarget::Type ) ) {
		return static_cast<jkxMovingBeamTarget &>( target ).BeamOrigin( );
	}
	idVec3 origin = target.GetPhysics( )->GetOrigin( );
	if ( target.IsType( idActor::Type ) ) {
		origin.z += 24.0f;
	}
	return origin;
}

void jkxFixedBeam::LinkTargetBeam( ) {
	const char *alias	 = spawnArgs.GetString( "beam_target_alias" );
	const char *name	 = spawnArgs.GetString( "source_target" );
	idEntity   *endpoint = NULL;
	if ( *alias ) {
		endpoint = gameLocal.FindEntity( va( "q3_beam_target_%s", alias ) );
	} else if ( *name ) {
		// G_Find chooses the first targetname in entity order.
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *other = gameLocal.entities[ i ];
			if ( other && !idStr::Icmp( name, other->spawnArgs.GetString( "source_targetname" ) ) ) {
				endpoint = other;
				break;
			}
		}
	}
	idVec3 point;
	if ( endpoint ) {
		point = BeamOrigin( *endpoint );
		// info_null survives startup linking but is deliberately removed.
		if ( idStr::Icmp( endpoint->spawnArgs.GetString( "source_class" ), "info_null" ) ) {
			spawnArgs.SetInt( "beam_enemy", gameLocal.GetSpawnId( endpoint ) );
		}
	} else if ( !spawnArgs.GetVector( "beam_endpoint", NULL, point ) ) {
		gameLocal.Warning( "JKX_BEAM_TARGET_MISSING '%s' on '%s'", *alias ? alias : name, GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	SetBeamTarget( point );
	spawnArgs.Delete( "beam_link_pending" );
	spawnArgs.SetInt( "attackDebounceTime", gameLocal.time );
	enabled	 = jkx::TargetBeamAutomatic( spawnArgs.GetInt( "spawnflags" ) );
	nextFire = jkx::TargetBeamNextThink( gameLocal.time, false );
}

void jkxFixedBeam::UseTargetBeam( idEntity *activator ) {
	if ( IsUseInactive( ) || !jkx::TargetBeamCanUse( spawnArgs.GetBool( "beam_link_pending" ),
													 spawnArgs.GetBool( "beam_use_disabled" ) ) ) {
		return;
	}
	if ( spawnArgs.GetInt( "spawnflags" ) & 8 ) {
		// Raven fires before assigning the activator, so a one-shot hit
		// credits the previous user, initially the beam itself.
		FireTargetBeam( );
		enabled = false;
	} else {
		enabled = !enabled;
		if ( enabled ) {
			nextFire = jkx::TargetBeamNextThink( gameLocal.time, true );
		}
	}
	damageOwner = activator;
	BecomeActive( TH_THINK );
}

void jkxFixedBeam::ThinkTargetBeam( ) {
	const int now = gameLocal.time;
	if ( now >= nextFire ) {
		if ( spawnArgs.GetBool( "beam_link_pending" ) ) {
			LinkTargetBeam( );
		} else if ( enabled ) {
			nextFire = jkx::TargetBeamNextThink( now, false );
			if ( spawnArgs.GetInt( "attackDebounceTime" ) <= now ) {
				const float wait = spawnArgs.FindKey( "beam_wait_ms" ) ? spawnArgs.GetFloat( "beam_wait_ms" )
																	   : spawnArgs.GetFloat( "wait" ) * 1000.0f;
				if ( wait < 0.0f ) {
					// Negative wait removes Use, not the recurring think.
					spawnArgs.SetBool( "beam_use_disabled", true );
				} else {
					const int jitter = spawnArgs.FindKey( "beam_random_ms" )
										   ? spawnArgs.GetInt( "beam_random_ms" )
										   : int( spawnArgs.GetFloat( "random" ) * 1000.0f );
					const int draw	 = jk2::RandomInteger( gameLocal.random, jitter * 2 + 1 ) - jitter;
					spawnArgs.SetInt( "attackDebounceTime", jkx::TargetBeamDebounce( now, wait, draw ) );
				}
				// Both games draw this second deadline even though the next
				// pulse only checks attackDebounceTime.
				const float speed  = Max( spawnArgs.GetFloat( "speed" ) * 1000.0f, float( jkx::TARGET_FRAME_TIME ) );
				const int	offset = jk2::RandomInteger( gameLocal.random, 1001 ) - 500;
				spawnArgs.SetInt( "painDebounceTime", int( now + speed + offset ) );
				FireTargetBeam( );
			}
		}
	}
	if ( !IsHidden( ) && now >= visibleUntil ) {
		Hide( );
	}
	if ( !enabled && !spawnArgs.GetBool( "beam_link_pending" ) && IsHidden( ) ) {
		BecomeInactive( TH_THINK );
	}
}

void jkxFixedBeam::FireTargetBeam( ) {
	const int	 flags = spawnArgs.GetInt( "spawnflags" );
	const idVec3 start = GetPhysics( )->GetOrigin( );
	// The rendered end doubles as Raven's origin2. A closed beam that
	// loses its target traces to the last impact, not the original marker.
	idVec3 point( renderEntity.shaderParms[ SHADERPARM_BEAM_END_X ], renderEntity.shaderParms[ SHADERPARM_BEAM_END_Y ],
				  renderEntity.shaderParms[ SHADERPARM_BEAM_END_Z ] );
	idEntityPtr<idEntity> endpoint;
	if ( spawnArgs.FindKey( "beam_enemy" ) && endpoint.SetSpawnId( spawnArgs.GetInt( "beam_enemy" ) ) &&
		 endpoint.GetEntity( ) ) {
		point = BeamOrigin( *endpoint.GetEntity( ) );
	}
	idVec3 dir = point - start;
	dir.Normalize( );
	trace_t trace;
	gameLocal.TracePoint( this, trace, start, point, MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP, this );
	// OPEN only changes where we draw. Damage still stops at the first hit.
	const bool	 open	= jkx::TargetBeamOpen( flags );
	const idVec3 end	= open ? point : trace.endpos;
	const int	 damage = spawnArgs.GetInt( "damage", spawnArgs.GetString( "beam_damage", "0" ) );
	if ( damage > 0 && trace.fraction < 1.0f && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_WORLD ) {
		idEntity *victim = gameLocal.entities[ trace.c.entityNum ];
		if ( victim && victim->fl.takedamage ) {
			victim->Damage( this, damageOwner.GetEntity( ), dir, jkx::TargetBeamDamage( flags ), float( damage ),
							INVALID_JOINT );
		}
	}
	SetBeamTarget( end );
	if ( *spawnArgs.GetString( "fx_beam" ) ) {
		// CG_DrawTargetBeam uses the resolved endpoints, even when the
		// trace shortened the line. Zero is also a valid authored endpoint.
		idVec3 towardStart = start - end;
		towardStart.Normalize( );
		const idMat3	axis = towardStart == vec3_zero ? mat3_identity : towardStart.ToMat3( );
		rvClientEffect *beam = gameLocal.PlayEffect( spawnArgs, "fx_beam", start, axis, false, end );
		if ( beam ) {
			// Play normally treats vec3_origin as an omitted endpoint.
			beam->GetRenderEffect( )->hasEndOrigin = true;
		}
	} else if ( jkx::TargetBeamLegacyLine( *spawnArgs.GetString( "source_fx" ) != '\0',
										   *spawnArgs.GetString( "shader" ) != '\0' ) ) {
		Show( );
		visibleUntil = gameLocal.time + spawnArgs.GetInt( "beam_duration_ms", "70" );
	}
	if ( jkx::TargetBeamImpact( flags ) && *spawnArgs.GetString( "fx_beam_impact" ) ) {
		const idVec3 normal = open ? -dir : ( trace.fraction < 1.0f ? trace.c.normal : vec3_zero );
		gameLocal.PlayEffect( spawnArgs, "fx_beam_impact", end, normal == vec3_zero ? mat3_identity : normal.ToMat3( ),
							  false );
	}
}

void jkxFixedBeam::Think( ) {
	if ( IsTargetBeam( ) ) {
		ThinkTargetBeam( );
		idBeam::Think( );
		return;
	}
	if ( spawnArgs.GetBool( "mouse_bolt" ) ) {
		const int now = gameLocal.time;
		if ( enabled && now >= nextFire ) {
			nextFire			  = now + idMath::ClampInt( 100, 60000, spawnArgs.GetInt( "beam_wait_ms" ) );
			const bool longSpark  = gameLocal.random.RandomFloat( ) * 0.6f >= 0.5f;
			const bool shortSpark = gameLocal.random.RandomFloat( ) * 0.6f >= 0.5f;
			if ( longSpark || shortSpark ) {
				const idVec3 start = GetPhysics( )->GetOrigin( );
				const idVec3 end   = spawnArgs.GetVector( "beam_endpoint" );
				trace_t		 trace;
				gameLocal.TracePoint( this, trace, start, end, CONTENTS_SOLID | CONTENTS_PROJECTILECLIP, this );
				SetBeamTarget( trace.endpos );
				SetShaderParm( SHADERPARM_BEAM_WIDTH, 4.0f + gameLocal.random.RandomFloat( ) * 3.0f );
				visibleUntil = now + ( longSpark ? 250 + gameLocal.random.RandomInt( 126 )
												 : 125 + gameLocal.random.RandomInt( 101 ) );
				Show( );
			}
			if ( gameLocal.random.RandomFloat( ) * 0.55f >= 0.5f ) {
				StartSound( va( "snd_mouse_bolt_%d", gameLocal.random.RandomInt( 3 ) ), SND_CHANNEL_ANY, 0, false,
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
	const bool visualTrace = spawnArgs.GetBool( "beam_visual_trace" );
	const bool electrical  = spawnArgs.GetBool( "beam_electrical" );
	if ( enabled && gameLocal.time >= nextFire ) {
		const idVec3 start = GetPhysics( )->GetOrigin( );
		idVec3		 end   = spawnArgs.GetVector( "beam_endpoint" );
		trace_t		 trace;
		// Raven's electrical arcs trace solid geometry. The generator's shot hull must not clip its own sparks.
		int mask = MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP;
		if ( electrical ) {
			mask = CONTENTS_SOLID;
		} else if ( visualTrace ) {
			mask = CONTENTS_SOLID | CONTENTS_PROJECTILECLIP;
		}
		gameLocal.TracePoint( this, trace, start, end, mask, this );
		if ( electrical && spawnArgs.GetString( "fx_electrical" )[ 0 ] != '\0' ) {
			idVec3 direction = trace.endpos - start;
			if ( direction.Normalize( ) > VECTOR_EPSILON ) {
				gameLocal.PlayEffect( spawnArgs, "fx_electrical", start, direction.ToMat3( ), false, trace.endpos );
			}
		} else {
			SetBeamTarget( trace.endpos );
			Show( );
			visibleUntil = gameLocal.time + spawnArgs.GetInt( "beam_duration_ms", "70" );
		}
		const int damage = visualTrace ? 0 : spawnArgs.GetInt( "beam_damage" );
		if ( damage > 0 && trace.fraction < 1.0f && trace.c.entityNum >= 0 && trace.c.entityNum < MAX_GENTITIES ) {
			idEntity *victim = gameLocal.entities[ trace.c.entityNum ];
			if ( victim != NULL ) {
				idVec3 direction = end - start;
				direction.Normalize( );
				idEntity *attacker = damageOwner.GetEntity( );
				victim->Damage( this, attacker != NULL ? attacker : this, direction, "damage_fixed_beam",
								float( damage ) / 20.0f, INVALID_JOINT );
			}
		}
		const int wait	 = spawnArgs.GetInt( "beam_wait_ms" );
		const int random = spawnArgs.GetInt( "beam_random_ms" );
		const int delay	 = idMath::ClampInt( 100, 60000, wait ) +
						   ( random > 0 ? idMath::Ftoi( random * ( electrical ? gameLocal.random.RandomFloat( )
																			  : gameLocal.random.CRandomFloat( ) ) )
										: 0 );
		nextFire		 = gameLocal.time + idMath::ClampInt( 1, 60000, delay );
	} else if ( !visualTrace && !IsHidden( ) && gameLocal.time >= visibleUntil ) {
		Hide( );
	}
	const float minimumWidth = spawnArgs.GetFloat( "beam_min_width" );
	if ( enabled && minimumWidth > 0.0f ) {
		// Raven restarts the cosine wave on each beam pulse. Its wave parameter of 8 is 4 Hz.
		const float maximumWidth = spawnArgs.GetFloat( "width" );
		const int	elapsed		 = Max( 0, gameLocal.time + spawnArgs.GetInt( "beam_wait_ms" ) - nextFire );
		const float phase		 = MS2SEC( elapsed ) * spawnArgs.GetFloat( "beam_width_hz", "4" ) * idMath::TWO_PI;
		const float blend		 = 0.5f + 0.5f * idMath::Cos( phase );
		SetShaderParm( SHADERPARM_BEAM_WIDTH, minimumWidth + ( maximumWidth - minimumWidth ) * blend );
	}
	idBeam::Think( );
}
