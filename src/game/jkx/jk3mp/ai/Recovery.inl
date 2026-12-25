#include "Recovery.h"
#include "../../mp/ForcePowers.h"
#include "../../jk2mp/ForcePowers.h"
#include "../../../Item.h"

void jkxNPC::PullWeaponJK3MP( idPlayer &caster, int rank ) {
	// OnSameTeam exempts player/NPC pairs. Siege excludes NPCs in
	// ForcePowerUsableOn, before TossClientWeapon's own Siege guard.
	if ( !gameLocal.isServer || GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 ||
		 jkx::ArenaSpecialist( *this, false ) != jkx::specialistMP_t::Default || spawnArgs.GetBool( "emplaced" ) ||
		 spawnArgs.GetInt( "forceHandExtend" ) == handKnockdownJK3MP ||
		 jk2::InKnockdown( *animator.CurrentAnim( ANIMCHANNEL_LEGS ), gameLocal.time ) ) {
		return;
	}
	const jkx::weapon_t held = jkxWeaponFire::Equipped( *this );
	const int			slot = jkx::RecoverySlotJK3MP( held );
	if ( slot < 0 || !( spawnArgs.GetInt( "npc_weapons" ) & jkx::NPCWeaponBit( held ) ) ) {
		return;
	}
	const idVec3 toward	  = jkx::OutcastActorOrigin( caster ) - jkx::OutcastActorOrigin( *this );
	const float	 distance = toward.Length( );
	// The armed infantry in this dispatch have no Force counter rank.
	if ( distance <= 256 && jkx::CanPullWeapon( rank, 0, distance, 1 + jk2::RandomInteger( gameLocal.random, 10 ) ) ) {
		const int reserve = spawnArgs.GetInt( jkx::NPCAmmo( held ).key );
		const int count	  = jkx::TossCount( slot, reserve, false, true );
		idVec3	  launch  = toward + idVec3( 0, 0, 64 );
		launch.Normalize( );
		if ( count > 0 && jkx::LaunchNPCWeaponJK3MP( caster, *this, slot, count, launch * 500 ) ) {
			jkx::SetNPCAmmo( spawnArgs, held, reserve - count );
			if ( jkx::RemoveOnToss( slot, reserve - count, true ) ) {
				const int owned = spawnArgs.GetInt( "npc_weapons" ) & ~jkx::NPCWeaponBit( held );
				spawnArgs.SetInt( "npc_weapons", owned );
				int slots = 0;
				for ( int i = 0; i < 16; ++i ) {
					if ( owned & jkx::NPCWeaponBit( jkx::ArenaWeapon( i, true ) ) ) {
						slots |= 1 << i;
					}
				}
				const jkx::weapon_t next = jkx::ArenaWeapon( jkx::FirstWeaponJK3MP( slots ), true );
				spawnArgs.SetBool( "weapon_none", next == jkx::weapon_t::WP_NONE );
				spawnArgs.SetBool( "saber_equipped", next == jkx::weapon_t::WP_SABER );
				spawnArgs.Set( "weapon_attack",
							   next == jkx::weapon_t::WP_NONE ? "" : jkxWeaponFire::AttackName( next ) );
			}
		}
	}
	idVec3 velocity = toward;
	velocity.Normalize( );
	velocity *= jkx::ThrowSpeed( rank, 0, distance );
	if ( int( physicsObj.GetLinearVelocity( ).z ) == 0 ) {
		velocity.z = Max( 128.0f, velocity.z );
	}
	physicsObj.SetLinearVelocity( velocity );
	const bool fall = jkx::ThrowKnockdownJK3MP( rank, 0, distance, IsInVehicle( ) );
	ApplyThrowJK3MP( jkx::ThrowHoldSP( velocity.Length( ) ), fall );
	if ( fall && spawnArgs.GetInt( "forceHandExtend" ) == handKnockdownJK3MP ) {
		spawnArgs.SetInt( "forceHandExtendTime", gameLocal.time + 700 );
		spawnArgs.SetBool( "quickerGetup", true );
	}
}

