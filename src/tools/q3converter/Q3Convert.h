#ifndef __Q3_CONVERTER_COMMAND_H__
#define __Q3_CONVERTER_COMMAND_H__
class idCmdArgs;

namespace q3converter {
bool RunJobs( const char *path, const char *retail );
void Convert_f( const idCmdArgs &args );
}
#endif
