// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "BrushChunk.h"
#include "ChunkPolicy.h"
#include "../../entity/ItemMotion.h"
#include "../movement/TrajectoryGravity.h"
#include "../../movement/Trajectory.h"

CLASS_DECLARATION( rvClientModel, jkxBrushChunk )
END_CLASS

namespace {

struct debris_t {
	idBounds			 bounds;
	jkx::chunkMaterial_t material;
	int					 count;
	int					 explosion;
	bool				 cargo;
	bool				 customSound = false;
	const char			*customModel = NULL;
	float				 scale;
};

constexpr int noExplosion = 3;

static const idSoundShader *ChunkSound( const idDict &media, const char *key ) {
	const char *name = media.GetString( key );
	return *name ? declManager->FindSound( name, false ) : NULL;
}

static void PlayChunkSound( const idSoundShader *sound, const idVec3 &position ) {
	idSoundWorld *world = soundSystem->GetSoundWorldFromId( SOUNDWORLD_GAME );
	if ( !sound || !world ) {
		return;
	}
	idSoundEmitter			*emitter = world->AllocSoundEmitter( );
	const soundShaderParms_t parms	 = { };
	emitter->UpdateEmitter( position, 0, &parms );
	emitter->StartSound( sound, SND_CHANNEL_ANY );
	emitter->Free( false );
}

static idVec3 ChunkOrigin( const idBounds &bounds, idRandom &random ) {
	idVec3 point;
	for ( int i = 0; i < 3; ++i ) {
		// Bias toward the middle. A brush rarely fills its whole box.
		const float r = random.RandomFloat( ) * 0.8f + 0.1f;
		point[ i ]	  = r * bounds[ 1 ][ i ] + ( 1 - r ) * bounds[ 0 ][ i ];
	}
	return point;
}

static void MiscModelExplosion( const idDict &media, const debris_t &debris, idRandom &random ) {
	const jkx::chunkMedia_t profile = jkx::ChunkMedia( debris.material, debris.explosion, false );
	const int				bursts	= jkx::ChunkBursts( profile, debris.explosion );
	for ( int i = 0; i < bursts; ++i ) {
		const idVec3 position  = ChunkOrigin( debris.bounds, random );
		idVec3		 direction = position - debris.bounds.GetCenter( );
		if ( !direction.Normalize( ) ) {
			direction.Set( 0, 0, 1 );
		}
		const char *key		= jkx::ChunkMedia( debris.material, debris.explosion, random.RandomInt( 2 ) != 0 ).effect;
		const int	choices = idMath::ClampInt( 1, 18, media.GetInt( va( "%s_choices", key ), "1" ) );
		const int	choice	= choices > 1 ? random.RandomInt( choices ) : 0;
		gameLocal.PlayEffect( media, choice ? va( "%s_%d", key, choice ) : key, position, direction.ToMat3( ) );
	}
}

static jkxBrushChunk *SpawnChunk( ) {
	idDict args;
	args.Set( "classname", "brush_chunk" );
	rvClientEntity *client = NULL;
	if ( !gameLocal.SpawnClientEntityDef( args, &client ) || !client ) {
		return NULL;
	}
	if ( !client->IsType( jkxBrushChunk::Type ) || client->entityNumber < 0 ) {
		client->PostEventMS( &EV_Remove, 0 );
		return NULL;
	}
	return static_cast<jkxBrushChunk *>( client );
}

static void CreateDebrisJK2MP( const idDict &media, const idBounds &bounds, idRandom &random ) {
	const int models = media.GetInt( "debris_models" );
	if ( models != 1 && models != 3 && models != 6 ) {
		return;
	}
	const idSoundShader *sound = ChunkSound( media, "snd_debris" );
	const idVec3		 half  = ( bounds[ 1 ] - bounds[ 0 ] ) * 0.5f;
	const int			 count = jkx::DebrisCountJK2MP( half.Length( ) * 2 );
	for ( int i = 0; i < count; ++i ) {
		idVec3 velocity;
		velocity.x			 = random.CRandomFloat( ) * 150;
		velocity.y			 = random.CRandomFloat( ) * 150;
		velocity.z			 = 150 + random.CRandomFloat( ) * 75;
		const int	choice	 = models == 1 ? 1 : 1 + random.RandomInt( models );
		const char *path	 = media.GetString( va( "model_debris_%d", choice ) );
		idVec3		position = bounds.GetCenter( );
		for ( int axis = 0; axis < 3; ++axis ) {
			const float extent = Max( 2.0f, half[ axis ] );
			position[ axis ] += jkx::DebrisOffsetJK2MP( extent, 1 + random.RandomInt( int( extent * 1.8f ) ) );
		}
		// Incomplete retail families keep their original random slots.
		const idRenderModel *part = *path ? renderModelManager->CheckModel( path ) : NULL;
		if ( !part ) {
			continue;
		}
		jkxBrushChunk *chunk = SpawnChunk( );
		if ( !chunk ) {
			break;
		}
		chunk->ThrowJK2MP( *part, position, velocity, sound, random );
	}
}

static void PresentDebris( const idDict &media, const debris_t &debris ) {
	idRandom random( gameLocal.time ^ int( debris.bounds[ 0 ].x ) ^ debris.count );
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP ) {
		CreateDebrisJK2MP( media, debris.bounds, random );
		return;
	}
	if ( debris.explosion != noExplosion ) {
		MiscModelExplosion( media, debris, random );
	}
	if ( debris.cargo ) {
		PlayChunkSound( ChunkSound( media, "snd_cargo" ), debris.bounds.GetCenter( ) );
	}
	const jkx::chunkMedia_t profile = jkx::ChunkMedia( debris.material, 0, false );
	if ( profile.sound && !debris.customSound ) {
		const char *key = profile.sound;
		if ( debris.material == jkx::chunkMaterial_t::Electrical ) {
			key = va( "%s%d", key, 1 + random.RandomInt( 6 ) );
		} else if ( debris.material == jkx::chunkMaterial_t::Crate1 ||
					debris.material == jkx::chunkMaterial_t::Crate2 ) {
			key = va( "%s%d", key, 1 + random.RandomInt( 2 ) );
		}
		PlayChunkSound( ChunkSound( media, key ), debris.bounds.GetCenter( ) );
	}
	if ( !profile.model ) {
		return;
	}
	for ( int i = 0; i < debris.count; ++i ) {
		const char *name = debris.customModel;
		if ( !name || !*name ) {
			const char *family = jkx::ChunkMedia( debris.material, 0, random.RandomInt( 2 ) != 0 ).model;
			name			   = media.GetString( va( "model_%s_%d", family, 1 + random.RandomInt( 4 ) ) );
		}
		const idRenderModel *model	= *name ? renderModelManager->CheckModel( name ) : NULL;
		if ( !model ) {
			continue;
		}
		jkxBrushChunk *client = SpawnChunk( );
		if ( !client ) {
			break;
		}
		const idVec3 position = ChunkOrigin( debris.bounds, random );
		// CG_Chunks ignores the transmitted attack normal and blows the
		// pieces outward from the brush center, even on a pain event.
		idVec3 velocity = position - debris.bounds.GetCenter( );
		velocity.Normalize( );
		velocity *= ( 150.0f + 225.0f * random.RandomFloat( ) ) * profile.speed;
		const float scale = ( debris.scale > 0 ? debris.scale : 1.0f ) * ( 0.75f + random.RandomFloat( ) * 0.5f );
		client->Launch( *model, scale, position, velocity, media, debris.customSound ? NULL : profile.bounce, random );
	}
}

