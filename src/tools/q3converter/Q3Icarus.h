#ifndef __Q3_CONVERTER_ICARUS_H__
#define __Q3_CONVERTER_ICARUS_H__

#include "Q3Bsp.h"

class idFile;

namespace q3converter {

enum icarusError_t {
	ICARUS_OK,
	ICARUS_BAD_HEADER,
	ICARUS_BAD_BLOCK,
	ICARUS_BAD_MEMBER,
	ICARUS_LIMIT,
	ICARUS_CANCELLED
};

struct icarusMember_t {
	uint32_t			 type;
	const unsigned char *data;
	int					 length;
	const char *Text( ) const;
};

struct icarusInstruction_t {
	uint32_t	  opcode;
	int			  offset;
	int			  nextOffset;
	int			  memberCount;
	unsigned char flags;
};

class icarusView_t {
public:
	static const int MAX_BYTES		   = 16 * 1024 * 1024;
	static const int FIRST_INSTRUCTION = 8;
	bool Open( const unsigned char *data, int length, const bspSettings_t &limits = bspSettings_t( ) );
	icarusError_t Error( ) const;
	int ErrorOffset( ) const;
	int Count( ) const;
	bool ReadInstruction( int offset, icarusInstruction_t &out ) const;
	bool ReadMember( const icarusInstruction_t &instruction, int index, icarusMember_t &out ) const;
	const char *LiteralDependency( const icarusInstruction_t &instruction ) const;

private:
	bool DecodeInstruction( int offset, icarusInstruction_t &out, int &badOffset, icarusError_t &error ) const;
	bool DecodeMember( int &cursor, icarusMember_t &out ) const;
	const unsigned char *bytes		 = NULL;
	int					 size		 = 0;
	int					 count		 = 0;
	icarusError_t		 error		 = ICARUS_BAD_HEADER;
	int					 errorOffset = 0;
};

struct icarusTranslation_t {
	int		 offset		  = -1;
	uint32_t opcode		  = 0;
	int		 instructions = 0;
	bool	 writeFailed  = false;
};

bool CanonicalIcarusPath( const char *value, char ( &out )[ 512 ] );

// A null file checks the same translation rules without emitting output.
enum icarusSoundMode_t {
	ICARUS_SOUND_DEFAULT,
	ICARUS_SOUND_ATTENUATED,
	ICARUS_SOUND_GLOBAL
};

// An empty successful path explicitly completes an unavailable voice cue without playback.
typedef bool ( *icarusSound_t )( const char *sample, int offset, icarusSoundMode_t mode, char ( &path )[ 128 ],
								 void *context );
bool WriteIcarusScript( const icarusView_t &script, const char *stem, idFile *file, icarusTranslation_t &result,
						icarusSound_t sound = NULL, void *context = NULL );
// Actor-owned spawn callback only.
bool WriteIcarusActorPatrolScript( const icarusView_t &script, const char *stem, idFile *file,
								   icarusTranslation_t &result );
bool WriteIcarusTimedUseCycle( const icarusView_t &script, int runner, idFile *file, icarusTranslation_t &result );
// The loader receives a canonical archive member and must honor maximumBytes.
// Output is committed only once the entire literal RUN closure translates.
typedef bool ( *icarusRunLoad_t )( const char *path, idList<unsigned char> &bytes, int maximumBytes, void *context );
bool WriteIcarusScriptWithRuns( const icarusView_t &script, const char *sourcePath, const char *stem, idFile *file,
								icarusTranslation_t &result, char ( &failurePath )[ 512 ], uint64_t &remainingWork,
								icarusRunLoad_t load, void *loadContext, icarusSound_t sound = NULL,
								void *soundContext = NULL );
} // namespace q3converter
#endif
