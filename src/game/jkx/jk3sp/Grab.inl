// Copyright (C) 2026 JKX
// Academy g_svcmds.cpp. Keep both ends in saved entity state and validate
// spawn generations so a replacement NPC never inherits a released hand.
namespace jkx {
static idActor *GrabActor( const idActor &actor, const char *key ) {
	idEntityPtr<idEntity> ref;
	int id;
	if ( !actor.spawnArgs.GetInt( key, "0", id ) || !ref.SetSpawnId( id ) ) {
		return NULL;
	}
	idEntity *entity = ref.GetEntity( );
	return entity && entity->IsType( idActor::Type ) ? static_cast<idActor *>( entity ) : NULL;
}

bool HoldingClient( const idActor &holder ) {
	const idActor *target = GrabActor( holder, "heldClient" );
	return target && GrabActor( *target, "heldByClient" ) == &holder;
}

// Raven's heldClient->owner excludes the grabber from collision. Death can
// replace the living hull with an articulated figure while still held.
static void SetGrabOwner( idActor &target, idActor &holder, bool held ) {
	idPhysics *physics = target.GetPhysics( );
	for ( int i = 0; physics && i < physics->GetNumClipModels( ); ++i ) {
		idClipModel *clip = physics->GetClipModel( i );
		if ( clip && clip->GetOwner( ) == ( held ? NULL : &holder ) ) {
			clip->SetOwner( held ? &holder : NULL );
		}
	}
}

static bool ReleaseEntity( idActor &holder ) {
	idActor *target = GrabActor( holder, "heldClient" );
	holder.spawnArgs.Delete( "heldClient" );
	if ( !target || GrabActor( *target, "heldByClient" ) != &holder ) {
		return false;
	}
	target->spawnArgs.Delete( "heldByClient" );
	SetGrabOwner( *target, holder, false );
	return true;
}

static void ClearGrab( idActor &actor ) {
	if ( actor.spawnArgs.FindKey( "heldClient" ) ) {
		ReleaseEntity( actor );
	}
	idActor *holder = GrabActor( actor, "heldByClient" );
	if ( holder && GrabActor( *holder, "heldClient" ) == &actor ) {
		// A derived class may already have destroyed its physics object.
		holder->spawnArgs.Delete( "heldClient" );
	}
}

void Grab_f( const idCmdArgs &args ) {
	idPlayer *holder = gameLocal.GetLocalPlayer( );
	if ( !holder || gameLocal.isMultiplayer || holder->GetGameTitle( ) != GAME_JK3 || holder->health <= 0 ) {
		return;
	}
	const char *name = args.Argv( 1 );
	if ( !name[ 0 ] ) {
		if ( !ReleaseEntity( *holder ) ) {
			gameLocal.Printf( "grab <NPC_targetname>\n" );
		}
		return;
	}
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( !entity || idStr::Icmp( name, entity->spawnArgs.GetString( "source_targetname", entity->GetName( ) ) ) ) {
			continue;
		}
		if ( entity != holder && entity->IsType( idActor::Type ) ) {
			ReleaseEntity( *holder );
			holder->spawnArgs.SetInt( "heldClient", gameLocal.GetSpawnId( entity ) );
			entity->spawnArgs.SetInt( "heldByClient", gameLocal.GetSpawnId( holder ) );
			SetGrabOwner( *static_cast<idActor *>( entity ), *holder, true );
		}
		return;
	}
}

static bool DragPoint( idActor &actor, const char *joint, idVec3 &point ) {
	const jointHandle_t handle = actor.GetAnimator( )->GetJointHandle( joint );
	idMat3 axis;
	return handle != INVALID_JOINT && actor.GetJointWorldTransform( handle, gameLocal.time, point, axis );
}

// G_RagDoll checks the grab distance before letting a held body skip
// the death animation. The living hull is still installed at this point.
static idActor *DeathHolder( idActor &target ) {
	idActor *holder = GrabActor( target, "heldByClient" );
	if ( !holder || GrabActor( *holder, "heldClient" ) != &target ) {
		return NULL;
	}
	idVec3 hand;
	idVec3 torso;
	if ( holder->health <= 0 || holder->GetGameTitle( ) != GAME_JK3 ||
		 ( DragPoint( *holder, "rhand", hand ) && DragPoint( target, "thoracic", torso ) &&
		   BodyDragAction( ( hand - torso ).Length( ) ) == DRAG_RELEASE ) ) {
		ReleaseEntity( *holder );
		return NULL;
	}
	return holder;
}

static void BodyDragUpdate( idActor &holder ) {
	idActor *target = GrabActor( holder, "heldClient" );
	if ( holder.health <= 0 || holder.GetGameTitle( ) != GAME_JK3 || !target ||
		 GrabActor( *target, "heldByClient" ) != &holder ) {
		ReleaseEntity( holder );
		return;
	}
	// Raven disabled PM_IKUpdate for ragdolls. Only G_RagDoll drives the
	// hand of a dead humanoid, never a living actor's pose or facing.
	if ( target->health > 0 || !target->GetPhysics( )->IsType( idPhysics_AF::Type ) ) {
		return;
	}
	SetGrabOwner( *target, holder, true );
	idPhysics_AF *physics = static_cast<idPhysics_AF *>( target->GetPhysics( ) );
	idAFBody *arm = physics->GetBody( "right_forearm" );
	idVec3 hand;
	idVec3 torso;
	idVec3 wrist;
	if ( !arm || !physics->GetBody( "torso" ) || !DragPoint( holder, "rhand", hand ) ||
		 !DragPoint( *target, "thoracic", torso ) || !DragPoint( *target, "rhand", wrist ) ) {
		return;
	}
	idVec3 direction = hand - torso;
	const bodyDragAction_t action = BodyDragAction( direction.Length( ) );
	if ( action == DRAG_RELEASE ) {
		ReleaseEntity( holder );
		return;
	}
	if ( action == DRAG_PULL ) {
		direction.Normalize( );
		direction *= 256.0f;
		direction.z = physics->GetLinearVelocity( ).z;
		physics->SetLinearVelocity( direction );
	}
	// The native AF forearm includes the hand. Apply the hand goal to that
	// body rather than overriding the animator or binding the whole corpse.
	if ( ( hand - wrist ).LengthSqr( ) >= 9.0f && gameLocal.GetMSec( ) > 0 ) {
		const int id = physics->GetBodyId( arm );
		idForce_Drag drag;
		drag.Init( g_dragDamping.GetFloat( ) );
		drag.SetPhysics( physics, id, ( wrist - physics->GetOrigin( id ) ) * physics->GetAxis( id ).Transpose( ) );
		drag.SetDragPosition( hand );
		drag.Evaluate( gameLocal.time );
	}
}
} // namespace jkx
