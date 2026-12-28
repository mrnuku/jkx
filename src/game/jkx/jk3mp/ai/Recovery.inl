// Copyright (C) 2026 JKX
#include "Recovery.h"
#include "../../mp/ItemTouch.h"
#include "../../mp/Pickup.h"
#include "../Dispenser.h"
#include "../Siege.h"
#include "../../mp/ForcePowers.h"
#include "../../mp/Throw.h"
#include "../../force/ThrowImpulse.h"
#include "../../../Item.h"

void jkxNPC::PullWeaponJK3MP( idPlayer &caster, int rank ) {
	// OnSameTeam exempts player/NPC pairs. Siege excludes NPCs in
	// ForcePowerUsableOn, before TossClientWeapon's own Siege guard.
	if ( !gameLocal.isServer || GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 ||
		 jkx::ItemActiveJK3MP( spawnArgs.GetInt( "ysalamiriUntil" ), gameLocal.time ) ||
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
	if ( health <= 0 || aifl.dead || IsHidden( ) || spawnArgs.FindKey( "noClipPreviousMoveType" ) ||
		 !jkx::ItemClassJK3MP( spawnArgs.GetString( "npc_class" ) ) ||
		 !jkx::CanGrabToss( drop.spawnArgs.GetInt( "tossOwner" ), gameLocal.GetSpawnId( this ),
							drop.spawnArgs.GetInt( "tossUntil" ), now ) ) {
		return false;
	}
	const bool	 dropped = drop.spawnArgs.GetBool( "dropped" );
	const idVec3 delta	 = jkx::OutcastActorOrigin( *this ) - drop.GetPhysics( )->GetOrigin( );
	if ( !jkx::PlayerTouchesItemMP( delta.x, delta.y, delta.z, dropped ) ) {
		return false;
	}
	const bool recovery =
		dropped && jkx::RecoverDropJK3MP( true, false, jkxWeaponFire::Equipped( *this ) == jkx::weapon_t::WP_NONE,
										  GetEnemy( ) != NULL, ForcedMarch( ), painTime,
										  spawnArgs.GetInt( "surrenderTime" ), 0, now );
	if ( !jkx::ItemPermissionJK3MP( drop.spawnArgs.GetInt( "spawnflags" ), recovery ) ) {
		return false;
	}
	const bool toss = drop.spawnArgs.FindKey( "tossSlot" ) != NULL;
	if ( toss && !jkx::EligibleDropJK3MP( *this, drop ) ) {
		return false;
	}
	const jkx::arenaItemDef_t *item = toss ? jkx::FindWeaponForSlotMP( drop.spawnArgs.GetInt( "tossSlot" ), true )
										   : jkx::FindItemMP( drop.spawnArgs.GetString( "arena_item" ), true );
	if ( !item ) {
		return false;
	}
	if ( item->type == jkx::arenaItemType_t::HEALTH ) {
		const int maximum = jkx::ArenaHealthLimit( spawnArgs.GetInt( "max_health" ), item->quantity );
		if ( spawnArgs.GetBool( "force_rage" ) || health >= maximum ) {
			return false;
		}
		health += jkx::HealthPickupAmount( health, maximum, item->quantity, drop.spawnArgs.GetInt( "count" ) );
		return true;
	}
	if ( item->type == jkx::arenaItemType_t::ARMOR ) {
		const int armor = spawnArgs.GetInt( "npc_shield" );
		const int gain	= jkx::ArenaArmorGain( true, armor, spawnArgs.GetInt( "max_health" ), *item );
		if ( gain <= 0 ) {
			return false;
		}
		spawnArgs.SetInt( "npc_shield", armor + gain );
		return true;
	}
	if ( item->type == jkx::arenaItemType_t::HOLDABLE ) {
		const int owned = spawnArgs.GetInt( "npc_holdables" );
		if ( !jkx::TakeHoldableJK3MP( item->tag[ 1 ], owned ) ) {
			return false;
		}
		// Selection uses the item index, inventory bits use the holdable tag.
		spawnArgs.SetInt( "npc_holdable", item->index[ 1 ] );
		spawnArgs.SetInt( "npc_holdables", owned | ( 1 << item->tag[ 1 ] ) );
		return true;
	}
	if ( item->type == jkx::arenaItemType_t::POWERUP ) {
		int		  boon		= spawnArgs.GetInt( "boonUntil" );
		int		  ysalamiri = spawnArgs.GetInt( "ysalamiriUntil" );
		const int count		= drop.spawnArgs.GetInt( "count" );
		if ( !jkx::TakePowerupJK3MP( item->tag[ 1 ], count ? count : item->quantity, now, boon, ysalamiri ) ) {
			return false;
		}
		spawnArgs.SetInt( "boonUntil", boon );
		spawnArgs.SetInt( "ysalamiriUntil", ysalamiri );
		return true;
	}
	const bool gun = item->type == jkx::arenaItemType_t::WEAPON;
	if ( !gun && item->type != jkx::arenaItemType_t::AMMO ) {
		return false;
	}
	const int slot = item->slot[ 1 ];
	if ( slot >= 0 ) {
		const jkx::weapon_t weapon	= jkx::ArenaWeapon( slot, true );
		const int			reserve = jkx::NPCAmmoCount( spawnArgs, weapon );
		const int			maximum = jkx::ArenaAmmoLimit( slot, 0 );
		const bool			owned	= ( spawnArgs.GetInt( "npc_weapons" ) & jkx::NPCWeaponBit( weapon ) ) != 0;
		if ( gun ? !jkx::CanGrabArenaWeapon( true, slot, owned && !dropped, reserve, maximum ) : reserve >= maximum ) {
			return false;
		}
	} else if ( gun || ( item->tag[ 1 ] == 1 && !jkx::CanGrabForceAmmoMP( spawnArgs.GetInt( "ammo_force" ) ) ) ) {
		return false;
	}
	if ( !GrantItemJK3MP( drop ) ) {
		return false;
	}
	if ( recovery && spawnArgs.GetInt( "weaponGoalJK3MP" ) == gameLocal.GetSpawnId( &drop ) ) {
		jkx::ClearRecoveryJK3MP( *this );
		if ( move.goalEntity.GetEntity( ) == &drop ) {
			StopMove( MOVE_STATUS_DONE );
		}
	}
	return true;
}

void jkxNPC::TouchWeaponsJK3MP( ) {
	if ( !jkx::ItemClassJK3MP( spawnArgs.GetString( "npc_class" ) ) ) {
		return;
	}
	// G_TouchTriggers measures item reach from ps.origin. An NPC can
	// pick up a nearby gun without its physical hull crossing the trigger.
	const idVec3   waist = jkx::OutcastActorOrigin( *this );
	const idBounds search( waist - idVec3( 44, 36, 36 ), waist + idVec3( 50, 36, 36 ) );
	idClipModel *contacts[ MAX_GENTITIES ];
	const int count = gameLocal.ClipModelsTouchingBounds( this, search, CONTENTS_TRIGGER, contacts, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *other = contacts[ i ]->GetEntity( );
		if ( other && other->IsType( idItem::Type ) &&
			 ( other->spawnArgs.FindKey( "tossSlot" ) || other->spawnArgs.FindKey( "arena_item" ) ) ) {
			static_cast<idItem *>( other )->PickupArenaNPCJK3MP( *this );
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

// Touch_Item has already accepted the pickup. As with player grants, keep
// the comparison tag separate from weaponData's destination ammo pool.
bool jkxNPC::GrantItemJK3MP( const idItem &item ) {
	const idDict			  &args = item.spawnArgs;
	const bool				   toss = args.FindKey( "tossSlot" ) != NULL;
	const jkx::arenaItemDef_t *def	= toss ? NULL : jkx::FindItemMP( args.GetString( "arena_item" ), true );
	if ( !gameLocal.isServer || ( !toss && ( !def || ( def->type != jkx::arenaItemType_t::AMMO &&
													   def->type != jkx::arenaItemType_t::WEAPON ) ) ) ) {
		return false;
	}
	const bool siege   = jkx::SiegeJK3MP( );
	const bool doubled = siege && spawnArgs.GetBool( "siege_double_ammo" );
	const int  owned   = spawnArgs.GetInt( "npc_weapons" );
	if ( def && !idStr::Icmp( def->classname, "ammo_all" ) ) {
		constexpr int slots[] = { 1, 3, 5, 8, 11, 9, 10 };
		for ( int slot : slots ) {
			const char *key		= jkx::ArenaReserveKey( slot );
			const int	current = spawnArgs.GetInt( key );
			const bool	have	= ( owned & jkx::NPCWeaponBit( jkx::ArenaWeapon( slot, true ) ) ) != 0;
			const int	gain	= jkx::AmmoAllGainJK3MP( slot, siege, doubled, have, current );
			if ( gain ) {
				spawnArgs.SetInt( key, jkx::GrantAmmo( spawnArgs, key, current, gain, current + gain ) );
			}
		}
		return true;
	}
	const int	slot	 = toss ? args.GetInt( "tossSlot" ) : def->slot[ 1 ];
	const bool	weapon	 = toss || def->type == jkx::arenaItemType_t::WEAPON;
	const bool	force	 = def && !idStr::Icmp( def->classname, "ammo_force" );
	const char *key		 = force ? "ammo_force" : jkx::ArenaReserveKey( slot );
	const int	maximum	 = force ? jkx::forceAmmoMaxMP : jkx::ArenaAmmoLimit( slot, 0 );
	const int	current	 = *key ? spawnArgs.GetInt( key ) : 0;
	const int	count	 = args.GetInt( toss ? "tossCount" : "count" );
	int			quantity = count ? count : toss ? jkx::TossQuantity( slot, true ) : def->quantity;
	if ( weapon ) {
		const int	compare = jkx::ArenaComparisonSlot( slot, true );
		const char *pool	= jkx::CompareEmplacedMP( slot, true ) ? "ammo_emplaced"
							  : compare							   ? jkx::ArenaReserveKey( compare )
																   : "";
		const int	supply	= *pool ? jkx::SignedReserve( spawnArgs, pool, spawnArgs.GetInt( pool ) ) : 0;
		quantity			= jkx::ArenaWeaponQuantity( quantity, supply, gameLocal.gameType == GAME_TDM && !siege,
														toss || args.GetBool( "dropped" ) );
	}
	const int accepted = jkx::ArenaAmmoAfterPickup( true, current, maximum, quantity, doubled );
	const int after	   = jkx::GrantAmmo( spawnArgs, key, current, quantity, accepted );
	if ( *key ) {
		spawnArgs.SetInt( key, after );
	}
	if ( weapon || ( slot >= 9 && slot <= 11 && after > 0 ) ) {
		spawnArgs.SetInt( "npc_weapons", owned | jkx::NPCWeaponBit( jkx::ArenaWeapon( slot, true ) ) );
	}
	return true;
}
