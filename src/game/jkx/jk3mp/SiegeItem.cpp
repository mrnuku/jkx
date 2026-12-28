#include "../../Game_local.h"
#include "../entity/ItemMotion.h"
#include "../mp/Player.h"
#include "../weapon/SaberBlade.h"
#include "BrushDamage.h"
#include "FallerMotion.h"
#include "SiegeItem.h"
#include "SiegeItemPolicy.h"

CLASS_DECLARATION( idEntity, jkxSiegeItem )
EVENT( EV_Activate, jkxSiegeItem::Event_Use )
EVENT( EV_Touch, jkxSiegeItem::Event_Touch )
END_CLASS

jkxSiegeItem::~jkxSiegeItem( ) {
	RemoveOwner( );
}

void jkxSiegeItem::Spawn( ) {
	home = GetPhysics( )->GetOrigin( );
	velocity.Zero( );
	health				= spawnArgs.GetInt( "health" );
	fl.takedamage		= health > 0;
	fl.neverDormant		= true;
	const bool offRadar = ( spawnArgs.GetInt( "q3_spawnflags" ) & 8 ) != 0;
	radar				= !offRadar && !spawnArgs.GetBool( "noradar" );
	if ( !jkx::SiegeJK3MP( ) || ( !offRadar && *spawnArgs.GetString( "source_targetname" ) ) ) {
		Hide( );
	}
	SetContents( );
	nextStep = gameLocal.time + 50;
	BecomeActive( TH_THINK );
}

void jkxSiegeItem::SetContents( ) {
	const bool touch = spawnArgs.GetBool( "canpickup", "1" ) || !fl.takedamage;
	GetPhysics( )->SetClipMask( touch ? MASK_SOLID : MASK_PLAYERSOLID );
	GetPhysics( )->SetContents(
		IsHidden( ) || carrier.GetSpawnId( ) || finished ? 0 : ( touch ? CONTENTS_TRIGGER : CONTENTS_SOLID ) );
}

void jkxSiegeItem::Fire( const char *key ) {
	const char *target = spawnArgs.GetString( key );
	if ( *target ) {
		ActivateNamedTargets( target, GetName( ), this );
	}
}

void jkxSiegeItem::Event_Use( idEntity *activator ) {
	if ( gameLocal.isClient || finished || !jkx::SiegeJK3MP( ) ) {
		return;
	}
	radar = true;
	if ( carrier.GetEntity( ) || ( ( spawnArgs.GetInt( "q3_spawnflags" ) & 8 ) && !IsHidden( ) ) ) {
		return;
	}
	Show( );
	SetContents( );
	nextStep		   = gameLocal.time + 50;
	const char *anchor = spawnArgs.GetString( "paintarget" );
	if ( !*anchor ) {
		return;
	}
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent != this && ent->GetInstance( ) == GetInstance( ) &&
			 !idStr::Icmp( anchor, ent->spawnArgs.GetString( "source_targetname" ) ) ) {
			idVec3 point = ent->GetPhysics( )->GetOrigin( );
			if ( !DropClear( point ) ) {
				point.z += 30;
				if ( !DropClear( point ) ) {
					const idVec3 forward = ent->IsType( idPlayer::Type )
											   ? static_cast<idPlayer *>( ent )->viewAngles.ToForward( )
											   : ent->GetPhysics( )->GetAxis( )[ 0 ];
					point -= forward * 30.0f;
					if ( !DropClear( point ) ) {
						return;
					}
				}
			}
			SetOrigin( point );
			return;
		}
	}
}