static void SendChunks( idEntity &brush, const idDeclEntityDef *media, const debris_t &debris ) {
	const int area = gameLocal.pvs.GetPVSArea( debris.bounds.GetCenter( ) );
	if ( area < 0 ) {
		return;
	}
	// The parent can be freed before this arrives. Route through the
	// permanent world and include the actual moving bounds, not a slot.
	idBitMsg msg;
	byte	 buffer[ 48 ];
	msg.Init( buffer, sizeof( buffer ) );
	msg.WriteByte( GAME_UNRELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( gameLocal.world ), 32 );
	msg.WriteByte( idWorldspawn::EVENT_BRUSH_CHUNKS );
	msg.WriteByte( brush.GetInstance( ) );
	idGameLocal::WriteDecl( msg, media );
	msg.WriteByte( int( debris.material ) );
	msg.WriteByte( debris.count );
	msg.WriteByte( debris.explosion | ( debris.cargo ? 4 : 0 ) );
	msg.WriteFloat( debris.scale );
	for ( int i = 0; i < 2; ++i ) {
		for ( int j = 0; j < 3; ++j ) {
			msg.WriteFloat( debris.bounds[ i ][ j ] );
		}
	}
	gameLocal.SendUnreliableMessagePVS( msg, &brush, area );
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( local && local->GetInstance( ) == brush.GetInstance( ) ) {
		const pvsHandle_t pvs	  = gameLocal.GetClientPVS( local, PVS_NORMAL );
		const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, area );
		gameLocal.pvs.FreeCurrentPVS( pvs );
		if ( visible ) {
			PresentDebris( media->dict, debris );
		}
	}
}

}

