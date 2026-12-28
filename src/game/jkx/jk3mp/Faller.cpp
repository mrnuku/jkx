// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../OutcastRandom.h"
#include "../mp/Corpse.h"
#include "Faller.h"
#include "FallerMotion.h"
#include "ExPhysics.h"

CLASS_DECLARATION( idAnimatedEntity, jkxFaller )
END_CLASS

jkxFaller::~jkxFaller( ) {
	SetPhysics( NULL );
}

void jkxFaller::Spawn( ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		if ( !gameLocal.isClient ) {
			PostEventMS( &EV_Remove, 0 );
		}
		return;
	}
	const idVec3   origin = GetPhysics( )->GetOrigin( );
	const idBounds bounds( idVec3( -15, -15, -24 ), idVec3( 15, 15, 40 ) );
	hull.SetSelf( this );
	hull.SetClipModel( new idClipModel( idTraceModel( bounds ) ), 1.0f );
	hull.SetOrigin( origin );
	hull.SetContents( MASK_PLAYERSOLID );
	SetPhysics( &hull );
	fl.neverDormant = true;
	if ( gameLocal.isServer ) {
		for ( int &value : tint ) {
			value = 1 + jk2::RandomInteger( gameLocal.random, 255 );
		}
		velocity.x = jk2::RandomFloat( gameLocal.random, -256.0f, 256.0f );
		velocity.y = jk2::RandomFloat( gameLocal.random, -256.0f, 256.0f );
		endTime	   = gameLocal.time + 15000;
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_FALLER spawn=%d time=%d tint=%d,%d,%d\n", entityNumber, gameLocal.time, tint[ 0 ],
							  tint[ 1 ], tint[ 2 ] );
		}
	}
	BecomeActive( TH_THINK );
}

void jkxFaller::Touch( ) {
	if ( !jkx::FallerImpact( velocity.z, gameLocal.time, debounce ) ) {
		return;
	}
	const int pain = 25 * ( 1 + jk2::RandomInteger( gameLocal.random, 3 ) );
	StartSound( va( "snd_pain%d", pain ), SND_CHANNEL_VOICE, 0, true, NULL );
	StartSound( "snd_impact", SND_CHANNEL_ANY, 0, true, NULL );
	endTime	 = gameLocal.time + 3000;
	debounce = gameLocal.time + 200;
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_FALLER impact=%d time=%d end=%d pain=%d\n", entityNumber, gameLocal.time, endTime,
						  pain );
	}
}

void jkxFaller::RunExPhys( ) {
	const idVec3 start = hull.GetOrigin( );
	trace_t		 trace;
	gameLocal.TraceBounds( this, trace, start, start - idVec3( 0, 0, 0.1f ), hull.GetBounds( ), MASK_PLAYERSOLID,
						   this );
	const bool grounded = trace.fraction < 1.0f;
	onEntity			= grounded && trace.c.entityNum < ENTITYNUM_WORLD;
	gravity				= jkx::GravityJK3MP( gravity, grounded );
	velocity.z -= gravity;
	if ( velocity == vec3_origin ) {
		return;
	}
	// G_RunExPhys projects with undamped velocity. The normal impulse
	// uses total speed after mass loss, not a reflected normal component.
	constexpr jkx::exPhysics_t faller	 = { 0.09f, 1.1f };
	const idVec3			   projected = start + velocity * 0.1f;
	velocity *= 1.0f - faller.mass;
	const float speed = velocity.Length( );
	if ( speed < 1.0f && grounded ) {
		velocity.Zero( );
		return;
	}
	if ( gameLocal.Contents( this, start, hull.GetClipModel( ), mat3_identity, MASK_PLAYERSOLID, this ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	gameLocal.TraceBounds( this, trace, start, projected, hull.GetBounds( ), MASK_PLAYERSOLID, this );
	SetOrigin( trace.endpos );
	if ( trace.fraction == 1.0f ) {
		return;
	}
	if ( trace.c.entityNum != ENTITYNUM_NONE ) {
		Touch( );
	}
	jkx::ImpactJK3MP( faller, trace.c.normal, velocity, gravity );
}

void jkxFaller::Think( ) {
	if ( gameLocal.isServer && gameLocal.time >= nextThink ) {
		if ( endTime < gameLocal.time ) {
			if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
				gameLocal.Printf( "JKX_FALLER expire=%d time=%d end=%d\n", entityNumber, gameLocal.time, endTime );
			}
			PostEventMS( &EV_Remove, 0 );
			return;
		}
		if ( velocity.z < -100.0f && !falling ) {
			StartSound( "snd_falling", SND_CHANNEL_VOICE, 0, true, NULL );
		}
		falling = velocity.z < -100.0f;
		RunExPhys( );
		nextThink = gameLocal.time + 25;
	}
	if ( gameLocal.isListenServer ) {
		PresentFaller( );
	}
}

bool jkxFaller::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	axis = mat3_identity;
	origin.Set( 0, 0, -24 );
	if ( ragdoll.IsActive( ) ) {
		ragdoll.GetPhysicsToVisualTransform( origin, axis );
		axis *= ragdoll.GetPhysics( )->GetAxis( );
		origin += ( smoothed - hull.GetOrigin( ) ) * axis.Transpose( );
	} else if ( presented ) {
		origin += ( smoothed - hull.GetOrigin( ) ) * hull.GetAxis( ).Transpose( );
	}
	return true;
}

