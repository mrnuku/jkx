// Copyright (C) 2026 JKX
#include "../../../src/framework/SessionBrowser.h"

static_assert( jkx::ScanDemoChildren( 0, 0, 0 ) );
static_assert( jkx::ScanDemoChildren( 7, 2047, 2047 ) );
static_assert( !jkx::ScanDemoChildren( 8, 0, 0 ) );
static_assert( !jkx::ScanDemoChildren( 1, 2048, 0 ) );
static_assert( !jkx::ScanDemoChildren( 1, 3, 2048 ) );
static_assert( !jkx::DemoSubfolder( "demos/final.mvd" ) );
static_assert( jkx::DemoSubfolder( "demos/round one/final.mvd" ) );
static_assert( jkx::IncludeInstalledModFilters( true, 1 ) );
static_assert( jkx::IncludeInstalledModFilters( true, -1 ) );
static_assert( !jkx::IncludeInstalledModFilters( true, 0 ) );
static_assert( !jkx::IncludeInstalledModFilters( false, 1 ) );
