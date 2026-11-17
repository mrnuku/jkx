#include "Game_local.h"
#include "ai/AI_Manager.h"
#include "Projectile.h"
#include "spawner.h"
#include "DeployedCharge.h"

static constexpr float JKX_TRIPWIRE_EMITTER_OFFSET = 6.6f;


CLASS_DECLARATION( idProjectile, idJKXDeployedCharge )
END_CLASS

idJKXDeployedCharge::~idJKXDeployedCharge( ) {
	ClearBeam( );
}

void idJKXDeployedCharge::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( armedAt );
}

void idJKXDeployedCharge::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( armedAt );
	beamValid = false;
}

bool idJKXDeployedCharge::ActiveDeployment( ) const {
	return !IsHidden( ) && ( state == LAUNCHED || state == STUCK );
}

int idJKXDeployedCharge::CountOwned( const idEntity *source ) {
	int count = 0;
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( entity != NULL && entity->IsType( idJKXDeployedCharge::Type ) ) {
			idJKXDeployedCharge *charge = static_cast<idJKXDeployedCharge *>( entity );
			if ( charge->GetOwner( ) == source && charge->ActiveDeployment( ) ) {
				++count;
			}
		}
	}
	return count;
}

int idJKXDeployedCharge::DetonateOwned( idEntity *source ) {
	idStaticList<idEntityPtr<idJKXDeployedCharge>, 16> charges;
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( entity == NULL || !entity->IsType( idJKXDeployedCharge::Type ) ) {
			continue;
		}
		idJKXDeployedCharge *charge = static_cast<idJKXDeployedCharge *>( entity );
		if ( charge->GetOwner( ) == source && charge->spawnArgs.GetInt( "jkx_deploy" ) == 2 &&
			 charge->ActiveDeployment( ) ) {
			if ( charges.Num( ) == charges.Max( ) ) {
				gameLocal.Warning( "JKX remote charge count exceeds the native deployment limit" );
				return 0;
			}
			idEntityPtr<idJKXDeployedCharge> pointer;
			pointer = charge;
			charges.Append( pointer );
		}
	}
	for ( int i = 0; i < charges.Num( ); ++i ) {
		idJKXDeployedCharge *charge = charges[ i ].GetEntity( );
		if ( charge != NULL && charge->ActiveDeployment( ) ) {
			charge->Explode( NULL, true );
		}
	}
	return charges.Num( );
}

bool idJKXDeployedCharge::Collide( const trace_t &collision, const idVec3 &velocity, bool &hitTeleporter ) {
	idEntity *hit = collision.c.entityNum >= 0 && collision.c.entityNum < ENTITYNUM_MAX_NORMAL
						? gameLocal.entities[ collision.c.entityNum ]
						: NULL;
	if ( state == LAUNCHED && collision.c.entityNum != ENTITYNUM_NONE &&
		 ( hit == NULL || !hit->IsType( idActor::Type ) ) ) {
		const idVec3 normal	 = collision.c.normal;
		idVec3		 tangent = idMath::Fabs( normal.x ) < 0.9f ? idVec3( 1, 0, 0 ) : idVec3( 0, 1, 0 );
		tangent -= normal * ( tangent * normal );
		tangent.Normalize( );
		const bool	 tripMine = spawnArgs.GetInt( "jkx_deploy" ) == 1;
		const idMat3 mount	  = tripMine ? normal.ToMat3( ) : idMat3( tangent, normal.Cross( tangent ), normal );
		GetPhysics( )->SetAxis( mount );
		applyRotation	= false;
		trace_t contact = collision;
		contact.endpos	= tripMine ? collision.c.point + normal * CM_CLIP_EPSILON : collision.endpos + normal * 2.0f;
		Stick( contact, hit, velocity.ToNormal( ) );
		armedAt = gameLocal.time + 1000;
		GetPhysics( )->SetContents( CONTENTS_BODY );
		if ( GetPhysics( )->GetClipModel( ) != NULL ) {
			GetPhysics( )->GetClipModel( )->SetOwner( this );
		}
		GetPhysics( )->LinkClip( );
		health		  = spawnArgs.GetInt( "jkx_deploy" ) == 1 ? 15 : 5;
		fl.takedamage = true;
		BecomeActive( TH_THINK );
		hitTeleporter = false;
		if ( cvarSystem->GetCVarBool( "developer" ) ) {
			gameLocal.Printf( "JKX_DEPLOY_STUCK name=%s role=%d proximity=%d armed=%d normal=(%s) origin=(%s)\n",
							  GetName( ), spawnArgs.GetInt( "jkx_deploy" ), int( spawnArgs.GetBool( "jkx_proximity" ) ),
							  armedAt, normal.ToString( 3 ), GetPhysics( )->GetOrigin( ).ToString( 3 ) );
		}
		return true;
	}
	return idProjectile::Collide( collision, velocity, hitTeleporter );
}