namespace jkx {

static bool EligibleDropJK3MP( const jkxNPC &actor, const idItem &drop ) {
	return drop.GetInstance( ) == actor.GetInstance( ) && drop.CanPickUp( ) && !drop.pickedUp &&
		   drop.spawnArgs.GetBool( "dropped" ) && DroppableWeapon( drop.spawnArgs.GetInt( "tossSlot" ), true );
}

static void ClearRecoveryJK3MP( jkxNPC &actor ) {
	actor.spawnArgs.Delete( "weaponGoalJK3MP" );
	OrderJK3MP( actor, jk2::squadState_t::STAND_AND_SHOOT );
}

} // namespace jkx

bool jkxNPC::PickupWeaponJK3MP( idItem &drop ) {
	const int now = gameLocal.time;
	if ( !gameLocal.isServer || health <= 0 || aifl.dead || !jkx::EligibleDropJK3MP( *this, drop ) ||
		 jkx::ArenaSpecialist( *this, false ) != jkx::specialistMP_t::Default ||
		 !jkx::RecoverDropJK3MP( true, false, jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_NONE,
								 GetEnemy( ) != NULL, ForcedMarch( ), painTime, spawnArgs.GetInt( "surrenderTime" ), 0,
								 now ) ||
		 !jkx::CanGrabToss( drop.spawnArgs.GetInt( "tossOwner" ), gameLocal.GetSpawnId( this ),
							drop.spawnArgs.GetInt( "tossUntil" ), now ) ) {
		return false;
	}
	const int			slot	= drop.spawnArgs.GetInt( "tossSlot" );
	const jkx::weapon_t weapon	= jkx::ArenaWeapon( slot, true );
	const int			reserve = spawnArgs.GetInt( jkx::NPCAmmo( weapon ).key );
	const int			maximum = jkx::ArenaAmmoLimit( slot, 0 );
	if ( !jkx::CanGrabDroppedWeapon( true, slot, reserve, maximum ) ) {
		return false;
	}
	if ( spawnArgs.GetInt( "weaponGoalJK3MP" ) == gameLocal.GetSpawnId( &drop ) ) {
		jkx::ClearRecoveryJK3MP( *this );
		if ( move.goalEntity.GetEntity( ) == &drop ) {
			StopMove( MOVE_STATUS_DONE );
		}
	}
	// Pickup_Weapon adds possession and reserve only. The unarmed humanoid
	// NPC path in PM_Weapon returns without selecting the newly owned gun.
	const int count	   = drop.spawnArgs.GetInt( "tossCount" );
	const int quantity = jkx::ArenaWeaponQuantity( count ? count : jkx::TossQuantity( slot, true ), 0, false, true );
	spawnArgs.SetInt( "npc_weapons", spawnArgs.GetInt( "npc_weapons" ) | jkx::NPCWeaponBit( weapon ) );
	jkx::SetNPCAmmo( spawnArgs, weapon, jkx::ArenaAmmoAfterPickup( true, reserve, maximum, quantity, false ) );
	drop.pickedUp = true;
	drop.Hide( );
	drop.PostEventMS( &EV_Remove, 0 );
	return true;
}

void jkxNPC::TouchWeaponsJK3MP( ) {
	if ( !GetEnemy( ) || jkxWeaponFire::Equipped( *this ) != jkx::weapon_t::WP_NONE ) {
		return;
	}
	idClipModel *contacts[ MAX_GENTITIES ];
	const int count = gameLocal.ClipModelsTouchingBounds( this, physicsObj.GetAbsBounds( ), CONTENTS_TRIGGER, contacts,
														  MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *other = contacts[ i ]->GetEntity( );
		if ( other && other->IsType( idItem::Type ) && other->spawnArgs.FindKey( "tossSlot" ) &&
			 physicsObj.ClipContents( contacts[ i ] ) ) {
			PickupWeaponJK3MP( *static_cast<idItem *>( other ) );
		}
	}
}