namespace jkx {
static float BreakSize( const idBounds &bounds ) {
	return idMath::Sqrt( idMath::Sqrt( bounds.GetVolume( ) ) ) * 1.75f;
}

bool CampaignBreakExplosion( idEntity &owner, bool model ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world || !gameLocal.GetLocalPlayer( ) ) {
		return false;
	}
	const char			  *name	 = owner.spawnArgs.GetString( "def_chunks" );
	const idDeclEntityDef *media = *name ? gameLocal.FindEntityDef( name, false ) : NULL;
	if ( !media || media->IsImplicit( ) ) {
		return false;
	}
	debris_t debris = { };
	debris.material =
		chunkMaterial_t( owner.spawnArgs.GetInt( model ? "material" : "q3_material", model ? "8" : "0" ) );
	debris.bounds	   = owner.GetPhysics( )->GetAbsBounds( );
	debris.explosion   = ChunkSize( BreakSize( debris.bounds ) );
	const char *effect = ChunkMedia( debris.material, debris.explosion, false ).effect;
	// Older campaign imports carry the chunk models and sounds only.
	if ( debris.material == chunkMaterial_t::SnowyRock || !effect || !*media->dict.GetString( effect ) ) {
		return false;
	}
	idRandom cosmetic( gameLocal.time ^ owner.entityNumber );
	MiscModelExplosion( media->dict, debris, cosmetic );
	return true;
}

static void EmitChunks( idEntity &brush, bool pain, bool suppressExplosion, bool model ) {
	if ( !gameLocal.world ) {
		return;
	}
	const gameVariant_t variant	 = gameLocal.GameVariant( );
	const bool			campaign = variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP;
	if ( campaign ? !gameLocal.GetLocalPlayer( ) : model || !gameLocal.isServer || variant != gameVariant_t::JK3MP ) {
		return;
	}
	const char			  *name	 = brush.spawnArgs.GetString( "def_chunks" );
	const idDeclEntityDef *media = *name ? gameLocal.FindEntityDef( name, false ) : NULL;
	if ( !media || media->IsImplicit( ) ) {
		return;
	}
	debris_t debris;
	debris.material =
		chunkMaterial_t( brush.spawnArgs.GetInt( campaign && !model ? "q3_material" : "material", model ? "8" : "0" ) );
	if ( ( campaign && debris.material == chunkMaterial_t::SnowyRock ) || ( pain && !StoneChips( debris.material ) ) ||
		 debris.material < chunkMaterial_t::Metal || debris.material > chunkMaterial_t::SnowyRock ) {
		return;
	}
	debris.bounds		= brush.GetPhysics( )->GetAbsBounds( );
	const idVec3 extent = debris.bounds[ 1 ] - debris.bounds[ 0 ];
	const float	 radius = brush.spawnArgs.GetFloat( "radius", "1" );
	const float	 mass	= brush.spawnArgs.GetFloat( "mass", "1" );
	idRandom	 cosmetic( gameLocal.time ^ brush.entityNumber );
	idRandom	&random = campaign ? cosmetic : gameLocal.random;
	const int count = pain ? random.RandomInt( 3 ) + 1 : CampaignChunkBase( model, int( random.RandomFloat( ) * 6 ) );
	// Raven's empirical fourth root sizes the chunks before the designer's
	// quantity multiplier. Chips from a hit use the diagonal instead.
	const float size = pain ? extent.Length( ) / 100.0f : BreakSize( debris.bounds );
	if ( campaign ) {
		// Brushes call CG_Chunks after splash damage and alerts, models
		// call it before firing targets. Both own the separate explosion.
		debris.count	   = CampaignChunks( count, radius, pain );
		debris.scale	   = pain ? size : size / count;
		debris.explosion   = noExplosion;
		debris.cargo	   = false;
		debris.customSound = !model && !pain && *brush.spawnArgs.GetString( "snd_break" );
		debris.customModel = model ? brush.spawnArgs.GetString( "model_chunk" ) : NULL;
		PresentDebris( media->dict, debris );
		return;
	}
	debris.count	 = ChunkCount( count, radius, pain );
	debris.scale	 = ( pain ? size : size / count ) * ( mass ? mass : 1 );
	debris.explosion = pain || suppressExplosion ? noExplosion : ChunkSize( size );
	debris.cargo =
		!pain && brush.spawnArgs.GetFloat( "splashRadius" ) > 0 && brush.spawnArgs.GetFloat( "splashDamage" ) > 0;
	SendChunks( brush, media, debris );
}

}

