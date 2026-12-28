// Copyright (C) 2026 JKX
#pragma once

#include "openq4_build_id_generated.h"

// Keep window branding independent of engine, save and network identifiers.
#ifdef JKX_VERSION_STRING
#define SYS_APP_NAME "JKX"
#define SYS_APP_VERSION JKX_VERSION_STRING
#define SYS_WINDOW_TITLE SYS_APP_NAME " " JKX_VERSION_STRING
#define SYS_SPLASH_LABEL SYS_WINDOW_TITLE
#else
#define SYS_APP_NAME GAME_NAME
#define SYS_APP_VERSION PROJECT_VERSION
#define SYS_WINDOW_TITLE GAME_WINDOW_TITLE
#define SYS_SPLASH_LABEL ENGINE_VERSION
#endif
