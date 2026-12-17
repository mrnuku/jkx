#pragma once
#include "../GameVariant.h"

// Raven NPC_senses.cpp, shared G_CheckAlertEvents selection for ordinary listeners.
namespace jkx {

enum class alertLevel_t {
	MINOR,
	SUSPICIOUS,
	DISCOVERED,
	DANGER,
	DANGER_GREAT
};
enum class alertType_t {
	SOUND,
	SIGHT
};

enum class alertSense_t {
	BOTH,
	SOUND,
	SIGHT
};

struct alertQuery_t {
	gameVariant_t variant;
	alertSense_t  sense;
	int			  lastAlertID;
	int			  selfSpawnId;
};

constexpr int AlertID( gameTitle_t title, alertType_t type, int counter ) {
	// Academy AddSoundEvent pre-increments, but AddSightEvent still
	// post-increments. A sound followed by sight can share the remembered ID.
	return title == GAME_JK3 && type == alertType_t::SOUND ? counter + 1 : counter;
}

// The caller visits the level's events in insertion order. Hearing and vision
// have independent spatial tests. An ordinary sound can pass through a wall.
template<class Listener, class Events>
int BestAlertEvent( const Listener &listener, const Events &events, int count, int ignoreAlert = -1,
					alertLevel_t minimum = alertLevel_t::MINOR, bool requireOwner = false,
					alertQuery_t query = { gameVariant_t::JK2SP, alertSense_t::BOTH, -1, -1 } ) {
	const bool academy	 = query.variant == gameVariant_t::JK3SP;
	int bestSound = -1;
	int bestSight = -1;
	for ( int index = 0; index < count; ++index ) {
		const bool	sound			= events[ index ].type == alertType_t::SOUND;
		// Raven's Outcast scans both senses and compares the pool slot even
		// when patrol supplies an ID. Academy distinguishes IDs from slots.
		if ( academy && query.sense == ( sound ? alertSense_t::SIGHT : alertSense_t::SOUND ) ) {
			continue;
		}
		if ( ( academy ? events[ index ].id : index ) == ignoreAlert || events[ index ].level < minimum ||
			 ( requireOwner && !listener.HasOwner( events[ index ] ) ) ) {
			continue;
		}
		const float senseRange		= sound ? listener.earshot : listener.visrange;
		const float radius			= events[ index ].radius;
		const float distanceSquared = listener.DistanceSquared( events[ index ] );
		if ( distanceSquared > senseRange * senseRange || distanceSquared > radius * radius ) {
			continue;
		}
		if ( !sound && !listener.InFOV( events[ index ] ) ) {
			continue;
		}
		if ( ( !sound || events[ index ].needLOS ) && !listener.ClearLOS( events[ index ] ) ) {
			continue;
		}
		int &best = sound ? bestSound : bestSight;
		if ( best < 0 || events[ index ].level >= events[ best ].level ) {
			best = index;
		}
	}
	// Raven G_CheckAlertEvents gives sound the tie. Distance only gates
	// eligibility. Academy tries sound if the winning sight cannot be remembered.
	if ( bestSight >= 0 && ( bestSound < 0 || events[ bestSight ].level > events[ bestSound ].level ) ) {
		if ( !academy || ( events[ bestSight ].id != query.lastAlertID &&
						   events[ bestSight ].ownerSpawnId != query.selfSpawnId ) ) {
			return bestSight;
		}
	}
	if ( academy && bestSound >= 0 &&
		 ( events[ bestSound ].id == query.lastAlertID || events[ bestSound ].ownerSpawnId == query.selfSpawnId ) ) {
		return -1;
	}
	return bestSound;
}
}
