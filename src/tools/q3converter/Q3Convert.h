// Copyright (C) 2026 JKX
#ifndef __Q3_CONVERTER_COMMAND_H__
#define __Q3_CONVERTER_COMMAND_H__
class idCmdArgs;

namespace q3converter {
class campaignOutput_t {
public:
	virtual ~campaignOutput_t( )			   = default;
	virtual bool PromoteCampaign( bool sharedScene ) = 0;
	virtual bool HasOutput( const char *path ) = 0;
	virtual bool SelectScene( const char *id ) = 0;
	virtual bool RestoreScene( const char *recipe, bool &restored ) = 0;
	virtual bool RecordScene( )										= 0;
};

bool RunJobs( const char *path, const char *retail, campaignOutput_t *output );
#ifdef JKX_SETUP
bool InstallTitle( const char *title, const char *base, const char *destination );
#endif
bool TranslateBehavior( const char *path, const char *stem, bool academy, bool arena, bool declarations,
						void ( *emit )( void *, const char *, int ), void *context );
void Convert_f( const idCmdArgs &args );
}
#endif