void jkxSiegeItem::Event_Touch( idEntity *other, trace_t *trace ) {
	if ( gameLocal.isClient || IsHidden( ) || finished || releasing || !other ||
		 !other->IsType( jkxMultiplayerPlayer::Type ) || other->GetInstance( ) != GetInstance( ) ||
		 !spawnArgs.GetBool( "canpickup", "1" ) || !jkx::SiegeJK3MP( ) ) {
		return;
	}
	jkxMultiplayerPlayer &player = *static_cast<jkxMultiplayerPlayer *>( other );
	const mpGameState_t	  state =
		gameLocal.mpGame.GetGameState( ) ? gameLocal.mpGame.GetGameState( )->GetMPGameState( ) : INACTIVE;
	if ( !jkx::SiegePickup( player.health, player.spectating, carrier.GetSpawnId( ) || player.HoldingObjectiveJK3MP( ),
							player.team + 1, spawnArgs.GetInt( "teamnotouch" ),
							state == GAMEON || state == SUDDENDEATH ) ) {
		return;
	}
	carrier = &player;
	player.SetObjectiveJK3MP( this );
	returnAt = 0;
	flashing = true;
	SetContents( );
	if ( *spawnArgs.GetString( "snd_pickup" ) ) {
		StartSound( "snd_pickup", SND_CHANNEL_ANY, 0, true, NULL );
	}
	if ( jkx::SiegePickupTarget( spawnArgs.GetBool( "pickuponlyonce", "1" ), pickedUp ) ) {
		pickedUp = true;
		Fire( "source_target2" );
	}
}

void jkxSiegeItem::RemoveOwner( ) {
	idPlayer *player = carrier.GetEntity( );
	carrier			 = NULL;
	if ( gameLocal.isServer && player && player->IsType( jkxMultiplayerPlayer::Type ) ) {
		jkxMultiplayerPlayer &owner = *static_cast<jkxMultiplayerPlayer *>( player );
		if ( owner.HoldingObjectiveJK3MP( ) == this ) {
			owner.SetObjectiveJK3MP( NULL );
		}
	}
}

bool jkxSiegeItem::DropClear( const idVec3 &pos ) {
	return !gameLocal.Contents( this, pos, GetPhysics( )->GetClipModel( ), GetPhysics( )->GetAxis( ),
								GetPhysics( )->GetClipMask( ), this );
}

void jkxSiegeItem::Release( bool death ) {
	if ( gameLocal.isClient || !carrier.GetSpawnId( ) || finished || releasing ) {
		return;
	}
	releasing = true;
	if ( death ) {
		if ( carrier.GetEntity( ) ) {
			// The immediate death hook precedes the next 50 ms item think.
			SetOrigin( jkx::OutcastActorOrigin( *carrier.GetEntity( ) ) );
		}
		idEntityPtr<idEntity> self( this );
		Fire( "source_target6" );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	idPlayer *player = carrier.GetEntity( );
	if ( !finished && death && player && !jkx::NoDrop( *this, jkx::OutcastActorOrigin( *player ) ) ) {
		// OpenJK retries above the body, then behind it when the victim died facing a wall.
		idVec3 pos = jkx::OutcastActorOrigin( *player );
		for ( int attempt = 0; attempt < 3; attempt++ ) {
			if ( DropClear( pos ) ) {
				SetOrigin( pos );
				velocity.x	= gameLocal.random.RandomInt( 161 ) - 80;
				velocity.y	= gameLocal.random.RandomInt( 161 ) - 80;
				velocity.z	= 40 + gameLocal.random.RandomInt( 41 );
				gravityStep = 0;
				returnAt	= gameLocal.time + jkx::siegeReturnDelayMP;
				RemoveOwner( );
				SetContents( );
				releasing = false;
				return;
			}
			pos += attempt == 0 ? idVec3( 0, 0, 30 ) : player->viewAngles.ToForward( ) * -30.0f;
		}
	}
	releasing = false;
	if ( !finished ) {
		ReturnHome( );
	}
}

void jkxSiegeItem::ReturnHome( ) {
	// SiegeItemRespawnEffect fires target5 at the old location, even without
	// a visual effect. A target chain may destroy the objective immediately.
	releasing = true;
	idEntityPtr<idEntity> self( this );
	Fire( "source_target5" );
	if ( !self.GetEntity( ) || finished ) {
		return;
	}
	if ( *spawnArgs.GetString( "fx_respawn" ) ) {
		gameLocal.PlayEffect( spawnArgs, "fx_respawn", GetPhysics( )->GetOrigin( ), idVec3( 0, 0, 1 ).ToMat3( ), false,
							  vec3_origin, true );
		gameLocal.PlayEffect( spawnArgs, "fx_respawn", home, idVec3( 0, 0, 1 ).ToMat3( ), false, vec3_origin, true );
	}
	SetOrigin( home );
	RemoveOwner( );
	returnAt  = 0;
	flashing  = false;
	painUntil = 0;
	velocity.Zero( );
	gravityStep = 0;
	releasing	= false;
	SetContents( );
}

bool jkxSiegeItem::Deliver( jkxMultiplayerPlayer &player, const char *goal ) {
	if ( gameLocal.isClient || finished || releasing ||
		 !jkx::SiegeDelivery( carrier.GetEntity( ) == &player, player.team + 1, spawnArgs.GetInt( "teamnocomplete" ),
							  goal && *goal && !idStr::Icmp( goal, spawnArgs.GetString( "goaltarget" ) ) ) ) {
		return false;
	}
	Finish( "source_target3" );
	return true;
}

void jkxSiegeItem::Finish( const char *key ) {
	finished	  = true;
	fl.takedamage = false;
	RemoveOwner( );
	Hide( );
	SetContents( );
	PostEventMS( &EV_Remove, 0 );
	Fire( key );
}

void jkxSiegeItem::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
						   float damageScale, int location ) {
	if ( !gameLocal.isClient && fl.takedamage && !IsHidden( ) && !jkx::ProtectedBrush( *this, attacker ) ) {
		idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	}
}

