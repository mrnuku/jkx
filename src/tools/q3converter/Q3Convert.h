#ifndef __Q3_CONVERTER_COMMAND_H__
#define __Q3_CONVERTER_COMMAND_H__
class idCmdArgs;

namespace q3converter {
class campaignOutput_t {
public:
	virtual ~campaignOutput_t( )			   = default;
	virtual bool PromoteCampaign( )			   = 0;
	virtual bool HasOutput( const char *path ) = 0;
	virtual bool SelectScene( const char *id ) = 0;
};

bool RunJobs( const char *path, const char *retail, campaignOutput_t *output );
void Convert_f( const idCmdArgs &args );
}
#endif
