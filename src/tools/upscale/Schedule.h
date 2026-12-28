// Copyright (C) 2026 JKX
#pragma once
#if defined( JKX_NCNN )
namespace jkxUpscale {
void StartMap( const char *map );
void EndMap( );
void Frame( );
void Precompute( const idCmdArgs &args );
}
#endif
