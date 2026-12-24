#include "../../Game_local.h"
#include "../combat/Death.h"
#include "../entity/SeveredLimb.h"
#include "../sp/Ragdoll.h"
#include "BodyQueue.h"
#include "Corpse.h"
#include "../entity/Disintegration.h"

CLASS_DECLARATION( idAnimatedEntity, jkxCorpse )
END_CLASS

jkxCorpse::~jkxCorpse( ) {
	FreeModelDef( );
	delete dissolve;
	if ( GetPhysics( ) == &body ) {
		SetPhysics( NULL );
	}
}

void jkxCorpse::Spawn( ) {
	// Raven reduces maxs[2] to -8 above a player floor at -24. Keep the
	// box passable to movement but hittable by both projectile trace masks.
	const idBounds bounds( idVec3( -15, -15, 0 ), idVec3( 15, 15, 16 ) );
	body.SetSelf( this );
	body.SetClipModel( new idClipModel( idTraceModel( bounds ) ), 1.0f );
	body.SetGravity( gameLocal.GetGravity( ) );
	body.SetClipMask( CONTENTS_SOLID | CONTENTS_PLAYERCLIP );
	body.SetMaxStepHeight( 0 );
	body.SetContents( 0 );
	SetPhysics( &body );
	// CopyToBodyQue updates damage eligibility, but never copies the
	// player's health into the slot. Each slot retains its own damage.
	health = 0;
	Hide( );
}

void jkxCorpse::CopyToBodyQue( idPlayer &actor, int pose, int time, int limb ) {
	const idDeclModelDef *definition = actor.GetAnimator( )->ModelDef( );
	if ( !definition || !gameLocal.isServer || !gameLocal.mpGame.GetGameState( ) ) {
		return;
	}
	const mpGameState_t match = gameLocal.mpGame.GetGameState( )->GetMPGameState( );
	if ( match == GAMEREVIEW || match == NEXTGAME || match == INACTIVE ) {
		return;
	}
	// The map owns the queue. Dormant slots stay linked to its entity
	// list, so no client or map lifetime leaks through a static pointer.
	int		   newest = 0;
	int		   count  = 0;
	jkxCorpse *slot	  = NULL;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( !ent->IsType( Type ) || ent->GetInstance( ) != actor.GetInstance( ) ) {
			continue;
		}
		jkxCorpse *corpse = static_cast<jkxCorpse *>( ent );
		newest			  = Max( newest, corpse->sequence );
		if ( !slot || corpse->sequence < slot->sequence ) {
			slot = corpse;
		}
		count++;
	}
	if ( count < jkx::bodyQueueSize ) {
		idDict args;
		args.SetVector( "origin", actor.GetPhysics( )->GetOrigin( ) );
		idEntity *entity = gameLocal.SpawnEntityDef( "bodyque", &args );
		if ( !entity || !entity->IsType( Type ) ) {
			return;
		}
		slot = static_cast<jkxCorpse *>( entity );
		slot->SetInstance( actor.GetInstance( ) );
	}
	const renderEntity_t &visual = *actor.GetRenderEntity( );
	slot->sequence				 = newest + 1;
	slot->timestamp				 = gameLocal.time;
	slot->disintegrated			 = 0;
	slot->ownerSlot				 = actor.entityNumber;
	slot->model					 = definition->Index( );
	slot->skin					 = actor.GetSkin( ) ? actor.GetSkin( )->Index( ) : -1;
	slot->mask	  = actor.spawnArgs.FindKey( "limbOriginalMask" ) ? actor.spawnArgs.GetInt( "limbOriginalMask" )
																  : int( visual.suppressSurfaceMask );
	slot->limb	  = limb;
	slot->pose	  = pose;
	slot->start	  = time;
	slot->academy = actor.GetGameTitle( ) == jkx::GAME_JK3;
	slot->yaw	  = visual.axis[ 0 ].ToYaw( );
	slot->tint.Set( visual.shaderParms[ 0 ], visual.shaderParms[ 1 ], visual.shaderParms[ 2 ] );
	const idPhysics &source = *actor.GetPhysics( );
	slot->offset			= ( visual.origin - source.GetOrigin( ) ) * visual.axis.Transpose( );
	slot->body.SetOrigin( source.GetOrigin( ) );
	slot->body.SetLinearVelocity( source.HasGroundContacts( ) ? vec3_origin : source.GetLinearVelocity( ) );
	slot->body.Activate( );
	slot->ApplyAppearance( );
}

