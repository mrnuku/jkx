// Copyright (C) 2026 JKX
#include "ItemMotion.h"
#include "ObjectMotion.h"
#include "../common/movement/TrajectoryGravity.h"
#include "../movement/Trajectory.h"
#include "../sp/ItemFlight.h"

static bool MovingDrop( const idItem &item ) {
	// Force can also move rack goods, map pickups and corpse keys. Preserve
	// their pickup identity instead of marking them as weapon drops.
	return ( item.spawnArgs.GetBool( "dropped" ) ||
			 ( !gameLocal.isMultiplayer && item.spawnArgs.GetBool( "itemThrown" ) ) ) &&
		   item.GetGameTitle( ) != jkx::TITLE_UNSET;
}

static bool RigidDropSP( const idItem &item ) {
	return !gameLocal.isMultiplayer && item.GetGameTitle( ) != jkx::TITLE_UNSET &&
		   item.spawnArgs.GetBool( "dropped" ) && item.IsType( idMoveableItem::Type );
}

void jkx::WakeDropSP( idItem &item ) {
	if ( !item.IsHidden( ) && !item.GetBindMaster( ) && item.GetPhysics( )->IsAtRest( ) && MovingDrop( item ) &&
		 gameLocal.GetCurrentGravityInfoIndex( &item ) < 0 ) {
		// Schedule a single evaluation. Activate() on the body itself would
		// clear the resting flag before RunItem could issue the zero-G drift.
		item.BecomeActive( TH_PHYSICS );
	}
}

static const idDict *DropRecordSP( const idItem &item ) {
	const idDict &args = item.spawnArgs;
	const jkx::gameVariant_t variant = jkx::GameVariant( item.GetGameTitle( ), false );
	const char *source = args.GetString( "source_classname", args.GetString( "source_class", args.GetString( "classname" ) ) );
	if ( const idDict *record = jkx::FindItemSP( variant, source ) ) {
		return record;
	}
	if ( jkx::GoodieKey( args ) || *jkx::SecurityKeyName( args ) ) {
		return jkx::FindItemForInventorySP( variant, jkx::GoodieKey( args ) ? "INV_GOODIE_KEY" : "INV_SECURITY_KEY" );
	}
	const char *weapon = args.GetString( "inv_weapon" );
	if ( *weapon ) {
		return jkx::FindItemForWeaponSP( variant, jkxWeaponFire::FromDefinition( weapon ) );
	}
	const idKeyValue *ammo = args.MatchPrefix( "inv_ammo_" );
	return ammo ? jkx::FindItemForAmmoSP( variant, ammo->GetKey( ).c_str( ) + 4 ) : NULL;
}

static bool DropBounds( const idItem &item, idBounds &bounds ) {
	if ( !MovingDrop( item ) ) {
		return false;
	}
	if ( gameLocal.isMultiplayer ) {
		bounds = idBounds( vec3_origin ).Expand( jkx::DROP_ITEM_RADIUS );
		return true;
	}
	// LaunchItem uses the axis-aligned items.dat box for touching a drop.
	// Standalone conversions can carry explicit dimensions without the bank.
	const idDict *record = DropRecordSP( item );
	if ( !record || !record->GetVector( "source_min", "", bounds[ 0 ] ) ||
		 !record->GetVector( "source_max", "", bounds[ 1 ] ) ) {
		if ( !item.spawnArgs.GetVector( "mins", "", bounds[ 0 ] ) ||
			 !item.spawnArgs.GetVector( "maxs", "", bounds[ 1 ] ) ) {
			bounds.Zero( );
		}
	}
	if ( bounds[ 0 ] == vec3_origin && bounds[ 1 ] == vec3_origin ) {
		bounds = idBounds( vec3_origin ).Expand( jkx::DROP_ITEM_RADIUS );
	}
	return true;
}

// Keep the contact hull in model space. The native body rotates it with
// the visible drop, independently of the generous upright pickup trigger.
static bool ItemModelHullSP( idItem &item, idTraceModel &hull ) {
	const renderEntity_t *render = item.GetRenderEntity( );
	if ( !render->hModel || render->hModel->IsDefaultModel( ) ) {
		return false;
	}
	const idBounds bounds = render->hModel->Bounds( NULL );
	const idVec3 size = bounds.Size( );
	if ( bounds.IsCleared( ) || bounds.GetVolume( ) <= 0.0f || size.Length( ) > 1024.0f ) {
		return false;
	}
	// The native sweep adds this clearance back at contact.
	const float inset = Min( CM_CLIP_EPSILON, Min( size.x, Min( size.y, size.z ) ) * 0.25f );
	hull.SetupBox( bounds.Expand( -inset ) );
	return true;
}

