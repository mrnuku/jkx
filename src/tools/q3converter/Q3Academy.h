// Copyright (C) 2026 JKX
#pragma once
#include "Q3Assets.h"

namespace q3converter {
struct arena_t;
bool ReadSiegeSaberTypes( assetSet_t &assets, idDict &types );
bool ReadArenaTextTable( assetSet_t &assets, const char *language, const char *table, idDict &values );
bool ReadClassicLabels( assetSet_t &assets, const char *language, idStr &definition, idStr &output );
bool BuildMutantBreath( assetSet_t &assets, idStr &output, idDict &imagesByShader );
bool BuildSandPulse( assetSet_t &assets, const char *name, idStr &output, idList<idStr> &sounds );
bool ExportTargetBeamMedia( assetSet_t &assets, bool academy );
bool BobaDustGraph( assetSet_t &assets, idStr &output );
bool WriteAsset( const idStr &name, const void *bytes, int size );
bool ReadOutcastNPCProfile( assetSet_t &assets, const char *role, idDict &profile );
bool GalakAttachments( assetSet_t &assets, idStr &output );
bool DroidHand( assetSet_t &assets, const idStr &model, const idStr &rig, idStr &output );
bool ReadSmallDroidProfile( assetSet_t &assets, const char *role, idDict &profile );
bool SmallDroids( assetSet_t &assets, idStr &out );
bool ReadArenaSounds( assetSet_t &assets, const idStr &model, const idStr &root, const idDict &counts,
					  const idDict &first, idDict &commands, idDict &samples, idStr &shaders );
bool ReadArenaNPCProfile( assetSet_t &assets, const char *role, idDict &profile, bool campaign );
bool BindArenaHumanoidEvents( assetSet_t &assets, const idStr &actor, idStr &output, int modelStart, const idStr &model,
							  const idStrList &poses );
bool BuildArsenalData( assetSet_t &assets, bool academy, idStr &output );
bool ExportArsenalBatch( assetSet_t &assets, bool academy );
bool ReadAcademyLoading( assetSet_t &assets, const char *table, const char *reference, idStr &decl );
bool ReadSiegeLabels( assetSet_t &assets, const char *language, const char *const *keys, int count, int first,
					  idStr &output );
bool ReadAcademyMenuLabels( assetSet_t &assets, const char *language, const char *const *keys, int count, int first,
							idStr &output );
bool ExportAcademyTargetPrint( assetSet_t &assets );
// A joint belongs to the first channel that claims it. Keep the face
// subtree independent of both locomotion and upper-body combat.
inline constexpr const char playerChannels[] = "channel torso ( *lower_lumbar *Motion -*face )\n"
											   "channel legs ( *origin -*lower_lumbar -*Motion -*face )\n"
											   "channel head ( *face )\n";
bool PublishWalkIKDefinition( const idStr &output, idStr definition );
bool ExportSharedEffectMaterials( assetSet_t &assets );
bool BindCampaignImage( const assetReference_t &source, const idList<byte> &bytes, idStr &path );
bool BindCampaignSound( assetSet_t &assets, const char *member, idStr &wave );
bool BuildCampaignSound( assetSet_t &assets, const char *member, idFile_Memory &audio );
bool BindCrawlAudio( assetSet_t &assets, bool batch, idStr &wave, idStrList &owned );
bool CampaignMovieDuration( assetSet_t &assets, const char *name, bool crawl, int &duration, bool publish = false );
bool DroidMuzzles( assetSet_t &assets, const idStr &model, const idStr &rig, int count, idStr &output );
bool AcademyScepterTags( assetSet_t &assets, idStr &output );
bool AcademySwordTag( assetSet_t &assets, idStr &output );
bool ReadShockRipple( idLexer &lex, int &rings, idStr &profile );
bool ReadExplosionShake( assetSet_t &assets, const idStr &path, idStr &output );
void ShockRippleStages( idStr &materials, const idStr &path );
bool ExportBossEffects( assetSet_t &assets, bool academy, idStr &definitions );
bool AcademyBladeTag( assetSet_t &assets, const char *path, int blade, idStr &output );
bool BindProtocolRig( assetSet_t &assets, const idStr &mesh, bool outcast, idDict &seen, idStr &out );

struct mechAlias_t {
	const char *alias;
	const char *clip;
	float		speed;
};

inline constexpr mechAlias_t mechAliases[] = { { "idle", "BOTH_STAND1", 0 },
											   { "walk", "BOTH_WALK1", 45 },
											   { "run", "BOTH_RUN1", 150 },
											   { "pain", "BOTH_PAIN1", 0 },
											   { "death", "BOTH_DEATH1", 0 } };
bool ExportGalakMech( assetSet_t &assets );
bool ExportLegacyWalker( assetSet_t &assets );
bool ExportMovementMedia( assetSet_t &assets, bool academy );
bool BuildObjectImpactEffects( assetSet_t &assets, const idStr &root, idStr &effects, idStr &materials,
							   idList<idStr> &samples, uint64_t &work, bool punch = false );
bool BuildGasTankEffects( assetSet_t &assets, const idStr &root, idDict &images, idStr &materials, idStr &effects );
bool ExportAcademyCampaign( assetSet_t &assets, const idCmdArgs &args );
}
