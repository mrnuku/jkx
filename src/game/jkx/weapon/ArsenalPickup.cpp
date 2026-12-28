// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../sp/weapon/ArsenalPickup.h"
#include "ArsenalPickup.h"
#include "WeaponFire.h"
#include "../sp/ItemData.h"
#include "../sp/Inventory.h"
#include "../sp/ItemFeedback.h"

int jkx::SignedReserve( const idDict &args, const char *key, int reserve ) {
	return reserve == 0 && key && *key ? Min( 0, args.GetInt( va( "balance_%s", key ) ) ) : reserve;
}

int jkx::GrantAmmo( idDict &args, const char *key, int reserve, int requested, int accepted ) {
	if ( !key || !*key ) {
		return accepted;
	}
	const idStr name	= va( "balance_%s", key );
	const int	balance = PickupBalance( reserve, args.GetInt( name ), requested, accepted );
	if ( balance < 0 && reserve >= 0 ) {
		args.SetInt( name, balance );
		return 0;
	}
	args.Delete( name );
	return balance;
}

void jkx::ClearAmmoBalances( idDict &args ) {
	while ( const idKeyValue *entry = args.MatchPrefix( "balance_ammo_" ) ) {
		args.Delete( entry->GetKey( ) );
	}
}

CLASS_DECLARATION( idItem, jkxArsenalPickup )
END_CLASS

void jkxArsenalPickup::Spawn( ) {
	const int slot	= spawnArgs.GetInt( "arsenal_slot" );
	const int count = spawnArgs.GetInt( "count" );
	const int flags = spawnArgs.GetInt( "spawnflags" );
	if ( ArsenalPickupPolicy( slot ) == NULL || count < -1000000 || count > 1000000 || flags < 0 ||
		 ( spawnArgs.GetBool( "arsenal_ammo_only" ) && ( slot < 8 || slot > 11 ) ) ) {
		gameLocal.Error( "Invalid JKX arsenal pickup '%s'", GetName( ) );
		return;
	}
	spin = false;
	if ( gameLocal.isMultiplayer || gameLocal.world == NULL || gameLocal.gameTitle == jkx::TITLE_UNSET ||
		 ArsenalPickupExcluded( flags, g_skill.GetInteger( ) ) ) {
		Hide( );
		PostEventMS( &EV_Remove, 0 );
	}
}

bool jkx::GrantArsenalSlotSP( idPlayer &player, int slot, bool updateHud ) {
	const arsenalPickupPolicy_t *policy = ArsenalPickupPolicy( slot );
	if ( !policy || !gameLocal.FindEntityDefDict( policy->weapon, false ) ) {
		return false;
	}
	const idStr slotKey		   = va( "def_weapon%d", slot );
	const idStr previousWeapon = player.spawnArgs.GetString( slotKey );
	const bool	previousSlot   = player.spawnArgs.FindKey( slotKey ) != NULL;
	player.spawnArgs.Set( slotKey, policy->weapon );
	if ( !( player.inventory.weapons & ( 1 << slot ) ) && !player.Give( "weapon", policy->weapon, false, updateHud ) ) {
		if ( previousSlot ) {
			player.spawnArgs.Set( slotKey, previousWeapon );
		} else {
			player.spawnArgs.Delete( slotKey );
		}
		return false;
	}
	player.inventory.ammoIndices[ slot ] = player.inventory.AmmoIndexForWeaponClass( policy->weapon );
	return true;
}

