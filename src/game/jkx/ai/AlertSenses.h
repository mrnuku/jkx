#pragma once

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

// The caller visits the level's events in insertion order. Hearing and vision
// have independent spatial tests. An ordinary sound can pass through a wall.
template<class Listener, class Events>
int BestAlertEvent( const Listener &listener, const Events &events, int count, int skipIndex = -1,
					alertLevel_t minimum = alertLevel_t::MINOR, bool requireOwner = false ) {
	int bestSound = -1;
	int bestSight = -1;
	for ( int index = 0; index < count; ++index ) {
		const bool	sound			= events[ index ].type == alertType_t::SOUND;
		if ( index == skipIndex || events[ index ].level < minimum ||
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
	if ( bestSight >= 0 && ( bestSound < 0 || events[ bestSight ].level > events[ bestSound ].level ) ) {
		return bestSight;
	}
	return bestSound;
}
}