bool jkxSiegeItem::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	flashing  = false;
	painUntil = gameLocal.time + 5000;
	return true;
}

void jkxSiegeItem::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !gameLocal.isClient && !finished ) {
		fl.takedamage = false;
		if ( *spawnArgs.GetString( "fx_death" ) ) {
			const bool alternate = *spawnArgs.GetString( "fx_death_1" ) && gameLocal.random.RandomInt( 2 );
			gameLocal.PlayEffect( spawnArgs, alternate ? "fx_death_1" : "fx_death", GetPhysics( )->GetOrigin( ),
								  idVec3( 0, 0, 1 ).ToMat3( ), false, vec3_origin, true );
		}
		Finish( "source_target4" );
	}
}

void jkxSiegeItem::MoveItem( ) {
	const idVec3   start  = GetPhysics( )->GetOrigin( );
	const idBounds bounds = GetPhysics( )->GetBounds( );
	const int	   mask	  = GetPhysics( )->GetClipMask( );
	trace_t		   tr;
	gameLocal.TraceBounds( this, tr, start, start - idVec3( 0, 0, 0.1f ), bounds, mask, this );
	if ( tr.fraction == 1.0f ) {
		gravityStep = Min( 512.0f, gravityStep + spawnArgs.GetFloat( "gravity", "3" ) );
		velocity.z -= gravityStep;
	} else {
		gravityStep = 0;
		if ( spawnArgs.GetBool( "canpickup", "1" ) && !DropClear( start ) ) {
			SetOrigin( start + idVec3( 0, 0, 1 ) );
			return;
		}
	}
	if ( velocity == vec3_origin ) {
		return;
	}
	// G_RunExPhys projects this step before mass attenuates the impact.
	const idVec3 end	 = start + velocity * 0.1f;
	const float	 damping = 1.0f - spawnArgs.GetFloat( "mass", "0.09" );
	velocity *= damping;
	const float speed = velocity.Length( );
	if ( speed < 1 && !gravityStep ) {
		velocity.Zero( );
		return;
	}
	gameLocal.TraceBounds( this, tr, start, end, bounds, mask, this );
	SetOrigin( tr.endpos );
	if ( tr.fraction < 1 ) {
		const idVec3 impulse = tr.c.normal * ( speed * spawnArgs.GetFloat( "bounce", "1.3" ) );
		velocity += impulse;
		if ( impulse.z > 0 ) {
			gravityStep = Max( 0.0f, gravityStep - impulse.z * damping );
		}
	}
}