void jkx::BrushChunks( idEntity &brush, bool pain, bool suppressExplosion ) {
	EmitChunks( brush, pain, suppressExplosion, false );
}

void jkx::BreakableModelChunks( idEntity &model ) {
	EmitChunks( model, false, true, true );
}

void jkx::BrushDebrisJK2MP( idEntity &brush ) {
	if ( !gameLocal.isServer || !gameLocal.world || gameLocal.GameVariant( ) != gameVariant_t::JK2MP ) {
		return;
	}
	const char			  *name	 = brush.spawnArgs.GetString( "def_chunks" );
	const idDeclEntityDef *media = *name ? gameLocal.FindEntityDef( name, false ) : NULL;
	if ( !media || media->IsImplicit( ) ) {
		return;
	}
	// Reuse the bounds and media event. Outcast derives its piece count
	// from the diagonal on each client, independent of the Academy byte.
	debris_t debris	 = { };
	debris.material	 = chunkMaterial_t::None;
	debris.explosion = noExplosion;
	debris.bounds	 = brush.GetPhysics( )->GetAbsBounds( );
	SendChunks( brush, media, debris );
}

void jkx::ReceiveBrushChunks( const idBitMsg &msg ) {
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !gameLocal.isClient || !gameLocal.world || !local ||
		 ( gameLocal.GameVariant( ) != gameVariant_t::JK3MP && gameLocal.GameVariant( ) != gameVariant_t::JK2MP ) ||
		 msg.GetRemainingReadBits( ) != 288 || !gameLocal.GetNumInstances( ) || !gameLocal.GetInstance( 0 ) ) {
		return;
	}
	const int instance = msg.ReadByte( );
	if ( instance != local->GetInstance( ) || instance != gameLocal.GetInstance( 0 )->GetSpawnInstanceID( ) ) {
		return;
	}
	const int index = gameLocal.NetworkDeclIndex( DECL_ENTITYDEF, msg.ReadLong( ) );
	if ( index < 0 || index >= declManager->GetNumDecls( DECL_ENTITYDEF ) ) {
		return;
	}
	const idDeclEntityDef *media =
		static_cast<const idDeclEntityDef *>( declManager->DeclByIndex( DECL_ENTITYDEF, index ) );
	debris_t debris;
	debris.material	 = chunkMaterial_t( msg.ReadByte( ) );
	debris.count	 = msg.ReadByte( );
	const int flags	 = msg.ReadByte( );
	debris.explosion = flags & 3;
	debris.cargo	 = ( flags & 4 ) != 0;
	debris.scale	 = msg.ReadFloat( );
	if ( !media || media->IsImplicit( ) || debris.material > chunkMaterial_t::SnowyRock || flags > 7 ||
		 !( idMath::Fabs( debris.scale ) < MAX_WORLD_SIZE ) ) {
		return;
	}
	for ( int i = 0; i < 2; ++i ) {
		for ( int j = 0; j < 3; ++j ) {
			const float value = msg.ReadFloat( );
			if ( !( idMath::Fabs( value ) <= MAX_WORLD_COORD ) ) {
				return;
			}
			debris.bounds[ i ][ j ] = value;
		}
	}
	for ( int i = 0; i < 3; ++i ) {
		if ( debris.bounds[ 0 ][ i ] > debris.bounds[ 1 ][ i ] ) {
			return;
		}
	}
	PresentDebris( media->dict, debris );
}

