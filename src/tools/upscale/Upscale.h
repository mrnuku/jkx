#pragma once

#if defined( JKX_NCNN )
class idCmdArgs;
class idStr;

namespace jkxUpscale {
// Probe one Vulkan tile. Failure selects original textures without CPU inference.
bool Recommend( idStr &model, int &workers );
void Command( const idCmdArgs &args );
}
#endif
