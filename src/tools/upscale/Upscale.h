// Copyright (C) 2026 JKX
#pragma once

#if defined( JKX_NCNN )
class idCmdArgs;
class idStr;

namespace jkxUpscale {
// Probe one Vulkan tile. Failure selects original textures without CPU inference.
bool Recommend( idStr &model, int &workers, bool verbose = true );
// Optional setup pass after mounting the selected titles. Cancellation
// leaves completed cache entries available to subsequent level loads.
bool PrepareShared( const char *model, int titles, bool ( *progress )( int, int, const char * ) );
// Main-thread lifecycle. Keep at most one image active and one unused permit.
// Poll returns 0 while running, 1 with a verified directory, or -1 on error.
// Cancel joins the worker before any engine or Vulkan teardown.
bool Begin( const char *image, const char *model, bool &cached );
// Synchronous lookup never starts a job, opens models or probes a GPU.
bool Lookup( const char *image, const char *model, idStr &base );
void AllowTile( );
int Poll( idStr &base );
void Cancel( );
void Command( const idCmdArgs &args );
}
#endif
