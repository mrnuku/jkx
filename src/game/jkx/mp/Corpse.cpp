// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../combat/Death.h"
#include "../entity/SeveredLimb.h"
#include "../sp/Ragdoll.h"
#include "BodyQueue.h"
#include "Corpse.h"
#include "Player.h"
#include "../entity/Disintegration.h"

CLASS_DECLARATION( idAnimatedEntity, jkxCorpse )
END_CLASS

jkxCorpse::~jkxCorpse( ) {
	ClearWeaponMP( );
	FreeModelDef( );
	delete dissolve;
	if ( GetPhysics( ) == &body ) {
		SetPhysics( NULL );
	}
}

void jkxCorpse::CaptureWeaponMP( idPlayer &actor, bool thrown ) {
	// CopyToBodyQue uses the outgoing weapon, before death clears the
	// flight and the SDK unbinds or repurposes the player's world model.
	idDict &args = actor.spawnArgs;
	args.Delete( "bodyWeaponModel" );
	idAnimatedEntity *item = actor.GetWeaponWorldModel( );
	idVec3			  origin;
	idMat3			  axis;
	if ( !jkx::BodyWeaponMP( actor.GetCurrentWeapon( ), thrown, actor.GetGameTitle( ) == jkx::GAME_JK3 ) || !item ||
		 item->IsHidden( ) || item->GetBindMaster( ) != &actor || item->GetBindJoint( ) == INVALID_JOINT ||
		 !item->GetAnimator( )->ModelDef( ) || !item->GetMasterPosition( origin, axis ) ) {
		return;
	}
	args.SetInt( "bodyWeaponModel", item->GetAnimator( )->ModelDef( )->Index( ) );
	args.SetInt( "bodyWeaponSkin", item->GetSkin( ) ? item->GetSkin( )->Index( ) : -1 );
	args.SetInt( "bodyWeaponJoint", int( item->GetBindJoint( ) ) );
	args.SetVector( "bodyWeaponOffset", ( item->GetPhysics( )->GetOrigin( ) - origin ) * axis.Transpose( ) );
	args.SetAngles( "bodyWeaponAngles", ( item->GetPhysics( )->GetAxis( ) * axis.Transpose( ) ).ToAngles( ) );
}

void jkxCorpse::SendWeaponMP( int clientNum ) const {
	if ( !gameLocal.isServer || !active || disintegrated ) {
		return;
	}
	static_assert( EVENT_BODY_SIDE < 254 && MAX_EVENT_PARAM_SIZE >= 40 );
	// ircg records the outgoing alignment even when there is no weapon
	// attachment. A later respawn or Force loadout change cannot alter it.
	if ( academy ) {
		byte	 side[ 5 ];
		idBitMsg alignment;
		alignment.Init( side, sizeof( side ) );
		alignment.BeginWriting( );
		alignment.WriteLong( sequence );
		alignment.WriteByte( lightSide );
		SendBodyEventMP( clientNum, EVENT_BODY_SIDE, alignment );
	}
	if ( weaponModel < 0 || weaponSequence != sequence ) {
		return;
	}
	byte	 buffer[ 40 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( sequence );
	msg.WriteLong( weaponModel );
	msg.WriteLong( weaponSkin );
	msg.WriteLong( weaponJoint );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( weaponOffset[ i ] );
		msg.WriteFloat( weaponAngles[ i ] );
	}
	SendBodyEventMP( clientNum, EVENT_BODY_WEAPON, msg );
}

