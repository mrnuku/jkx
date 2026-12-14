#pragma once
#include "../../ai/JediTactics.h"

// Raven Academy AI_Jedi.cpp, Jedi_Aggression and Jedi_ReCalcParryTime.
namespace jkx {
inline int JediAggressionJK3( int aggression, bool friendly, bool desann ) {
	const int lower = friendly ? 1 : desann ? 5 : 3;
	const int upper = friendly ? 7 : desann ? 20 : 10;
	return aggression < lower ? lower : aggression > upper ? upper : aggression;
}
}
