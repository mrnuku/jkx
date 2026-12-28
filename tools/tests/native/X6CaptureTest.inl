// Copyright (C) 2026 JKX
#include "../../../src/framework/MenuCapture.h"

static_assert( openq4::MenuOwnsPress( openq4::MENU_CAPTURE_FORCE, false, true ) );
static_assert( openq4::MenuOwnsPress( openq4::MENU_CAPTURE_VOICE | 1, false, true ) );
static_assert( !openq4::MenuOwnsPress( 3, false, true ) );
static_assert( !openq4::MenuOwnsPress( openq4::menuCaptureMask, true, true ) );
static_assert( !openq4::MenuOwnsPress( openq4::menuCaptureMask, true, false ) );
static_assert( !openq4::EndPointerCapture( openq4::MENU_CAPTURE_NONE, false, true, false ) );
static_assert( !openq4::EndPointerCapture( openq4::MENU_CAPTURE_FORCE, true, false, false ) );
static_assert( openq4::EndPointerCapture( openq4::MENU_CAPTURE_FORCE, false, false, false ) );
static_assert( openq4::EndPointerCapture( openq4::MENU_CAPTURE_VOICE, true, true, false ) );
static_assert( openq4::EndPointerCapture( openq4::MENU_CAPTURE_VOICE, true, false, true ) );
