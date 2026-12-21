#pragma once

#if defined( JKX_NCNN )
class idCmdArgs;
class idStr;

namespace jkxUpscale {
// Probe one Vulkan tile. Failure selects original textures without CPU inference.
bool Recommend( idStr &model, int &workers );
// Main-thread lifecycle. Keep at most one image active and one unused permit.
// Poll returns 0 while running, 1 with a verified directory, or -1 on error.
// Cancel joins the worker before any engine or Vulkan teardown.
bool Begin( const char *image, const char *model );
// Cache-only miss leaves no active job and never opens models or a GPU.
bool BeginCached( const char *image, const char *model );
void AllowTile( );
int Poll( idStr &base );
void Cancel( );
void Command( const idCmdArgs &args );
}
#endif
