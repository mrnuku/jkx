#pragma once

namespace jkx {

struct mineAttack_t {
	const char *animation;
	int			duration;
	int			impact;
	int			damage;
};

// Keep Raven's short circuit: an elevated enemy gets a separate chance
// at the leap before the ordinary attack draw.
template<class Draw> constexpr mineAttack_t MineAttackSP( float height, Draw &draw ) {
	if ( ( height > 10 && draw( ) > 0.1f ) || draw( ) > 0.8f ) {
		return { "BOTH_ATTACK4", 1750 + static_cast<int>( draw( ) * 200 ), 950, 10 };
	}
	if ( draw( ) > 0.5f ) {
		if ( draw( ) > 0.8f ) {
			return { "BOTH_ATTACK3", 850, 400, 10 };
		}
		return { "BOTH_ATTACK1", 850, 450, 5 };
	}
	return { "BOTH_ATTACK2", 1250, 700, 5 };
}

constexpr bool MineSensePlayerSP( float distanceSquared ) {
	return distanceSquared < 256 * 256;
}

constexpr bool MineAdvanceSP( float distanceSquaredXY, bool waiting, bool attackDone ) {
	return ( distanceSquaredXY > 54 * 54 || waiting ) && attackDone;
}

constexpr bool MineInterruptSP( int damage ) {
	return damage >= 10;
}

}
