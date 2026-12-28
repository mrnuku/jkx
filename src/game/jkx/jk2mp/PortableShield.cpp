// Copyright (C) 2026 JKX
// Raven JK2MP and JK3MP g_items.c PlaceShield / CreateShield / ShieldThink.
#include "../../Game_local.h"
#include "../../mp/match/MatchDeadline.h"
#include "PortableShield.h"
#include "../mp/ShieldHit.h"
#include "../mp/Holdable.h"
#include "../mp/Deployable.h"
#include "../jk3mp/Siege.h"

CLASS_DECLARATION( idEntity, jkxPortableShield )
EVENT( EV_Touch, jkxPortableShield::Event_Touch )
END_CLASS

// The field owns the first reference. A line can outlive a snapshot
// correction, an owner passing through the shield, or the shield itself.
struct jkxShieldMeshMP {
	idRenderModel *model;
	int			   references = 1;

	void Release( ) {
		if ( --references == 0 ) {
			renderModelManager->FreeModel( model );
			delete this;
		}
	}
};

void jkxShieldLinesMP::ReleaseFirst( ) {
	gameRenderWorld->FreeEntityDef( lines[ 0 ].handle );
	lines[ 0 ].mesh->Release( );
	lines.RemoveIndex( 0 );
}

jkxShieldLinesMP::~jkxShieldLinesMP( ) {
	while ( lines.Num( ) ) {
		ReleaseFirst( );
	}
}

void jkxShieldLinesMP::Shift( int deltaMsec ) {
	pausedFrame = gameLocal.framenum;
	for ( int i = 0; i < lines.Num( ); ++i ) {
		mpMatchShiftTimeOrigin( lines[ i ].start, deltaMsec );
	}
}

void jkxShieldLinesMP::Draw( int viewInstance ) {
	const int  now	  = gameLocal.GetPresentationTimeMsec( );
	const bool paused = pausedFrame == gameLocal.framenum || gameLocal.mpGame.IsGameplayFrozen( ) ||
						gameLocal.IsPresentationMenuPaused( );
	const bool reset = instance != viewInstance || ( lines.Num( ) && !paused && now < lines[ lines.Num( ) - 1 ].start );
	while ( lines.Num( ) && ( reset || ( !paused && !jkx::ShieldLineActiveMP( lines[ 0 ].start, now ) ) ) ) {
		ReleaseFirst( );
	}
	instance = viewInstance;
	if ( paused ) {
		return;
	}

	// CG_Special / FX_DrawPortableShield emit once per drawn frame. Each
	// emission keeps its own damage shader, including during ShieldPain.
	for ( idEntity *ent = gameLocal.activeEntities.Next( ); ent; ent = ent->activeNode.Next( ) ) {
		if ( !ent->IsType( jkxPortableShield::Type ) ||
			 !jkx::EmitShieldLineMP( paused, ent->IsHidden( ), ent->fl.networkStale, ent->GetInstance( ), instance ) ) {
			continue;
		}
		jkxPortableShield &shield = *static_cast<jkxPortableShield *>( ent );
		if ( !shield.field ) {
			continue;
		}
		// Both retail local-entity pools recycle the oldest of 512 entries.
		if ( lines.Num( ) == 512 ) {
			ReleaseFirst( );
		}
		renderEntity_t image = { };
		image.hModel		 = shield.field->model;
		image.bounds		 = shield.GetRenderEntity( )->bounds;
		image.origin		 = shield.GetPhysics( )->GetOrigin( );
		image.axis.Identity( );
		image.noShadow							 = true;
		image.shaderParms[ SHADERPARM_RED ]		 = image.shaderParms[ SHADERPARM_GREEN ] =
			image.shaderParms[ SHADERPARM_BLUE ] = image.shaderParms[ SHADERPARM_ALPHA ] = 1.0f;
		image.shaderParms[ SHADERPARM_MODE ] = shield.fieldState & jkx::shieldDamageMP ? 1 : 0;
		const qhandle_t handle				 = gameRenderWorld->AddEntityDef( &image );
		if ( handle >= 0 ) {
			++shield.field->references;
			lines.Append( line_t{ shield.field, handle, now } );
		}
	}
}

jkxPortableShield::~jkxPortableShield( ) {
	FreeField( );
}

void jkxPortableShield::FreeField( ) {
	if ( field ) {
		field->Release( );
		field = NULL;
	}
}