void jkxCorpse::SendBodyEventMP( int clientNum, int event, const idBitMsg &msg ) const {
	if ( clientNum < 0 ) {
		ServerSendInstanceEvent( event, &msg, false, -1 );
		return;
	}
	byte	 data[ 16 + MAX_EVENT_PARAM_SIZE ];
	idBitMsg initial;
	initial.Init( data, sizeof( data ) );
	initial.BeginWriting( );
	initial.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	initial.WriteLong( gameLocal.GetSpawnId( this ) );
	initial.WriteByte( event );
	initial.WriteLong( gameLocal.time );
	initial.WriteBits( msg.GetSize( ), idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	initial.WriteData( msg.GetData( ), msg.GetSize( ) );
	networkSystem->ServerSendReliableMessage( clientNum, initial );
}

bool jkxCorpse::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event == EVENT_BODY_SIDE ) {
		if ( gameLocal.isClient && msg.GetRemainingReadBits( ) == 40 ) {
			const int incoming = msg.ReadLong( );
			const int side	   = msg.ReadByte( );
			if ( jkx::BodyWeaponEventMP( sequence, sideSequence, incoming ) && ( side == 0 || side == 1 ) ) {
				sideSequence = incoming;
				lightSide	 = side != 0;
			}
		}
		return true;
	}
	if ( event != EVENT_BODY_WEAPON ) {
		return idAnimatedEntity::ClientReceiveEvent( event, time, msg );
	}
	if ( !gameLocal.isClient || msg.GetRemainingReadBits( ) != 40 * 8 ) {
		return true;
	}
	const int incoming = msg.ReadLong( );
	if ( !jkx::BodyWeaponEventMP( sequence, weaponSequence, incoming ) ) {
		return true;
	}
	const int index	   = msg.ReadLong( );
	const int material = msg.ReadLong( );
	const int joint	   = msg.ReadLong( );
	if ( index < 0 || index >= declManager->GetNumDecls( DECL_MODELDEF ) || material < -1 ||
		 material >= declManager->GetNumDecls( DECL_SKIN ) || joint < 0 ) {
		return true;
	}
	idVec3	 origin;
	idAngles angles;
	for ( int i = 0; i < 3; ++i ) {
		origin[ i ] = msg.ReadFloat( );
		angles[ i ] = msg.ReadFloat( );
		if ( FLOAT_IS_NAN( origin[ i ] ) || FLOAT_IS_NAN( angles[ i ] ) ) {
			return true;
		}
	}
	ClearWeaponMP( );
	weaponSequence = incoming;
	weaponModel	   = index;
	weaponSkin	   = material;
	weaponJoint	   = joint;
	weaponOffset   = origin;
	weaponAngles   = angles;
	return true;
}

void jkxCorpse::ClearWeaponMP( ) {
	if ( weaponHandle >= 0 && gameRenderWorld ) {
		gameRenderWorld->FreeEntityDef( weaponHandle );
	}
	weaponHandle = -1;
}

bool jkxCorpse::ClientStale( ) {
	ClearWeaponMP( );
	ClearFadeJK3MP( );
	return idAnimatedEntity::ClientStale( );
}