bool jkxNPC::RecoverWeaponJK3MP( ) {
	idEntity *enemyActor = GetEnemy( );
	if ( !enemyActor || !ValidEnemyJK3MP( *enemyActor, true ) ) {
		if ( spawnArgs.FindKey( "weaponGoalJK3MP" ) ) {
			if ( move.goalEntity.GetSpawnId( ) == spawnArgs.GetInt( "weaponGoalJK3MP" ) ) {
				StopMove( MOVE_STATUS_DONE );
			}
			jkx::ClearRecoveryJK3MP( *this );
		}
		return false;
	}
	const int	now		 = gameLocal.time;
	const char *behavior = spawnArgs.GetString( "behavior" );
	// NPC_RunBehavior starts flight before stormtrooper dispatch. Finding
	// cover selects HUNT_AND_KILL, allowing CheckGetNewWeapon on arrival.
	if ( spawnArgs.GetBool( "fleeUnarmed" ) ) {
		return true;
	}
	if ( jkx::ArenaNPCSide( *this ) == jkx::npcTeamMP_t::Enemy && idStr::Icmp( behavior, "bs_hunt_and_kill" ) ) {
		return StartFleeJK3MP( enemyActor, jkx::ArenaSenseOrigin( *enemyActor ), 5000, 10000 );
	}
	if ( spawnArgs.GetInt( "cp_point" ) && spawnArgs.GetInt( "squadState" ) == int( jk2::squadState_t::RETREAT ) ) {
		CheckScoutArrivalJK3MP( false, false, false );
		if ( move.fl.moving ) {
			return true;
		}
	}
	if ( spawnArgs.FindKey( "weaponGoalJK3MP" ) ) {
		idEntityPtr<idItem> pending;
		pending.SetSpawnId( spawnArgs.GetInt( "weaponGoalJK3MP" ) );
		if ( move.goalEntity.GetSpawnId( ) == spawnArgs.GetInt( "weaponGoalJK3MP" ) ) {
			if ( pending.GetEntity( ) && jkx::EligibleDropJK3MP( *this, *pending.GetEntity( ) ) && move.fl.moving &&
				 !move.fl.goalUnreachable ) {
				return true;
			}
			StopMove( MOVE_STATUS_DONE );
		}
		jkx::ClearRecoveryJK3MP( *this );
	}
	if ( move.goalEntity || move.fl.moving || !jkx::TimerDone( spawnArgs, "panic", now ) ||
		 !jkx::RecoverDropJK3MP( true, false, true, true, false, painTime, spawnArgs.GetInt( "surrenderTime" ), 0,
								 now ) ) {
		return false;
	}
	const idVec3	  origin  = jkx::OutcastActorOrigin( *this );
	const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( origin );
	idItem			 *nearest = NULL;
	float			  best	  = idMath::INFINITY;
	// Entity order and strict improvement retain the lower slot on ties.
	for ( int i = 0; i < gameLocal.num_entities; ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( !entity || !entity->IsType( idItem::Type ) ) {
			continue;
		}
		idItem &item = *static_cast<idItem *>( entity );
		if ( !jkx::EligibleDropJK3MP( *this, item ) ) {
			continue;
		}
		const idVec3 spot	  = item.GetPhysics( )->GetOrigin( );
		const float	 distance = ( spot - origin ).LengthSqr( );
		if ( distance < best && gameLocal.pvs.InCurrentPVS( pvs, spot ) &&
			 jkx::SquadRouteJK3MP( *this, spot - idVec3( 0, 0, 24 ), &item ) ) {
			best	= distance;
			nearest = &item;
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( !nearest ) {
		return false;
	}
	// NPC_SetPickUpGoal snapshots an item-sized box at the initial position.
	// Raven's centered ITEM_RADIUS is independent of the model's visuals.
	constexpr int radius = 15;
	const idVec3  goal	 = nearest->GetPhysics( )->GetOrigin( ) - idVec3( 0, 0, radius );
	if ( !StartMove( MOVE_TO_POSITION, goal, PointReachableAreaNum( goal ), nearest, NULL,
					 jkx::RecoveryRadiusJK3MP( radius ) ) ) {
		return false;
	}
	ReleaseCombatPoint( );
	spawnArgs.SetInt( "weaponGoalJK3MP", gameLocal.GetSpawnId( nearest ) );
	spawnArgs.Delete( "tempBehavior" );
	jkx::OrderJK3MP( *this, jk2::squadState_t::TRANSITION );
	return true;
}
