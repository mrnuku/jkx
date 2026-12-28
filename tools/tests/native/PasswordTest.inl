// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/Password.h"

static_assert( !jkx::PasswordRequiredMP( "" ) );
static_assert( !jkx::PasswordRequiredMP( "NoNE" ) );
static_assert( jkx::PasswordRequiredMP( "N" ) );
static_assert( jkx::PasswordRequiredMP( "none " ) );
static_assert( jkx::PasswordRequiredMP( " none" ) );
static_assert( jkx::PasswordRequiredMP( "0" ) );
static_assert( jkx::PasswordMatchesMP( false, "NONE", "ignored" ) );
static_assert( jkx::PasswordMatchesMP( true, "", "" ) );
static_assert( !jkx::PasswordMatchesMP( false, "Ab", "ab" ) );
static_assert( !jkx::PasswordMatchesMP( true, "Ab", "A" ) );
static_assert( !jkx::PasswordMatchesMP( true, "Ab", "Abc" ) );
static_assert( jkx::PasswordMatchesMP( false, "Ab", "Ab" ) );
static_assert( jkx::PasswordMatchesMP( true, "%a%%", ".a.." ) );
static_assert( !jkx::PasswordMatchesMP( false, "%a%%", ".a.." ) );
