// Copyright (C) 2026 JKX
#include "../../../src/tools/q3converter/Q3Rotor.h"

static_assert( q3converter::MoverModelAttachment( true, false, false, false ) );
static_assert( q3converter::MoverModelAttachment( true, true, false, false ) );
static_assert( !q3converter::MoverModelAttachment( false, true, false, false ) );
static_assert( !q3converter::MoverModelAttachment( false, false, true, false ) );
static_assert( !q3converter::MoverModelAttachment( true, false, false, true ) );
static_assert( q3converter::TrainRootAttachment( false, true, false, false, true ) );
static_assert( !q3converter::TrainRootAttachment( true, true, false, false, true ) );
static_assert( !q3converter::TrainRootAttachment( false, true, true, false, true ) );
static_assert( !q3converter::TrainRootAttachment( false, true, false, true, true ) );
static_assert( !q3converter::TrainRootAttachment( false, false, false, false, true ) );
static_assert( !q3converter::TrainRootAttachment( false, true, false, false, false ) );
static_assert( q3converter::MoverModelScale( true, true, true, 125 ) == 1.25f );
static_assert( q3converter::MoverModelScale( true, true, true, 0 ) == 1.0f );
static_assert( q3converter::MoverModelScale( true, true, false, 125 ) == 1.0f );
static_assert( q3converter::MoverModelScale( true, false, true, 125 ) == 1.0f );
static_assert( q3converter::MoverModelScale( false, true, true, 125 ) == 1.0f );