void jkxSiegeItem::Think( ) {
	if ( !gameLocal.isClient && !IsHidden( ) && !finished && nextStep <= gameLocal.time ) {
		nextStep = gameLocal.time + 50;
		if ( spawnArgs.GetBool( "showhealth" ) ) {
			const int charged =
				jkx::SiegeItemCharge( health, spawnArgs.GetInt( "health" ), spawnArgs.GetInt( "health_chargeamt" ),
									  chargeAt, gameLocal.time );
			if ( health != charged ) {
				health	 = charged;
				chargeAt = gameLocal.time + spawnArgs.GetInt( "health_chargerate" );
			}
		}
		idEntityPtr<idEntity> self( this );
		if ( carrier.GetSpawnId( ) ) {
			idPlayer *player = carrier.GetEntity( );
			if ( !player || player->spectating || player->GetInstance( ) != GetInstance( ) || player->health < 1 ) {
				Release( player && !player->spectating && player->health < 1 );
			} else {
				SetOrigin( jkx::OutcastActorOrigin( *player ) );
			}
		} else if ( spawnArgs.GetBool( "usephysics", "1" ) ) {
			MoveItem( );
		}
		if ( !self.GetEntity( ) ) {
			return;
		}
		if ( jkx::SiegeReturnDue( returnAt, gameLocal.time ) ) {
			ReturnHome( );
			if ( !self.GetEntity( ) ) {
				return;
			}
		}
	}
	PresentItem( );
}

void jkxSiegeItem::ThinkMatchPaused( int deltaMsec ) {
	idEntity::ThinkMatchPaused( deltaMsec );
	nextStep += deltaMsec;
	if ( returnAt ) {
		returnAt += deltaMsec;
	}
	if ( chargeAt ) {
		chargeAt += deltaMsec;
	}
	if ( painUntil ) {
		painUntil += deltaMsec;
	}
}

void jkxSiegeItem::PresentItem( ) {
	if ( IsHidden( ) || !( gameLocal.isClient || gameLocal.isListenServer ) ) {
		smoothTime = -1;
		UpdateVisuals( );
		Present( );
		return;
	}
	const int	 now	= gameLocal.isClient ? gameLocal.realClientTime : gameLocal.time;
	const idVec3 point	= GetPhysics( )->GetOrigin( );
	const bool	 smooth = spawnArgs.GetBool( "usephysics", "1" );
	if ( carrier.GetSpawnId( ) || ( gameLocal.isClient && snapshotOwner ) ) {
		// CG_General tests the carrier's trick bits before touching the bolt.
		// Do not expose a carried objective at its box while the owner loads.
		const idPlayer *player = carrier.GetEntity( );
		if ( !player || !player->IsType( jkxMultiplayerPlayer::Type ) ) {
			smoothTime = -1;
			FreeModelDef( );
			return;
		}
		const jkxMultiplayerPlayer	 &owner	 = *static_cast<const jkxMultiplayerPlayer *>( player );
		idPlayer					 *viewer = gameLocal.GetLocalPlayer( );
		const jkx::predictionState_t &state	 = owner.ForceGlowStateMP( );
		if ( viewer && viewer != player && jkx::TrickActiveMP( state.trickUntil, owner.ForceGlowTimeMP( ) ) &&
			 ( state.trickTargets & jkx::MindTrickBit( viewer->entityNumber ) ) ) {
			smoothTime = -1;
			FreeModelDef( );
			return;
		}
		UpdateVisuals( );
		// First-person carriers see the HUD icon instead of the hand bolt.
		// CG_RenderTimeEntBolt seeds their next drop at the carrier origin.
		const bool firstPerson = viewer == player && viewer->GetRenderView( ) &&
								 viewer->GetRenderView( )->viewID == renderEntity.suppressSurfaceInViewID;
		smoothed			   = firstPerson ? jkx::OutcastActorOrigin( *player ) : renderEntity.origin;
		smoothTime			   = smooth ? now : -1;
	} else {
		if ( !smooth || smoothTime < 0 || now < smoothTime ) {
			smoothed = point;
		} else if ( now != smoothTime && smoothed != point ) {
			// Siege snapshots contain the authoritative position but no ground
			// entity. Use the same short support probe as MoveItem for the visual.
			trace_t support;
			gameLocal.TraceBounds( this, support, point, point - idVec3( 0, 0, 0.1f ), GetPhysics( )->GetBounds( ),
								   GetPhysics( )->GetClipMask( ), this );
			const bool	 onEntity  = support.fraction < 1.0f && support.c.entityNum < ENTITYNUM_WORLD;
			const idVec3 delta	   = point - smoothed;
			const float	 timeScale = cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( );
			const float	 blend	   = jkx::GeneralModelBlendJK3MP( onEntity, delta.LengthSqr( ), timeScale );
			smoothed			   = blend == 1.0f ? point : smoothed + delta * blend;
		}
		smoothTime = smooth ? now : -1;
		UpdateVisuals( );
	}
	Present( );
}

