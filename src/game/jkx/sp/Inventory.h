#pragma once

class idActor;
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
constexpr int ForceCrystalGain( int energy, int quantity, int count = 0 ) {
	const int amount = count ? count : quantity;
	if ( energy < 0 || energy >= 200 || amount <= 0 ) {
		return 0;
	}
	if ( energy >= 100 ) {
		return energy > 175 ? 200 - energy : 25;
	}
	return amount < 125 - energy ? amount : 125 - energy;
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

bool IsLooseCampaignItem( const idDict &item );
bool CanGiveItemSP( idActor &actor, const idItem &item, int flags );
bool GoodieKey( const idDict &item );
const char *SecurityKeyName( const idDict &item );
void SetKeyIdentity( idDict &item, const char *name, bool goodie );
bool SecurityKeyGive( idActor &actor, const char *name );
bool SecurityKeyCheck( idActor &actor, const char *name );
void SecurityKeyTake( idActor &actor, const char *name );
bool GoodieKeyTake( idPlayer &player );

} // namespace jkx