void jkxPortableShield::Spawn( ) {
	const char	 *media	 = GetGameTitle( ) == jkx::GAME_JK3 ? "shield_sounds_academy" : "shield_sounds_outcast";
	const idDict *sounds = gameLocal.FindEntityDefDict( media, false );
	if ( sounds ) {
		spawnArgs.SetDefaults( sounds );
	}
	siege		  = jkx::SiegeJK3MP( );
	health		  = jkx::ShieldHealthMP( siege );
	fl.takedamage = false;
	GetPhysics( )->SetContents( 0 );
	Hide( );
	BecomeActive( TH_THINK );
}

bool jkxPortableShield::Place( idPlayer &player ) {
	const idVec3 org	 = player.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	idVec3		 forward = player.viewAngles.ToForward( );
	forward.z			 = 0;
	const float	   size	 = jkx::ShieldHullMP( false );
	const idBounds hull( idVec3( -size, -size, 0 ), idVec3( size, size, size ) );
	trace_t		   tr;
	gameLocal.TraceBounds( &player, tr, org, org + forward * 64, hull, MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE,
						   &player );
	if ( tr.fraction <= 0.9f ) {
		return false;
	}
	const idVec3 start = tr.endpos;
	const idTraceModel shape( hull );
	const idClipModel  clip( shape );
	if ( gameLocal.Contents( &player, start, &clip, mat3_identity, MASK_SOLID, &player ) ) {
		return false;
	}
	gameLocal.TraceBounds( &player, tr, start, start - idVec3( 0, 0, 4096 ), hull, MASK_SOLID, &player );
	idDict args;
	args.SetVector( "origin", tr.endpos );
	// The field keeps the team color it had when placed. Replicate it
	// through the spawn definition even after the owner has disconnected.
	const bool red	  = gameLocal.PlayersShareSide( ) && player.team == TEAM_MARINE;
	idEntity  *entity = gameLocal.SpawnEntityDef( red ? "portable_shield_red_mp" : "portable_shield_mp", &args );
	if ( !entity || !entity->IsType( Type ) ) {
		return false;
	}
	jkxPortableShield *shield = static_cast<jkxPortableShield *>( entity );
	shield->SetInstance( player.GetInstance( ) );
	shield->owner	  = &player;
	shield->alongX	  = idMath::Fabs( forward.x ) <= idMath::Fabs( forward.y );
	shield->nextThink = gameLocal.time + 500;
	shield->StartSound( "snd_attach", SND_CHANNEL_ANY, 0, true, NULL );
	return true;
}

