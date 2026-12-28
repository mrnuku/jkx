// Copyright (C) 2026 JKX
#include "../../../src/tools/q3converter/Q3AmbientBank.h"
#include "../../../src/game/jkx/entity/SpeakerPolicy.h"

// fanblade and fanshaft appear in both banks. reactor_beam appears twice in bmodelSet.
static_assert( q3converter::ReplaceAmbientSet( q3converter::ambientBank_t::LOCAL,
											   q3converter::ambientBank_t::BMODEL ) );
static_assert( q3converter::ReplaceAmbientSet( q3converter::ambientBank_t::BMODEL,
											   q3converter::ambientBank_t::BMODEL ) );
static_assert( !q3converter::ReplaceAmbientSet( q3converter::ambientBank_t::BMODEL,
												q3converter::ambientBank_t::LOCAL ) );
static_assert( !q3converter::ReplaceAmbientSet( q3converter::ambientBank_t::LOCAL,
												q3converter::ambientBank_t::GENERAL ) );
static_assert( jkx::SpeakerRepeatTime( 3000, 0.0f, 0.19f, -0.5f ) == 2950 );
