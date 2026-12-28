// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int BubbleChargeJK3( int armor ) {
	return armor < 250 ? armor + 1 : 250;
}

constexpr int BubbleIntensityJK3( int armor ) {
	return armor > 100 ? armor - 100 : 0;
}

// CheckArmor returns damage saved. Only DEMP and ordinary damage while
// shielded spend armor. The down-shield saber case actually saves 75%.
constexpr int BubbleArmorJK3( int damage, int &armor, bool active, bool immune, bool saber, bool shieldOnly,
							  bool demp ) {
	if ( immune ) {
		return 0;
	}
	if ( !active ) {
		return saber ? damage - int( damage * 0.75f ) : damage;
	}
	if ( saber || shieldOnly ) {
		return 0;
	}
	if ( demp ) {
		armor = 0;
		return damage;
	}
	const int saved = armor < damage ? armor : damage;
	armor -= saved;
	return damage - saved;
}

constexpr bool BubbleShieldReady( int armor, bool down ) {
	return armor > 100 && !down;
}

constexpr bool BubbleShieldContact( float distanceSquared, bool touchedEnemy ) {
	return touchedEnemy || distanceSquared < 75.0f * 75.0f;
}

// This patrol samples the two origins, unlike the usual multi-point eye trace.
constexpr bool SaberDroidInRange( float distanceSquared, float yaw, float pitch ) {
	return distanceSquared <= 64 * 64 && yaw >= -90 && yaw <= 90 && pitch >= -45 && pitch <= 45;
}

constexpr bool SaberDroidAdvance( bool close, float distanceSquared, float reach, bool held, int swing ) {
	return ( !close || distanceSquared >= reach * reach ) && ( !held || swing == 3 );
}

// AI_SaberDroid uses four distinct contact windows, even for the two
// attacks sharing LS_A_L2R. Only the strong cut can run during its swing.
constexpr int SaberDroidPower( int swing, int elapsed, int remaining ) {
	switch ( swing ) {
		case 0:
			return elapsed >= 200 && remaining > 200 ? 2 : 0;
		case 1:
			return elapsed >= 200 && remaining > 300 ? 1 : 0;
		case 2:
			return elapsed >= 150 && remaining > 250 ? 1 : 0;
		case 3:
			return elapsed >= 300 && remaining > 200 ? 3 : 0;
		default:
			return 0;
	}
}
}