void jkxPortableShield::CreateShield( ) {
	const idVec3 base = GetPhysics( )->GetOrigin( );
	trace_t		 tr;
	const int	 mask = MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE;
	gameLocal.TracePoint( this, tr, base, base + idVec3( 0, 0, 254 ), mask, this );
	const int	 height = int( 254 * tr.fraction );
	const idVec3 center = base + idVec3( 0, 0, height / 2 );
	const idVec3 side	= alongX ? idVec3( 1, 0, 0 ) : idVec3( 0, 1, 0 );
	gameLocal.TracePoint( this, tr, center, base + side * 255, mask, this );
	const int positive = int( 255 * tr.fraction );
	gameLocal.TracePoint( this, tr, center, base - side * 255, mask, this );
	const int negative = int( 255 * tr.fraction );
	halfWidth		   = ( positive + negative ) / 2;
	halfHeight		   = height / 2;
	if ( halfHeight <= 0 || halfWidth <= 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	SetOrigin( center + side * ( halfWidth - negative ) );
	fieldState = jkx::ShieldFieldStateMP( positive + negative, height, false );
	BuildField( );
	if ( fieldState ) {
		SendFieldStateMP( -1 );
	}
	if ( bot_debug.GetInteger( ) ) {
		gameLocal.Printf( "JKX_SHIELD_FIELD width=%d height=%d time=%d\n", positive + negative, height,
						  gameLocal.time );
	}
}

void jkxPortableShield::BuildField( ) {
	const int	   width  = jkx::ShieldFieldWidthMP( halfWidth, fieldState );
	const int	   height = jkx::ShieldFieldHeightMP( halfHeight, fieldState );
	const idVec3   edge = alongX ? idVec3( halfWidth, 0, 0 ) : idVec3( 0, halfWidth, 0 );
	const idVec3   up( 0, 0, halfHeight );
	const idVec3   extent = edge + up + ( alongX ? idVec3( 0, 4, 0 ) : idVec3( 4, 0, 0 ) );
	idBounds	   bounds( -extent, extent );
	// Both releases give the north/south field a full-height upper
	// clip extent, while the quad remains centered on the measured span.
	bounds[ 1 ].z = jkx::ShieldUpperClipMP( height, alongX );
	GetPhysics( )->SetClipModel( new idClipModel( idTraceModel( bounds ) ), 1.0f );
	GetPhysics( )->SetContents( 0 );
	// Retain the field bounds for network PVS tests without a persistent render def.
	renderEntity.bounds = bounds;
	if ( !gameLocal.isServer || gameLocal.isListenServer ) {
		field		 = new jkxShieldMeshMP;
		field->model = renderModelManager->AllocModel( );
		field->model->InitEmpty( "_portable_shield" );
		srfTriangles_t *quad	  = field->model->AllocSurfaceTriangles( 4, 6 );
		quad->numVerts			  = 4;
		quad->numIndexes		  = 6;
		quad->bounds			  = bounds;
		quad->tangentsCalculated  = true;
		// FX_DrawPortableShield uses the original base and the two traced
		// widths. Undo only the integer centering already in our origin.
		idVec3 positive			   = edge;
		positive[ alongX ? 0 : 1 ] = jkx::ShieldPositiveEdgeMP( width );
		const idVec3	span( 0, 0, height * .5f );
		const idVec3	points[]  = { -edge - span, positive - span, positive + span, -edge + span };
		const glIndex_t indices[] = { 0, 1, 2, 0, 2, 3 };
		for ( int i = 0; i < 4; i++ ) {
			quad->verts[ i ].Clear( );
			quad->verts[ i ].xyz = points[ i ];
			quad->bounds.AddPoint( points[ i ] );
			quad->verts[ i ].st.Set( jkx::ShieldSMP( i ), jkx::ShieldTMP( i ) );
		}
		memcpy( quad->indexes, indices, sizeof( indices ) );
		modelSurface_t surface = { };
		const char	  *key	   = GetGameTitle( ) == jkx::GAME_JK3 ? "mtr_field_jk3" : "mtr_field_jk2";
		surface.shader		   = declManager->FindMaterial( spawnArgs.GetString( key ) );
		surface.geometry	   = quad;
		field->model->AddSurface( surface );
		renderEntity.bounds = quad->bounds;
	}
}

void jkxPortableShield::ClientPredictionThink( ) {
	Present( );
}

void jkxPortableShield::SendFieldStateMP( int clientNum ) const {
	if ( !gameLocal.isServer || !halfWidth || !halfHeight ) {
		return;
	}
	static_assert( EVENT_FIELD_STATE < 256 );
	byte	 buffer[ 16 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	if ( clientNum < 0 ) {
		msg.WriteByte( fieldState );
		ServerSendInstanceEvent( EVENT_FIELD_STATE, &msg, false, -1 );
		return;
	}
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteLong( gameLocal.GetSpawnId( this ) );
	msg.WriteByte( EVENT_FIELD_STATE );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 1, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	msg.WriteByte( fieldState );
	networkSystem->ServerSendReliableMessage( clientNum, msg );
}

void jkxPortableShield::DamageField( bool damaged ) {
	// ShieldDie plays the same sound as ShieldPain but does not set
	// the damage shader. ShieldThink clears it after the last pain.
	if ( damaged != ( ( fieldState & jkx::shieldDamageMP ) != 0 ) ) {
		fieldState ^= jkx::shieldDamageMP;
		SendFieldStateMP( -1 );
	}
}

int jkxPortableShield::DeployerIdMP( ) const {
	return gameLocal.isClient ? deployerId : owner.GetSpawnId( );
}

bool jkxPortableShield::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event == EVENT_DEPLOYER ) {
		if ( gameLocal.isClient && msg.GetRemainingReadBits( ) == 32 ) {
			// The player may still be outside this peer's PVS. Compare the
			// complete generation at draw time rather than resolving a slot now.
			deployerId = msg.ReadLong( );
		}
		return true;
	}
	if ( event == EVENT_FIELD_STATE ) {
		if ( !gameLocal.isClient || msg.GetRemainingReadBits( ) != 8 ) {
			return true;
		}
		const int					incoming = msg.ReadByte( );
		const jkx::shieldReplayMP_t replay	 = jkx::ShieldFieldReplayMP( fieldState, incoming, field != NULL );
		if ( replay == jkx::shieldReplayMP_t::Ignore ) {
			return true;
		}
		fieldState = incoming;
		// An early event is consumed by the first non-empty snapshot.
		// A later correction must not restart the loop or change solidity.
		if ( replay == jkx::shieldReplayMP_t::Rebuild ) {
			FreeField( );
			BuildField( );
			GetPhysics( )->SetContents( IsHidden( ) ? 0 : CONTENTS_SOLID );
			UpdateVisuals( );
		}
		return true;
	}
	return idEntity::ClientReceiveEvent( event, time, msg );
}