void jkxFaller::PresentFaller( ) {
	const bool initial = !presented;
	if ( initial ) {
		presented = true;
		smoothed  = hull.GetOrigin( );
		SetColor( tint[ 0 ] / 255.0f, tint[ 1 ] / 255.0f, tint[ 2 ] / 255.0f );
		UpdateModelTransform( );
		const frameBlend_t first = { 0, 0, 0, 1.0f, 0.0f };
		animator.SetFrame( ANIMCHANNEL_ALL, animator.GetAnim( spawnArgs.GetString( "af_reference_anim" ) ), first );
	}
	const int  mode	 = cvarSystem->GetCVarInteger( "broadsword" );
	const bool start = jkx::StartFallerFigure( mode, figureAttempted );
	if ( start ) {
		figureAttempted = true;
		ragdoll.SetAnimator( &animator );
		animator.CreateFrame( gameLocal.time, true );
		if ( const char *base = jkx::RagReferenceJK3MP( *this, NULL ) ) {
			spawnArgs.Set( "af_reference_anim", base );
		}
		if ( ragdoll.Load( this, spawnArgs.GetString( "death_af" ) ) ) {
			// EF_RAG is a client pose. Keep the replicated hull in charge of
			// gameplay collision even on a listen server.
			// The snapshot's onEntity bit excludes world support. Repeat
			// G_RunExPhys's short trace once when seeding the visual figure.
			trace_t		 support;
			const idVec3 point	= hull.GetOrigin( );
			const bool grounded = onEntity || gameLocal.TraceBounds( this, support, point, point - idVec3( 0, 0, 0.1f ),
																	 hull.GetBounds( ), MASK_PLAYERSOLID, this );
			const idVec3 launch = velocity * jkx::FallerFigureVelocityScale( grounded );
			animator.CreateFrame( gameLocal.time, true );
			ragdoll.SetupPose( this, gameLocal.time );
			ragdoll.GetPhysics( )->UpdateClipModels( );
			ragdoll.Start( );
			SetPhysics( &hull );
			idPhysics_AF *figure = ragdoll.GetPhysics( );
			figure->SetContents( 0 );
			for ( int i = 0; i < figure->GetNumBodies( ); ++i ) {
				figure->GetBody( i )->SetClipMask( CONTENTS_SOLID );
				figure->SetLinearVelocity( launch, i );
			}
		}
	}
	if ( ( initial || start ) && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_FALLER visual=%d rag=%d tint=%d,%d,%d\n", entityNumber, ragdoll.IsActive( ), tint[ 0 ],
						  tint[ 1 ], tint[ 2 ] );
	}
	const idVec3 delta = hull.GetOrigin( ) - smoothed;
	const float	 timeScale = cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( );
	const float	 blend	   = jkx::GeneralModelBlendJK3MP( onEntity, delta.LengthSqr( ), timeScale );
	smoothed			   = blend == 1.0f ? hull.GetOrigin( ) : smoothed + delta * blend;
	if ( mode && ragdoll.IsActive( ) ) {
		idPhysics_AF *figure = ragdoll.GetPhysics( );
		// The separate server box is solid. It must not be a contact
		// surface for this entity's own client-side ragdoll.
		hull.DisableClip( );
		figure->Evaluate( gameLocal.time - gameLocal.previousTime, gameLocal.time );
		hull.EnableClip( );
		figure->SetOrigin( smoothed );
		ragdoll.UpdateAnimation( );
	}
	UpdateVisuals( );
	UpdateAnimation( );
	Present( );
}

void jkxFaller::ClientPredictionThink( ) {
	if ( gameLocal.isNewFrame ) {
		PresentFaller( );
	}
}

void jkxFaller::WriteToSnapshot( idBitMsgDelta &msg ) const {
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( hull.GetOrigin( )[ i ] );
		msg.WriteFloat( velocity[ i ] * 10.0f );
		msg.WriteByte( tint[ i ] );
	}
	msg.WriteBits( onEntity, 1 );
}

void jkxFaller::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	idVec3 origin;
	for ( int i = 0; i < 3; ++i ) {
		origin[ i ]	  = msg.ReadFloat( );
		velocity[ i ] = msg.ReadFloat( ) * 0.1f;
		tint[ i ]	  = msg.ReadByte( );
	}
	onEntity = msg.ReadBits( 1 ) != 0;
	if ( !msg.IsReadOverflowed( ) ) {
		SetOrigin( origin );
	}
}
