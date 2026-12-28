// Copyright (C) 2026 JKX
#include "Disintegration.h"

jkxDisintegration::jkxDisintegration( int time, const idVec3 &hit, int event )
	: start( time ), contact( hit ), replicaEvent( event ), random( time ) {
}

jkxDisintegration::~jkxDisintegration( ) {
	delete pose;
	if ( frame ) {
		renderModelManager->FreeModel( frame );
	}
}

void jkxDisintegration::AddSurface( const modelSurface_t &surface, const idMaterial *shader, bool shell ) {
	const srfTriangles_t &mesh = *surface.geometry;
	// Reserve two intersections per cut face. A cut with two surviving
	// corners becomes a quad. The separate glowing pass is never clipped.
	int cuts = 0;
	if ( !shell ) {
		for ( int i = 0; i + 2 < mesh.numIndexes; i += 3 ) {
			const bool a = distances[ mesh.indexes[ i ] ] >= 0;
			const bool b = distances[ mesh.indexes[ i + 1 ] ] >= 0;
			const bool c = distances[ mesh.indexes[ i + 2 ] ] >= 0;
			if ( a != b || b != c ) {
				++cuts;
			}
		}
	}
	srfTriangles_t *tri		= frame->AllocSurfaceTriangles( mesh.numVerts + 2 * cuts, mesh.numIndexes + 3 * cuts );
	tri->numIndexes			= 0;
	tri->numVerts			= mesh.numVerts;
	tri->bounds				= mesh.bounds.Expand( 2 );
	tri->tangentsCalculated = mesh.tangentsCalculated;
	for ( int i = 0; i < mesh.numVerts; ++i ) {
		idDrawVert &v		   = tri->verts[ i ];
		v					   = mesh.verts[ i ];
		const float distance   = distances[ i ];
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
	// Q4 diffuse stages need not sample vertex alpha. Cut the geometry
	// at the same coverage threshold as Raven's GLS_ATEST_GE_C0.
	for ( int i = 0; i + 2 < mesh.numIndexes; i += 3 ) {
		int	 visible = 0;
		bool edge	 = false;
		for ( int j = 0; j < 3; ++j ) {
			const float distance = distances[ mesh.indexes[ i + j ] ];
			if ( distance >= 0 ) {
				visible |= 1 << j;
			}
			edge |= distance < 180;
		}
		if ( !visible || ( shader && !shell && !edge ) ) {
			continue;
		}
		const jkx::burnFace_t face = jkx::BurnFace( shell ? 7 : visible );
		int					  polygon[ 4 ];
		for ( int j = 0; j < face.count; ++j ) {
			const int corner = face.corners[ j ];
			if ( corner < 3 ) {
				polygon[ j ] = mesh.indexes[ i + corner ];
			} else {
				const int  a	= mesh.indexes[ i + corner - 3 ];
				const int  b	= mesh.indexes[ i + ( corner - 2 ) % 3 ];
				const bool live = distances[ a ] >= 0;
				polygon[ j ]	= tri->numVerts++;
				tri->verts[ polygon[ j ] ].LerpAll( tri->verts[ live ? b : a ], tri->verts[ live ? a : b ],
													jkx::burnAlpha );
			}
		}
		for ( int j = 2; j < face.count; ++j ) {
			tri->indexes[ tri->numIndexes++ ] = polygon[ 0 ];
			tri->indexes[ tri->numIndexes++ ] = polygon[ j - 1 ];
			tri->indexes[ tri->numIndexes++ ] = polygon[ j ];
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
		// Freeze the smoke attachment with the rendered death pose, even
		// while the SDK animator continues processing the death state.
		const bool wampa =
			!gameLocal.isMultiplayer && academy && !idStr::Icmp( source.spawnArgs.GetString( "npc_class" ), "wampa" );
		const jointHandle_t spine = source.GetAnimator( )->GetJointHandle( wampa ? "lower_spine" : "lower_lumbar" );
		if ( spine != INVALID_JOINT && spine < body.numJoints ) {
			smokeJoint	  = body.joints[ spine ].ToVec3( );
			hasSmokeJoint = true;
		}
		frame = renderModelManager->AllocModel( );
	}
	// The hole tracks the original world hit as the actor moves. Raven
	// corrects yaw only, using the campaign actor's view yaw.
	const idMat3	 &facing = !gameLocal.isMultiplayer && source.IsType( idActor::Type )
								   ? static_cast<idActor &>( source ).viewAxis
								   : body.axis;
	const idVec3	  point = ( contact - body.origin ) * idAngles( 0, facing[ 0 ].ToYaw( ), 0 ).ToMat3( ).Transpose( );
	const bool		  shell	 = jkx::BurnShell( gameLocal.isMultiplayer, academy );
	const idMaterial *burn	 = shell ? declManager->FindMaterial( "jkx/disruptor/burn", false ) : NULL;
	if ( !BuildFrame( body, point, burn, false ) ) {
		source.FreeModelDef( );
		return;
	}
	gameRenderWorld->UpdateEntityDef( source.GetModelDefHandle( ), &body );
	const int elapsed = gameLocal.time - start;
	if ( shell && hasSmokeJoint && elapsed < 1000 && smokeFrame != gameLocal.framenum && viewer->GetRenderView( ) ) {
		smokeFrame			= gameLocal.framenum;
		const float	  scale = cvarSystem->GetCVarFloat( "timescale" );
		const idDecl *smoke = declManager->FindType( DECL_EFFECT, "effects/jk2/disruptor_death_smoke", false );
		if ( smoke && scale * scale * random.RandomFloat( ) > 0.05f ) {
			idVec3 origin = body.origin + smokeJoint * body.axis;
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

bool jkxDisintegration::GlowFrame( renderEntity_t &body, const idMaterial *shader ) {
	if ( !body.hModel || !body.joints || !shader || gameLocal.time < start ) {
		return false;
	}
	if ( !pose ) {
		pose = body.hModel->InstantiateDynamicModel( &body, NULL, NULL );
		if ( !pose ) {
			return false;
		}
		frame = renderModelManager->AllocModel( );
	}
	// CG_General sets oldorigin to the body origin, so the shell burns
	// out from the model origin without a weapon hit or smoke emitter.
	return BuildFrame( body, vec3_origin, shader, true );
}

bool jkxDisintegration::BuildFrame( renderEntity_t &body, const idVec3 &point, const idMaterial *burn, bool glowOnly ) {
	const int		  elapsed = gameLocal.time - start;
	const idMaterial *charred = glowOnly ? NULL : declManager->FindMaterial( "jkx/disruptor/char", false );
	frame->InitEmpty( "_disintegration" );
	for ( int i = 0; i < pose->NumBaseSurfaces( ); ++i ) {
		const modelSurface_t &surface = *pose->Surface( i );
		if ( !surface.geometry || !surface.geometry->verts || !surface.geometry->indexes || !surface.shader ||
			 !surface.shader->IsDrawn( ) ) {
			continue;
		}
		distances.SetNum( surface.geometry->numVerts );
		for ( int j = 0; j < distances.Num( ); ++j ) {
			distances[ j ] = jkx::BurnDistance( elapsed, ( surface.geometry->verts[ j ].xyz - point ).LengthSqr( ) );
		}
		if ( !glowOnly ) {
			AddSurface( surface, NULL, false );
		}
		if ( charred ) {
			AddSurface( surface, charred, false );
		}
		if ( burn ) {
			AddSurface( surface, burn, true );
		}
	}
	if ( !frame->NumSurfaces( ) ) {
		return false;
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
	return true;
}

void idActor::ClearDisintegration( ) {
	if ( disintegration ) {
		FreeModelDef( );
		delete disintegration;
		disintegration = NULL;
	}
}

void idActor::ReplayDisintegrationJK3MP( int client ) const {
	if ( !disintegration || disintegration->replicaEvent < 0 || IsHidden( ) ||
		 jkx::BurnExpired( true, gameLocal.time - disintegration->start ) ) {
		return;
	}
	// Acknowledged spawn in this arena. Retain the original event time so
	// a fresh replica joins the front already in progress.
	byte	 buffer[ 32 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( disintegration->replicaEvent );
	msg.WriteLong( disintegration->start );
	msg.WriteBits( 12, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByteAlign( );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( disintegration->contact[ i ] );
	}
	networkSystem->ServerSendReliableMessage( client, msg );
}

void idActor::StartDisintegration( const idVec3 &point, int began, int replicaEvent ) {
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
	disintegration = new jkxDisintegration( began, point, replicaEvent );
	UpdateVisuals( );
}
