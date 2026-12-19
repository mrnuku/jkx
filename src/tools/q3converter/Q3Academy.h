#pragma once
#include "Q3Assets.h"

namespace q3converter {
bool PublishWalkIKDefinition( const idStr &output, idStr definition );
bool BuildCampaignSound( assetSet_t &assets, const char *member, idFile_Memory &audio );
bool BuildCrawlAudio( assetSet_t &assets, const char *local, idFile_Memory &audio, idStr &binding );
bool AcademyMovieDuration( assetSet_t &assets, const char *name, bool crawl, int &duration );
bool AcademyScepterTags( assetSet_t &assets, idStr &output );
bool AcademyBladeTag( assetSet_t &assets, const char *path, int blade, idStr &output );
bool ExportGalakMech( assetSet_t &assets );
bool ExportLegacyWalker( assetSet_t &assets );
bool ExportAcademyCampaign( assetSet_t &assets, const idCmdArgs &args );
}