void jkxCorpse::PresentWeaponMP( ) {
	const idPlayer *viewer = gameLocal.GetLocalPlayer( );
	// CopyBodyMP keeps the intact model when local dismemberment is disabled.
	const bool removed = renderEntity.hModel != animator.ModelHandle( ) &&
						 ( limb == jkx::HL_ARM_RT || limb == jkx::HL_HAND_RT || limb == jkx::HL_WAIST );
	if ( removed || !viewer || viewer->GetInstance( ) != GetInstance( ) || fl.networkStale || IsHidden( ) ||
		 disintegrated || weaponSequence != sequence || weaponModel < 0 || weaponJoint < 0 ||
		 weaponJoint >= animator.NumJoints( ) ) {
		ClearWeaponMP( );
		return;
	}
	idVec3 origin;
	idMat3 axis;
	if ( !GetJointWorldTransform( static_cast<jointHandle_t>( weaponJoint ), gameLocal.time, origin, axis ) ) {
		ClearWeaponMP( );
		return;
	}
	if ( !weaponPose.ModelDef( ) || weaponPose.ModelDef( )->Index( ) != weaponModel ) {
		ClearWeaponMP( );
		if ( !weaponPose.SetModel( declManager->DeclByIndex( DECL_MODELDEF, weaponModel )->GetName( ) ) ) {
			weaponModel = -1;
			return;
		}
	}
	renderEntity_t attachment = { };
	attachment.entityNum	  = entityNumber;
	attachment.hModel		  = weaponPose.ModelHandle( );
	attachment.customSkin =
		weaponSkin < 0 ? NULL : static_cast<const idDeclSkin *>( declManager->DeclByIndex( DECL_SKIN, weaponSkin ) );
	attachment.origin			= origin + weaponOffset * axis;
	attachment.axis				= weaponAngles.ToMat3( ) * axis;
	attachment.shaderParms[ 0 ] = attachment.shaderParms[ 1 ] = attachment.shaderParms[ 2 ] = 1;
	attachment.shaderParms[ SHADERPARM_ALPHA ] = renderEntity.shaderParms[ SHADERPARM_ALPHA ];
	weaponPose.GetJoints( &attachment.numJoints, &attachment.joints );
	attachment.bounds = attachment.hModel->Bounds( &attachment );
	if ( weaponHandle < 0 ) {
		weaponHandle = gameRenderWorld->AddEntityDef( &attachment );
	} else {
		gameRenderWorld->UpdateEntityDef( weaponHandle, &attachment );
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

void jkxCorpse::CopyToBodyQue( idPlayer &actor, int pose, int time, int limb, int life ) {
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
	slot->ownerSpawn			 = gameLocal.GetSpawnId( &actor );
	slot->ownerLife				 = life;
	slot->model					 = definition->Index( );
	slot->skin					 = actor.GetSkin( ) ? actor.GetSkin( )->Index( ) : -1;
	slot->mask	  = actor.spawnArgs.FindKey( "limbOriginalMask" ) ? actor.spawnArgs.GetInt( "limbOriginalMask" )
																  : int( visual.suppressSurfaceMask );
	slot->limb	  = limb;
	slot->pose	  = pose;
	slot->start	  = time;
	slot->academy = actor.GetGameTitle( ) == jkx::GAME_JK3;
	slot->lightSide				 = actor.spawnArgs.GetInt( "force_side" ) == 1;
	slot->sideSequence			 = slot->sequence;
	slot->weaponModel			 = actor.spawnArgs.GetInt( "bodyWeaponModel", "-1" );
	if ( slot->weaponModel >= 0 ) {
		slot->weaponSequence = slot->sequence;
		slot->weaponSkin	 = actor.spawnArgs.GetInt( "bodyWeaponSkin" );
		slot->weaponJoint	 = actor.spawnArgs.GetInt( "bodyWeaponJoint" );
		slot->weaponOffset	 = actor.spawnArgs.GetVector( "bodyWeaponOffset" );
		slot->weaponAngles	 = actor.spawnArgs.GetAngles( "bodyWeaponAngles" );
	}
	slot->yaw	  = visual.axis[ 0 ].ToYaw( );
	slot->tint.Set( visual.shaderParms[ 0 ], visual.shaderParms[ 1 ], visual.shaderParms[ 2 ] );
	const idPhysics &source = *actor.GetPhysics( );
	slot->offset			= ( visual.origin - source.GetOrigin( ) ) * visual.axis.Transpose( );
	slot->body.SetOrigin( source.GetOrigin( ) );
	slot->body.SetLinearVelocity( source.HasGroundContacts( ) ? vec3_origin : source.GetLinearVelocity( ) );
	slot->body.Activate( );
	slot->ApplyAppearance( );
	slot->SendWeaponMP( -1 );
}

void jkxCorpse::ApplyAppearance( ) {
	ClearWeaponMP( );
	ClearFadeJK3MP( );
	burnSound = false;
	humUntil  = 0;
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
		ClearWeaponMP( );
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
		if ( !disintegrated && renderEntity.hModel && renderEntity.shaderParms[ SHADERPARM_ALPHA ] == 1.0f ) {
			// EV_BODYFADE suppresses the inside of the face before alpha
			// exposes it. The GLM surface name is distinct from its material.
			for ( int i = 0; i < 32; ++i ) {
				const char *surface = renderEntity.hModel->GetHitSurfaceName( i );
				if ( surface && !idStr::Icmp( surface, "head_eyes_mouth" ) ) {
					renderEntity.suppressSurfaceMask |= 1u << i;
				}
			}
		}
		const float alpha = disintegrated ? 1.0f - elapsed * 0.001f : jkx::BodyAlphaJK3MP( elapsed ) / 255.0f;
		SetShaderParm( SHADERPARM_ALPHA, alpha );
		SetShaderParm( SHADERPARM_TIME_OF_DEATH, MS2SEC( began ) );
		if ( alpha <= 0 &&
			 ( disintegrated ||
			   ( elapsed >= 3400 && jkx::BurnDistance( elapsed - jkx::bodyBurnStartJK3MP,
													   Square( renderEntity.bounds.GetRadius( ) ) ) < 0 ) ) ) {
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

static bool BodyContactJK3MP( idAnimatedEntity &actor, int start ) {
	idAnimator &animator = *actor.GetAnimator( );
	// CG_Rag_Trace tests the world model alone. A mover crossing the
	// dying body must not trigger the switch to articulated physics.
	const idClip	 *clip	= gameLocal.GetEntityClipWorld( &actor );
	idCollisionModel *world = clip ? clip->GetWorldCollisionModel( ) : NULL;
	if ( !world ) {
		return false;
	}
	const idAnimBlend *fall		= animator.CurrentAnim( ANIMCHANNEL_ALL );
	const int		   duration = fall->GetEndTime( ) - fall->GetStartTime( );
	const char *const  bones[]	= { "rhand", "lhand", "cranium", "rtalus", "ltalus" };
	idVec3			   head;
	idMat3			   axis;
	if ( !actor.GetJointWorldTransform( animator.GetJointHandle( bones[ 2 ] ), gameLocal.time, head, axis ) ) {
		return false;
	}
	// Arena hulls have their origin at the feet. Raven traces to the
	// original player origin, 24 units above the floor.
	const idVec3 center = actor.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	for ( int i = jkx::FirstBodyTraceJK3MP( start, gameLocal.time, duration ); i < 5; ++i ) {
		idVec3 point = head;
		if ( i != 2 &&
			 !actor.GetJointWorldTransform( animator.GetJointHandle( bones[ i ] ), gameLocal.time, point, axis ) ) {
			continue;
		}
		trace_t trace;
		gameLocal.TranslationModel( &actor, trace, point, i < 2 ? head : center, NULL, mat3_identity, MASK_SOLID, world,
									vec3_origin, mat3_identity );
		if ( trace.fraction < 1.0f || gameLocal.ContentsModel( &actor, point, NULL, mat3_identity, MASK_SOLID, world,
															   vec3_origin, mat3_identity ) ) {
			return true;
		}
	}
	return false;
}

// CG_RagAnimForPositioning samples the current pelvis for both EF_RAG
// objects and copied bodies. The settling base does not replace that pose.
const char *jkx::RagReferenceJK3MP( idAnimatedEntity &actor, const char *fallback ) {
	idAnimator		   &rig	   = *actor.GetAnimator( );
	const jointHandle_t pelvis = rig.GetJointHandle( "pelvis" );
	idVec3				origin;
	idMat3				axis;
	if ( pelvis != INVALID_JOINT && actor.GetJointWorldTransform( pelvis, gameLocal.time, origin, axis ) ) {
		const char *base = jkx::RagAnimForPositioningJK3( -axis[ 2 ].z, true );
		if ( rig.GetAnim( base ) ) {
			return base;
		}
	}
	return fallback;
}

static bool LoadVisualFigureJK3MP( idAnimatedEntity &actor, idAnimator &rig, idAF &figure, const char *reference ) {
	// Check the loaded rig first: idAF::AddBody treats a missing joint as fatal.
	const idDeclAF *decl = static_cast<const idDeclAF *>( declManager->FindType( DECL_AF, "jk3_humanoid", false ) );
	if ( !decl || decl->GetState( ) != DS_PARSED || !rig.GetAnim( "BOTH_STAND1" ) ) {
		return false;
	}
	for ( int i = 0; i < decl->bodies.Num( ); ++i ) {
		if ( rig.GetJointHandle( decl->bodies[ i ]->jointName ) == INVALID_JOINT ) {
			return false;
		}
	}
	idDict args;
	args.Set( "death_af", "jk3_humanoid" );
	args.Set( "death_af_base_joint", "pelvis" );
	args.Set( "af_reference_anim", reference ? reference : jkx::RagReferenceJK3MP( actor, "BOTH_STAND1" ) );
	args.SetInt( "af_reference_frame", 0 );
	figure.SetAnimator( &rig );
	if ( !figure.LoadVisual( &actor, "jk3_humanoid", args ) ) {
		figure.UnloadDeathPose( );
		return false;
	}
	return true;
}

void jkxVisualDeath::Capture( idList<idJointMat> &sample ) const {
	// Duplicate only the current pose. Preserve the root offset from the
	// player hull while allowing the copied body's origin to move.
	const idPhysics_AF *physics = figure.GetPhysics( );
	sample.SetNum( physics->GetNumBodies( ) );
	const idVec3 base = physics->GetOrigin( ) - offset;
	for ( int i = 0; i < sample.Num( ); ++i ) {
		sample[ i ].SetTranslation( physics->GetOrigin( i ) - base );
		sample[ i ].SetRotation( physics->GetAxis( i ) );
	}
}

static idVec3 StartVisualFigureJK3MP( idAnimatedEntity &actor, idAF &figure, bool airborne,
									  const idList<idJointMat> *sample = NULL ) {
	idPhysics_AF *physics = figure.GetPhysics( );
	if ( sample && sample->Num( ) == physics->GetNumBodies( ) ) {
		for ( int i = 0; i < sample->Num( ); ++i ) {
			idAFBody *bone = physics->GetBody( i );
			bone->SetWorldOrigin( actor.GetPhysics( )->GetOrigin( ) + ( *sample )[ i ].ToVec3( ) );
			bone->SetWorldAxis( ( *sample )[ i ].ToMat3( ) );
		}
	} else {
		figure.SetupPose( &actor, gameLocal.time );
	}
	const idVec3  offset  = physics->GetOrigin( ) - actor.GetPhysics( )->GetOrigin( );
	physics->UpdateClipModels( );
	physics->SetContents( 0 );
	figure.Start( );
	for ( int i = 0; i < physics->GetNumBodies( ); ++i ) {
		physics->GetBody( i )->SetClipMask( CONTENTS_SOLID );
		physics->SetLinearVelocity( airborne ? actor.GetPhysics( )->GetLinearVelocity( ) * 2.0f : vec3_origin, i );
	}
	return offset;
}

void jkxVisualDeath::Present( idPlayer &actor, int start ) {
	idAnimator &source = *actor.GetAnimator( );
	const int	mode   = cvarSystem->GetCVarInteger( "broadsword" );
	if ( !mode || unavailable || !source.ModelDef( ) || actor.GetModelDefHandle( ) < 0 ) {
		return;
	}
	if ( !figure.IsActive( ) ) {
		const bool airborne = !actor.GetPhysics( )->HasGroundContacts( );
		if ( !jkx::RagDollImmediateJK3( mode, airborne, actor.GetPhysics( )->GetLinearVelocity( ).Length( ) ) &&
			 !BodyContactJK3MP( actor, start ) ) {
			return;
		}
		// Copy the actor's current sample via SetupPose. All subsequent
		// simulation and joint changes belong to this draw-only animator.
		reference = jkx::RagReferenceJK3MP( actor, "BOTH_STAND1" );
		if ( !rig.SetModel( source.ModelDef( )->GetName( ) ) ||
			 !LoadVisualFigureJK3MP( actor, rig, figure, reference ) ) {
			unavailable = true;
			return;
		}
		offset = StartVisualFigureJK3MP( actor, figure, airborne );
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_PLAYER_AF slot=%d life=%d mode=%d airborne=%d\n", actor.entityNumber, life, mode,
							  int( airborne ) );
		}
	}
	if ( source.ModelDef( ) != rig.ModelDef( ) ) {
		return;
	}
	idPhysics_AF *physics = figure.GetPhysics( );
	if ( frame != gameLocal.framenum ) {
		frame = gameLocal.framenum;
		physics->Evaluate( gameLocal.time - gameLocal.previousTime, gameLocal.time );
		physics->SetOrigin( actor.GetPhysics( )->GetOrigin( ) + offset );
		figure.UpdateAnimation( );
		rig.CreateFrame( gameLocal.time, true );
	}
	renderEntity_t visual = *actor.GetRenderEntity( );
	idVec3		   origin;
	figure.GetPhysicsToVisualTransform( origin, visual.axis );
	visual.axis *= physics->GetAxis( );
	visual.origin		= physics->GetOrigin( ) + origin * visual.axis;
	visual.callback		= NULL;
	visual.callbackData = NULL;
	visual.forceUpdate	= true;
	rig.GetJoints( &visual.numJoints, &visual.joints );
	rig.GetBounds( gameLocal.time, visual.bounds );
	gameRenderWorld->UpdateEntityDef( actor.GetModelDefHandle( ), &visual );
}

void jkxCorpse::PresentFigureJK3MP( ) {
	const int mode = cvarSystem->GetCVarInteger( "broadsword" );
	if ( !mode || figureUnavailable || disintegrated || gameLocal.time - timestamp >= 30000 || IsHidden( ) ) {
		return;
	}
	if ( !figure.IsActive( ) ) {
		const bool airborne = !body.OnGround( );
		// Check after the snapshot has applied both entities in either order.
		// A matching visual sample belongs to this client, never to the server hull.
		idList<idJointMat> inherited;
		const char		  *reference = NULL;
		const idEntity	  *owner = ownerSlot >= 0 && ownerSlot < MAX_CLIENTS ? gameLocal.entities[ ownerSlot ] : NULL;
		const bool		   ownerRagging =
			owner && owner->IsType( jkxMultiplayerPlayer::Type ) &&
			static_cast<const jkxMultiplayerPlayer *>( owner )->BodyOwnerRaggingJK3MP(
				GetInstance( ), model, pose, timestamp, ownerSpawn, ownerLife, inherited, reference );
		if ( !ownerRagging && !jkx::RagDollImmediateJK3( mode, airborne, body.GetLinearVelocity( ).Length( ) ) &&
			 !BodyContactJK3MP( *this, start ) ) {
			return;
		}
		figureUnavailable = !LoadVisualFigureJK3MP( *this, animator, figure, reference );
		if ( figureUnavailable ) {
			return;
		}
		const idAnimBlend *fall = animator.CurrentAnim( ANIMCHANNEL_ALL );
		const int		   anim = fall->AnimNum( );
		const int		   sample =
			anim ? jkx::BodyRagFrameJK3MP( fall->GetFrameNumber( gameLocal.time ), animator.NumFrames( anim ) ) : -1;
		if ( sample >= 0 ) {
			const frameBlend_t frame = { 0, sample, sample, 1.0f, 0.0f };
			animator.SetFrame( ANIMCHANNEL_ALL, anim, frame );
		}
		animator.CreateFrame( gameLocal.time, true );
		figureOffset = StartVisualFigureJK3MP( *this, figure, airborne, ownerRagging ? &inherited : NULL );
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_CORPSE_AF slot=%d seq=%d pose=%d mode=%d airborne=%d inherited=%d\n", ownerSlot,
							  sequence, pose, mode, int( airborne ), int( ownerRagging ) );
		}
	}
	idPhysics_AF *physics = figure.GetPhysics( );
	physics->Evaluate( gameLocal.time - gameLocal.previousTime, gameLocal.time );
	physics->SetOrigin( body.GetOrigin( ) + figureOffset );
	figure.UpdateAnimation( );
	UpdateVisuals( );
}

