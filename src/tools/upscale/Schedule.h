// Copyright (C) 2026 JKX
#pragma once
#if defined( JKX_NCNN )
namespace jkxUpscale {
struct LoadingProgress {
	int completed;
	int total;
	int hits;
	int secondsLeft;
};

const LoadingProgress *MapProgress( );
void StartMap( const char *map );
void EndMap( );
void Frame( );
void Precompute( const idCmdArgs &args );
}
#endif
