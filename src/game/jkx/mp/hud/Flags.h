#pragma once

namespace jkx {
struct flagStatusMP_t {
	int	 x;
	int	 y;
	bool red;
	bool crossed;
};

// Both games put the stolen enemy flag first. A dropped flag consumes
// no slot, so a lone warning remains at the first position.
constexpr flagStatusMP_t FlagStatusMP( bool academy, bool redPlayer, bool own, bool haveEnemy ) {
	const int offset = own && haveEnemy ? 36 : 2;
	return { academy ? 60 : offset, academy ? 290 - offset : 365, own == redPlayer, own };
}

constexpr bool FlagTakeSoundMP( bool otherAtBase, int lastTaken, int now ) {
	return otherAtBase || lastTaken <= now - 10000;
}
}