// Savegames store both the pickup trigger and the physical trace. Repair
// only the obsolete trigger-sized cube or a key pinned to a corpse. Other
// authored clip models and correctly settled bodies retain their saved state.
static void RestoreDropHullSP( idItem &item, idClipModel *trigger ) {
	idDict &args = item.spawnArgs;
	if ( gameLocal.isMultiplayer || item.GetGameTitle( ) == jkx::TITLE_UNSET || item.IsHidden( ) ||
		 !trigger || !trigger->IsEnabled( ) || item.GetBindMaster( ) || *args.GetString( "itemclipmodel" ) ) {
		return;
	}
	idPhysics *body = item.GetPhysics( );
	idClipModel *clip = body->GetClipModel( );
	const bool pinned = args.FindKey( "corpse_key" ) && args.GetBool( "nodrop" ) && !args.GetBool( "dropped" );
	if ( !clip || !clip->IsEnabled( ) || !clip->IsTraceModel( ) ) {
		return;
	}
	if ( !pinned ) {
		const idBounds fallback = idBounds( vec3_origin ).Expand( jkx::DROP_ITEM_RADIUS );
		if ( !args.GetBool( "dropped" ) || trigger->GetBounds( ) != fallback ||
			 args.GetVector( "mins" ) != fallback[ 0 ] || args.GetVector( "maxs" ) != fallback[ 1 ] ) {
			return;
		}
		idTraceModel previous( fallback );
		previous.Rotate( args.GetMatrix( "rotation" ).Transpose( ) );
		if ( !previous.bounds.Compare( clip->GetBounds( ), 0.001f ) ) {
			return;
		}
	}
	idTraceModel hull;
	if ( !ItemModelHullSP( item, hull ) ) {
		return;
	}
	idClipModel *replacement = new idClipModel( hull );
	const idVec3 origin = body->GetOrigin( );
	const idMat3 axis = body->GetAxis( );
	if ( gameLocal.Contents( &item, origin, replacement, axis, body->GetClipMask( ), &item ) ) {
		delete replacement;
		return;
	}
	// Recomputing rigid-body mass properties clears momentum.
	const idVec3 linear = body->GetLinearVelocity( );
	const idVec3 angular = body->GetAngularVelocity( );
	replacement->SetContents( clip->GetContents( ) );
	replacement->SetOwner( clip->GetOwner( ) );
	body->SetClipModel( replacement, idMath::ClampFloat( 0.001f, 1000.0f, args.GetFloat( "density", "0.5" ) ) );
	if ( pinned ) {
		args.Delete( "nodrop" );
		args.SetBool( "dropped", true );
		body->SetAxis( axis );
		body->SetClipMask( MASK_SOLID | CONTENTS_PLAYERCLIP );
	} else {
		body->SetAngularVelocity( angular );
	}
	body->SetLinearVelocity( linear );
	idBounds touch;
	if ( DropBounds( item, touch ) && touch != trigger->GetBounds( ) ) {
		trigger->LoadModel( idTraceModel( touch ), NULL );
		trigger->Link( &item, 0, origin, mat3_identity );
	}
}

bool jkx::NoDrop( idEntity &item, const idVec3 &contact ) {
	idClipModel *volumes[ MAX_GENTITIES ];
	const int count = gameLocal.ClipModelsTouchingBounds( &item, idBounds( contact ), CONTENTS_TRIGGER, volumes,
														   MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		const idClipModel *volume = volumes[ i ];
		const idEntity *owner = volume->GetEntity( );
		if ( !owner || !owner->spawnArgs.GetBool( "jkx_noDropVolume" ) || volume->IsRenderModel( ) ) {
			continue;
		}
		idCollisionModel *model = volume->GetCollisionModel( );
		// G_RunItem tests point contents at the collision origin, not the
		// pickup hull or the bounding box of a slanted no-drop brush.
		if ( model && gameLocal.ContentsModel( &item, contact, NULL, mat3_identity, -1, model,
											   volume->GetOrigin( ), volume->GetAxis( ) ) ) {
			return true;
		}
	}
	return false;
}

