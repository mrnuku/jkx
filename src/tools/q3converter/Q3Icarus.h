// Copyright (C) 2026 JKX
#ifndef __Q3_CONVERTER_ICARUS_H__
#define __Q3_CONVERTER_ICARUS_H__

#include "Q3Bsp.h"

class idFile;
class idDict;

namespace q3converter {

// ICARUS 1.57 on-disk values, named as in Raven's tokenizer and interpreter.
namespace ravenIcarus {
enum token_t : uint32_t {
	TK_STRING		= 4,
	TK_INT			= 5,
	TK_FLOAT		= 6,
	TK_IDENTIFIER	= 7,
	TK_VECTOR		= 14,
	TK_GREATER_THAN = 15,
	TK_LESS_THAN	= 16,
	TK_EQUALS		= 17,
	TK_NOT			= 18
};

enum opcode_t : uint32_t {
	ID_AFFECT	 = 19,
	ID_SOUND	 = 20,
	ID_MOVE		 = 21,
	ID_ROTATE	 = 22,
	ID_WAIT		 = 23,
	ID_BLOCK_END = 25,
	ID_SET		 = 26,
	ID_LOOP		 = 27,
	ID_PRINT	 = 29,
	ID_USE		 = 30,
	ID_FLUSH	 = 31,
	ID_RUN		 = 32,
	ID_KILL		 = 33,
	ID_REMOVE	 = 34,
	ID_CAMERA	 = 35,
	ID_GET		 = 36,
	ID_RANDOM	 = 37,
	ID_IF		 = 38,
	ID_ELSE		 = 39,
	ID_TASK		 = 41,
	ID_DO		 = 42,
	ID_DECLARE	 = 43,
	ID_FREE		 = 44,
	ID_SIGNAL	  = 46,
	ID_WAITSIGNAL = 47,
	ID_PLAY		 = 48,
	ID_TAG		 = 49,
	ID_EOF		 = 50
};

enum subtype_t : uint32_t {
	TYPE_ANGLES	 = 53,
	TYPE_ORIGIN	 = 54,
	TYPE_INSERT	 = 55,
	TYPE_FLUSH	 = 56,
	TYPE_PAN	 = 57,
	TYPE_ZOOM	 = 58,
	TYPE_MOVE	 = 59,
	TYPE_FADE	 = 60,
	TYPE_PATH	  = 61,
	TYPE_ENABLE	 = 62,
	TYPE_DISABLE = 63,
	TYPE_SHAKE	 = 64,
	TYPE_ROLL	  = 65,
	TYPE_TRACK	 = 66,
	TYPE_DISTANCE = 67,
	TYPE_FOLLOW	 = 68
};
} // namespace ravenIcarus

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
	bool Open( const unsigned char *data, int length, const bspSettings_t &limits = bspSettings_t( ),
			   bool academySource = false );

	// Borrow validated instruction bytes while routing a linked program.
	const unsigned char *Data( ) const {
		return bytes;
	}

	bool AcademySource( ) const {
		return academy;
	}
	icarusError_t Error( ) const;
	int ErrorOffset( ) const;
	int Count( ) const;
	bool ReadInstruction( int offset, icarusInstruction_t &out ) const;
	bool ReadMember( const icarusInstruction_t &instruction, int index, icarusMember_t &out ) const;
	bool BrushOwnerOperation( const icarusInstruction_t &instruction, bool &motion ) const;
	const char *LiteralAnimation( const icarusInstruction_t &instruction ) const;
	const char *LiteralDependency( const icarusInstruction_t &instruction ) const;

private:
	bool academy = false;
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
	const char *reason		 = NULL;
	bool		ownerMotion	 = false;
};

// Academy SP objectives.h identifiers, shared by script validation and localization.
constexpr int OUTCAST_FAILURE_COUNT = 10;
const char *CampaignFailureKey( int index );
const char *AcademyMissionKey( int index, bool failure );
int AcademyMissionId( const char *key, bool failure );

bool CanonicalIcarusPath( const char *value, char ( &out )[ 512 ] );
bool ArenaUseScript( const icarusView_t &script, icarusTranslation_t &failure );

bool WriteIcarusDeclarations( idFile *file, icarusTranslation_t &result );

// A null file checks the same translation rules without emitting output.
enum icarusSoundMode_t {
	ICARUS_SOUND_DEFAULT,
	ICARUS_SOUND_ATTENUATED,
	ICARUS_SOUND_GLOBAL,
	ICARUS_SOUND_LOOP,
	ICARUS_SOUND_ARENA
};

// An empty successful path completes an unavailable SP one-shot without playback.
typedef bool ( *icarusSound_t )( const char *sample, int offset, icarusSoundMode_t mode, char ( &path )[ 128 ],
								 void *context );
bool WriteIcarusScript( const icarusView_t &script, const char *stem, idFile *file, icarusTranslation_t &result,
						icarusSound_t sound = NULL, void *context = NULL, bool actorSpawn = false );
// Actor-owned spawn callback only.
bool WriteIcarusActorPatrolScript( const icarusView_t &script, const char *stem, idFile *file,
								   icarusTranslation_t &result );
bool WriteIcarusTimedUseCycle( const icarusView_t &script, int runner, idFile *file, icarusTranslation_t &result,
							   const idList<const char *> *absentTargets = NULL );
// The loader receives a canonical archive member and must honor maximumBytes.
// Output is committed only once the entire literal RUN and behavior callback closure translates.
typedef bool ( *icarusRunLoad_t )( const char *path, idList<unsigned char> &bytes, int maximumBytes, void *context );

struct icarusRoffRequest_t {
	char receiver[ 128 ];
	char path[ 128 ];
	// No AFFECT means the calling actor owns the track. Filled at link time.
	char ownerFunction[ 128 ];
};

struct icarusBehaviorValue_t {
	idStr name;
	idStr value;
	bool  indirect = false;
};

struct icarusBehaviorDestination_t {
	icarusBehaviorValue_t assignment;
	int					  checked  = 0;
	bool				  arena	   = false;
	bool				  resolved = false;
};

// GET reads can precede their writers, including across independent runners.
// Values own their text because a linked script's input dies after conversion.
struct icarusBehaviorSources_t {
	idList<idStr>				  getters;
	idList<idStr>						loopGetters;
	idList<icarusBehaviorValue_t> values;
	idList<icarusBehaviorDestination_t> destinations;
	idList<int>					  positions;
	int							  getter  = 0;
	int							  scanned = 0;

	bool Dynamic( ) const {
		return getters.Num( ) || loopGetters.Num( ) || destinations.Num( );
	}
};

class entityView_t;
bool CollectBehaviorParameters( const entityView_t &entities, idList<icarusBehaviorValue_t> &values, uint64_t &work );
bool NextBehaviorProgram( icarusBehaviorSources_t &sources, char ( &path )[ 512 ], uint64_t &work );
bool CollectIcarusLoops( const icarusBehaviorSources_t &sources, idList<idStr> &samples, uint64_t &work );
bool WriteIcarusScriptWithRuns( const icarusView_t &script, const char *sourcePath, const char *stem, idFile *file,
								icarusTranslation_t &result, char ( &failurePath )[ 512 ], uint64_t &remainingWork,
								icarusRunLoad_t load, void *loadContext, icarusSound_t sound = NULL,
								void *soundContext = NULL, bool actorSpawn = false, bool modelCallbacks = false,
								bool arenaUse = false, idList<icarusRoffRequest_t> *motions = NULL,
								idDict *behaviorPrograms = NULL, icarusBehaviorSources_t *sources = NULL,
								bool declarationsWritten = false );
} // namespace q3converter
#endif