void jkxCorpse::ApplyAppearance( ) {
	if ( dissolve ) {
		FreeModelDef( );
		delete dissolve;
		dissolve = NULL;
	}
	ClearFigure( );
	figureUnavailable = false;
	// CG_BodyQueueCopy cleans the previous body before duplicating its
	// replacement. Reusing the same model must not retain old wound decals.
	if ( gameRenderWorld && modelDefHandle >= 0 ) {
		gameRenderWorld->RemoveDecals( modelDefHandle );
	}
	if ( model < 0 || model >= declManager->GetNumDecls( DECL_MODELDEF ) || skin < -1 ||
		 skin >= declManager->GetNumDecls( DECL_SKIN ) || ownerSlot >= MAX_CLIENTS || pose < 1 ||
		 pose > jkx::lastDeathPose || limb > jkx::HL_HEAD ) {
		active = false;
		Hide( );
		body.SetContents( 0 );
		body.UnlinkClip( );
		return;
	}
	SetModel( declManager->DeclByIndex( DECL_MODELDEF, model )->GetName( ) );
	SetSkin( skin < 0 ? NULL : static_cast<const idDeclSkin *>( declManager->DeclByIndex( DECL_SKIN, skin ) ) );
	SetColor( tint );
	renderEntity.suppressSurfaceMask					 = mask;
	renderEntity.shaderParms[ SHADERPARM_ALPHA ]		 = 1.0f;
	renderEntity.shaderParms[ SHADERPARM_TIME_OF_DEATH ] = 0;
	const char			 *clip							 = jkx::DeathPoseName( pose );
	const idDeclModelDef *definition					 = animator.ModelDef( );
	int					  animation						 = clip && definition ? definition->GetSpecificAnim( clip ) : 0;
	if ( !animation ) {
		animation = animator.GetAnim( "BOTH_DEATH1" );
	}
	if ( animation ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, animation, gameLocal.time, 0 );
		animator.CurrentAnim( ANIMCHANNEL_ALL )->SetStartTime( Min( gameLocal.time, start ) );
	}
	if ( limb && ( gameLocal.isClient || gameLocal.isListenServer ) ) {
		jkxSeveredLimb::CopyBodyMP( *this, static_cast<jkx::hitLoc_t>( limb ) );
	}
	sink		  = 0;
	active		  = true;
	fl.takedamage = true;
	body.SetContents( CONTENTS_CORPSE | CONTENTS_RENDERMODEL | CONTENTS_PROJECTILECLIP );
	body.LinkClip( );
	Show( );
	UpdateVisuals( );
	BecomeActive( TH_THINK );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_CORPSE slot=%d seq=%d source=%d pose=%d limb=%d time=%d\n", ownerSlot, sequence,
						  entityNumber, pose, limb, timestamp );
	}
}

void jkxCorpse::Killed( idEntity *, idEntity *, int, const idVec3 &, int ) {
	if ( gameLocal.isServer && !disintegrated && jkx::BodyDie( health, false, 0 ) ) {
		disintegrated = gameLocal.time;
		BodySink( );
	}
}

bool jkxCorpse::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	if ( figure.IsActive( ) ) {
		figure.GetPhysicsToVisualTransform( origin, axis );
		axis *= figure.GetPhysics( )->GetAxis( );
		origin += figureOffset * axis.Transpose( );
		return true;
	}
	origin = offset;
	origin.z -= sink;
	axis = idAngles( 0, yaw, 0 ).ToMat3( );
	return true;
}