void jkxPortableShield::SetSolid( bool solid ) {
	fl.takedamage = solid;
	GetPhysics( )->SetContents( solid ? CONTENTS_SOLID : 0 );
	if ( solid ) {
		Show( );
		StartSound( "snd_loop", SND_CHANNEL_BODY, 0, false, NULL );
	} else {
		StopSound( SND_CHANNEL_BODY, false );
		Hide( );
	}
	if ( !gameLocal.isClient ) {
		StartSound( solid ? "snd_on" : "snd_off", SND_CHANNEL_ANY, 0, true, NULL );
	}
	UpdateVisuals( );
}

void jkxPortableShield::Event_Touch( idEntity *other, trace_t *trace ) {
	idPlayer *player = owner.GetEntity( );
	if ( gameLocal.isClient || IsHidden( ) || health <= 0 || !player || !other || !other->IsType( idPlayer::Type ) ) {
		return;
	}
	if ( jkx::ShieldPassMP( gameLocal.PlayersShareSide( ), player == other,
							player->team == static_cast<idPlayer *>( other )->team ) ) {
		SetSolid( false );
		nextThink = gameLocal.time + 200;
	}
}

bool jkxPortableShield::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	nextThink = gameLocal.time + 400;
	DamageField( true );
	StartSound( "snd_damage", SND_CHANNEL_ANY, 0, true, NULL );
	return true;
}

void jkxPortableShield::ThinkMatchPaused( int deltaMsec ) {
	idEntity::ThinkMatchPaused( deltaMsec );
	mpMatchShiftOptionalDeadline( nextThink, deltaMsec );
}

void jkxPortableShield::Think( ) {
	if ( gameLocal.isClient ) {
		Present( );
		return;
	}
	if ( health <= 0 ) {
		return;
	}
	const int now = gameLocal.time;
	if ( !halfWidth ) {
		if ( now < nextThink ) {
			return;
		}
		CreateShield( );
		if ( !halfWidth || !halfHeight ) {
			return;
		}
	}
	if ( now >= nextThink ) {
		const jkx::shieldTickMP_t tick = jkx::ShieldTickMP( health, siege, !IsHidden( ) );
		if ( tick.clearPain ) {
			DamageField( false );
		}
		health = tick.health;
		if ( health <= 0 ) {
			RemoveField( );
			return;
		}
		if ( IsHidden( ) ) {
			nextThink = now + 200;
			trace_t		 tr;
			const idVec3 center = GetPhysics( )->GetOrigin( );
			gameLocal.TraceBounds( this, tr, center, center, GetPhysics( )->GetBounds( ), CONTENTS_BODY, this );
			if ( tr.fraction == 1 ) {
				SetSolid( true );
				nextThink = now + 1000;
			}
		} else {
			nextThink = now + 1000;
		}
	}
	Present( );
}

void jkxPortableShield::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	StartSound( "snd_damage", SND_CHANNEL_ANY, 0, true, NULL );
	RemoveField( );
}

void jkxPortableShield::RemoveField( ) {
	fl.takedamage = false;
	// ShieldRemove clears the loop now, before the 100 ms entity tail.
	StopSound( SND_CHANNEL_BODY, true );
	StartSound( "snd_off", SND_CHANNEL_ANY, 0, true, NULL );
	PostEventMS( &EV_Remove, 100 );
}

void jkxPortableShield::WriteToSnapshot( idBitMsgDelta &msg ) const {
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	for ( int i = 0; i < 3; i++ ) {
		msg.WriteFloat( origin[ i ] );
	}
	msg.WriteBits( alongX, 1 );
	msg.WriteBits( halfWidth, 8 );
	msg.WriteBits( halfHeight, 7 );
	msg.WriteBits( !IsHidden( ), 1 );
}

void jkxPortableShield::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	idVec3 origin;
	for ( int i = 0; i < 3; i++ ) {
		origin[ i ] = msg.ReadFloat( );
	}
	alongX			 = msg.ReadBits( 1 ) != 0;
	halfWidth		 = msg.ReadBits( 8 );
	halfHeight		 = msg.ReadBits( 7 );
	const bool solid = msg.ReadBits( 1 ) != 0;
	if ( msg.IsReadOverflowed( ) || !halfWidth || !halfHeight ) {
		return;
	}
	SetOrigin( origin );
	if ( !field ) {
		BuildField( );
	}
	if ( IsHidden( ) == solid ) {
		SetSolid( solid );
	}
}