static void BodyLayerJK3MP( int &handle, renderEntity_t *layer ) {
	if ( !layer ) {
		if ( handle >= 0 && gameRenderWorld ) {
			gameRenderWorld->FreeEntityDef( handle );
		}
		handle = -1;
	} else if ( handle < 0 ) {
		handle = gameRenderWorld->AddEntityDef( layer );
	} else {
		gameRenderWorld->UpdateEntityDef( handle, layer );
	}
}

void jkxCorpse::ClearFadeJK3MP( ) {
	BodyLayerJK3MP( glowHandle, NULL );
	BodyLayerJK3MP( electricHandle, NULL );
	delete fadeShell;
	fadeShell = NULL;
}

void jkxCorpse::FreeModelDef( ) {
	ClearFadeJK3MP( );
	idAnimatedEntity::FreeModelDef( );
}

void jkxCorpse::PresentFadeJK3MP( ) {
	const int		began	= timestamp + 30000;
	const int		elapsed = gameLocal.time - began;
	const idPlayer *viewer	= gameLocal.GetLocalPlayer( );
	if ( elapsed < 0 || !academy || disintegrated || sideSequence != sequence || IsHidden( ) || !viewer ||
		 viewer->GetInstance( ) != GetInstance( ) || fl.networkStale || !renderEntity.hModel ) {
		ClearFadeJK3MP( );
		return;
	}
	if ( fadeFrame == gameLocal.framenum ) {
		return;
	}
	fadeFrame				   = gameLocal.framenum;
	const bool		  burning  = elapsed >= jkx::bodyBurnStartJK3MP;
	const char		 *material = lightSide ? ( burning ? "jk3/body/shield_burn" : "jk3/body/shield_glow" )
										   : ( burning ? "jk3/body/red_burn" : "jk3/body/red_glow" );
	const idMaterial *shader   = declManager->FindMaterial( material, false );
	renderEntity_t	  glow	   = renderEntity;
	glow.noShadow			   = true;
	glow.shaderParms[ SHADERPARM_TIME_OF_DEATH ] = 0;
	if ( burning ) {
		if ( !fadeShell ) {
			fadeShell = new jkxDisintegration( began + jkx::bodyBurnStartJK3MP, vec3_origin );
		}
		BodyLayerJK3MP( glowHandle, fadeShell->GlowFrame( glow, shader ) ? &glow : NULL );
	} else {
		glow.customShader = shader;
		for ( int i = 0; i < 4; ++i ) {
			glow.shaderParms[ i ] = jkx::BodyTintJK3MP( elapsed ) / 255.0f;
		}
		BodyLayerJK3MP( glowHandle, shader ? &glow : NULL );
	}
	const char *cue = NULL;
	if ( burning && !burnSound ) {
		burnSound = true;
		cue		  = lightSide ? "sound/jk3/weapons/force/see.wav" : "sound/jk3/weapons/force/lightning.wav";
	} else if ( lightSide && elapsed < 2200 && gameLocal.time >= humUntil ) {
		cue = "sound/jk3/weapons/saber/saberhum1.wav";
	}
	if ( cue ) {
		int length = 0;
		StartSoundShader( declManager->FindSound( cue, false ), SND_CHANNEL_ANY, 0, false, &length );
		humUntil = gameLocal.time + length;
	}
	if ( jkx::BodyElectricJK3MP( elapsed, lightSide ) ) {
		idRandom	   random( timestamp ^ entityNumber ^ gameLocal.framenum );
		renderEntity_t arc							= renderEntity;
		arc.noShadow								= true;
		arc.shaderParms[ SHADERPARM_TIME_OF_DEATH ] = 0;
		arc.shaderParms[ SHADERPARM_RED ] = arc.shaderParms[ SHADERPARM_ALPHA ] = 1;
		arc.shaderParms[ SHADERPARM_GREEN ] = arc.shaderParms[ SHADERPARM_BLUE ] = 0;
		arc.customShader =
			declManager->FindMaterial( random.RandomInt( 2 ) ? "jk3/body/electric" : "jk3/body/electric2", false );
		BodyLayerJK3MP( electricHandle, arc.customShader ? &arc : NULL );
		if ( random.RandomFloat( ) > 0.9f ) {
			StartSoundShader( declManager->FindSound( "sound/jk3/effects/energy_crackle.wav", false ), SND_CHANNEL_ANY,
							  0, false, NULL );
		}
	} else {
		BodyLayerJK3MP( electricHandle, NULL );
	}
}

