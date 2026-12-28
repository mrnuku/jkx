// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/Reaction.h"
#include "../../../src/game/jkx/ai/DroidPain.h"

namespace {
struct cueDraw_t {
	int draw;
	int bound = 0;

	constexpr int operator( )( int range ) {
		bound = range;
		return draw;
	}
};

constexpr bool CheckDroidChatterDraws( ) {
	cueDraw_t random{ 1 };
	if ( jkx::DroidNoiseDueJK3MP( 50, 50, true, random ) || !jkx::DroidNoiseDueJK3MP( 51, 50, false, random ) ||
		 random.bound ) {
		return false;
	}
	if ( jkx::DroidNoiseDueJK3MP( 51, 50, true, random ) || random.bound != 21 ) {
		return false;
	}
	random.draw = 0;
	return jkx::DroidNoiseDueJK3MP( 101, 50, true, random );
}

constexpr bool CheckResistanceDraws( ) {
	cueDraw_t random{ 1 };
	if ( jkx::JediResistanceCue( true, random )[ 4 ] != 'c' || random.bound ) {
		return false;
	}
	if ( jkx::JediResistanceCue( false, random )[ 4 ] != 't' || random.bound != 2 ) {
		return false;
	}
	random.draw = 0;
	return jkx::JediResistanceCue( false, random )[ 4 ] == 'g';
}

constexpr bool CheckVictoryApproach( bool close ) {
	int walk = 0;
	int end	 = 0;
	if ( jkx::JediApproachVictoryJK3( 50, walk, end, true ) != jkx::gloatStep_t::Walk || end != 10050 || walk != -1 ) {
		return false;
	}
	const int			   now	= close ? 100 : 10050;
	const jkx::gloatStep_t step = jkx::JediApproachVictoryJK3( now, walk, end, !close );
	return step == ( close ? jkx::gloatStep_t::Stop : jkx::gloatStep_t::Walk ) && end == now &&
		   jkx::JediApproachVictoryJK3( now + 50, walk, end, false ) == jkx::gloatStep_t::Speak && walk == -2 &&
		   jkx::JediApproachVictoryJK3( now + 100, walk, end, false ) == jkx::gloatStep_t::Done;
}

static_assert( CheckDroidChatterDraws( ) );
static_assert( CheckResistanceDraws( ) );
static_assert( CheckVictoryApproach( true ) && CheckVictoryApproach( false ) );
static_assert( jkx::JediVictorySide( false, false, 0, false ) );
static_assert( jkx::JediVictorySide( true, true, 1, true ) );
static_assert( !jkx::JediVictorySide( true, false, 1, true ) );
static_assert( !jkx::JediVictorySide( true, true, 0, true ) );
static_assert( !jkx::JediVictorySide( true, true, 1, false ) );
} // namespace
