// Copyright (C) 2026 JKX
// Included by WeaponSaber.cpp alongside the campaign's enemy selector.
#include "../weapon/ArsenalPickupPolicy.h"
#include "Speech.inl"

// BG_CanItemBeGrabbed is a query. Do not call GiveToPlayer to probe a pickup.
static bool CanLookAtItem( idPlayer &player, const idDict &item ) {
	const idDict &state = player.spawnArgs;
	const bool academy = player.GetGameTitle( ) == jkx::GAME_JK3;
	if ( item.GetBool( "inv_carry" ) ) {
		// Map travel and GiveJK2Category both retain only the inv_* fields.
		const bool bacta = item.GetBool( "inv_bacta" );
		const char *name = item.GetString( "inv_name" );
		if ( bacta || !idStr::Icmp( name, "#str_981128" ) ) {
			int count = 0;
			for ( int i = 0; i < player.inventory.items.Num( ); ++i ) {
				const idDict &entry = *player.inventory.items[ i ];
				if ( bacta ? entry.GetBool( "inv_bacta" ) : !idStr::Icmp( entry.GetString( "inv_name" ), name ) ) {
					++count;
				}
			}
			return count < 5;
		}
		return true;
	}
	if ( item.GetInt( "inv_health" ) > 0 ) {
		return jkx::LookAtHealth( academy, state.GetInt( "force_rage_until" ) > gameLocal.time, player.health,
								  player.inventory.maxHealth );
	}
	if ( item.GetInt( "inv_armor" ) > 0 ) {
		return player.inventory.armor < player.inventory.maxHealth;
	}
	if ( item.GetInt( "battery_pickup" ) > 0 ) {
		return state.GetInt( "battery_charge", "2500" ) < 2500;
	}
	const char *weapon = item.GetString( "inv_weapon" );
	if ( *weapon ) {
		if ( academy && !idStr::Icmp( weapon, "weapon_saber" ) ) {
			// Academy ignores pickups when both hands are already occupied.
			const idDict *primary = jkx::SaberDefinition( state.GetString( "sab_primary" ) );
			return !*state.GetString( "sab_secondary" ) && !( primary && primary->GetBool( "twoHanded" ) );
		}
		const int slot = player.SlotForWeapon( weapon );
		if ( slot >= 0 && !( player.inventory.weapons & ( 1 << slot ) ) ) {
			return true;
		}
	}
	if ( item.GetInt( "inv_ammo_force" ) > 0 ) {
		return state.GetInt( "forcePower", "100" ) < 200;
	}
	const char *const reserves[] = { "ammo_powercell", "ammo_metal_bolts", "ammo_thermal", "ammo_tripmine", "ammo_detpack" };
	const int limits[] = { 300, 400, 10, TRIPMINE_AMMO_MAX, DETPACK_AMMO_MAX };
	for ( int i = 0; i < 5; ++i ) {
		if ( item.GetInt( va( "inv_%s", reserves[ i ] ) ) > 0 ) {
			return state.GetInt( reserves[ i ] ) < limits[ i ];
		}
	}
	const char *const nativeAmmo[] = { "ammo_blaster", "ammo_rocketlauncher" };
	for ( const char *ammo : nativeAmmo ) {
		if ( item.GetInt( va( "inv_%s", ammo ) ) > 0 ) {
			const int index = player.inventory.AmmoIndexForAmmoClass( ammo );
			return player.inventory.ammo[ index ] < player.inventory.MaxAmmoForAmmoClass( &player, ammo );
		}
	}
	return false;
}