static bool DropSupported( idItem &item ) {
	idPhysics *body = item.GetPhysics( );
	const idVec3 start = body->GetOrigin( );
	trace_t support;
	// Allow the one-unit clearance used by the MP floor snap, including
	// truncation towards zero on floors below world zero.
	gameLocal.Translation( &item, support, start, start - idVec3( 0, 0, gameLocal.isMultiplayer ? 2.0f : 1.0f ),
						   body->GetClipModel( ), body->GetAxis( ), body->GetClipMask( ), &item );
	return support.fraction < 1.0f && support.c.normal.z > 0.0f;
}

void idItem::RunItem( ) {
	if ( !pickedUp && spawnArgs.FindKey( "corpse_key" ) && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
		idEntityPtr<idEntity> carrier;
		carrier.SetSpawnId( spawnArgs.GetInt( "corpse_key" ) );
		idEntity *body = carrier.GetEntity( );
		// The body reserves this key for the player, but its bounds center
		// is not physical support. RunItem moves the key and its trigger.
		if ( !body || body->IsHidden( ) || body->health > 0 ) {
			spawnArgs.Delete( "corpse_key" );
			BecomeInactive( TH_THINK );
		}
	}
	if ( !MovingDrop( *this ) || pickedUp ) {
		RunPhysics( );
		return;
	}

	idPhysics *body = GetPhysics( );
	const idVec3 oldGravity = body->GetGravity( );
	// Campaign G_RunItem samples the current gravity even after launch.
	// Leave arena drops on DEFAULT_GRAVITY and keep local gravity volumes.
	if ( !gameLocal.isMultiplayer ) {
		const idVec3 currentGravity = gameLocal.GetCurrentGravity( this );
		if ( body->GetGravity( ) != currentGravity ) {
			body->SetGravity( currentGravity );
		}
	}
	const idVec3 gravity = body->GetGravity( );
	const bool weightless = !gameLocal.isMultiplayer && gravity == vec3_origin;
	if ( body->IsAtRest( ) ) {
		if ( !gameLocal.isMultiplayer ) {
			spawnArgs.Delete( "itemFlightTime" );
		}
		if ( weightless ) {
			// In SP, losing gravity gives a resting pickup a small drift.
			idVec3 drift;
			drift.x = gameLocal.random.CRandomFloat( ) * 40.0f;
			drift.y = gameLocal.random.CRandomFloat( ) * 40.0f;
			drift.z = gameLocal.random.RandomFloat( ) * 20.0f;
			body->SetLinearVelocity( drift );
			return;
		}
		if ( DropSupported( *this ) ) {
			return;
		}
		body->Activate( );
	}

	const idVec3 start = body->GetOrigin( );
	idVec3		 incoming  = body->GetLinearVelocity( );
	const idMat3 axis = body->GetAxis( );
	const int	 frame	   = gameLocal.time - gameLocal.previousTime;
	idVec3		 sweepBias = vec3_origin;
	const bool rigid = RigidDropSP( *this );
	if ( !gameLocal.isMultiplayer && !rigid && frame > 0 ) {
		if ( GetBindMaster( ) || gameLocal.GetCurrentGravityInfoIndex( this ) >= 0 ||
			 gameLocal.LiquidContentsAtPoint( start, this ) ) {
			// Native local fields and buoyancy interrupt the free-flight segment.
			spawnArgs.Delete( "itemFlightTime" );
		} else {
			// The body already saves its position, velocity and previous gravity.
			// Only the segment epoch is needed to resample both from Raven's base.
			int epoch;
			if ( !spawnArgs.GetInt( "itemFlightTime", "0", epoch ) || epoch > gameLocal.previousTime ) {
				epoch = gameLocal.previousTime;
				spawnArgs.SetInt( "itemFlightTime", epoch );
			}
			const float	 age	= MS2SEC( gameLocal.previousTime - epoch );
			const idVec3 change = gravity - oldGravity;
			incoming			= jkx::GravityDelta( incoming, change, age );
			sweepBias			= jkx::ItemSweepBiasSP( gravity, change, age, MS2SEC( frame ) );
			if ( sweepBias != vec3_origin || change != vec3_origin ) {
				body->SetLinearVelocity( incoming + sweepBias );
			}
		}
	}
	// Capture the first native collision only for this step. Resolve it
	// after Evaluate has finished writing the particle or rigid body state.
	trace_t contact;
	contact.fraction = 1.0f;
	itemContact = &contact;
	RunPhysics( );
	itemContact = NULL;
	if ( contact.fraction >= 1.0f ) {
		if ( sweepBias != vec3_origin && !body->IsAtRest( ) ) {
			// The correction was only for the sweep, never for the next impulse.
			body->SetLinearVelocity( body->GetLinearVelocity( ) - sweepBias );
		}
		if ( weightless ) {
			body->SetLinearVelocity( body->GetLinearVelocity( ) * 0.975f );
			spawnArgs.Delete( "itemFlightTime" );
		}
		return;
	}

	const bool noDrop = !gameLocal.isClient && jkx::NoDrop( *this, contact.endpos );
	if ( rigid && !noDrop ) {
		// The body has already resolved impact, torque, friction and rest.
		// Keep checking support on movers even after the body goes to sleep.
		if ( contact.c.entityNum != ENTITYNUM_WORLD ) {
			BecomeActive( TH_THINK );
		}
		return;
	}
	const bool embedded = !gameLocal.isMultiplayer && contact.fraction <= 0.0f &&
		gameLocal.Contents( this, start, body->GetClipModel( ), axis, body->GetClipMask( ), this );
	const int elapsed = static_cast<int>( ( gameLocal.time - gameLocal.previousTime ) * contact.fraction );
	const idVec3 velocity = jkx::GravityDelta( incoming, gravity, MS2SEC( elapsed ) );
	const bool	 mapItem  = !gameLocal.isMultiplayer && !spawnArgs.GetBool( "dropped" );
	const idVec3 outgoing =
		jkx::BounceItem( velocity, contact.c.normal, spawnArgs.GetFloat( "physicsBounce", mapItem ? "0.5" : "0" ) );
	switch ( jkx::ItemContact( gameLocal.isMultiplayer, noDrop, embedded, contact.c.normal.z, outgoing.z ) ) {
	case jkx::itemContact_t::Remove:
		trigger->SetContents( 0 );
		if ( IsType( rvItemCTFFlag::Type ) ) {
			const int team = static_cast<rvItemCTFFlag *>( this )->GetFlagTeam( );
			rvItemCTFFlag::ResetFlag( team == TEAM_MARINE ? POWERUP_CTF_MARINEFLAG : POWERUP_CTF_STROGGFLAG );
		} else {
			PostEventMS( &EV_Remove, 0 );
		}
		return;
	case jkx::itemContact_t::Embedded:
		body->SetLinearVelocity(
			jkx::GravityDelta( incoming, gravity, MS2SEC( gameLocal.time - gameLocal.previousTime ) ) );
		return;
	case jkx::itemContact_t::Settle:
		if ( !gameLocal.isMultiplayer ) {
			spawnArgs.Delete( "itemFlightTime" );
		}
		SetOrigin( jkx::RestItem( contact.endpos, gameLocal.isMultiplayer ) );
		if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.GetBool( "saberDrop" ) ) {
			// OpenJK keeps the hilt pitch when aligning the pickup to the floor.
			const float	   pitch = jkx::SaberItemPitchJK3( spawnArgs.GetBool( "boltToWrist" ) );
			const idAngles facing( pitch, body->GetAxis( ).ToAngles( ).yaw, 0 );
			SetAxis( jkx::PitchRollForSlope( contact.c.normal, facing, true ).ToMat3( ) );
		}
		body->PutToRest( );
		// A mover can leave a resting pickup unsupported without touching it again.
		if ( contact.c.entityNum != ENTITYNUM_WORLD ) {
			BecomeActive( TH_THINK );
		}
		break;
	case jkx::itemContact_t::Bounce:
		if ( !gameLocal.isMultiplayer ) {
			spawnArgs.SetInt( "itemFlightTime", gameLocal.time );
		}
		SetOrigin( contact.endpos + contact.c.normal );
		body->SetAngularVelocity( vec3_origin );
		body->SetLinearVelocity( outgoing );
		break;
	}
}
