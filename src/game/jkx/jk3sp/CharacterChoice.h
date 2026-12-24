#pragma once

namespace jkx {
// Item_Multi_FindCvarByValue falls back to zero before the signed step.
// Indexed feeder selections reject a stale row instead of wrapping it.
constexpr int CharacterChoiceIndexJK3SP( int count, int current, int step, int index ) {
	if ( count <= 0 ) {
		return -1;
	}
	if ( !step ) {
		return index >= 0 && index < count ? index : -1;
	}
	const int start = current < 0 || current >= count ? 0 : current;
	if ( step < 0 ) {
		return start == 0 ? count - 1 : start - 1;
	}
	return start + 1 == count ? 0 : start + 1;
}
}