void jkxCorpse::Think( ) {
	BodySink( );
	if ( active ) {
		RunPhysics( );
		const idPlayer *viewer = gameLocal.GetLocalPlayer( );
		if ( jkx::VisualFigureJK3MP( academy, gameLocal.isNewFrame, viewer != NULL,
									 viewer && viewer->GetInstance( ) == GetInstance( ), fl.networkStale ) ) {
			PresentFigureJK3MP( );
		}
		UpdateAnimation( );
		const bool faded = academy && !disintegrated && renderEntity.shaderParms[ SHADERPARM_ALPHA ] <= 0;
		if ( faded ) {
			idAnimatedEntity::FreeModelDef( );
			ClearWeaponMP( );
		} else {
			Present( );
		}
		if ( ( gameLocal.isClient || gameLocal.isListenServer ) && gameLocal.isNewFrame ) {
			if ( !faded ) {
				PresentWeaponMP( );
			}
			if ( academy ) {
				PresentFadeJK3MP( );
			}
		}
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
	if ( academy ) {
		msg.WriteLong( ownerSpawn );
		msg.WriteLong( ownerLife );
	}
	msg.WriteFloat( yaw );
	for ( int i = 0; i < 3; i++ ) {
		msg.WriteFloat( offset[ i ] );
		msg.WriteFloat( tint[ i ] );
	}
}

void jkxCorpse::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	if ( !msg.ReadBits( 1 ) ) {
		ClearWeaponMP( );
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
	if ( academy ) {
		ownerSpawn = msg.ReadLong( );
		ownerLife  = msg.ReadLong( );
	}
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