void jkxCorpse::BodySink( ) {
	const jkx::bodyState_t state =
		jkx::BodySink( academy, gameLocal.time - timestamp, disintegrated ? gameLocal.time - disintegrated : -1 );
	if ( state.remove ) {
		ClearFigure( );
		Hide( );
		body.SetContents( 0 );
		body.PutToRest( );
		body.UnlinkClip( );
		fl.takedamage = false;
		active		  = false;
		BecomeInactive( TH_THINK );
	} else if ( state.fade ) {
		fl.takedamage		= false;
		const int	began	= disintegrated ? disintegrated : timestamp + 30000;
		const int	elapsed = Max( 0, gameLocal.time - began );
		const float alpha	= disintegrated ? 1.0f - elapsed * 0.001f
											: ( elapsed > 2540 ? 0.0f : ( 254 - int( elapsed * 0.08f ) ) / 255.0f );
		SetShaderParm( SHADERPARM_ALPHA, alpha );
		SetShaderParm( SHADERPARM_TIME_OF_DEATH, MS2SEC( began ) );
		if ( alpha <= 0 ) {
			Hide( );
		}
	} else if ( sink != state.sink ) {
		sink = state.sink;
		UpdateVisuals( );
	}
}

void jkxCorpse::ClearFigure( ) {
	if ( figure.IsActive( ) ) {
		figure.Stop( );
		figure.UnloadDeathPose( );
	}
}

bool jkxCorpse::BodyContactJK3MP( ) {
	// CG_Rag_Trace tests the world model alone. A mover crossing the
	// dying body must not trigger the switch to articulated physics.
	const idClip	 *clip	= gameLocal.GetEntityClipWorld( this );
	idCollisionModel *world = clip ? clip->GetWorldCollisionModel( ) : NULL;
	if ( !world ) {
		return false;
	}
	const idAnimBlend *fall		= animator.CurrentAnim( ANIMCHANNEL_ALL );
	const int		   duration = fall->GetEndTime( ) - fall->GetStartTime( );
	const char *const  bones[]	= { "rhand", "lhand", "cranium", "rtalus", "ltalus" };
	idVec3			   head;
	idMat3			   axis;
	if ( !GetJointWorldTransform( animator.GetJointHandle( bones[ 2 ] ), gameLocal.time, head, axis ) ) {
		return false;
	}
	// Arena hulls have their origin at the feet. Raven traces to the
	// original player origin, 24 units above the floor.
	const idVec3 center = body.GetOrigin( ) + idVec3( 0, 0, 24 );
	for ( int i = jkx::FirstBodyTraceJK3MP( start, gameLocal.time, duration ); i < 5; ++i ) {
		idVec3 point = head;
		if ( i != 2 && !GetJointWorldTransform( animator.GetJointHandle( bones[ i ] ), gameLocal.time, point, axis ) ) {
			continue;
		}
		trace_t trace;
		gameLocal.TranslationModel( this, trace, point, i < 2 ? head : center, NULL, mat3_identity, MASK_SOLID, world,
									vec3_origin, mat3_identity );
		if ( trace.fraction < 1.0f || gameLocal.ContentsModel( this, point, NULL, mat3_identity, MASK_SOLID, world,
															   vec3_origin, mat3_identity ) ) {
			return true;
		}
	}
	return false;
}