bool idJKXDeployedCharge::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	if ( state != STUCK || spawnArgs.GetInt( "jkx_deploy" ) != 1 ) {
		return idProjectile::GetPhysicsToVisualTransform( origin, axis );
	}
	// The static mine model points along local +X, like the beam.
	origin.Zero( );
	axis = mat3_identity;
	return true;
}

void idJKXDeployedCharge::ClearBeam( ) {
	if ( beamHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( beamHandle );
		beamHandle = -1;
	}
}

void idJKXDeployedCharge::Hide( ) {
	idProjectile::Hide( );
	ClearBeam( );
}

void idJKXDeployedCharge::Think( ) {
	idProjectile::Think( );
	beamValid = false;
	if ( state != STUCK || IsHidden( ) || spawnArgs.GetInt( "jkx_deploy" ) != 1 || gameLocal.time < armedAt ) {
		ClearBeam( );
		return;
	}
	const idVec3 start	   = GetPhysics( )->GetOrigin( ) + GetPhysics( )->GetAxis( )[ 0 ] * JKX_TRIPWIRE_EMITTER_OFFSET;
	bool		 tripped   = false;
	const bool	 proximity = spawnArgs.GetBool( "jkx_proximity" );
	if ( proximity ) {
		const int detonateAt = spawnArgs.GetInt( "jkx_proximity_detonate_at" );
		if ( detonateAt != 0 ) {
			if ( gameLocal.time >= detonateAt ) {
				Explode( NULL, true );
			}
			return;
		}
		tripped = gameLocal.time >= armedAt + SEC2MS( 40 );
		for ( int i = 0; !tripped && i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *entity = gameLocal.entities[ i ];
			if ( entity == NULL || entity == GetOwner( ) || !entity->IsType( idActor::Type ) || entity->health <= 0 ||
				 ( entity->GetPhysics( )->GetOrigin( ) - start ).LengthSqr( ) >= 128.0f * 128.0f ) {
				continue;
			}
			idVec3 hit;
			if ( CanDamage( entity->GetPhysics( )->GetAbsBounds( ).GetCenter( ), hit ) ) {
				tripped = true;
				break;
			}
		}
	} else {
		trace_t		   trace;
		const idBounds beamBounds( idVec3( -4.0f, -4.0f, -4.0f ), idVec3( 4.0f, 4.0f, 4.0f ) );
		gameLocal.TraceBounds( this, trace, start, start + GetPhysics( )->GetAxis( )[ 0 ] * 2048.0f, beamBounds,
							   MASK_SHOT_BOUNDINGBOX, this );
		beamEnd			 = trace.endpos;
		beamValid		 = true;
		idEntity *entity = trace.fraction < 1.0f && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_MAX_NORMAL
							   ? gameLocal.entities[ trace.c.entityNum ]
							   : NULL;
		tripped			 = entity != NULL && entity->IsType( idActor::Type );
	}
	if ( tripped ) {
		if ( cvarSystem->GetCVarBool( "developer" ) ) {
			gameLocal.Printf( "JKX_DEPLOY_TRIGGER name=%s proximity=%d\n", GetName( ),
							  int( spawnArgs.GetBool( "jkx_proximity" ) ) );
		}
		if ( proximity ) {
			spawnArgs.SetInt( "jkx_proximity_detonate_at", gameLocal.time + 200 );
		} else {
			Explode( NULL, true );
		}
		ClearBeam( );
		return;
	}
	Present( );
}

void idJKXDeployedCharge::Present( ) {
	idProjectile::Present( );
	if ( !beamValid || !ActiveDeployment( ) ) {
		ClearBeam( );
		return;
	}
	const idMaterial *material = declManager->FindMaterial( spawnArgs.GetString( "mtr_jkx_trip_beam" ), false );
	if ( material == NULL ) {
		ClearBeam( );
		return;
	}
	renderEntity_t beam;
	memset( &beam, 0, sizeof( beam ) );
	beam.entityNum	  = entityNumber;
	beam.origin		  = GetPhysics( )->GetOrigin( ) + GetPhysics( )->GetAxis( )[ 0 ] * JKX_TRIPWIRE_EMITTER_OFFSET;
	beam.axis		  = mat3_identity;
	beam.hModel		  = renderModelManager->FindModel( "_beam" );
	beam.customShader = material;
	beam.noShadow	  = true;
	beam.noSelfShadow = true;
	beam.bounds		  = idBounds( vec3_origin );
	beam.bounds.AddPoint( beamEnd - beam.origin );
	beam.bounds.ExpandSelf( 2.0f );
	for ( int i = 0; i < 4; ++i ) {
		beam.shaderParms[ i ] = 1.0f;
	}
	for ( int i = 0; i < 3; ++i ) {
		beam.shaderParms[ SHADERPARM_BEAM_END_X + i ] = beamEnd[ i ];
	}
	beam.shaderParms[ SHADERPARM_BEAM_WIDTH ] = 2.125f;
	if ( beamHandle == -1 ) {
		beamHandle = gameRenderWorld->AddEntityDef( &beam );
	} else {
		gameRenderWorld->UpdateEntityDef( beamHandle, &beam );
	}
}
