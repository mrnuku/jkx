#pragma once

namespace jkx {

// A slot may be recycled between acknowledged snapshots without leaving PVS.
constexpr bool EnteredReplicaJK3MP( int current, int acknowledged, int previous, bool wasVisible ) {
	return current == acknowledged && ( !wasVisible || acknowledged != previous );
}

constexpr bool RevealCorpseJK3MP( bool wasHidden, bool hidden, bool dead ) {
	return wasHidden && !hidden && dead;
}

}