bool jkxArsenalPickup::GiveToPlayer( idPlayer *player, bool updateHud ) {
	if ( player == NULL || player->health <= 0 || player->spectating || IsHidden( ) || pickedUp ||
		 gameLocal.isMultiplayer || gameLocal.world == NULL || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		return false;
	}
	const arsenalPickupPolicy_t *defaults = ArsenalPickupPolicy( spawnArgs.GetInt( "arsenal_slot" ) );
	if ( defaults == NULL || ( defaults->slot == 14 && player->GetGameTitle( ) != jkx::GAME_JK3 ) ) {
		return false;
	}
	arsenalPickupPolicy_t policy  = *defaults;
	const char			 *reserve = policy.slot == 8 ? "ammo_rocketlauncher" : policy.ammoKey;
	policy.maximum				  = jkxWeaponFire::AmmoMaximumSP( *player, reserve, policy.maximum );
	const bool ammoOnly			  = spawnArgs.GetBool( "arsenal_ammo_only" );
	// In both campaigns the deployable ammo is also the weapon. Rockets only replenish ammo.
	const bool grantsWeapon	 = !ammoOnly || policy.slot > 8;
	const int  weaponsBefore = player->inventory.weapons;
	const bool owned		 = ( weaponsBefore & ( 1 << policy.slot ) ) != 0;
	int		   ammoIndex	 = -1;
	int		   current		 = 0;
	if ( policy.slot == 8 ) {
		ammoIndex = player->inventory.AmmoIndexForAmmoClass( reserve );
		if ( ammoIndex < 0 || ammoIndex >= MAX_AMMO ) {
			return false;
		}
		current = player->inventory.ammo[ ammoIndex ];
	} else if ( *reserve ) {
		current = player->spawnArgs.GetInt( policy.ammoKey );
	}
	const bool unlimited			   = current < 0;
	current							   = idMath::ClampInt( 0, policy.maximum, current );
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const idDict *data = ammoOnly ? jkx::FindItemForAmmoSP( variant, reserve )
								  : jkx::FindItemForWeaponSP( variant, jkxWeaponFire::FromDefinition( policy.weapon ) );
	const int				 quantity  = data ? data->GetInt( "source_count" ) : -1;
	int						 amount	   = 0;
	int						 requested = 0;
	if ( !PlanArsenalPickup( policy, ammoOnly, spawnArgs.GetInt( "count" ), owned, current, amount,
							 jkx::DroppedItemSP( spawnArgs ), quantity, &requested ) ||
		 ( grantsWeapon && !jkx::GrantArsenalSlotSP( *player, policy.slot, updateHud ) ) ) {
		return false;
	}
	amount =
		jkx::GrantAmmo( player->spawnArgs, reserve, unlimited ? -1 : current, requested, current + amount ) - current;
	if ( policy.slot == 8 ) {
		player->spawnArgs.SetInt( "max_ammo_rocketlauncher", policy.maximum );
		player->inventory.ammo[ ammoIndex ] = current + amount;
	} else if ( *reserve ) {
		player->spawnArgs.SetInt( policy.ammoKey, current + amount );
	}
	if ( updateHud && data ) {
		jkx::ItemFeedbackSP( *player, *data );
	}
	if ( updateHud && player->GetHud( ) != NULL ) {
		player->GetHud( )->SetStateString( "itemtext",
										   common->GetLocalizedString( spawnArgs.GetString( "inv_name" ) ) );
		player->GetHud( )->SetStateString( "itemicon", spawnArgs.GetString( "inv_icon" ) );
		player->GetHud( )->SetStateInt( "pickup_until", gameLocal.time + 3000 );
		player->GetHud( )->HandleNamedEvent( "itemPickup" );
	}
	if ( jkx::LogEnabled( d_weapon, 2 ) ) {
		gameLocal.Printf( "JKX_ARSENAL_PICKUP source=%d slot=%d ammo_only=%d granted=%d before=%d after=%d "
						  "weapons_before=%d weapons_after=%d\n",
						  spawnArgs.GetInt( "q3_source_entity", "-1" ), policy.slot, int( ammoOnly ),
						  int( grantsWeapon && !owned ), current, current + amount, weaponsBefore,
						  player->inventory.weapons );
	}
	return true;
}

bool jkxArsenalPickup::Pickup( idPlayer *player ) {
	if ( !idItem::Pickup( player ) ) {
		return false;
	}
	const char *target = spawnArgs.GetString( "pickup_target" );
	if ( target[ 0 ] != '\0' ) {
		ActivateNamedTargets( target, GetName( ), player );
	}
	return true;
}