bool jkxSiegeItem::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	idPlayer *player					 = carrier.GetEntity( );
	renderEntity.suppressSurfaceInViewID = player ? player->entityNumber + 1 : 0;
	if ( !player && smoothTime >= 0 ) {
		axis   = mat3_identity;
		origin = ( smoothed - GetPhysics( )->GetOrigin( ) ) * GetPhysics( )->GetAxis( ).Transpose( );
		return true;
	}
	if ( !player || !player->GetAnimator( ) ) {
		return false;
	}
	const jointHandle_t hand = player->GetAnimator( )->GetJointHandle( "lhand" );
	idVec3				point;
	idMat3				bolt;
	if ( hand == INVALID_JOINT || !player->GetJointWorldTransform( hand, gameLocal.time, point, bolt ) ) {
		return false;
	}
	const idMat3 yaw = idAngles( 0, ( -bolt[ 1 ] ).ToYaw( ), 0 ).ToMat3( );
	axis			 = yaw * GetPhysics( )->GetAxis( ).Transpose( );
	origin			 = ( point - GetPhysics( )->GetOrigin( ) ) * yaw.Transpose( );
	return true;
}

void jkxSiegeItem::WriteToSnapshot( idBitMsgDelta &msg ) const {
	const idVec3 point = GetPhysics( )->GetOrigin( );
	for ( int i = 0; i < 3; i++ ) {
		msg.WriteFloat( point[ i ] );
	}
	msg.WriteLong( carrier.GetSpawnId( ) );
	msg.WriteLong( health );
	msg.WriteLong( painUntil );
	msg.WriteBits( radar, 1 );
	msg.WriteBits( flashing, 1 );
	msg.WriteBits( IsHidden( ), 1 );
}

void jkxSiegeItem::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	idVec3 point;
	for ( int i = 0; i < 3; i++ ) {
		point[ i ] = msg.ReadFloat( );
	}
	snapshotOwner = msg.ReadLong( );
	carrier		  = NULL;
	health		  = msg.ReadLong( );
	painUntil	  = msg.ReadLong( );
	radar		  = msg.ReadBits( 1 ) != 0;
	flashing	  = msg.ReadBits( 1 ) != 0;
	if ( msg.ReadBits( 1 ) ) {
		Hide( );
	} else {
		Show( );
	}
	SetOrigin( point );
	ClientPredictionThink( );
}

void jkxSiegeItem::ClientPredictionThink( ) {
	if ( snapshotOwner && !carrier.GetEntity( ) ) {
		carrier.SetSpawnId( snapshotOwner );
	}
	SetContents( );
	PresentItem( );
}