void jkxCorpse::PresentFigureJK3MP( ) {
	const int mode = cvarSystem->GetCVarInteger( "broadsword" );
	if ( !mode || figureUnavailable || disintegrated || gameLocal.time - timestamp >= 30000 || IsHidden( ) ) {
		return;
	}
	if ( !figure.IsActive( ) ) {
		const bool airborne = !body.OnGround( );
		if ( !jkx::RagDollImmediateJK3( mode, airborne, body.GetLinearVelocity( ).Length( ) ) &&
			 !BodyContactJK3MP( ) ) {
			return;
		}
		// Use the same exact MD5 reference as the arena faller. Check the
		// loaded rig first: idAF::AddBody treats a missing joint as fatal.
		figureUnavailable	 = true;
		const idDeclAF *decl = static_cast<const idDeclAF *>( declManager->FindType( DECL_AF, "jk3_humanoid", false ) );
		if ( !decl || decl->GetState( ) != DS_PARSED || !animator.GetAnim( "BOTH_STAND1" ) ) {
			return;
		}
		for ( int i = 0; i < decl->bodies.Num( ); ++i ) {
			if ( animator.GetJointHandle( decl->bodies[ i ]->jointName ) == INVALID_JOINT ) {
				return;
			}
		}
		spawnArgs.Set( "death_af", "jk3_humanoid" );
		spawnArgs.Set( "death_af_base_joint", "pelvis" );
		spawnArgs.Set( "af_reference_anim", "BOTH_STAND1" );
		spawnArgs.SetInt( "af_reference_frame", 0 );
		figure.SetAnimator( &animator );
		if ( !figure.Load( this, "jk3_humanoid" ) ) {
			figure.UnloadDeathPose( );
			return;
		}
		figureUnavailable = false;
		animator.CreateFrame( gameLocal.time, true );
		figure.SetupPose( this, gameLocal.time );
		idPhysics_AF *physics = figure.GetPhysics( );
		figureOffset		  = physics->GetOrigin( ) - body.GetOrigin( );
		physics->UpdateClipModels( );
		figure.Start( );
		SetPhysics( &body );
		physics->SetContents( 0 );
		for ( int i = 0; i < physics->GetNumBodies( ); ++i ) {
			physics->GetBody( i )->SetClipMask( CONTENTS_SOLID );
			physics->SetLinearVelocity( airborne ? body.GetLinearVelocity( ) * 2.0f : vec3_origin, i );
		}
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_CORPSE_AF slot=%d seq=%d pose=%d mode=%d airborne=%d\n", ownerSlot, sequence, pose,
							  mode, int( airborne ) );
		}
	}
	idPhysics_AF *physics = figure.GetPhysics( );
	physics->Evaluate( gameLocal.time - gameLocal.previousTime, gameLocal.time );
	physics->SetOrigin( body.GetOrigin( ) + figureOffset );
	figure.UpdateAnimation( );
	UpdateVisuals( );
}

void jkxCorpse::Think( ) {
	BodySink( );
	if ( active ) {
		RunPhysics( );
		if ( academy && gameLocal.isClient && !gameLocal.isServer && gameLocal.isNewFrame ) {
			PresentFigureJK3MP( );
		}
		UpdateAnimation( );
		Present( );
		if ( disintegrated && gameLocal.isNewFrame ) {
			if ( !dissolve ) {
				dissolve = new jkxDisintegration( disintegrated, body.GetOrigin( ) + idVec3( 0, 0, 24 ) );
			}
			dissolve->Draw( *this, academy );
		}
	}
}

void jkxCorpse::ClientPredictionThink( ) {
	if ( active ) {
		Think( );
	}
}

void jkxCorpse::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteBits( active, 1 );
	if ( !active ) {
		return;
	}
	body.WriteToSnapshot( msg );
	msg.WriteLong( sequence );
	msg.WriteLong( timestamp );
	msg.WriteLong( disintegrated );
	msg.WriteLong( model );
	msg.WriteLong( skin );
	msg.WriteLong( mask );
	msg.WriteLong( start );
	msg.WriteByte( ownerSlot );
	msg.WriteByte( pose );
	msg.WriteByte( limb );
	msg.WriteBits( academy, 1 );
	msg.WriteFloat( yaw );
	for ( int i = 0; i < 3; i++ ) {
		msg.WriteFloat( offset[ i ] );
		msg.WriteFloat( tint[ i ] );
	}
}

void jkxCorpse::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	if ( !msg.ReadBits( 1 ) ) {
		ClearFigure( );
		active = false;
		Hide( );
		body.SetContents( 0 );
		body.UnlinkClip( );
		return;
	}
	const int prior = sequence;
	body.ReadFromSnapshot( msg );
	sequence	  = msg.ReadLong( );
	timestamp	  = msg.ReadLong( );
	disintegrated = msg.ReadLong( );
	model		  = msg.ReadLong( );
	skin		  = msg.ReadLong( );
	mask		  = msg.ReadLong( );
	start		  = msg.ReadLong( );
	ownerSlot	  = msg.ReadByte( );
	pose		  = msg.ReadByte( );
	limb		  = msg.ReadByte( );
	academy		  = msg.ReadBits( 1 ) != 0;
	yaw			  = msg.ReadFloat( );
	for ( int i = 0; i < 3; i++ ) {
		offset[ i ] = msg.ReadFloat( );
		tint[ i ]	= msg.ReadFloat( );
	}
	if ( msg.IsReadOverflowed( ) ) {
		return;
	}
	if ( !active || sequence != prior ) {
		ApplyAppearance( );
	}
	if ( active ) {
		BodySink( );
		UpdateVisuals( );
	}
}
