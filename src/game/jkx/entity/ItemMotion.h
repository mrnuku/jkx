// Copyright (C) 2026 JKX
#pragma once

class idEntity;
class idItem;

namespace jkx {

bool NoDrop( idEntity &entity, const idVec3 &origin );
void WakeDropSP( idItem &item );

constexpr float DROP_ITEM_RADIUS = 15.0f;

// G_BounceItem uses the raw hilt model, unlike a recallable flying blade.
constexpr float SaberItemPitchJK3( bool boltToWrist ) {
	return boltToWrist ? 0.0f : 90.0f;
}

enum class itemContact_t {
	Remove,
	Embedded,
	Settle,
	Bounce
};

constexpr itemContact_t ItemContact( bool multiplayer, bool noDrop, bool startSolid, float normalZ, float outgoingZ ) {
	if ( noDrop ) {
		return itemContact_t::Remove;
	}
	if ( !multiplayer && startSolid ) {
		return itemContact_t::Embedded;
	}
	return normalZ > 0.0f && outgoingZ < 40.0f ? itemContact_t::Settle : itemContact_t::Bounce;
}

// G_BounceItem uses physicsBounce, independent of the EF/FL_BOUNCE_HALF flag.
// LaunchItem leaves that field zero. G_SpawnItem initializes map items to 0.5.
inline idVec3 BounceItem( const idVec3 &velocity, const idVec3 &normal, float physicsBounce ) {
	return ( velocity - normal * ( 2.0f * ( velocity * normal ) ) ) * physicsBounce;
}

inline idVec3 RestItem( const idVec3 &contact, bool multiplayer ) {
	if ( !multiplayer ) {
		return contact;
	}
	// The MP games add one unit of clearance before truncating all three axes.
	idVec3 snapped;
	snapped.x = static_cast<int>( contact.x );
	snapped.y = static_cast<int>( contact.y );
	snapped.z = static_cast<int>( contact.z + 1.0f );
	return snapped;
}

}