jkxBrushChunk::~jkxBrushChunk( ) {
	FreeEntityDef( );
	if ( scaled ) {
		renderModelManager->FreeModel( scaled );
	}
}

void jkxBrushChunk::Launch( const idRenderModel &model, float scale, const idVec3 &position, const idVec3 &velocity,
							const idDict &media, const char *bounce, idRandom &random ) {
	// Q4's render axes must stay orthonormal. Scale a private copy of
	// each static chunk once, leaving the cached asset untouched.
	scaled = renderModelManager->AllocModel( );
	// Keep a resolvable source name for inherited client model saves.
	// These short-lived visuals expire on the first update after a load.
	scaled->InitEmpty( model.Name( ) );
	for ( int i = 0; i < model.NumBaseSurfaces( ); ++i ) {
		const modelSurface_t *part = model.Surface( i );
		if ( !part || !part->geometry || !part->shader ) {
			continue;
		}
		const srfTriangles_t &source = *part->geometry;
		srfTriangles_t		 &copy	 = *scaled->AllocSurfaceTriangles( source.numVerts, source.numIndexes );
		copy.numVerts				 = source.numVerts;
		copy.numIndexes				 = source.numIndexes;
		copy.bounds.Clear( );
		for ( int v = 0; v < source.numVerts; ++v ) {
			copy.verts[ v ] = source.verts[ v ];
			copy.verts[ v ].xyz *= scale;
			copy.bounds.AddPoint( copy.verts[ v ].xyz );
		}
		memcpy( copy.indexes, source.indexes, copy.numIndexes * sizeof( copy.indexes[ 0 ] ) );
		modelSurface_t surface = { };
		surface.id			   = part->id;
		surface.geometry	   = &copy;
		surface.shader		   = part->shader;
		scaled->AddSurface( surface );
	}
	if ( !scaled->NumBaseSurfaces( ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	scaled->FinishSurfaces( );
	renderEntity.hModel	  = scaled;
	renderEntity.bounds	  = scaled->Bounds( &renderEntity );
	StartFlight( position, velocity, 1300 + int( random.RandomFloat( ) * 900 ) );
	for ( int i = 0; i < 3; ++i ) {
		angles[ i ] = random.RandomFloat( ) * 360.0f;
	}
	spin.pitch = random.CRandomFloat( );
	spin.yaw   = random.CRandomFloat( );
	spin.roll  = 0;
	spin *= random.RandomFloat( ) * 600.0f + 200.0f;
	worldAxis	 = angles.ToMat3( );
	bounceFactor = 0.2f + random.RandomFloat( ) * 0.2f;
	if ( bounce ) {
		sounds[ 0 ] = ChunkSound( media, va( "%s1", bounce ) );
		sounds[ 1 ] = ChunkSound( media, va( "%s2", bounce ) );
	}
	visual.SetSeed( random.RandomInt( ) );
	Present( );
}

void jkxBrushChunk::StartFlight( const idVec3 &position, const idVec3 &velocity, int duration ) {
	renderEntity.noShadow = true;
	arena				  = gameLocal.GetLocalPlayer( )->GetInstance( );
	startTime			  = gameLocal.time;
	timeBase			  = startTime;
	endTime				  = startTime + duration;
	PostEventMS( &EV_Remove, endTime - startTime );
	origin		  = position;
	worldOrigin	  = position;
	worldVelocity = velocity;
}

void jkxBrushChunk::ThrowJK2MP( const idRenderModel &model, const idVec3 &position, const idVec3 &velocity,
								const idSoundShader *bounce, idRandom &random ) {
	// CG_ThrowChunk uses an unscaled mesh. Even its angles use TR_GRAVITY.
	outcastDebris = true;
	SetModel( model.Name( ) );
	StartFlight( position, velocity, 5000 + int( random.RandomFloat( ) * 3000 ) );
	angles.Set( 20, 180, 20 );
	spin		 = idAngles( velocity );
	worldAxis	 = mat3_identity;
	bounceFactor = 0.3f;
	sounds[ 0 ]	 = bounce;
	Present( );
}

void jkxBrushChunk::BounceSound( const idVec3 &position ) {
	// A fragment may make one sound at most. A silent bounce can
	// also retire the cue so settling piles don't keep rattling.
	if ( visual.RandomInt( 2 ) ) {
		PlayChunkSound( sounds[ visual.RandomInt( 2 ) ], position );
	} else if ( !visual.RandomInt( 2 ) ) {
		return;
	}
	sounds[ 0 ] = NULL;
	sounds[ 1 ] = NULL;
}

void jkxBrushChunk::Think( ) {
	idPlayer *local = gameLocal.GetLocalPlayer( );
	const int now	= gameLocal.time;
	if ( !local || local->GetInstance( ) != arena || now < startTime || now >= endTime ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	renderEntity.shaderParms[ SHADERPARM_ALPHA ] =
		jkx::FragmentAlpha( gameLocal.isMultiplayer, settled, endTime - now ) / 255.0f;
	if ( settled && !gameLocal.isMultiplayer ) {
		// A vanishing support releases a stationary piece from rest.
		trace_t floor;
		gameLocal.TracePoint( local, floor, worldOrigin, worldOrigin - idVec3( 0, 0, 1 ), CONTENTS_SOLID, NULL );
		if ( floor.fraction == 1.0f ) {
			settled = false;
			worldVelocity.Zero( );
			timeBase = now;
		}
	}
	if ( !settled && now > timeBase ) {
		const float elapsed = MS2SEC( now - timeBase );
		const idVec3 gravity =
			gameLocal.isMultiplayer ? idVec3( 0, 0, -jkx::objectGravityMP ) : gameLocal.GetCurrentGravity( this );
		const idVec3 to = origin + elapsed * worldVelocity + jkx::GravityOffset( gravity, elapsed );
		trace_t trace;
		gameLocal.TracePoint( local, trace, worldOrigin, to, CONTENTS_SOLID, NULL );
		worldOrigin = trace.endpos;
		if ( trace.fraction == 1.0f ) {
			const float age			= MS2SEC( now - startTime );
			idAngles	orientation = angles + spin * age;
			if ( outcastDebris ) {
				orientation.roll += jkx::GravityOffset( -jkx::objectGravityMP, age );
			}
			worldAxis = orientation.ToMat3( );
		} else if ( jkx::NoDrop( *local, worldOrigin ) ) {
			PostEventMS( &EV_Remove, 0 );
			return;
		} else {
			if ( outcastDebris ) {
				// Unlike material chunks, debrissound plays on each contact,
				// at the trajectory base before the reflection updates it.
				PlayChunkSound( sounds[ 0 ], origin );
			} else {
				BounceSound( worldOrigin );
			}
			const int previous = Max( timeBase, gameLocal.previousTime );
			const int hit	   = previous + int( ( now - previous ) * trace.fraction );
			worldVelocity	   = jkx::GravityDelta( worldVelocity, gravity, MS2SEC( hit - timeBase ) );
			worldVelocity = jkx::BounceItem( worldVelocity, trace.c.normal, bounceFactor );
			settled		  = ( trace.c.normal.z > 0 && worldVelocity.z < 40.0f ) || trace.c.normal == vec3_zero;
			origin		  = worldOrigin;
			timeBase	  = now;
		}
	}
	Present( );
}
