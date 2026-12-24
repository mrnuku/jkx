#include "Disintegration.h"

jkxDisintegration::jkxDisintegration( int time, const idVec3 &contact )
	: start( time ), point( contact ), random( time ) {
}

jkxDisintegration::~jkxDisintegration( ) {
	delete pose;
	if ( frame ) {
		renderModelManager->FreeModel( frame );
	}
}

void jkxDisintegration::AddSurface( const modelSurface_t &surface, int elapsed, const idMaterial *shader, bool shell ) {
	const srfTriangles_t &mesh = *surface.geometry;
	srfTriangles_t		 *tri  = frame->AllocSurfaceTriangles( mesh.numVerts, mesh.numIndexes );
	tri->numIndexes			   = 0;
	tri->numVerts			   = mesh.numVerts;
	tri->bounds				   = mesh.bounds.Expand( 2 );
	tri->tangentsCalculated	   = mesh.tangentsCalculated;
	for ( int i = 0; i < mesh.numVerts; ++i ) {
		idDrawVert &v		   = tri->verts[ i ];
		v					   = mesh.verts[ i ];
		const float distance   = jkx::BurnDistance( elapsed, ( v.xyz - point ).LengthSqr( ) );
		const int	brightness = jkx::BurnIntensity( distance );
		if ( shell ) {
			const idVec3 normal = v.GetNormal( );
			if ( distance < 0 ) {
				v.xyz += idVec3( 2 * normal.x, 2 * normal.y, 0.5f * normal.z );
			} else if ( distance < 50 ) {
				v.xyz += idVec3( normal.x, normal.y, 0 );
			}
			v.SetColor( brightness < 0 ? 0 : 0xffffffffu );
		} else if ( shader ) {
			// A black overlay modulates even skins whose stages ignore vertex color.
			v.SetColor( PackColor( idVec4( 0, 0, 0, brightness < 0 ? 1.0f : 1.0f - brightness / 255.0f ) ) );
		}
	}
	// The native diffuse stage is opaque. Drop triangles as the front
	// overtakes them rather than trying to fade the entire actor at once.
	for ( int i = 0; i + 2 < mesh.numIndexes; i += 3 ) {
		bool visible = false;
		bool edge	 = false;
		for ( int j = 0; j < 3; ++j ) {
			const idVec3 &v		   = mesh.verts[ mesh.indexes[ i + j ] ].xyz;
			const float	  distance = jkx::BurnDistance( elapsed, ( v - point ).LengthSqr( ) );
			visible |= distance >= 0;
			edge |= distance < 180;
		}
		if ( visible && ( !shader || shell || edge ) ) {
			for ( int j = 0; j < 3; ++j ) {
				tri->indexes[ tri->numIndexes++ ] = mesh.indexes[ i + j ];
			}
		}
	}
	if ( !tri->numIndexes ) {
		frame->FreeSurfaceTriangles( tri );
		return;
	}
	modelSurface_t part = { };
	part.id				= frame->NumSurfaces( );
	part.geometry		= tri;
	part.shader			= shader ? shader : surface.shader;
	frame->AddSurface( part );
}

void jkxDisintegration::Draw( idAnimatedEntity &source, bool academy ) {
	idPlayer	  *viewer = gameLocal.GetLocalPlayer( );
	renderEntity_t body	  = *source.GetRenderEntity( );
	if ( !viewer || viewer->GetInstance( ) != source.GetInstance( ) || source.fl.networkStale || source.IsHidden( ) ||
		 source.GetModelDefHandle( ) < 0 || !body.hModel || !body.joints || gameLocal.time < start ) {
		return;
	}
	if ( !pose ) {
		pose = body.hModel->InstantiateDynamicModel( &body, NULL, NULL );
		if ( !pose ) {
			return;
		}
		point = ( point - body.origin ) * body.axis.Transpose( );
		frame = renderModelManager->AllocModel( );
	}
	const int		  elapsed = gameLocal.time - start;
	const bool		  shell	  = jkx::BurnShell( gameLocal.isMultiplayer, academy );
	const idMaterial *charred = declManager->FindMaterial( "jkx/disruptor/char", false );
	const idMaterial *burn	  = shell ? declManager->FindMaterial( "jkx/disruptor/burn", false ) : NULL;
	frame->InitEmpty( "_disintegration" );
	for ( int i = 0; i < pose->NumBaseSurfaces( ); ++i ) {
		const modelSurface_t &surface = *pose->Surface( i );
		if ( !surface.geometry || !surface.geometry->verts || !surface.geometry->indexes || !surface.shader ||
			 !surface.shader->IsDrawn( ) ) {
			continue;
		}
		AddSurface( surface, elapsed, NULL, false );
		if ( charred ) {
			AddSurface( surface, elapsed, charred, false );
		}
		if ( burn ) {
			AddSurface( surface, elapsed, burn, true );
		}
	}
	if ( !frame->NumSurfaces( ) ) {
		source.FreeModelDef( );
		return;
	}
	body.hModel							 = frame;
	body.callback						 = NULL;
	body.callbackData					 = NULL;
	body.joints							 = NULL;
	body.numJoints						 = 0;
	body.forceUpdate					 = true;
	body.noShadow						 = true;
	body.bounds							 = pose->Bounds( NULL ).Expand( 2 );
	body.shaderParms[ SHADERPARM_ALPHA ] = 1;
	gameRenderWorld->UpdateEntityDef( source.GetModelDefHandle( ), &body );

	if ( shell && elapsed < 1000 && smokeFrame != gameLocal.framenum && viewer->GetRenderView( ) ) {
		smokeFrame			= gameLocal.framenum;
		const float	  scale = cvarSystem->GetCVarFloat( "timescale" );
		const idDecl *smoke = declManager->FindType( DECL_EFFECT, "effects/jk2/disruptor_death_smoke", false );
		if ( smoke && scale * scale * random.RandomFloat( ) > 0.05f ) {
			idVec3				origin;
			idMat3				joint;
			const jointHandle_t spine = source.GetAnimator( )->GetJointHandle( "lower_lumbar" );
			if ( spine != INVALID_JOINT && source.GetJointWorldTransform( spine, gameLocal.time, origin, joint ) ) {
				origin -= viewer->GetRenderView( )->viewaxis[ 0 ] * 18;
				origin.z += random.CRandomFloat( ) * 20;
				const idMat3 axis = ( gameLocal.isMultiplayer ? idVec3( 0, 1, 0 ) : idVec3( 0, 0, 1 ) ).ToMat3( );
				gameLocal.PlayEffect( smoke, origin, axis );
				if ( random.RandomFloat( ) > 0.5f ) {
					gameLocal.PlayEffect( smoke, origin, axis );
				}
			}
		}
	}
}

void idActor::ClearDisintegration( ) {
	if ( disintegration ) {
		FreeModelDef( );
		delete disintegration;
		disintegration = NULL;
	}
}

void idActor::StartDisintegration( const idVec3 &point, int began ) {
	if ( disintegration ) {
		return;
	}
	if ( !gameLocal.isMultiplayer ) {
		spawnArgs.SetBool( "disintegrated", true );
		spawnArgs.SetInt( "disintegrate_time", began );
		spawnArgs.SetVector( "disintegrate_point", point );
		GetPhysics( )->SetContents( 0 );
	} else if ( !gameLocal.isClient && !IsType( idPlayer::Type ) ) {
		GetPhysics( )->SetContents( 0 );
		GetPhysics( )->SetLinearVelocity( vec3_origin );
	}
	disintegration = new jkxDisintegration( began, point );
	UpdateVisuals( );
}