static int FindLocalInterestPointSP( idPlayer &player ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world ) {
		return -1;
	}
	const idDict &world = gameLocal.world->spawnArgs;
	const int	  count = world.GetInt( "interest_count" );
	if ( count <= 0 ) {
		return -1;
	}
	idVec3 eyes;
	jk2::ActorSightPose( player, eyes, NULL, false );
	const pvsHandle_t pvs	   = gameLocal.pvs.SetupCurrentPVS( eyes );
	float			  closest  = idMath::INFINITY;
	int				  best	   = -1;
	int				  admitted = 0;
	const int		  excluded = 1 << idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	for ( int i = 0; i < count && admitted < 64; ++i ) {
		if ( world.GetInt( va( "interest_%d_exclude", i ) ) & excluded ) {
			continue;
		}
		++admitted;
		const idVec3 point = world.GetVector( va( "interest_%d", i ) );
		const idVec3 delta = point - eyes;
		if ( !jkx::LocalInterestSP( idMath::Fabs( delta.x ), idMath::Fabs( delta.y ), idMath::Fabs( delta.z ),
									closest ) ||
			 !gameLocal.pvs.InCurrentPVS( pvs, point ) ) {
			continue;
		}
		// G_ClearLineOfSight retries a single breakable window here.
		trace_t trace;
		gameLocal.TracePoint( &player, trace, eyes, point, MASK_OPAQUE, &player );
		if ( trace.fraction < 1 ) {
			idEntity *hit = gameLocal.GetTraceEntity( trace );
			if ( !hit || hit->health > 100 || hit->spawnArgs.GetInt( "count" ) != 1 ||
				 idStr::Icmp( hit->spawnArgs.GetString( "source_class" ), "func_breakable" ) ) {
				continue;
			}
			const idVec3 entry = trace.endpos;
			gameLocal.TracePoint( &player, trace, entry, point, MASK_OPAQUE, hit );
		}
		if ( trace.fraction == 1 ) {
			best	= i;
			closest = delta.LengthSqr( );
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( best >= 0 ) {
		const char *target = world.GetString( va( "interest_%d_target", best ) );
		if ( *target ) {
			player.ActivateNamedTargets( target, "target_interest", &player );
		}
	}
	return best;
}

static idItem *FindLookItem( idPlayer &player, const idVec3 &origin, const idVec3 &forward ) {
	idEntity *nearby[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( &player, idBounds( origin ).Expand( 256.0f ), MASK_ALL,
														nearby, MAX_GENTITIES );
	idVec3 eye;
	jk2::ActorSightPose( player, eye, NULL, false );
	idItem *best = NULL;
	float bestRating = 0.0f;
	for ( int i = 0; i < count; ++i ) {
		if ( !nearby[ i ]->IsType( idItem::Type ) ) {
			continue;
		}
		idItem *item = static_cast<idItem *>( nearby[ i ] );
		if ( !item->CanPickUp( ) || ( item->spawnArgs.GetInt( "spawnflags" ) & 4 ) ||
			 !CanLookAtItem( player, item->spawnArgs ) || !gameLocal.InPlayerPVS( item ) ) {
			continue;
		}
		const idVec3 point = item->GetPhysics( )->GetOrigin( );
		idVec3 direction = point - origin;
		const float distance = direction.Normalize( );
		const char *name = item->spawnArgs.GetString( "classname" );
		const bool key = !idStr::Icmpn( name, "base_security_key", 17 );
		const float rating = jkx::LookItemRating( distance, direction * forward, key );
		if ( rating > bestRating && player.CanSeeFrom( eye, point, false ) ) {
			best = item;
			bestRating = rating;
		}
	}
	return best;
}

namespace jkx {
idAngles PlayerLookAngles( idPlayer &player, bool aim ) {
	if ( gameLocal.isMultiplayer ) {
		return ang_zero;
	}
	idDict &state = player.spawnArgs;
	idActor *enemy = PlayerLookEnemy( player );
	idEntityPtr<idEntity> item;
	const int spawnId = state.GetInt( "lookItem" );
	idEntity *target = enemy;
	if ( !enemy && spawnId && item.SetSpawnId( spawnId ) ) {
		target = item.GetEntity( );
	}
	idEntityPtr<idEntity> opponent;
	if ( state.GetInt( "opponentLookUntil" ) > gameLocal.time &&
		 opponent.SetSpawnId( state.GetInt( "opponentLookSpawnId" ) ) && opponent.GetEntity( ) ) {
		target = opponent.GetEntity( );
	}
	idEntityPtr<idEntity> scripted;
	const int			  lookId = state.GetInt( "scriptLookSpawnId" );
	if ( lookId ) {
		if ( scripted.SetSpawnId( lookId ) && scripted.GetEntity( ) ) {
			target = scripted.GetEntity( );
		} else {
			state.Delete( "scriptLookSpawnId" );
		}
	}
	const int  interest	 = state.GetInt( "lookInterest", "-1" );
	const bool pointLook = !target && interest >= 0 && gameLocal.world;
	const bool looking	 = aim && ( pointLook || ( target && !target->IsHidden( ) ) );
	const bool active = aim && ( looking || state.GetInt( "lookingDebounceTime" ) > gameLocal.time );
	if ( !aim && !state.FindKey( "lastHeadAngles" ) ) {
		return ang_zero;
	}
	// CG_G2PlayerAngles seeds the head with half view pitch before
	// sampling Motion. Losing a target eases back to this pose, not zero.
	idAngles angles( aim ? player.viewAngles.pitch * 0.5f : 0.0f, 0, 0 );
	if ( active ) {
		if ( looking ) {
			const idVec3 point = pointLook ? gameLocal.world->spawnArgs.GetVector( va( "interest_%d", interest ) )
								 : target->IsType( idActor::Type ) ? static_cast<idActor *>( target )->GetEyePosition( )
																   : target->GetPhysics( )->GetOrigin( );
			angles = ( point - player.GetEyePosition( ) ).ToAngles( ) - player.viewAngles;
			angles.Normalize180( );
			angles.pitch = idMath::ClampFloat( -50, 50, angles.pitch );
			angles.yaw = idMath::ClampFloat( -70, 70, angles.yaw );
			angles.roll = 0;
			state.SetInt( "lookingDebounceTime", gameLocal.time + 1000 );
		}
		// CG_UpdateLookAngles eases back for one second after losing the target.
		// Update once per simulation command, independent of render interpolation.
		const idAngles prior = state.GetAngles( "lastHeadAngles", "0 0 0" );
		angles = prior + ( angles - prior ) * ( looking && ( pointLook || target == enemy ) ? 0.3f : 0.15f );
	}
	if ( aim ) {
		state.SetAngles( "lastHeadAngles", angles );
		AddHeadBobSP( player, angles );
		angles.pitch = idMath::ClampFloat( -25, 50, angles.pitch );
		angles.yaw = idMath::ClampFloat( -55, 50, angles.yaw );
	} else {
		state.Delete( "lastHeadAngles" );
		state.Delete( "lookingDebounceTime" );
	}
	idAnimator &animator = *player.GetAnimator( );
	const char *const names[] = { "cervical", "cranium" };
	for ( int i = 0; i < 2; ++i ) {
		const jointHandle_t joint = animator.GetJointHandle( names[ i ] );
		if ( joint == INVALID_JOINT ) {
			continue;
		}
		if ( aim ) {
			const idAngles turn( angles.pitch * ( i ? 0.4f : 0.2f ), angles.roll * ( i ? 0.6f : 0.3f ),
								 angles.yaw * ( i ? 0.6f : 0.3f ) );
			animator.SetJointAxis( joint, JOINTMOD_LOCAL, turn.ToMat3( ) );
		} else {
			animator.ClearJoint( joint );
		}
	}
	return angles;
}

void BlendLookTorso( idAngles &adjustment, const idAngles &gaze ) {
	// Even a centered gaze shares the thoracic rotation with the spine.
	adjustment.pitch = LookTorsoAngle( adjustment.pitch, gaze.pitch * 0.4f );
	adjustment.roll	 = LookTorsoAngle( adjustment.roll, gaze.yaw * 0.1f );
	adjustment.yaw	 = LookTorsoAngle( adjustment.yaw, gaze.roll * 0.1f );
}
}
