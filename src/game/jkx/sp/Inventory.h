// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

class idActor;
class idEntity;
class idItem;
class idDict;
class idPlayer;

namespace jkx {

constexpr int MAX_SECURITY_KEYS	 = 5;
constexpr int SECURITY_KEY_BYTES = 24;
constexpr int MAX_BATTERIES		 = 2500;

// Raven Pickup_Ammo uses a nonzero entity count in place of the item quantity.
// Add_Ammo2 gives only 25 per crystal once fully charged. Reaching the double
// cap still consumes this pickup. BG_CanItemBeGrabbed rejects the next one.
constexpr int ForceCrystalGain( int energy, int quantity, int count = 0, int maximum = 100 ) {
	const int amount = count ? count : quantity;
	if ( maximum <= 0 || maximum > 1000 || energy >= 2 * maximum ) {
		return 0;
	}
	if ( energy >= maximum ) {
		const int room = 2 * maximum - energy;
		return room < 25 ? room : 25;
	}
	// Unlike native clip ammo, a negative Force reserve is a real balance.
	// Add_Ammo2 applies the signed count without a lower gameplay cap.
	if ( amount < 0 ) {
		constexpr int minimum = -2147483647 - 1;
		return energy < minimum - amount ? minimum - energy : amount;
	}
	const int limit = maximum < 25 ? 2 * maximum : maximum + 25;
	return energy > limit - amount ? limit - energy : amount;
}

// FinishSpawningItem sets count to the definition quantity. A later
// script can still change it before Pickup_Battery reads the item.
constexpr int BatteryPickupQuantity( int quantity, int count ) {
	return count ? count : quantity;
}

constexpr int BatteryTransfer( int charge, int reserve ) {
	return charge < 0 || charge >= MAX_BATTERIES || reserve <= 0 ? 0
		   : reserve < MAX_BATTERIES - charge					 ? reserve
																 : MAX_BATTERIES - charge;
}

constexpr int GonkReserve( int skill ) {
	return skill <= 0 ? 2000 : skill == 1 ? 1875 : 1250;
}

constexpr bool AcceptSecurityKey( int count ) {
	return count < MAX_SECURITY_KEYS;
}

constexpr int FreeSecurityKeySlot( const char *const ( &messages )[ MAX_SECURITY_KEYS ] ) {
	for ( int i = 0; i < MAX_SECURITY_KEYS; ++i ) {
		if ( !messages[ i ] || !*messages[ i ] ) {
			return i;
		}
	}
	return -1;
}

// Touch_Item excludes the legacy walker pilot as CLASS_ATST, unlike
// an ordinary mounted rider whose own class remains unchanged.
constexpr bool PickupActorSP( int health, bool walker, bool excludedClass ) {
	return health > 0 && !walker && !excludedClass;
}

constexpr bool HoldableRoomSP( int count ) {
	return count < 5;
}

// BG_CanItemBeGrabbed caps each inventory item from electrobinoculars
// through sentry separately. INV_GOODIE_KEY follows that range in both games.
// A key still attached to its carrier belongs to NPC_Touch, not Touch_Item.
constexpr bool CanTakeHoldableNPCSP( int count, bool goodie, bool carrier ) {
	return !carrier && ( goodie || HoldableRoomSP( count ) );
}

constexpr bool TargetGiveNPCSP( gameTitle_t title, int flags, bool playerTeam, bool droppedEligible, bool goal ) {
	if ( title == GAME_JK3 ) {
		// Academy's ITMSF_NOPLAYER tests a nonzero client number despite
		// its name. An eligible dropped weapon must be the NPC's goal.
		return !( flags & 2 ) && ( droppedEligible ? goal : ( flags & 4 ) != 0 );
	}
	return title == GAME_JK2 && !( flags & ( playerTeam ? 4 : 2 ) ) && ( droppedEligible || ( flags & 6 ) );
}

constexpr bool TargetGivePlayerSP( gameTitle_t title, int flags, bool use, int movementTime, bool held,
								   bool knockedDown ) {
	// Outcast ITMSF_MONSTER and Academy ITMSF_ALLOWNPC both reject the player.
	if ( movementTime > 0 || held || knockedDown || ( flags & 4 ) ) {
		return false;
	}
	return title != GAME_JK3 || !( flags & 128 ) || use;
}

// Cmd_UseInventory_f omits the Academy bacta slot, even though its
// explicit use_bacta command still consumes carried canisters.
constexpr bool UseSelectedItemSP( bool academy, int slot ) {
	return slot >= 0 && slot < 5 && ( !academy || slot != 1 );
}

// Keep existing save IDs while traversing the g_items.h inventory order.
constexpr int InventorySlotSP( int index ) {
	return index == 2 ? 4 : index == 3 ? 2 : index == 4 ? 3 : index;
}

constexpr int BactaHealthSP( int health, int maximum ) {
	if ( health <= 0 || health >= maximum ) {
		return health;
	}
	return maximum - health < 25 ? maximum : health + 25;
}

constexpr bool SeekerReadySP( int count, int now, int until ) {
	return count > 0 && now > until;
}

int CountHoldableSP( const idPlayer &player, const char *counter );
int InventoryCountSP( const idPlayer &player, int slot );
bool HasHoldableSP( const idPlayer &player, int slot );
void SelectHoldableSP( idPlayer &player, int step );

bool CanPickUpWeapons( const char *kind, bool academy );
bool PickupActorSP( idActor &actor );
const char *HoldableCounterSP( const idDict &item, const char *source );
void TouchCampaignItemSP( idEntity &actor, idItem &item );
bool GrantArsenalSlotSP( idPlayer &player, int slot, bool updateHud );

constexpr bool LearnHolocronSP( int count, int level, bool known ) {
	return count >= 0 && count < 4 && ( !known || count > level );
}

bool PickupHolocronSP( idActor &actor, const idDict &item );
bool IsLooseCampaignItem( const idDict &item );
bool CanGiveItemSP( idActor &actor, const idItem &item, int flags );
bool GoodieKey( const idDict &item );
const char *SecurityKeyName( const idDict &item );
void SetKeyIdentity( idDict &item, const char *name, bool goodie );
void DropKeySP( idActor &actor );
void ReleaseCorpseKeySP( idEntity &key );

// Despite LaunchItem's comment only named security keys are exempt.
constexpr bool ExpireKeySP( bool goodie, bool targeted ) {
	return goodie && !targeted;
}
bool SecurityKeyGive( idActor &actor, const char *name );
bool SecurityKeyCheck( idActor &actor, const char *name );
void SecurityKeyTake( idActor &actor, const char *name );
bool GoodieKeyTake( idPlayer &player );

} // namespace jkx
