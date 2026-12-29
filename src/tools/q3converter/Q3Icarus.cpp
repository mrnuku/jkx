// Copyright (C) 2026 JKX
// Original offline reader for Raven ICARUS 1.57 compiled blocks. See JKX-R05.
#include "Q3Icarus.h"
#include "Q3Entities.h"
#include "Q3Roff.h"
#include "../../game/jkx/combat/HitRegion.h"
#include "../../game/jkx/common/script/BehaviorFields.h"
#include "../../game/jkx/sp/script/Equipment.h"
#include "../../game/jkx/jk3sp/script/MissionFailure.h"
#include "../../framework/GameDirPolicy.h"
#include "../../framework/MovieTransport.h"
#include "../../idlib/Endian.h"
#include <cmath>

namespace q3converter {
using namespace ravenIcarus;

namespace {
static uint32_t ReadU32( const unsigned char *bytes ) {
	return ReadLittleUInt32( bytes );
}

// ICARUS stores an identifier used as an operand as an IEEE-754 float.
static uint32_t EncodedIdentifier( uint32_t identifier ) {
	const float operand = float( identifier );
	uint32_t	bits;
	memcpy( &bits, &operand, sizeof( bits ) );
	return bits;
}

static bool AsciiEqual( const char *text, const char *lowercase ) {
	while ( *lowercase != '\0' ) {
		char value = *text++;
		if ( value >= 'A' && value <= 'Z' ) {
			value = char( value + 'a' - 'A' );
		}
		if ( value != *lowercase++ ) {
			return false;
		}
	}
	return *text == '\0';
}
} // namespace

// The two clients interpret statusTextIndex through missionFailedTable,
// even when Q3_SetStatusText assigned an older STAT_* ordinal.
const char *CampaignFailureKey( int index ) {
	static_assert( sizeof( jkx::campaignFailureNames ) / sizeof( jkx::campaignFailureNames[ 0 ] ) ==
				   OUTCAST_FAILURE_COUNT );
	return index >= 0 && index < OUTCAST_FAILURE_COUNT ? jkx::campaignFailureNames[ index ] : NULL;
}

// Academy SP game/objectives.h. Keep the existing Yavin language keys stable.
// These indices are language slots, not the ordinal assigned by a STAT_*
// command. Append the three inherited names missing from SP_INGAME so
// the existing Academy translations retain their original ids.
const char *AcademyMissionKey( int index, bool failure ) {
	static const char *const failures[]	  = { "MISSIONFAILED_LUKE",
											  "MISSIONFAILED_R5D2",
											  "MISSIONFAILED_PRISONERS",
											  "MISSIONFAILED_EMPLACEDGUNS",
											  "MISSIONFAILED_LADYLUCK",
											  "MISSIONFAILED_KYLECAPTURE",
											  "MISSIONFAILED_TOOMANYALLIESDIED",
											  "MISSIONFAILED_CHEWIE",
											  "MISSIONFAILED_KYLE",
											  "MISSIONFAILED_ROSH",
											  "MISSIONFAILED_WEDGE",
											  "MISSIONFAILED_TURNED" };
	static const char *const objectives[] = { "LIGHTSIDE_OBJ",
											  "HOTH2_OBJ1",
											  "HOTH2_OBJ2",
											  "HOTH2_OBJ3",
											  "HOTH3_OBJ1",
											  "HOTH3_OBJ2",
											  "HOTH3_OBJ3",
											  "T2_DPREDICAMENT_OBJ1",
											  "T2_DPREDICAMENT_OBJ2",
											  "T2_DPREDICAMENT_OBJ3",
											  "T2_DPREDICAMENT_OBJ4",
											  "T2_RANCOR_OBJ1",
											  "T2_RANCOR_OBJ2",
											  "T2_RANCOR_OBJ3",
											  "T2_RANCOR_OBJ4",
											  "T2_RANCOR_OBJ5",
											  "T2_RANCOR_OBJ5_2",
											  "T2_RANCOR_OBJ6",
											  "T2_WEDGE_OBJ1",
											  "T2_WEDGE_OBJ2",
											  "T2_WEDGE_OBJ3",
											  "T2_WEDGE_OBJ4",
											  "T2_WEDGE_OBJ5",
											  "T2_WEDGE_OBJ6",
											  "T2_WEDGE_OBJ7",
											  "T2_WEDGE_OBJ8",
											  "T2_WEDGE_OBJ9",
											  "T2_WEDGE_OBJ10",
											  "T2_WEDGE_OBJ11",
											  "T2_WEDGE_OBJ12",
											  "T3_RIFT_OBJ1",
											  "T3_RIFT_OBJ2",
											  "T3_RIFT_OBJ3",
											  "T1_DANGER_OBJ1",
											  "T1_DANGER_OBJ2",
											  "T1_DANGER_OBJ3",
											  "T1_DANGER_OBJ4",
											  "T1_DANGER_OBJ5",
											  "T3_BOUNTY_OBJ1",
											  "T3_BOUNTY_OBJ2",
											  "T3_BOUNTY_OBJ3",
											  "T3_BOUNTY_OBJ4",
											  "T3_BOUNTY_OBJ5",
											  "T3_BOUNTY_OBJ6",
											  "T3_BOUNTY_OBJ7",
											  "T3_BOUNTY_OBJ8",
											  "T3_BOUNTY_OBJ9",
											  "T2_ROGUE_OBJ1",
											  "T2_ROGUE_OBJ2",
											  "T2_TRIP_OBJ1",
											  "T2_TRIP_OBJ2",
											  "T3_BYSS_OBJ1",
											  "T3_BYSS_OBJ2",
											  "T3_BYSS_OBJ3",
											  "T3_HEVIL_OBJ1",
											  "T3_HEVIL_OBJ2",
											  "T3_HEVIL_OBJ3",
											  "T3_STAMP_OBJ1",
											  "T3_STAMP_OBJ2",
											  "T3_STAMP_OBJ3",
											  "T3_STAMP_OBJ4",
											  "TASPIR1_OBJ1",
											  "TASPIR1_OBJ2",
											  "TASPIR1_OBJ3",
											  "TASPIR1_OBJ4",
											  "TASPIR2_OBJ1",
											  "TASPIR2_OBJ2",
											  "VJUN1_OBJ1",
											  "VJUN1_OBJ2",
											  "VJUN2_OBJ1",
											  "VJUN3_OBJ1",
											  "YAVIN1_OBJ1",
											  "YAVIN1_OBJ2",
											  "YAVIN2_OBJ1",
											  "T1_FATAL_OBJ1",
											  "T1_FATAL_OBJ2",
											  "T1_FATAL_OBJ3",
											  "T1_FATAL_OBJ4",
											  "T1_FATAL_OBJ5",
											  "T1_FATAL_OBJ6",
											  "KOR1_OBJ1",
											  "KOR1_OBJ2",
											  "KOR2_OBJ1",
											  "KOR2_OBJ2",
											  "KOR2_OBJ3",
											  "KOR2_OBJ4",
											  "T1_RAIL_OBJ1",
											  "T1_RAIL_OBJ2",
											  "T1_RAIL_OBJ3",
											  "T1_SOUR_OBJ1",
											  "T1_SOUR_OBJ2",
											  "T1_SOUR_OBJ3",
											  "T1_SOUR_OBJ4",
											  "T1_SURPRISE_OBJ1",
											  "T1_SURPRISE_OBJ2",
											  "T1_SURPRISE_OBJ3",
											  "T1_SURPRISE_OBJ4" };
	if ( index < 0 ) {
		return NULL;
	}
	if ( failure ) {
		const int count = int( sizeof( failures ) / sizeof( failures[ 0 ] ) );
		if ( index < count ) {
			return failures[ index ];
		}
		index -= count;
		const int inherited = int( sizeof( jkx::inheritedFailuresJK3SP ) / sizeof( jkx::inheritedFailuresJK3SP[ 0 ] ) );
		return index < inherited ? jkx::inheritedFailuresJK3SP[ index ].name : NULL;
	}
	return index < int( sizeof( objectives ) / sizeof( objectives[ 0 ] ) ) ? objectives[ index ] : NULL;
}

int AcademyMissionId( const char *key, bool failure ) {
	for ( int i = 0;; ++i ) {
		const char *name = AcademyMissionKey( i, failure );
		if ( !name ) {
			break;
		}
		if ( key && !idStr::Icmp( key, name ) ) {
			if ( AsciiEqual( name, "yavin1_obj1" ) ) {
				return 91000001;
			}
			if ( AsciiEqual( name, "yavin1_obj2" ) ) {
				return 91000002;
			}
			if ( AsciiEqual( name, "missionfailed_rosh" ) ) {
				return 91000003;
			}
			const int inherited = failure ? jkx::InheritedFailureJK3SP( name ) : 0;
			return inherited ? inherited : ( failure ? 91001000 : 91000100 ) + i;
		}
	}
	return 0;
}

const char *icarusMember_t::Text( ) const {
	return type == TK_STRING || type == TK_IDENTIFIER ? reinterpret_cast<const char *>( data ) : NULL;
}

bool icarusView_t::Open( const unsigned char *data, int length, const bspSettings_t &limits, bool academySource ) {
	academy		= academySource;
	bytes		= NULL;
	size		= 0;
	count		= 0;
	errorOffset = 0;
	error		= ICARUS_BAD_HEADER;
	if ( data == NULL || length < FIRST_INSTRUCTION || memcmp( data, "IBI", 4 ) != 0 ||
		 ReadU32( data + 4 ) != 0x3fc8f5c3u ) {
		return false;
	}
	if ( length > MAX_BYTES || uint64_t( length ) > limits.memoryLimit ||
		 uint64_t( length - FIRST_INSTRUCTION ) > limits.maximumReferences ) {
		error = ICARUS_LIMIT;
		return false;
	}
	bytes	   = data;
	size	   = length;
	int offset = FIRST_INSTRUCTION;
	while ( offset < size ) {
		errorOffset = offset;
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			error = ICARUS_CANCELLED;
			return false;
		}
		if ( count == 65536 ) {
			error = ICARUS_LIMIT;
			return false;
		}
		icarusInstruction_t instruction;
		if ( !DecodeInstruction( offset, instruction, errorOffset, error ) ) {
			return false;
		}
		offset = instruction.nextOffset;
		++count;
	}
	error		= ICARUS_OK;
	errorOffset = 0;
	return true;
}

bool icarusView_t::DecodeMember( int &cursor, icarusMember_t &out ) const {
	if ( cursor < FIRST_INSTRUCTION || cursor > size - 8 ) {
		return false;
	}
	const uint32_t type = ReadU32( bytes + cursor );
	// Raven's CBlockMember::ReadMember skips the size word for ID_RANDOM
	// and resets one float of WAIT state. The translated wait samples once
	// on entry, so neither the serialized size nor the cached value is used.
	const uint32_t length = type == ID_RANDOM ? 4u : ReadU32( bytes + cursor + 4 );
	cursor += 8;
	if ( length > 1024u * 1024u || length > uint32_t( size - cursor ) ||
		 ( ( type == TK_INT || type == TK_FLOAT ) && length != 4 ) ) {
		return false;
	}
	const unsigned char *data = bytes + cursor;
	if ( ( type == TK_STRING || type == TK_IDENTIFIER ) &&
		 ( length == 0 || data[ length - 1 ] != 0 || memchr( data, 0, length - 1 ) != NULL ) ) {
		return false;
	}
	out = { type, data, int( length ) };
	cursor += int( length );
	return true;
}

bool icarusView_t::DecodeInstruction( int offset, icarusInstruction_t &out, int &badOffset,
									  icarusError_t &failure ) const {
	badOffset = offset;
	if ( offset < FIRST_INSTRUCTION || offset > size - 9 ) {
		failure = ICARUS_BAD_BLOCK;
		return false;
	}
	const uint32_t memberCount = ReadU32( bytes + offset + 4 );
	int			   cursor	   = offset + 9;
	if ( memberCount > 1024 || memberCount > uint32_t( ( size - cursor ) / 8 ) ) {
		failure = memberCount > 1024 ? ICARUS_LIMIT : ICARUS_BAD_BLOCK;
		return false;
	}
	for ( uint32_t i = 0; i < memberCount; ++i ) {
		badOffset = cursor;
		icarusMember_t member;
		if ( !DecodeMember( cursor, member ) ) {
			failure = ICARUS_BAD_MEMBER;
			return false;
		}
	}
	out = { ReadU32( bytes + offset ), offset, cursor, int( memberCount ), bytes[ offset + 8 ] };
	return true;
}

icarusError_t icarusView_t::Error( ) const {
	return error;
}

int icarusView_t::ErrorOffset( ) const {
	return errorOffset;
}

int icarusView_t::Count( ) const {
	return error == ICARUS_OK ? count : 0;
}

bool icarusView_t::ReadInstruction( int offset, icarusInstruction_t &out ) const {
	int			  badOffset;
	icarusError_t failure;
	return error == ICARUS_OK && DecodeInstruction( offset, out, badOffset, failure );
}

bool icarusView_t::ReadMember( const icarusInstruction_t &instruction, int index, icarusMember_t &out ) const {
	if ( error != ICARUS_OK || index < 0 || index >= instruction.memberCount ||
		 instruction.offset < FIRST_INSTRUCTION || instruction.offset > size - 9 ) {
		return false;
	}
	int cursor = instruction.offset + 9;
	for ( int i = 0; i <= index; ++i ) {
		if ( !DecodeMember( cursor, out ) || cursor > instruction.nextOffset ) {
			return false;
		}
	}
	return true;
}

const char *icarusView_t::LiteralDependency( const icarusInstruction_t &instruction ) const {
	if ( error != ICARUS_OK || instruction.offset < FIRST_INSTRUCTION || instruction.offset > size - 9 ||
		 instruction.memberCount == 0 || ( instruction.opcode != ID_SET && instruction.opcode != ID_RUN ) ) {
		return NULL;
	}
	int			   cursor = instruction.offset + 9;
	icarusMember_t first;
	if ( !DecodeMember( cursor, first ) || first.Text( ) == NULL ) {
		return NULL;
	}
	const char *reference = first.Text( );
	if ( instruction.opcode == ID_SET ) {
		if ( instruction.memberCount < 2 || first.length < 7 ||
			 !AsciiEqual( reference + first.length - 7, "script" ) ) {
			return NULL;
		}
		icarusMember_t second;
		if ( !DecodeMember( cursor, second ) || second.Text( ) == NULL ) {
			return NULL;
		}
		reference = second.Text( );
	}
	return *reference != '\0' && !AsciiEqual( reference, "null" ) && !AsciiEqual( reference, "none" ) ? reference
																									  : NULL;
}

namespace {
static bool ScriptText( const char *text ) {
	if ( text == NULL || strlen( text ) >= 128 ) {
		return false;
	}
	for ( const char *at = text; *at != '\0'; ++at ) {
		if ( *at < 32 || *at > 126 || *at == '"' || *at == '\\' ) {
			return false;
		}
	}
	return true;
}

// Raven PRINT annotations contain Windows-1252 punctuation. Keep generated
// script source ASCII and leave object names and dependency paths untouched.
static bool FormatPrint( const char *text, char ( &line )[ 384 ], bool arena ) {
	if ( text == NULL ) {
		return false;
	}
	char message[ 321 ];
	int	 length = 0;
	for ( const char *at = text; *at != '\0'; ++at ) {
		const unsigned char c = static_cast<unsigned char>( *at );
		if ( length + ( c == 0x85 ? 3 : 1 ) >= int( sizeof( message ) ) ) {
			return false;
		}
		if ( c == 0x92 || c == 0x91 ) {
			message[ length++ ] = '\'';
		} else if ( c == 0x85 ) {
			memcpy( message + length, "...", 3 );
			length += 3;
		} else if ( c < 32 || c > 126 || c == '"' || c == '\\' ) {
			return false;
		} else {
			message[ length++ ] = *at;
		}
	}
	message[ length ] = '\0';
	idStr::snPrintf(
		line, sizeof( line ),
		message[ 0 ] == '!' || message[ 0 ] == '@'
			? ( arena ? "\towner.jkxArenaPrint( \"%s\" );\n" : "\towner.jkxSetDisplayText( \"ID_PRINT\", \"%s\" );\n" )
			: "\tsys.println( \"%s\" );\n",
		message );
	return true;
}

static bool WaitMilliseconds( const icarusView_t &script, const icarusInstruction_t &instruction, int index,
							  double &result ) {
	icarusMember_t member;
	if ( !script.ReadMember( instruction, index, member ) || member.type != TK_FLOAT || member.length != 4 ) {
		return false;
	}
	const uint32_t bits = ReadU32( member.data );
	float		   milliseconds;
	memcpy( &milliseconds, &bits, sizeof( milliseconds ) );
	result = milliseconds;
	return result >= -2147483648.0 && result <= 2147483647.0;
}

static bool WaitSeconds( const icarusView_t &script, const icarusInstruction_t &instruction, int index,
						 double &seconds ) {
	double milliseconds;
	// MOVE trajectories can last much longer than a camera cue. Keep a
	// fractional bit for ScriptTravelTime's half-millisecond rounding.
	const int limit = instruction.opcode == ID_MOVE ? ( 1 << 22 ) : 600000;
	if ( !WaitMilliseconds( script, instruction, index, milliseconds ) || milliseconds < 0 || milliseconds > limit ) {
		return false;
	}
	seconds = milliseconds / 1000;
	return true;
}

const char waitDeclaration[] = "#ifndef JKX_NATIVE_WAIT_EVENT\n#define JKX_NATIVE_WAIT_EVENT\n"
							   "scriptEvent void jkxWait( float seconds );\n#endif\n"
							   "#ifndef JKX_NATIVE_WAIT_MS_EVENT\n#define JKX_NATIVE_WAIT_MS_EVENT\n"
							   "scriptEvent void jkxWaitMS( float milliseconds );\n"
							   "scriptEvent float jkxWaitForVariable( string name );\n#endif\n"
							   "#ifndef JKX_NATIVE_SCRIPT_FRAME\n#define JKX_NATIVE_SCRIPT_FRAME\n"
							   "scriptEvent float jkxScriptFrame();\n#endif\n";

static bool ScriptWrite( idFile *file, const char *line, icarusTranslation_t &result ) {
	if ( file == NULL ) {
		return true;
	}
	const int length = int( strlen( line ) );
	if ( file->Write( line, length ) != length ) {
		result.writeFailed = true;
		return false;
	}
	return true;
}
} // namespace

namespace {
struct scriptBlock_t {
	const char *name;
	uint32_t	opcode;
	int			parentBegin;
	int			offset;
	int			begin;
	int			end;
	int			after;
	bool		insertLoopClear;
	bool		insertPresentation;
	int			receiverParm = 0;
	int			callDepth	 = 0;
	bool		calledByTask  = false;
	int			channels	  = 0;
	bool		receiverGroup = false;
	bool		retainsRoutes = false;
	bool		receiverVariable = false;
	bool		checkLoopWait	 = false;
};

static int ReadSourceParmGet( const icarusView_t &script, const icarusInstruction_t &instruction, uint32_t resultType,
							  int members = 3 );

static const int MAX_SCRIPT_BLOCKS = 128;
// Authored AFFECTs nest as the speaker changes (29 levels in Outcast).
// Unlike a recursive DO chain, each receiver has its own sequencer.
static const int MAX_SCRIPT_SCOPES = 32;
static const int MAX_SCRIPT_DEPTH  = 24;

// IF and LOOP have their own instruction sequences but share a task manager.
// AFFECT changes receiver. ParseTask pushes a group on the same manager.
static int TaskScope( const scriptBlock_t *blocks, int count, int begin ) {
	for ( int i = count - 1; i >= 0; --i ) {
		const scriptBlock_t &block = blocks[ i ];
		if ( block.begin == begin && ( block.opcode == ID_LOOP || block.opcode == ID_IF || block.opcode == ID_ELSE ||
									   block.opcode == ID_TASK ) ) {
			begin = block.parentBegin;
		}
	}
	return begin;
}

static bool IsInsertedLoopClear( const icarusView_t &script, const scriptBlock_t &block ) {
	icarusInstruction_t clear;
	icarusMember_t		field;
	icarusMember_t		sample;
	return script.ReadInstruction( block.begin, clear ) && clear.opcode == ID_SET && clear.flags == 0 &&
		   clear.memberCount == 2 && clear.nextOffset == block.end && script.ReadMember( clear, 0, field ) &&
		   field.Text( ) != NULL && AsciiEqual( field.Text( ), "set_loopsound" ) &&
		   script.ReadMember( clear, 1, sample ) && sample.Text( ) != NULL && AsciiEqual( sample.Text( ), "null" );
}

static bool AnimationHoldField( const char *field ) {
	return field && ( AsciiEqual( field, "set_anim_holdtime_both" ) || AsciiEqual( field, "set_anim_holdtime_upper" ) ||
					  AsciiEqual( field, "set_anim_holdtime_lower" ) );
}

static bool MatchNamedCommand( const icarusView_t &script, int &offset, uint32_t opcode, const char *name ) {
	icarusInstruction_t instruction;
	icarusMember_t		target;
	if ( !script.ReadInstruction( offset, instruction ) || instruction.flags != 0 || instruction.opcode != opcode ||
		 instruction.memberCount != 1 || !script.ReadMember( instruction, 0, target ) || target.Text( ) == NULL ||
		 !AsciiEqual( target.Text( ), name ) ) {
		return false;
	}
	offset = instruction.nextOffset;
	return true;
}

// A native script float must still advance by one at every iteration.
// Keep the original burst limit for loops without an unconditional sleep.
static const float MAX_EXACT_LOOP_COUNT = 16777216.0f;
static const float MAX_LOOP_BURST		= 2048.0f;

static bool ReadLiteralLoopCount( const icarusView_t &script, const icarusInstruction_t &instruction, int &count ) {
	icarusMember_t member;
	if ( instruction.memberCount != 1 || !script.ReadMember( instruction, 0, member ) || member.type != TK_FLOAT ||
		 member.length != 4 ) {
		return false;
	}
	const uint32_t bits = ReadU32( member.data );
	float		   authored;
	memcpy( &authored, &bits, sizeof( authored ) );
	if ( !( authored >= -2147483648.0f && authored <= MAX_EXACT_LOOP_COUNT ) ) {
		return false;
	}
	// CheckLoop truncates first and enters the body before checking zero.
	const int iterations = int( authored );
	count				 = iterations < 0 ? -1 : Max( 1, iterations );
	return true;
}

// CSequencer::CheckLoop draws a new integer count on entry, including each nested re-entry.
static bool ReadLoopRange( const icarusView_t &script, const icarusInstruction_t &instruction, float &minimum,
						   float &maximum ) {
	int count;
	if ( ReadLiteralLoopCount( script, instruction, count ) ) {
		minimum = float( count );
		maximum = minimum;
		return true;
	}
	icarusMember_t op;
	if ( instruction.memberCount != 3 || !script.ReadMember( instruction, 0, op ) || op.type != ID_RANDOM ) {
		return false;
	}
	for ( int i = 1; i <= 2; ++i ) {
		icarusMember_t member;
		if ( !script.ReadMember( instruction, i, member ) || member.type != TK_FLOAT || member.length != 4 ) {
			return false;
		}
		const uint32_t bits = ReadU32( member.data );
		float		   value;
		memcpy( &value, &bits, sizeof( value ) );
		if ( !( value >= -2147483648.0f && value <= MAX_EXACT_LOOP_COUNT ) ) {
			return false;
		}
		if ( i == 1 ) {
			minimum = value;
		} else {
			maximum = value;
		}
	}
	// Q_flrand uses the signed difference, including zero and reversed ranges.
	return true;
}

// CTaskManager::Wait uses a strict deadline. WAIT(0) still gives up this update.
static bool StartsWithTimedWait( const icarusView_t &script, int offset ) {
	icarusInstruction_t wait;
	if ( !script.ReadInstruction( offset, wait ) || wait.opcode != ID_WAIT || wait.flags ) {
		return false;
	}
	double		   minimum;
	double		   maximum;
	icarusMember_t first;
	if ( wait.memberCount == 1 ) {
		return WaitMilliseconds( script, wait, 0, minimum ) && minimum >= 0;
	}
	return wait.memberCount == 3 && script.ReadMember( wait, 0, first ) && first.type == ID_RANDOM &&
		   WaitMilliseconds( script, wait, 1, minimum ) && minimum >= 0 &&
		   WaitMilliseconds( script, wait, 2, maximum ) && maximum >= 0;
}

static const scriptBlock_t *FindLocalTask( const scriptBlock_t *blocks, int count, int scope, int offset,
										   const char *name );

static bool JoinedTaskWait( const icarusView_t &script, int offset, int end, const char *name,
							icarusInstruction_t &wait ) {
	icarusMember_t target;
	return offset < end && script.ReadInstruction( offset, wait ) && wait.opcode == ID_WAIT && wait.flags == 0 &&
		   wait.memberCount == 1 && script.ReadMember( wait, 0, target ) && target.Text( ) &&
		   strcmp( name, target.Text( ) ) == 0;
}

// CTaskManager::Wait polls until the mover's channel completes. NPC
// navigation and animation loops need the spawn entry's owner lifetime.
static bool DirectTaskWait( const icarusView_t &script, const scriptBlock_t &task ) {
	icarusInstruction_t order;
	double				milliseconds;
	return script.ReadInstruction( task.begin, order ) && !order.flags && order.nextOffset == task.end &&
		   ( order.opcode == ID_MOVE || order.opcode == ID_ROTATE ) && order.memberCount > 0 &&
		   WaitMilliseconds( script, order, order.memberCount - 1, milliseconds ) && milliseconds > 0;
}

// DO borrows its task on this sequencer, even when the declaration is
// later in the file. A declaration alone and an AFFECT on another actor
// cannot put the caller to sleep. Conditional waits still need a guard.
static bool LoopCanWait( const icarusView_t &script, const scriptBlock_t *blocks, int count,
						 const scriptBlock_t &sequence, bool *visited ) {
	const int index = int( &sequence - blocks );
	if ( visited[ index ] ) {
		return false;
	}
	visited[ index ] = true;
	int offset		 = sequence.begin;
	while ( offset < sequence.end ) {
		icarusInstruction_t op;
		if ( !script.ReadInstruction( offset, op ) ) {
			return false;
		}
		offset = op.nextOffset;
		if ( op.opcode == ID_TASK || op.opcode == ID_AFFECT ) {
			int i = index + 1;
			while ( i < count && blocks[ i ].offset != op.offset ) {
				++i;
			}
			if ( i == count ) {
				return false;
			}
			offset = blocks[ i ].after;
		} else if ( op.opcode == ID_WAITSIGNAL ||
					( op.opcode == ID_WAIT && StartsWithTimedWait( script, op.offset ) ) ) {
			return true;
		} else if ( op.opcode == ID_DO ) {
			icarusMember_t name;
			if ( op.memberCount == 1 && script.ReadMember( op, 0, name ) && name.Text( ) ) {
				const scriptBlock_t *child =
					FindLocalTask( blocks, count, sequence.begin, icarusView_t::MAX_BYTES, name.Text( ) );
				icarusInstruction_t wait;
				if ( child && ( ( JoinedTaskWait( script, offset, sequence.end, name.Text( ), wait ) &&
								  DirectTaskWait( script, *child ) ) ||
								LoopCanWait( script, blocks, count, *child, visited ) ) ) {
					return true;
				}
			}
		}
	}
	return false;
}

static const char *ReadRegisterGet( const icarusView_t &script, const icarusInstruction_t &instruction,
									uint32_t resultType, int members = 3 );

// ParseAffect and CheckAffect both read the caller's string. The first
// lookup assigns the sequence, the second checks its receiver at execution.
static bool ReadAffect( const icarusView_t &script, const icarusInstruction_t &op, scriptBlock_t &block, bool arena ) {
	icarusMember_t mode;
	icarusMember_t name;
	if ( op.flags || ( op.memberCount != 2 && op.memberCount != 4 ) ||
		 !script.ReadMember( op, op.memberCount - 1, mode ) || mode.type != TK_FLOAT || mode.length != 4 ) {
		return false;
	}
	const uint32_t value	 = ReadU32( mode.data );
	block.insertPresentation = value == EncodedIdentifier( TYPE_INSERT );
	if ( !block.insertPresentation && value != EncodedIdentifier( TYPE_FLUSH ) ) {
		return false;
	}
	if ( op.memberCount == 4 ) {
		block.receiverParm = ReadSourceParmGet( script, op, TK_STRING, 4 );
		if ( !block.receiverParm ) {
			// The arena server only guarantees a returned pointer for PARMs.
			if ( arena || !ReadRegisterGet( script, op, TK_STRING, 4 ) ) {
				return false;
			}
			block.receiverVariable = true;
		}
	}
	if ( !script.ReadMember( op, op.memberCount == 4 ? 2 : 0, name ) || !ScriptText( name.Text( ) ) ||
		 !*name.Text( ) ) {
		return false;
	}
	block.name = name.Text( );
	return true;
}

static void AffectTarget( const scriptBlock_t &block, char ( &target )[ 160 ] ) {
	if ( block.receiverParm ) {
		idStr::snPrintf( target, sizeof( target ), "owner.getKey( \"source_parm%d\" )", block.receiverParm );
	} else if ( block.receiverVariable ) {
		idStr::snPrintf( target, sizeof( target ), "owner.jkxGetTextVar( \"%s\", 1 )", block.name );
	} else {
		idStr::snPrintf( target, sizeof( target ), "\"%s\"", block.name );
	}
}

static bool CollectScriptBlocks( const icarusView_t &script, scriptBlock_t ( &blocks )[ MAX_SCRIPT_BLOCKS ], int &count,
								 int &end, bool &hasNavGoal, icarusTranslation_t &result, bool actorPatrol, bool arena,
								 bool *dissolve = NULL ) {
	int					stack[ MAX_SCRIPT_SCOPES ];
	int					depth  = 0;
	int					lastClosed = -1;
	int					offset = icarusView_t::FIRST_INSTRUCTION;
	icarusInstruction_t instruction;
	while ( script.ReadInstruction( offset, instruction ) ) {
		offset = instruction.nextOffset;
		if ( instruction.opcode == ID_SET ) {
			icarusMember_t field;
			if ( dissolve && script.ReadMember( instruction, 0, field ) && field.Text( ) &&
				 AsciiEqual( field.Text( ), "set_end_screendissolve" ) ) {
				*dissolve = true;
			}
			if ( script.ReadMember( instruction, 0, field ) &&
				 ( ( field.Text( ) && AsciiEqual( field.Text( ), "set_navgoal" ) ) ||
				   ( !arena && field.type == ID_GET ) ) ) {
				hasNavGoal = true;
			}
		}
		if ( instruction.opcode != ID_AFFECT && instruction.opcode != ID_TASK && instruction.opcode != ID_IF &&
			 instruction.opcode != ID_ELSE && instruction.opcode != ID_LOOP && instruction.opcode != ID_BLOCK_END ) {
			continue;
		}
		result.offset = instruction.offset;
		result.opcode = instruction.opcode;
		if ( instruction.flags != 0 ) {
			return false;
		}
		if ( instruction.opcode != ID_BLOCK_END ) {
			if ( depth == MAX_SCRIPT_SCOPES || count == MAX_SCRIPT_BLOCKS ) {
				return false;
			}
			const int	parentBegin = depth == 0 ? icarusView_t::FIRST_INSTRUCTION : blocks[ stack[ depth - 1 ] ].begin;
			scriptBlock_t &block	   = blocks[ count ];
			block = { NULL, instruction.opcode, parentBegin, instruction.offset, offset, 0, 0, false, false };
			if ( instruction.opcode == ID_ELSE ) {
				if ( instruction.memberCount != 0 || lastClosed < 0 || blocks[ lastClosed ].opcode != ID_IF ||
					 blocks[ lastClosed ].parentBegin != parentBegin ||
					 blocks[ lastClosed ].after != instruction.offset ) {
					return false;
				}
			} else if ( instruction.opcode == ID_LOOP ) {
				float iterations;
				float maximum;
				if ( !ReadLoopRange( script, instruction, iterations, maximum ) ||
					 ( Max( iterations, maximum ) > MAX_LOOP_BURST && !StartsWithTimedWait( script, offset ) ) ) {
					return false;
				}
				block.checkLoopWait = ( iterations <= -1 || maximum <= -1 ) && !( depth == 0 && actorPatrol );
				// Only the closest sequence owns the loop. A TASK inside an
				// AFFECT is callable, while a nested AFFECT is detached.
				for ( int ancestor = depth - 1; block.checkLoopWait && ancestor >= 0; --ancestor ) {
					const uint32_t opcode = blocks[ stack[ ancestor ] ].opcode;
					if ( opcode == ID_TASK || opcode == ID_AFFECT ) {
						block.checkLoopWait = opcode == ID_TASK || arena;
						break;
					}
				}
			} else if ( instruction.opcode == ID_AFFECT ) {
				if ( !ReadAffect( script, instruction, block, arena ) ) {
					if ( !arena && ReadSourceParmGet( script, instruction, TK_FLOAT, 4 ) ) {
						result.reason = "Raven ParseAffect rejects GET FLOAT receivers (expected GET STRING)";
					}
					return false;
				}
			} else if ( instruction.opcode == ID_TASK ) {
				icarusMember_t name;
				if ( instruction.memberCount != 1 || !script.ReadMember( instruction, 0, name ) ||
					 !ScriptText( name.Text( ) ) || !*name.Text( ) ) {
					return false;
				}
				block.name = name.Text( );
			}
			stack[ depth++ ] = count++;
		} else {
			if ( depth == 0 || instruction.memberCount != 0 ) {
				return false;
			}
			lastClosed			 = stack[ --depth ];
			scriptBlock_t &block = blocks[ lastClosed ];
			block.end			 = instruction.offset;
			block.after			 = offset;
			// INSERT and FLUSH use the same command grammar. Only an
			// immediate loop clear can leave the actor's thread untouched.
			if ( block.insertPresentation && IsInsertedLoopClear( script, block ) ) {
				block.insertLoopClear	 = true;
				block.insertPresentation = false;
			}
		}
	}
	if ( depth != 0 ) {
		result.offset = blocks[ stack[ depth - 1 ] ].offset;
		result.opcode = blocks[ stack[ depth - 1 ] ].opcode;
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		if ( blocks[ i ].checkLoopWait ) {
			bool visited[ MAX_SCRIPT_BLOCKS ] = { };
			if ( !LoopCanWait( script, blocks, count, blocks[ i ], visited ) ) {
				result.offset = blocks[ i ].offset;
				result.opcode = ID_LOOP;
				return false;
			}
		}
	}
	end = offset;
	return true;
}

static bool FloatVariableName( const char *name ) {
	if ( name == NULL || name[ 0 ] == '\0' || strlen( name ) > 64 ) {
		return false;
	}
	for ( const char *at = name; *at != '\0'; ++at ) {
		const char ch = *at;
		if ( !( ( ch >= 'A' && ch <= 'Z' ) || ( ch >= 'a' && ch <= 'z' ) || ch == '_' ||
				( at != name && ch >= '0' && ch <= '9' ) ) ) {
			return false;
		}
	}
	return true;
}

static bool FormatLiteralMoverZOffset( const icarusView_t &script, const icarusInstruction_t &instruction,
									   const char *field, char ( &line )[ 384 ], bool taskBody ) {
	icarusMember_t member;
	if ( field == NULL || !AsciiEqual( field, "set_z_offset" ) || instruction.memberCount != 2 ||
		 !script.ReadMember( instruction, 1, member ) || member.type != TK_FLOAT || member.length != 4 ) {
		return false;
	}
	const uint32_t bits = ReadU32( member.data );
	float		   offset;
	memcpy( &offset, &bits, sizeof( offset ) );
	if ( !( offset >= -4096.0f && offset <= 4096.0f ) ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxSetMoverZOffset( %.9f ) ) { return%s; }\n", offset,
					 taskBody ? " 0" : "" );
	return true;
}

static int SourceParameterSlot( const char *name ) {
	if ( name != NULL ) {
		for ( int slot = 1; slot <= 16; ++slot ) {
			char field[ 16 ];
			idStr::snPrintf( field, sizeof( field ), "set_parm%d", slot );
			if ( AsciiEqual( name, field ) ) {
				return slot;
			}
		}
	}
	return 0;
}

static int ReadSourceParmGet( const icarusView_t &script, const icarusInstruction_t &instruction, uint32_t resultType,
							  int members ) {
	icarusMember_t getToken;
	icarusMember_t type;
	icarusMember_t parameter;
	if ( instruction.flags != 0 || instruction.memberCount != members ||
		 !script.ReadMember( instruction, 0, getToken ) || getToken.type != ID_GET || getToken.length != 4 ||
		 ReadU32( getToken.data ) != EncodedIdentifier( ID_GET ) || !script.ReadMember( instruction, 1, type ) ||
		 type.type != TK_FLOAT || type.length != 4 || ReadU32( type.data ) != EncodedIdentifier( resultType ) ||
		 !script.ReadMember( instruction, 2, parameter ) ) {
		return 0;
	}
	return SourceParameterSlot( parameter.Text( ) );
}

static int ReadSourceWaitParm( const icarusView_t &script, const icarusInstruction_t &instruction ) {
	return ReadSourceParmGet( script, instruction, TK_FLOAT );
}

static bool FormatSourceParmSet( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
								 char ( &line )[ 384 ], bool taskBody ) {
	if ( field == NULL || instruction.memberCount != 4 ) {
		return false;
	}
	icarusMember_t getToken;
	icarusMember_t type;
	icarusMember_t parameter;
	if ( !script.ReadMember( instruction, 1, getToken ) || getToken.type != ID_GET || getToken.length != 4 ||
		 ReadU32( getToken.data ) != EncodedIdentifier( ID_GET ) || !script.ReadMember( instruction, 2, type ) ||
		 type.type != TK_FLOAT || type.length != 4 || ReadU32( type.data ) != EncodedIdentifier( TK_FLOAT ) ||
		 !script.ReadMember( instruction, 3, parameter ) || parameter.Text( ) == NULL ) {
		return false;
	}
	const int slot = SourceParameterSlot( parameter.Text( ) );
	if ( slot == 0 || !AsciiEqual( field, "set_z_offset" ) ) {
		return false;
	}
	const int	byteOffset	= instruction.offset;
	const char *returnValue = taskBody ? " 0" : "";
	const int	written		= idStr::snPrintf( line, sizeof( line ),
											   "\tstring jkxParm%d = owner.getKey( \"source_parm%d\" );\n"
											   "\tif ( jkxParm%d == \"\" ) { return%s; }\n",
											   byteOffset, slot, byteOffset, returnValue );
	if ( written < 0 || written >= int( sizeof( line ) ) ) {
		return false;
	}
	idStr::snPrintf( line + written, sizeof( line ) - written,
					 "\tif ( !owner.jkxSetMoverZOffset( sys.strToFloat( jkxParm%d ) ) ) { return%s; }\n", byteOffset,
					 returnValue );
	return true;
}

static bool FormatFloatVariable( const icarusView_t &script, const icarusInstruction_t &instruction,
								 char ( &line )[ 384 ], bool							taskBody ) {
	icarusMember_t name;
	icarusMember_t operand;
	int			   operation;
	float		   value = 0.0f;
	if ( instruction.opcode == ID_DECLARE ) {
		if ( instruction.memberCount != 2 || !script.ReadMember( instruction, 0, operand ) ||
			 operand.type != TK_FLOAT || ReadU32( operand.data ) != EncodedIdentifier( TK_FLOAT ) ||
			 !script.ReadMember( instruction, 1, name ) ) {
			return false;
		}
		operation = 0;
	} else if ( instruction.opcode == ID_FREE ) {
		if ( instruction.memberCount != 1 || !script.ReadMember( instruction, 0, name ) ) {
			return false;
		}
		operation = 3;
	} else {
		if ( instruction.memberCount != 2 || !script.ReadMember( instruction, 0, name ) ||
			 !script.ReadMember( instruction, 1, operand ) || operand.Text( ) == NULL ) {
			return false;
		}
		const char *text = operand.Text( );
		char	   *end;
		value = strtof( text, &end );
		if ( end == text || *end != '\0' || !std::isfinite( value ) ) {
			return false;
		}
		operation = value != 0.0f && ( text[ 0 ] == '+' || text[ 0 ] == '-' ) ? 2 : 1;
	}
	if ( !FloatVariableName( name.Text( ) ) ) {
		return false;
	}
	const char *nameText = name.Text( );
	if ( instruction.opcode == ID_SET && ( nameText[ 0 ] == 's' || nameText[ 0 ] == 'S' ) &&
		 ( nameText[ 1 ] == 'e' || nameText[ 1 ] == 'E' ) && ( nameText[ 2 ] == 't' || nameText[ 2 ] == 'T' ) &&
		 nameText[ 3 ] == '_' ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxFloatVar( \"%s\", %d, %.9g ) ) { return%s; }\n", nameText,
					 operation, double( value ), taskBody ? " 0" : "" );
	for ( char *at = line; *at != '\0'; ++at ) {
		// Separate arguments use comma-space, while a decimal comma has a digit after it.
		if ( *at == ',' && at[ 1 ] >= '0' && at[ 1 ] <= '9' ) {
			*at = '.';
		}
	}
	return true;
}

static bool RegisterName( const char *name ) {
	return FloatVariableName( name ) && idStr::Icmpn( name, "set_", 4 ) != 0;
}

// Only the receiver knows the type declared by an earlier RUN. Keep the
// original spelling until Q3_SetVar can distinguish "+1" from a string.
static bool FormatRegisterWrite( const icarusView_t &script, const icarusInstruction_t &instruction,
								 char ( &line )[ 384 ], bool							taskBody ) {
	if ( instruction.opcode == ID_FREE ) {
		return FormatFloatVariable( script, instruction, line, taskBody );
	}
	icarusMember_t first;
	icarusMember_t second;
	if ( instruction.memberCount != 2 || !script.ReadMember( instruction, 0, first ) ||
		 !script.ReadMember( instruction, 1, second ) ) {
		return false;
	}
	const char *suffix	  = taskBody ? " 0" : "";
	const char *name	  = first.Text( );
	const char *value	  = second.Text( );
	char		numeric[ 64 ];
	if ( instruction.opcode == ID_SET && second.type == TK_FLOAT && second.length == 4 ) {
		// CTaskManager::Get passes %f even when a register was declared
		// by a different script. Preserve that spelling for string storage.
		float		   number;
		const uint32_t bits = ReadU32( second.data );
		memcpy( &number, &bits, sizeof( number ) );
		if ( ( bits & 0x7f800000u ) == 0x7f800000u ) {
			return false;
		}
		idStr::snPrintf( numeric, sizeof( numeric ), "%.6f", double( number ) );
		if ( char *comma = strchr( numeric, ',' ) ) {
			*comma = '.';
		}
		value = numeric;
	}
	int			operation = 3;
	if ( instruction.opcode == ID_DECLARE ) {
		if ( first.type != TK_FLOAT || first.length != 4 ) {
			return false;
		}
		const uint32_t type = ReadU32( first.data );
		if ( type == EncodedIdentifier( TK_FLOAT ) ) {
			return FormatFloatVariable( script, instruction, line, taskBody );
		}
		if ( type != EncodedIdentifier( TK_STRING ) && type != EncodedIdentifier( TK_VECTOR ) ) {
			return false;
		}
		operation = type == EncodedIdentifier( TK_STRING ) ? 1 : 2;
		name	  = second.Text( );
		value	  = "";
	} else if ( instruction.opcode != ID_SET || !ScriptText( value ) ) {
		return false;
	} else if ( const int slot = SourceParameterSlot( name ) ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxSetScriptParm( %d, \"%s\" ) ) { return%s; }\n", slot,
						 value, suffix );
		return true;
	}
	if ( !RegisterName( name ) ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxTextVar( \"%s\", %d, \"%s\" ) ) { return%s; }\n", name,
					 operation, value, suffix );
	return true;
}

static const char *ReadTypedGet( const icarusView_t &script, const icarusInstruction_t &instruction,
								 uint32_t resultType, int members, int first = 0 ) {
	icarusMember_t get;
	icarusMember_t type;
	icarusMember_t name;
	if ( instruction.memberCount != members || !script.ReadMember( instruction, first, get ) || get.type != ID_GET ||
		 get.length != 4 || ReadU32( get.data ) != EncodedIdentifier( ID_GET ) ||
		 !script.ReadMember( instruction, first + 1, type ) || type.type != TK_FLOAT || type.length != 4 ||
		 ReadU32( type.data ) != EncodedIdentifier( resultType ) ||
		 !script.ReadMember( instruction, first + 2, name ) ) {
		return NULL;
	}
	return name.Text( );
}

static const char *ReadRegisterGet( const icarusView_t &script, const icarusInstruction_t &instruction,
									uint32_t resultType, int members ) {
	const char *name = ReadTypedGet( script, instruction, resultType, members );
	return name && RegisterName( name ) ? name : NULL;
}

static const char *StringUseVariable( const icarusView_t &script, const icarusInstruction_t &instruction ) {
	return ReadRegisterGet( script, instruction, TK_STRING );
}

static bool FormatSecurityKey( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
							   char ( &line )[ 384 ] ) {
	icarusMember_t message;
	if ( !script.AcademySource( ) || !field || !AsciiEqual( field, "set_security_key" ) ||
		 instruction.memberCount != 2 || !script.ReadMember( instruction, 1, message ) ||
		 !ScriptText( message.Text( ) ) ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ), "\towner.jkxSecurityKey( \"%s\" );\n", message.Text( ) );
	return true;
}

static bool FormatRailCenter( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
							  char ( &line )[ 384 ] ) {
	if ( !script.AcademySource( ) || !field || instruction.memberCount != 2 ) {
		return false;
	}
	const bool	   locked = AsciiEqual( field, "set_railcentertracklocked" );
	icarusMember_t track;
	if ( ( !locked && !AsciiEqual( field, "set_railcentertrackunlocked" ) ) ||
		 !script.ReadMember( instruction, 1, track ) || !ScriptText( track.Text( ) ) || !track.Text( )[ 0 ] ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ), "\towner.jkxRailCenter( \"%s\", %d );\n", track.Text( ), locked ? 1 : 0 );
	return true;
}

static bool FormatTriggerInactive( const icarusView_t &script, const icarusInstruction_t &instruction,
								   const char *field, char ( &line )[ 384 ], bool taskBody ) {
	icarusMember_t value;
	if ( field == NULL || !AsciiEqual( field, "set_inactive" ) || instruction.memberCount != 2 ||
		 !script.ReadMember( instruction, 1, value ) || value.Text( ) == NULL ) {
		return false;
	}
	// Q3_Interface accepts lock operations as well as activation booleans.
	// Only the door event updates the entire mover team.
	if ( AsciiEqual( value.Text( ), "locked" ) || AsciiEqual( value.Text( ), "unlocked" ) ) {
		idStr::snPrintf( line, sizeof( line ), "\towner.lock( %d );\n", AsciiEqual( value.Text( ), "locked" ) ? 2 : 0 );
		return true;
	}
	if ( !AsciiEqual( value.Text( ), "true" ) && !AsciiEqual( value.Text( ), "false" ) ) {
		return false;
	}
	// The owner already follows AFFECT and RUN. Q3_SetInactive also applies
	// to a direct SET, without requiring an AFFECT around it.
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxSetTriggerInactive( %d ) ) { return%s; }\n",
					 AsciiEqual( value.Text( ), "true" ) ? 1 : 0, taskBody ? " 0" : "" );
	return true;
}

// CTaskManager passes both numeric tokens and authored string literals to
// Q3_Set as text. Validate the entire literal before emitting a script number.
static bool ActorNumber( const icarusMember_t &operand, float &value, bool allowText ) {
	if ( operand.type == TK_FLOAT && operand.length == 4 ) {
		const uint32_t bits = ReadU32( operand.data );
		memcpy( &value, &bits, sizeof( value ) );
	} else if ( allowText && operand.Text( ) ) {
		const char *text = operand.Text( );
		char	   *end;
		value = strtof( text, &end );
		if ( end == text || *end != '\0' ) {
			return false;
		}
	} else {
		return false;
	}
	return std::isfinite( value );
}

static bool AnimationHoldDuration( const icarusMember_t &operand, int &milliseconds, bool academy ) {
	float value;
	if ( !ActorNumber( operand, value, true ) ||
		 ( !( value >= 0 && value <= ( academy ? 1000000 : 600000 ) ) && value != -1 ) ) {
		return false;
	}
	milliseconds = int( value );
	return true;
}

static const char *AnimationHoldWait( const char *field, bool taskBody ) {
	if ( !taskBody ) {
		return "";
	}
	if ( AsciiEqual( field, "set_anim_holdtime_lower" ) ) {
		return "\twhile ( !!owner && owner.getFloatKey( \"anim_hold_legs_until\" ) ) { sys.waitFrame(); }\n";
	}
	if ( AsciiEqual( field, "set_anim_holdtime_upper" ) ) {
		return "\twhile ( !!owner && owner.getFloatKey( \"anim_hold_until\" ) ) { sys.waitFrame(); }\n";
	}
	return "\twhile ( !!owner && ( owner.getFloatKey( \"anim_hold_until\" ) || owner.getFloatKey( "
		   "\"anim_hold_legs_until\" ) ) ) { sys.waitFrame(); }\n";
}

static bool VelocityField( const char *field ) {
	return AsciiEqual( field, "set_xvelocity" ) || AsciiEqual( field, "set_yvelocity" ) ||
		   AsciiEqual( field, "set_zvelocity" );
}

// These commands reach Q3_Set in Academy MP, but the release completes
// them without passing the order on to an NPC. OpenJK later restored some.
static bool ServerMovementStub( const char *field ) {
	if ( jkx::ScriptNpcField( field ) != jkx::immediateSet_t::Unsupported ) {
		return true;
	}
	const char *const fields[] = { "set_leader",		"set_forwardmove",	"set_rightmove", "set_location",
								   "set_look_target",	"set_running",		"set_walking",	 "set_chase_enemies",
								   "set_crouched",		"set_forced_march", "set_noavoid",	 "set_dont_flee",
								   "set_use_cp_nearest" };
	for ( const char *name : fields ) {
		if ( AsciiEqual( field, name ) ) {
			return true;
		}
	}
	return false;
}

static bool ServerActorScalar( const char *field ) {
	return field && ( VelocityField( field ) || AsciiEqual( field, "set_health" ) || AsciiEqual( field, "set_armor" ) ||
					  AsciiEqual( field, "set_gravity" ) );
}

static bool ActorScalar( const char *field ) {
	if ( !field ) {
		return false;
	}
	const char *const fields[] = { "set_shot_spacing",	 "set_forwardmove",	 "set_rightmove",	  "set_crouched",
								   "set_running",		 "set_walking",		 "set_chase_enemies", "set_noavoid",
								   "set_no_falltodeath", "set_no_knockback", "set_width",		  "set_friction",
								   "set_dyaw",			 "set_dpitch",		 "set_face_move_dir", "set_visrange",
								   "set_earshot",		 "set_walkspeed",	 "set_runspeed",	  "set_yawspeed",
								   "set_shootdist",		 "set_aim",			 "set_aggression",	  "set_vigilance",
								   "set_hfov",			 "set_vfov" };
	for ( const char *name : fields ) {
		if ( AsciiEqual( field, name ) ) {
			return true;
		}
	}
	return ServerActorScalar( field );
}

static bool ServerCombatOrder( const char *field ) {
	const char *const fields[] = {
		"set_enemy",		"set_ignorealerts",		  "set_look_for_enemies", "set_notarget",	"set_ignoreenemies",
		"set_locked_enemy", "set_no_groups",		  "set_dontfire",		  "set_dontshoot",	"set_alt_fire",
		"set_fire_weapon",	"set_invincible",		  "set_undying",		  "set_ignorepain", "set_no_falltodeath",
		"set_no_knockback", "set_clean_damaging_ents" };
	for ( const char *name : fields ) {
		if ( AsciiEqual( field, name ) ) {
			return true;
		}
	}
	return false;
}

static bool CampaignDamageGuard( const char *field ) {
	return jkx::ImmediateScriptField( field, false, false ) == jkx::immediateSet_t::ActorValue;
}

static bool SpeechField( const char *field ) {
	return AsciiEqual( field, "set_greet_allies" ) || AsciiEqual( field, "set_no_response" ) ||
		   AsciiEqual( field, "set_no_combat_talk" ) || AsciiEqual( field, "set_no_alert_talk" ) ||
		   AsciiEqual( field, "set_use_subtitles" );
}

static bool DisplayField( const char *field ) {
	return AsciiEqual( field, "set_scrolltext" ) || AsciiEqual( field, "set_lcarstext" ) ||
		   AsciiEqual( field, "set_captiontextcolor" ) || AsciiEqual( field, "set_centertextcolor" ) ||
		   AsciiEqual( field, "set_scrolltextcolor" );
}

static bool ActorCombatRead( const char *field, bool arena ) {
	return field &&
		   ( AsciiEqual( field, "set_anim_holdtime_lower" ) || AsciiEqual( field, "set_anim_holdtime_upper" ) ||
			 AsciiEqual( field, "set_notarget" ) || AsciiEqual( field, "set_invincible" ) ||
			 AsciiEqual( field, "set_wait" ) ||
			 ( !arena && ( AsciiEqual( field, "set_ignoreenemies" ) || AsciiEqual( field, "set_ignorealerts" ) ||
						   AsciiEqual( field, "set_delayscripttime" ) || AsciiEqual( field, "set_dontshoot" ) ||
						   AsciiEqual( field, "set_followdist" ) || AsciiEqual( field, "set_player_usable" ) ||
						   AsciiEqual( field, "set_missionstatustime" ) || AsciiEqual( field, "set_dontfire" ) ||
						   AsciiEqual( field, "set_alt_fire" ) || AsciiEqual( field, "set_use_cp_nearest" ) ||
						   AsciiEqual( field, "set_locked_enemy" ) || AsciiEqual( field, "set_look_for_enemies" ) ||
						   AsciiEqual( field, "set_forced_march" ) || SpeechField( field ) ||
						   AsciiEqual( field, "set_player_locked" ) || AsciiEqual( field, "set_lock_player_weapons" ) ||
						   AsciiEqual( field, "set_timescale" ) || AsciiEqual( field, "set_morelight" ) ||
						   AsciiEqual( field, "set_startframe" ) || AsciiEqual( field, "set_endframe" ) ||
						   AsciiEqual( field, "set_animframe" ) || AsciiEqual( field, "set_shader_anim" ) ||
						   AsciiEqual( field, "set_disable_shader_anim" ) || AsciiEqual( field, "set_loop_anim" ) ||
						   AsciiEqual( field, "set_invisible" ) || AsciiEqual( field, "set_no_force" ) ||
						   AsciiEqual( field, "set_no_acrobatics" ) || AsciiEqual( field, "set_no_impact_damage" ) ||
						   AsciiEqual( field, "set_shields" ) || AsciiEqual( field, "set_dismemberable" ) ||
						   AsciiEqual( field, "set_vampire" ) || AsciiEqual( field, "set_force_invincible" ) ||
						   AsciiEqual( field, "set_ignorepain" ) || AsciiEqual( field, "set_undying" ) ) ) );
}

static bool ServerEquipmentOrder( const char *field ) {
	// The shipped g_ICARUScb handles scale and saber activation. Its
	// equipment and Force level callbacks only warn and complete the task.
	const char *const fields[] = { "set_scale",
								   "set_saberactive",
								   "set_weapon",
								   "set_item",
								   "set_addlhandbolt_model",
								   "set_addrhandbolt_model",
								   "set_removelhandbolt_model",
								   "set_removerhandbolt_model",
								   "set_force_heal_level",
								   "set_force_jump_level",
								   "set_force_speed_level",
								   "set_force_push_level",
								   "set_force_pull_level",
								   "set_force_mindtrick_level",
								   "set_force_grip_level",
								   "set_force_lightning_level",
								   "set_saber_throw",
								   "set_saber_defense",
								   "set_saber_offense",
								   "set_no_force",
								   "set_no_acrobatics",
								   "set_no_mindtrick" };
	for ( const char *name : fields ) {
		if ( AsciiEqual( field, name ) ) {
			return true;
		}
	}
	return false;
}

static bool ServerCinematicStub( const char *field ) {
	// Both the shipped server and OpenJK warn and advance the task without
	// installing a camera group or skip script, or changing CS_MUSIC.
	return AsciiEqual( field, "set_music_state" ) || AsciiEqual( field, "set_cinematic_skipscript" ) ||
		   AsciiEqual( field, "set_camera_group" ) || AsciiEqual( field, "set_camera_group_tag" ) ||
		   AsciiEqual( field, "set_camera_group_z_ofs" );
}

static bool ServerActorField( const char *field ) {
	return ( field && ( ServerCinematicStub( field ) || SpeechField( field ) || DisplayField( field ) ||
						jkx::ScriptObjectiveAction( field, false ) >= 0 || AsciiEqual( field, "set_interface" ) ||
						AsciiEqual( field, "set_timescale" ) || AsciiEqual( field, "set_icarus_freeze" ) ||
						AsciiEqual( field, "set_icarus_unfreeze" ) || AsciiEqual( field, "set_player_locked" ) ||
						AsciiEqual( field, "set_lock_player_weapons" ) || ServerMovementStub( field ) ||
						AsciiEqual( field, "set_viewtarget" ) || ServerCombatOrder( field ) ||
						ServerEquipmentOrder( field ) || AsciiEqual( field, "set_morelight" ) ||
						AsciiEqual( field, "set_adjust_area_portals" ) || AsciiEqual( field, "set_startframe" ) ||
						AsciiEqual( field, "set_endframe" ) || AsciiEqual( field, "set_animframe" ) ||
						AsciiEqual( field, "set_loop_anim" ) || AnimationHoldField( field ) ) ) ||
		   ActorScalar( field ) ||
		   ( field && ( AsciiEqual( field, "set_copy_origin" ) || AsciiEqual( field, "set_fullname" ) ||
						AsciiEqual( field, "set_player_team" ) || AsciiEqual( field, "set_enemy_team" ) ||
						AsciiEqual( field, "set_lockyaw" ) ) );
}

static bool ActorNumberField( const char *field ) {
	return field && ( ServerActorScalar( field ) || AsciiEqual( field, "set_friction" ) ||
					  AsciiEqual( field, "set_forwardmove" ) || AsciiEqual( field, "set_rightmove" ) );
}

static bool FormatActorSet( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
							char ( &line )[ 384 ], bool taskBody, bool arena, bool waitFacing = true ) {
	if ( field == NULL || instruction.memberCount != 2 ) {
		return false;
	}
	icarusMember_t operand;
	if ( !script.ReadMember( instruction, 1, operand ) ) {
		return false;
	}
	float	   value;
	if ( !arena && script.AcademySource( ) && AsciiEqual( field, "set_skin" ) ) {
		if ( !ScriptText( operand.Text( ) ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ),
						 "\tif ( !owner.jkxSetScriptField( \"VALUE:L:SET_SKIN\", \"%s\" ) ) { return%s; }\n",
						 operand.Text( ), taskBody ? " 0" : "" );
		return true;
	}
	if ( !arena && script.AcademySource( ) &&
		 ( AsciiEqual( field, "set_no_angles" ) || AsciiEqual( field, "set_winter_gear" ) ) ) {
		// Q3_Set compares the resolved text with "true". All other
		// operands (including numeric 1) release the angle lock or restore the outfit.
		const bool enabled = operand.Text( ) && AsciiEqual( operand.Text( ), "true" );
		if ( !operand.Text( ) && !( operand.type == TK_FLOAT && operand.length == 4 ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ),
						 "\tif ( !owner.jkxSetScriptField( \"VALUE:L:%s\", \"%s\" ) ) { return%s; }\n",
						 AsciiEqual( field, "set_no_angles" ) ? "SET_NO_ANGLES" : "SET_WINTER_GEAR",
						 enabled ? "true" : "false", taskBody ? " 0" : "" );
		return true;
	}
	if ( script.AcademySource( ) && AsciiEqual( field, "set_damageentity" ) && operand.type == TK_FLOAT &&
		 operand.length == 4 ) {
		const uint32_t bits = ReadU32( operand.data );
		memcpy( &value, &bits, sizeof( value ) );
		if ( !( value >= -2147483648.0f && value < 2147483648.0f ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\towner.jkxDamageEntity( %d );\n", int( value ) );
		return true;
	}
	if ( AsciiEqual( field, "set_copy_origin" ) || AsciiEqual( field, "set_fullname" ) ) {
		const bool	copy = AsciiEqual( field, "set_copy_origin" );
		const char *text = operand.Text( );
		if ( !ScriptText( text ) || ( copy ? !*text : script.AcademySource( ) && !arena ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\towner.%s( \"%s\" );\n",
						 copy ? "jkxCopyScriptOrigin" : "jkxSetScriptFullName", text );
		return true;
	}
	if ( AsciiEqual( field, "set_scale" ) ) {
		// Both campaigns and Academy's server read the resolved text via atof.
		if ( !ActorNumber( operand, value, true ) ) {
			return false;
		}
		const float stored = arena ? value * 100.0f : value;
		if ( !( stored >= -2147483648.0f && stored < 2147483648.0f ) ) {
			return false;
		}
		if ( arena ) {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( !owner.jkxSetScriptActorValue( \"SET_SCALE\", %.9g ) ) { return%s; }\n",
							 double( value ), taskBody ? " 0" : "" );
		} else {
			// Both SP games truncate into entityState.scale. modelScale, the
			// vector used by the renderer and Ghoul2, is a different field.
			idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxCrystalProperty( 0, %d ) ) { return%s; }\n",
							 int( stored ), taskBody ? " 0" : "" );
		}
		return true;
	}
	if ( !arena && AsciiEqual( field, "set_clean_damaging_ents" ) ) {
		// Raven treats this SET as an action, regardless of the supplied value.
		idStr::Copynz( line, "\towner.jkxCleanDamagingEnts();\n", sizeof( line ) );
		return true;
	}
	if ( AsciiEqual( field, "set_no_knockback" ) || ( arena && AsciiEqual( field, "set_saberactive" ) ) ||
		 AsciiEqual( field, "set_notarget" ) || ( !arena && CampaignDamageGuard( field ) ) ) {
		const char *text = operand.Text( );
		if ( !arena && text && AsciiEqual( field, "set_notarget" ) && AsciiEqual( text, "default" ) ) {
			// Q3_Set invokes Q3_SetNoTarget only for true or false in both campaigns.
			idStr::Copynz( line, "\t// SET_NOTARGET DEFAULT preserves the current flag.\n", sizeof( line ) );
			return true;
		}
		if ( !text || ( !AsciiEqual( text, "true" ) && !AsciiEqual( text, "false" ) ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxSetScriptActorValue( \"%s\", %d ) ) { return%s; }\n",
						 field, AsciiEqual( text, "true" ) ? 1 : 0, taskBody ? " 0" : "" );
		return true;
	}
	if ( !arena && !script.AcademySource( ) && AsciiEqual( field, "set_mission_status_screen" ) ) {
		// The Outcast setter ignores its BOOL operand and always enables the next status screen.
		idStr::snPrintf( line, sizeof( line ), "\towner.jkxSetDisplayText( \"SET_MISSION_STATUS_SCREEN\", \"\" );\n" );
		return true;
	}
	if ( AsciiEqual( field, "set_timescale" ) ) {
		if ( operand.type == TK_FLOAT && operand.length == 4 ) {
			const uint32_t bits = ReadU32( operand.data );
			memcpy( &value, &bits, sizeof( value ) );
		} else {
			const char *text = operand.Text( );
			if ( !text || !*text ) {
				return false;
			}
			char *end = NULL;
			value	  = strtof( text, &end );
			if ( *end ) {
				return false;
			}
		}
		if ( !std::isfinite( value ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\tsys.jkxTimeScale( %.9f );\n", double( value ) );
		char *comma = strchr( line, ',' );
		if ( comma ) {
			*comma = '.';
		}
		return true;
	}
	if ( AsciiEqual( field, "set_icarus_freeze" ) || AsciiEqual( field, "set_icarus_unfreeze" ) ) {
		const char *name = operand.Text( );
		if ( !ScriptText( name ) || !*name ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\towner.jkxFreeze( \"%s\", %d );\n", name,
						 AsciiEqual( field, "set_icarus_freeze" ) ? 1 : 0 );
		return true;
	}
	if ( arena && AnimationHoldField( field ) ) {
		// Q3_SetAnimHoldTime is a server stub, but Q3_Set still assigns
		// a task to the selected channels. No duration is applied.
		idStr::snPrintf( line, sizeof( line ), "\towner.jkxSetActor( \"%s\", 0 );\n", field );
		return true;
	}
	if ( arena && ServerActorField( field ) && !ServerActorScalar( field ) ) {
		if ( ( ServerCinematicStub( field ) || AsciiEqual( field, "set_viewtarget" ) ) &&
			 !ScriptText( operand.Text( ) ) ) {
			return false;
		}
		// The shipped Academy server warned and continued here. Later OpenJK restored
		// several SP setters, but running their campaign owner would change a match.
		idStr::snPrintf( line, sizeof( line ), "\tsys.println( \"JKX_ICARUS_SERVER_UNSUPPORTED %s at %d\" );\n", field,
						 instruction.offset );
		return true;
	}
	if ( AsciiEqual( field, "set_location" ) ) {
		const char *label = operand.Text( );
		if ( !ScriptText( label ) || !*label ) {
			return false;
		}
		// G_CheckTasksCompleted completes TID_LOCATION on contact. Do not turn a
		// missing location (-1) into a successful test or issue a move.
		idStr::snPrintf( line, sizeof( line ), "\tif ( !jkxIcarusWaitLocation( owner, \"%s\" ) ) { return%s; }\n",
						 label, taskBody ? " 0" : "" );
		return true;
	}
	const bool scalar		= ActorNumberField( field );
	const bool aim			= AsciiEqual( field, "set_aim" );
	const bool moveSpeed	= AsciiEqual( field, "set_walkspeed" ) || AsciiEqual( field, "set_runspeed" );
	const bool width		= AsciiEqual( field, "set_width" );
	const bool saberOffense = AsciiEqual( field, "set_saber_offense" );
	const bool academyRank =
		script.AcademySource( ) &&
		( AsciiEqual( field, "set_force_absorb_level" ) || AsciiEqual( field, "set_force_drain_level" ) ||
		  AsciiEqual( field, "set_force_protect_level" ) || AsciiEqual( field, "set_force_rage_level" ) ||
		  AsciiEqual( field, "set_force_sight_level" ) );
	const bool saberRank = AsciiEqual( field, "set_saber_throw" ) || AsciiEqual( field, "set_saber_defense" );
	const bool fakePush	 = AsciiEqual( field, "set_force_push_fake" );
	if ( script.AcademySource( ) && !arena &&
		 ( AsciiEqual( field, "set_saber1" ) || AsciiEqual( field, "set_saber2" ) ) ) {
		const char *text = operand.Text( );
		if ( !FloatVariableName( text ) ) {
			return false;
		}
		// Keep the existing removal command. Names, including a primary
		// removal, use the same receiver as a computed Q3_Set operand.
		if ( !AsciiEqual( field, "set_saber2" ) || ( !AsciiEqual( text, "none" ) && !AsciiEqual( text, "remove" ) ) ) {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( !owner.jkxSetScriptField( \"VALUE:L:%s\", \"%s\" ) ) { return%s; }\n", field, text,
							 taskBody ? " 0" : "" );
			return true;
		}
		value = 0;
	} else if ( script.AcademySource( ) && !arena &&
				( AsciiEqual( field, "set_force_grip" ) || AsciiEqual( field, "set_force_lightning" ) ) ) {
		const char *text = operand.Text( );
		if ( !text || ( !AsciiEqual( text, "true" ) && !AsciiEqual( text, "false" ) ) ) {
			return false;
		}
		value = AsciiEqual( text, "true" ) ? 1 : 0;
	} else if ( script.AcademySource( ) &&
				( fakePush || AsciiEqual( field, "set_force_push" ) || AsciiEqual( field, "set_force_pull" ) ) ) {
		// Academy's Q3_Set compares the stringified operand to "true".
		// A numeric 1 clears the request. Fake push fires even on "false".
		const char *text = operand.Text( );
		if ( !text && operand.type != TK_FLOAT && operand.type != TK_INT ) {
			return false;
		}
		value = fakePush || ( text && AsciiEqual( text, "true" ) ) ? 1 : 0;
	} else if ( AnimationHoldField( field ) ) {
		int duration;
		if ( !AnimationHoldDuration( operand, duration, !arena && script.AcademySource( ) ) ||
			 ( duration == -1 && !AsciiEqual( field, "set_anim_holdtime_lower" ) ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxSetActor( \"%s\", %d ) ) { return%s; }\n%s", field,
						 duration, taskBody ? " 0" : "", AnimationHoldWait( field, taskBody && duration > 0 ) );
		return true;
	} else if ( jkx::ScriptFaceOrder( field ) ) {
		// Retail eye requests carry numeric zero, NULL or DEFAULT. Q3_Face
		// interprets timed operands as seconds, including fractional holds.
		if ( operand.type == TK_FLOAT && operand.length == 4 ) {
			const uint32_t bits = ReadU32( operand.data );
			memcpy( &value, &bits, sizeof( value ) );
		} else {
			const char *text = operand.Text( );
			if ( !text ) {
				return false;
			}
			if ( AsciiEqual( text, "null" ) || AsciiEqual( text, "default" ) ) {
				value = 0.0f;
			} else {
				char *end = NULL;
				value	  = strtof( text, &end );
				if ( end == text || *end != '\0' ) {
					return false;
				}
			}
		}
		if ( !( value >= 0.0f && double( value ) * 1000.0 <= 0x7fffffff - 10000 ) ) {
			return false;
		}
	} else if ( AsciiEqual( field, "set_lockyaw" ) ) {
		const char *yaw = operand.Text( );
		if ( yaw == NULL ) {
			return false;
		}
		if ( AsciiEqual( yaw, "off" ) ) {
			field = "SET_LOCKYAW_OFF";
			value = 0.0f;
		} else if ( AsciiEqual( yaw, "auto" ) ) {
			field = "SET_LOCKYAW_AUTO";
			value = 0.0f;
		} else {
			char *end = NULL;
			value	  = strtof( yaw, &end );
			if ( end == yaw || *end != '\0' || !( value >= -360000.0f && value <= 360000.0f ) ) {
				return false;
			}
		}
	} else if ( script.AcademySource( ) && !arena && ( aim || AsciiEqual( field, "set_aggression" ) ) &&
				operand.Text( ) ) {
		// Academy also ships quoted ranks. Q3_SetAim and Q3_SetAggression
		// accepts only 1 through 5. Do not silently truncate malformed text.
		const char *rank = operand.Text( );
		if ( rank[ 0 ] < '1' || rank[ 0 ] > '5' || rank[ 1 ] ) {
			return false;
		}
		value = float( rank[ 0 ] - '0' );
	} else if ( !arena && script.AcademySource( ) &&
				( AsciiEqual( field, "set_saber1bladeon" ) || AsciiEqual( field, "set_saber1bladeoff" ) ||
				  AsciiEqual( field, "set_saber2bladeon" ) || AsciiEqual( field, "set_saber2bladeoff" ) ) ) {
		if ( operand.type != TK_FLOAT || operand.length != 4 ) {
			return false;
		}
		const uint32_t bits = ReadU32( operand.data );
		memcpy( &value, &bits, sizeof( value ) );
		if ( !( value >= 0 && value < 8 ) || value != int( value ) ) {
			return false;
		}
	} else if ( !arena && script.AcademySource( ) && AsciiEqual( field, "set_force_heal" ) ) {
		if ( !operand.Text( ) ||
			 !( AsciiEqual( operand.Text( ), "true" ) || AsciiEqual( operand.Text( ), "false" ) ) ) {
			return false;
		}
		value = AsciiEqual( operand.Text( ), "true" ) ? 1 : 0;
	} else if ( !arena && script.AcademySource( ) && AsciiEqual( field, "set_dismember_limb" ) ) {
		if ( !operand.Text( ) || !AsciiEqual( operand.Text( ), "hl_arm_lt" ) ) {
			return false;
		}
		value = jkx::HL_ARM_LT;
	} else if ( AsciiEqual( field, "set_dyaw" ) || AsciiEqual( field, "set_dpitch" ) ||
				AsciiEqual( field, "set_aggression" ) || AsciiEqual( field, "set_shootdist" ) ) {
		const bool turn = AsciiEqual( field, "set_dyaw" ) || AsciiEqual( field, "set_dpitch" );
		if ( !ActorNumber( operand, value, !arena && turn ) ||
			 ( !AsciiEqual( field, "set_shootdist" ) && !( value >= -360000.0f && value <= 360000.0f ) ) ) {
			return false;
		}
	} else if ( academyRank || saberOffense || saberRank || AsciiEqual( field, "set_force_jump_level" ) ||
				AsciiEqual( field, "set_force_push_level" ) || AsciiEqual( field, "set_force_pull_level" ) ||
				AsciiEqual( field, "set_force_speed_level" ) || AsciiEqual( field, "set_force_heal_level" ) ||
				AsciiEqual( field, "set_force_grip_level" ) || AsciiEqual( field, "set_force_mindtrick_level" ) ||
				AsciiEqual( field, "set_force_lightning_level" ) ) {
		if ( operand.type == TK_FLOAT ) {
			const uint32_t bits = ReadU32( operand.data );
			memcpy( &value, &bits, sizeof( value ) );
		} else {
			const char *text = operand.Text( );
			if ( text == NULL || text[ 0 ] < '0' || text[ 0 ] > '7' || text[ 1 ] != '\0' ) {
				return false;
			}
			value = float( text[ 0 ] - '0' );
		}
		// Academy Q3_SetForcePowerLevel also admits the saber style IDs
		// through SS_STAFF. Defense and throw are ordinary ranks in both games.
		const float maximumRank = saberOffense && script.AcademySource( ) ? 7.0f : 3.0f;
		if ( !( value >= 0.0f && value <= maximumRank ) || value != float( int( value ) ) ) {
			return false;
		}
	} else if ( width ) {
		if ( operand.type != TK_FLOAT || operand.length != 4 ) {
			return false;
		}
		const uint32_t bits = ReadU32( operand.data );
		memcpy( &value, &bits, sizeof( value ) );
		// Q3_Set reads the width with atoi. Keep the positive native
		// trace-model safety range after truncating the operand.
		if ( !( value >= 1.0f && value < 129.0f ) ) {
			return false;
		}
		value = float( int( value ) );
	} else if ( moveSpeed && operand.Text( ) != NULL ) {
		const char	*text	= operand.Text( );
		const size_t length = strlen( text );
		if ( length == 0 || length > 4 ) {
			return false;
		}
		int speed = 0;
		for ( size_t i = 0; i < length; ++i ) {
			if ( text[ i ] < '0' || text[ i ] > '9' ) {
				return false;
			}
			speed = speed * 10 + text[ i ] - '0';
		}
		if ( speed > 2000 ) {
			return false;
		}
		value = float( speed );
	} else if ( AsciiEqual( field, "set_lean" ) ) {
		if ( !operand.Text( ) && operand.type != TK_FLOAT && operand.type != TK_INT ) {
			return false;
		}
		value = operand.Text( ) ? jkx::ScriptLeanSP( operand.Text( ) ) : 0;
	} else if ( scalar || AsciiEqual( field, "set_shot_spacing" ) ) {
		if ( !ActorNumber( operand, value, AsciiEqual( field, "set_armor" ) ) ) {
			return false;
		}
		if ( !( value >= -2147483648.0f && value < 2147483648.0f ) ) {
			return false;
		}
		if ( !VelocityField( field ) ) {
			value = float( int( value ) );
		}
	} else if ( aim || moveSpeed || AsciiEqual( field, "set_hfov" ) || AsciiEqual( field, "set_vfov" ) ||
				AsciiEqual( field, "set_vigilance" ) || AsciiEqual( field, "set_yawspeed" ) ||
				AsciiEqual( field, "set_visrange" ) ||
				( script.AcademySource( ) && AsciiEqual( field, "set_render_cull_radius" ) ) ||
				AsciiEqual( field, "set_earshot" ) || AsciiEqual( field, "set_followdist" ) ) {
		float authored;
		if ( !ActorNumber( operand, authored, !arena && AsciiEqual( field, "set_yawspeed" ) ) ) {
			return false;
		}
		// Q3_SetAim silently ignores invalid ranks. Leave that choice to the NPC.
		if ( aim ? !( authored >= -2147483648.0f && authored < 2147483648.0f )
				 : !( authored >= 0.0f && authored <= 65536.0f ) || ( moveSpeed && authored > 2000.0f ) ) {
			return false;
		}
		value = aim ? float( int( authored ) ) : authored;
	} else {
		const char *text = operand.Text( );
		if ( text == NULL ) {
			return false;
		}
		if ( AsciiEqual( field, "set_interface" ) ) {
			idStr::snPrintf( line, sizeof( line ), "\towner.jkxSetInterface( %d );\n",
							 AsciiEqual( text, "true" ) ? 1 : 0 );
			return true;
		}
		if ( DisplayField( field ) || ( !arena && AsciiEqual( field, "set_hud" ) ) ||
			 ( !arena && script.AcademySource( ) && AsciiEqual( field, "set_centertext" ) ) ) {
			if ( !ScriptText( text ) || strlen( text ) > 310 ) {
				return false;
			}
			idStr::snPrintf( line, sizeof( line ), "\towner.jkxSetDisplayText( \"%s\", \"%s\" );\n", field, text );
			return true;
		}
		if ( AsciiEqual( field, "set_player_locked" ) ) {
			// Both campaigns stop client zero, even from a script running on another actor.
			idStr::snPrintf( line, sizeof( line ), "\t$player1.jkxSetActor( \"SET_PLAYER_LOCKED\", %d );\n",
							 AsciiEqual( text, "true" ) ? 1 : 0 );
			return true;
		}
		if ( AsciiEqual( field, "set_lock_player_weapons" ) ) {
			idStr::snPrintf( line, sizeof( line ), "\t$player1.setKey( \"lock_player_weapons\", \"%d\" );\n",
							 AsciiEqual( text, "true" ) ? 1 : 0 );
			return true;
		}
		if ( AsciiEqual( field, "set_enemy" ) ) {
			if ( !ScriptText( text ) || text[ 0 ] == '\0' ) {
				return false;
			}
			idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.setNamedEnemy( \"%s\" ) ) { return%s; }\n", text,
							 taskBody ? " 0" : "" );
			return true;
		}
		if ( AsciiEqual( field, "set_enemy_team" ) || AsciiEqual( field, "set_player_team" ) ) {
			// Both SP team tables reserve zero for TEAM_FREE (no enemy).
			if ( AsciiEqual( text, "team_free" ) ) {
				value = 0;
			} else if ( AsciiEqual( text, "team_player" ) ) {
				value = 1;
			} else if ( AsciiEqual( text, "team_enemy" ) ) {
				value = 2;
			} else if ( AsciiEqual( text, "team_neutral" ) ) {
				value = 3;
			} else {
				return false;
			}
		} else if ( AsciiEqual( field, "set_weapon" ) ) {
			const int order = jkx::ScriptWeaponOrderSP( text, script.AcademySource( ) );
			if ( order < -1 ) {
				return false;
			}
			value = float( order );
		} else if ( AsciiEqual( field, "set_item" ) ) {
			const int order = jkx::ScriptItemOrderSP( text );
			if ( order < 0 ) {
				return false;
			}
			value = float( order );
		} else if ( AsciiEqual( field, "set_leader" ) ) {
			if ( !AsciiEqual( text, "null" ) && !AsciiEqual( text, "none" ) ) {
				if ( !ScriptText( text ) || text[ 0 ] == '\0' ) {
					return false;
				}
				idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.setNamedLeader( \"%s\" ) ) { return%s; }\n", text,
								 taskBody ? " 0" : "" );
				return true;
			}
			value = 0;
		} else if ( AsciiEqual( field, "set_behavior_state" ) ||
					( !arena && script.AcademySource( ) && AsciiEqual( field, "set_default_bstate" ) ) ) {
			if ( AsciiEqual( text, "bs_default" ) ) {
				value = 1;
			} else if ( AsciiEqual( text, "bs_follow_leader" ) ) {
				value = 2;
			} else if ( AsciiEqual( text, "bs_wait" ) ) {
				value = 3;
			} else if ( AsciiEqual( text, "bs_remove" ) ) {
				value = 4;
			} else if ( AsciiEqual( text, "bs_noclip" ) ) {
				value = 5;
			} else if ( AsciiEqual( text, "bs_sleep" ) ) {
				value = 6;
			} else if ( AsciiEqual( text, "bs_cinematic" ) ) {
				value = 7;
			} else if ( AsciiEqual( text, "bs_jump" ) ) {
				value = 8;
			} else if ( AsciiEqual( text, "bs_search" ) ) {
				value = 9;
			} else if ( AsciiEqual( text, "bs_wander" ) ) {
				value = 10;
			} else if ( AsciiEqual( text, "bs_flee" ) ) {
				value = 11;
			} else if ( AsciiEqual( text, "bs_advance_fight" ) ) {
				value = 12;
			} else if ( !arena && AsciiEqual( field, "set_behavior_state" ) &&
						( AsciiEqual( text, "bs_run_and_shoot" ) || AsciiEqual( text, "bs_patrol" ) ||
						  AsciiEqual( text, "bs_stand_and_shoot" ) ) ) {
				// Internal AI names, absent from both SP BSTables. Pass Raven's
				// failed lookup so Q3_SetBState still drops noclip.
				value = -1;
			} else {
				return false;
			}
		} else {
			if ( !AsciiEqual( field, "set_running" ) && !AsciiEqual( field, "set_walking" ) &&
				 !AsciiEqual( field, "set_no_response" ) && !AsciiEqual( field, "set_look_for_enemies" ) &&
				 !AsciiEqual( field, "set_chase_enemies" ) && !AsciiEqual( field, "set_dontfire" ) &&
				 !AsciiEqual( field, "set_dontshoot" ) && !AsciiEqual( field, "set_ignoreenemies" ) &&
				 !AsciiEqual( field, "set_ignorealerts" ) && !AsciiEqual( field, "set_no_combat_talk" ) &&
				 !AsciiEqual( field, "set_no_alert_talk" ) && !AsciiEqual( field, "set_no_mindtrick" ) &&
				 !AsciiEqual( field, "set_no_force" ) && !AsciiEqual( field, "set_no_acrobatics" ) &&
				 !AsciiEqual( field, "set_noavoid" ) &&
				 !( script.AcademySource( ) && AsciiEqual( field, "set_no_impact_damage" ) ) &&
				 !( script.AcademySource( ) && AsciiEqual( field, "set_no_pvs_cull" ) ) &&
				 !AsciiEqual( field, "set_saberactive" ) && !AsciiEqual( field, "set_morelight" ) &&
				 !AsciiEqual( field, "set_crouched" ) && !AsciiEqual( field, "set_fire_weapon" ) &&
				 !( !arena && script.AcademySource( ) && jkx::AcademyBooleanOrder( field ) ) &&
				 !AsciiEqual( field, "set_forced_march" ) && !AsciiEqual( field, "set_face_movedir" ) &&
				 !AsciiEqual( field, "set_face_move_dir" ) && !AsciiEqual( field, "set_dont_flee" ) &&
				 !AsciiEqual( field, "set_ignorepain" ) && !AsciiEqual( field, "set_invincible" ) &&
				 !AsciiEqual( field, "set_no_falltodeath" ) && !AsciiEqual( field, "set_no_knockback" ) &&
				 !AsciiEqual( field, "set_undying" ) && !AsciiEqual( field, "set_alt_fire" ) &&
				 !( script.AcademySource( ) &&
					( AsciiEqual( field, "set_cloak" ) || AsciiEqual( field, "set_shields" ) ) ) &&
				 !AsciiEqual( field, "set_player_usable" ) && !AsciiEqual( field, "set_locked_enemy" ) &&
				 !AsciiEqual( field, "set_no_groups" ) && !AsciiEqual( field, "set_notarget" ) &&
				 !AsciiEqual( field, "set_greet_allies" ) && !AsciiEqual( field, "set_use_subtitles" ) &&
				 !AsciiEqual( field, "set_use_cp_nearest" ) ) {
				return false;
			}
			const bool fleeDefault = AsciiEqual( field, "set_dont_flee" ) && AsciiEqual( text, "default" );
			if ( !fleeDefault && !AsciiEqual( text, "true" ) && !AsciiEqual( text, "false" ) ) {
				return false;
			}
			value = AsciiEqual( text, "true" ) ? 1 : 0;
		}
	}
	const bool turn = AsciiEqual( field, "set_dyaw" ) || AsciiEqual( field, "set_dpitch" );
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.%s( \"%s\", %.9g ) ) { return%s; }\n%s",
					 scalar ? "jkxSetScriptActorValue" : "jkxSetActor", field, double( value ), taskBody ? " 0" : "",
					 waitFacing && turn ? "\tjkxIcarusWaitFacing( owner );\n" : "" );
	for ( char *at = line; *at != '\0'; ++at ) {
		if ( *at == ',' && at[ 1 ] >= '0' && at[ 1 ] <= '9' ) {
			*at = '.';
		}
	}
	return true;
}

static const char *CameraTag( const icarusView_t &script, const icarusInstruction_t &instruction, bool pan,
							  double &seconds, float *direction = NULL, bool *dynamic = NULL ) {
	const int  count = pan ? 9 : 5;
	const bool get	 = dynamic && instruction.memberCount == count + 2;
	if ( instruction.opcode != ID_CAMERA || instruction.flags != 0 || ( !get && instruction.memberCount != count ) ) {
		return NULL;
	}
	icarusMember_t tag;
	const char	  *name = NULL;
	if ( get ) {
		name = ReadTypedGet( script, instruction, TK_STRING, count + 2, 2 );
		if ( !SourceParameterSlot( name ) && !RegisterName( name ) ) {
			return NULL;
		}
		*dynamic = true;
	} else {
		if ( !script.ReadMember( instruction, 2, tag ) || !ScriptText( tag.Text( ) ) || !*tag.Text( ) ) {
			return NULL;
		}
		name = tag.Text( );
	}

	// Literal camera opcode, TAG token, lookup kind, and optional authored PAN direction.
	const uint32_t	panFields[]	 = { EncodedIdentifier( TYPE_PAN ),
									 EncodedIdentifier( ID_TAG ),
									 0,
									 EncodedIdentifier( TYPE_ANGLES ),
									 EncodedIdentifier( TK_VECTOR ),
									 0,
									 0,
									 0,
									 0 };
	const uint32_t	moveFields[] = { EncodedIdentifier( TYPE_MOVE ), EncodedIdentifier( ID_TAG ), 0,
									 EncodedIdentifier( TYPE_ORIGIN ), 0 };
	const uint32_t *fields		 = pan ? panFields : moveFields;
	for ( int i = 0; i < count - 1; ++i ) {
		if ( i == 2 ) {
			continue;
		}
		icarusMember_t member;
		const uint32_t expectedType = i == 1 ? uint32_t( ID_TAG ) : ( pan && i == 4 ? TK_VECTOR : TK_FLOAT );
		if ( !script.ReadMember( instruction, get && i > 2 ? i + 2 : i, member ) || member.type != expectedType ||
			 member.length != 4 ) {
			return NULL;
		}
		const uint32_t bits = ReadU32( member.data );
		if ( direction && pan && i >= 5 ) {
			memcpy( &direction[ i - 5 ], &bits, sizeof( float ) );
			if ( !std::isfinite( direction[ i - 5 ] ) ) {
				return NULL;
			}
		} else if ( bits != fields[ i ] ) {
			return NULL;
		}
	}
	return WaitSeconds( script, instruction, instruction.memberCount - 1, seconds ) ? name : NULL;
}

static const char *InstantCameraTag( const icarusView_t &script, const icarusInstruction_t &instruction, bool pan ) {
	double		seconds;
	const char *tag = CameraTag( script, instruction, pan, seconds );
	return tag != NULL && seconds == 0.0 ? tag : NULL;
}

static uint32_t CameraCommand( const icarusView_t &script, const icarusInstruction_t &instruction ) {
	icarusMember_t command;
	return instruction.opcode == ID_CAMERA && instruction.flags == 0 && script.ReadMember( instruction, 0, command ) &&
				   command.type == TK_FLOAT && command.length == 4
			   ? ReadU32( command.data )
			   : 0;
}

static bool ReadCameraZoom( const icarusView_t &script, const icarusInstruction_t &instruction, float &angle,
							double &seconds ) {
	icarusMember_t fov;
	if ( instruction.memberCount != 3 || !script.ReadMember( instruction, 1, fov ) || fov.type != TK_FLOAT ||
		 fov.length != 4 || !WaitSeconds( script, instruction, 2, seconds ) ) {
		return false;
	}
	const uint32_t bits = ReadU32( fov.data );
	memcpy( &angle, &bits, sizeof( angle ) );
	return angle >= 1.0f && angle <= 179.0f;
}

static bool FormatCameraVector( const icarusView_t &script, const icarusInstruction_t &instruction, bool pan,
								char ( &line )[ 384 ], bool taskBody ) {
	double seconds;
	if ( instruction.memberCount != ( pan ? 10 : 6 ) ||
		 !WaitSeconds( script, instruction, instruction.memberCount - 1, seconds ) ||
		 ( seconds > 0.0 && seconds < 0.001 ) || seconds > 600.0 ) {
		return false;
	}
	float values[ 3 ];
	float direction[ 3 ] = { };
	for ( int i = 1; i < instruction.memberCount - 1; ++i ) {
		icarusMember_t member;
		if ( !script.ReadMember( instruction, i, member ) || member.length != 4 ) {
			return false;
		}
		const uint32_t bits = ReadU32( member.data );
		if ( i == 1 || i == 5 ) {
			if ( member.type != TK_VECTOR || bits != EncodedIdentifier( TK_VECTOR ) ) {
				return false;
			}
		} else if ( member.type != TK_FLOAT ) {
			return false;
		} else {
			float value;
			memcpy( &value, &bits, sizeof( value ) );
			if ( !( value >= -131072.0f && value <= 131072.0f ) ) {
				return false;
			}
			if ( i < 5 ) {
				values[ i - 2 ] = value;
			} else {
				direction[ i - 6 ] = value;
			}
		}
	}
	const int ms = int( seconds * 1000.0 + 0.5 );
	if ( direction[ 0 ] || direction[ 1 ] || direction[ 2 ] ) {
		idStr::snPrintf(
			line, sizeof( line ),
			"\tif ( !sys.jkxCameraPanDirection( '%.6f %.6f %.6f', '%.6f %.6f %.6f', %d.%03d ) ) { return%s; }\n",
			values[ 0 ], values[ 1 ], values[ 2 ], direction[ 0 ], direction[ 1 ], direction[ 2 ], ms / 1000, ms % 1000,
			taskBody ? " 0" : "" );
	} else {
		idStr::snPrintf( line, sizeof( line ),
						 "\tif ( !sys.jkxCameraVector( %d, '%.6f %.6f %.6f', %d.%03d ) ) { return%s; }\n", int( pan ),
						 double( values[ 0 ] ), double( values[ 1 ] ), double( values[ 2 ] ), ms / 1000, ms % 1000,
						 taskBody ? " 0" : "" );
	}
	for ( char *at = line; *at != '\0'; ++at ) {
		if ( *at == ',' && at[ 1 ] >= '0' && at[ 1 ] <= '9' ) {
			*at = '.';
		}
	}
	return true;
}

static bool ShakeArgument( const icarusView_t &script, const icarusInstruction_t &instruction, int &index, float limit,
						   char ( &expression )[ 96 ] ) {
	icarusMember_t member;
	if ( !script.ReadMember( instruction, index, member ) || member.length != 4 ) {
		return false;
	}
	const bool range = member.type == ID_RANDOM;
	if ( range ) {
		++index;
	}
	float values[ 2 ];
	for ( int i = 0; i < ( range ? 2 : 1 ); ++i ) {
		if ( !script.ReadMember( instruction, index, member ) || member.type != TK_FLOAT || member.length != 4 ) {
			return false;
		}
		++index;
		const uint32_t bits = ReadU32( member.data );
		memcpy( &values[ i ], &bits, sizeof( float ) );
		if ( !( values[ i ] >= 0.0f && values[ i ] <= limit ) ) {
			return false;
		}
	}
	if ( range ) {
		if ( values[ 1 ] < values[ 0 ] ) {
			return false;
		}
		idStr::snPrintf( expression, sizeof( expression ), "%.9f + sys.random( %.9f )", values[ 0 ],
						 values[ 1 ] - values[ 0 ] );
	} else {
		idStr::snPrintf( expression, sizeof( expression ), "%.9f", values[ 0 ] );
	}
	for ( char *c = expression; *c; ++c ) {
		if ( *c == ',' ) {
			*c = '.';
		}
	}
	return true;
}

static bool FormatCamera( const icarusView_t &script, const icarusInstruction_t &instruction, char ( &line )[ 384 ],
						  bool taskBody, bool arena = false ) {
	const uint32_t kind = CameraCommand( script, instruction );
	if ( kind == EncodedIdentifier( TYPE_DISABLE ) && instruction.memberCount == 1 ) {
		idStr::snPrintf( line, sizeof( line ), "\tsys.firstPerson();\n" );
		return true;
	}
	if ( kind == EncodedIdentifier( TYPE_MOVE ) || kind == EncodedIdentifier( TYPE_PAN ) ) {
		const bool	pan = kind == EncodedIdentifier( TYPE_PAN );
		double		seconds;
		float		direction[ 3 ] = { };
		bool		dynamic		   = false;
		const char *tag			   = CameraTag( script, instruction, pan, seconds, direction, arena ? NULL : &dynamic );
		if ( tag == NULL ) {
			return FormatCameraVector( script, instruction, pan, line, taskBody );
		}
		if ( ( seconds > 0.0 && seconds < 0.001 ) || seconds > 600.0 ) {
			return false;
		}
		const int milliseconds = int( seconds * 1000.0 + 0.5 );
		char	  expression[ 192 ];
		if ( dynamic ) {
			idStr::snPrintf( expression, sizeof( expression ), "owner.jkxGetTextVar( \"%s\", %d )", tag,
							 jkx::SCRIPT_TEXT_OPERAND );
		} else {
			idStr::snPrintf( expression, sizeof( expression ), "\"%s\"", tag );
		}
		if ( direction[ 0 ] || direction[ 1 ] || direction[ 2 ] ) {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( !sys.jkxCameraPanTagDirection( %s, '%.6f %.6f %.6f', %d.%03d ) ) { return%s; }\n",
							 expression, direction[ 0 ], direction[ 1 ], direction[ 2 ], milliseconds / 1000,
							 milliseconds % 1000, taskBody ? " 0" : "" );
			for ( char *at = strchr( line, '\'' ); at && *at; ++at ) {
				if ( *at == ',' && at[ 1 ] >= '0' && at[ 1 ] <= '9' ) {
					*at = '.';
				}
			}
			return true;
		}
		idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.%s( %s, %d.%03d ) ) { return%s; }\n",
						 pan ? "jkxCameraPan" : "jkxCameraMove", expression, milliseconds / 1000, milliseconds % 1000,
						 taskBody ? " 0" : "" );
		return true;
	}
	if ( kind == EncodedIdentifier( TYPE_FOLLOW ) || kind == EncodedIdentifier( TYPE_TRACK ) ) {
		icarusMember_t group;
		icarusMember_t authoredSpeed;
		icarusMember_t authoredLerp;
		if ( instruction.memberCount != 4 || !script.ReadMember( instruction, 1, group ) ||
			 !ScriptText( group.Text( ) ) || group.Text( )[ 0 ] == '\0' ||
			 !script.ReadMember( instruction, 2, authoredSpeed ) || authoredSpeed.type != TK_FLOAT ||
			 !script.ReadMember( instruction, 3, authoredLerp ) || authoredLerp.type != TK_FLOAT ) {
			return false;
		}
		const uint32_t speedBits = ReadU32( authoredSpeed.data );
		const uint32_t lerpBits	 = ReadU32( authoredLerp.data );
		float		   speed;
		memcpy( &speed, &speedBits, sizeof( speed ) );
		if ( !( speed >= 0.0f && speed <= 1000.0f ) || ( lerpBits != 0 && lerpBits != 0x3f800000u ) ) {
			return false;
		}
		const int milliSpeed = int( speed * 1000.0f + 0.5f );
		idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.%s( \"%s\", %d.%03d, %d ) ) { return%s; }\n",
						 kind == EncodedIdentifier( TYPE_FOLLOW ) ? "jkxCameraFollow" : "jkxCameraTrack", group.Text( ),
						 milliSpeed / 1000, milliSpeed % 1000, lerpBits == 0 ? 0 : 1, taskBody ? " 0" : "" );
		return true;
	}
	if ( kind == EncodedIdentifier( TYPE_SHAKE ) ) {
		if ( script.AcademySource( ) && instruction.memberCount > 3 ) {
			int	 index = 1;
			char strength[ 96 ];
			char duration[ 96 ];
			if ( !ShakeArgument( script, instruction, index, 65536.0f, strength ) ||
				 !ShakeArgument( script, instruction, index, 600000.0f, duration ) ||
				 index != instruction.memberCount ) {
				return false;
			}
			idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.jkxCameraShake( %s, %s ) ) { return%s; }\n", strength,
							 duration, taskBody ? " 0" : "" );
			return true;
		}
		icarusMember_t amplitude;
		icarusMember_t duration;
		if ( instruction.memberCount != 3 || !script.ReadMember( instruction, 1, amplitude ) ||
			 amplitude.type != TK_FLOAT || amplitude.length != 4 || !script.ReadMember( instruction, 2, duration ) ||
			 duration.type != TK_FLOAT || duration.length != 4 ) {
			return false;
		}
		const uint32_t strengthBits = ReadU32( amplitude.data );
		const uint32_t durationBits = ReadU32( duration.data );
		float		   strength;
		float		   milliseconds;
		memcpy( &strength, &strengthBits, sizeof( strength ) );
		memcpy( &milliseconds, &durationBits, sizeof( milliseconds ) );
		if ( !( strength >= 0.0f && strength <= 65536.0f && milliseconds >= 0.0f && milliseconds <= 600000.0f ) ) {
			return false;
		}
		const int milliStrength = int( strength * 1000.0f + 0.5f );
		idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.jkxCameraShake( %d.%03d, %d ) ) { return%s; }\n",
						 milliStrength / 1000, milliStrength % 1000, int( milliseconds ), taskBody ? " 0" : "" );
		return true;
	}
	if ( kind == EncodedIdentifier( TYPE_DISTANCE ) ) {
		if ( instruction.memberCount != 3 ) {
			return false;
		}
		float values[ 2 ];
		for ( int i = 0; i < 2; ++i ) {
			icarusMember_t member;
			if ( !script.ReadMember( instruction, i + 1, member ) || member.type != TK_FLOAT || member.length != 4 ) {
				return false;
			}
			const uint32_t bits = ReadU32( member.data );
			memcpy( &values[ i ], &bits, sizeof( float ) );
			if ( !std::isfinite( values[ i ] ) ) {
				return false;
			}
		}
		idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.jkxCameraDistance( %.6f, %d ) ) { return%s; }\n",
						 values[ 0 ], int( values[ 1 ] != 0.0f ), taskBody ? " 0" : "" );
		char *comma = strchr( line, ',' );
		if ( comma && comma[ 1 ] != ' ' ) {
			*comma = '.';
		}
		return true;
	}
	if ( kind == EncodedIdentifier( TYPE_ROLL ) ) {
		icarusMember_t angle;
		double		   seconds;
		if ( instruction.memberCount != 3 || !script.ReadMember( instruction, 1, angle ) || angle.type != TK_FLOAT ||
			 angle.length != 4 || !WaitSeconds( script, instruction, 2, seconds ) || seconds > 600.0 ) {
			return false;
		}
		const uint32_t bits = ReadU32( angle.data );
		float		   degrees;
		memcpy( &degrees, &bits, sizeof( degrees ) );
		if ( !std::isfinite( degrees ) ) {
			return false;
		}
		const int ms = int( seconds * 1000.0 + 0.5 );
		idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.jkxCameraRoll( %.6f, %d.%03d ) ) { return%s; }\n",
						 double( degrees ), ms / 1000, ms % 1000, taskBody ? " 0" : "" );
		char *comma = strchr( line, ',' );
		if ( comma && comma[ 1 ] != ' ' ) {
			*comma = '.';
		}
		return true;
	}
	if ( kind == EncodedIdentifier( TYPE_ZOOM ) ) {
		float  angle;
		double seconds;
		if ( !ReadCameraZoom( script, instruction, angle, seconds ) ) {
			return false;
		}
		const int milliseconds = int( seconds * 1000.0 + 0.5 );
		const int milliDegrees = int( angle * 1000.0f + 0.5f );
		idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.jkxCameraZoom( %d.%03d, %d.%03d ) ) { return%s; }\n",
						 milliDegrees / 1000, milliDegrees % 1000, milliseconds / 1000, milliseconds % 1000,
						 taskBody ? " 0" : "" );
		return true;
	}
	if ( kind != EncodedIdentifier( TYPE_FADE ) || instruction.memberCount != 12 ) {
		return false;
	}

	float colors[ 8 ];
	for ( int i = 0; i < 10; ++i ) {
		icarusMember_t member;
		if ( !script.ReadMember( instruction, i + 1, member ) || member.length != 4 ) {
			return false;
		}
		const uint32_t bits = ReadU32( member.data );
		if ( i == 0 || i == 5 ) {
			if ( member.type != TK_VECTOR || bits != EncodedIdentifier( TK_VECTOR ) ) { // Literal vector marker.
				return false;
			}
			continue;
		}
		float value;
		memcpy( &value, &bits, sizeof( value ) );
		if ( member.type != TK_FLOAT || !( value >= 0.0f && value <= 1.0f ) ) {
			return false;
		}
		colors[ i < 5 ? i - 1 : i - 2 ] = value;
	}
	double seconds;
	if ( !WaitSeconds( script, instruction, 11, seconds ) ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ),
					 "\tsys.fadeTo( '%.9g %.9g %.9g', %.9g, 0 );\n"
					 "\tsys.fadeTo( '%.9g %.9g %.9g', %.9g, %.9g );\n",
					 double( colors[ 0 ] ), double( colors[ 1 ] ), double( colors[ 2 ] ), double( colors[ 3 ] ),
					 double( colors[ 4 ] ), double( colors[ 5 ] ), double( colors[ 6 ] ), double( colors[ 7 ] ),
					 seconds );
	for ( char *at = line; *at != '\0'; ++at ) {
		if ( *at == ',' && at[ 1 ] >= '0' && at[ 1 ] <= '9' ) {
			*at = '.';
		}
	}
	return true;
}

// CTaskManager::Camera evaluates its operands before calling the Academy
// server's warning-only CGCam, Fade and Path callbacks. No SP camera or
// path asset is required, but a shake still consumes its RANDOM draws.
static bool FormatArenaCamera( const icarusView_t &script, const icarusInstruction_t &instruction,
							   char ( &line )[ 384 ] ) {
	const uint32_t kind	 = CameraCommand( script, instruction );
	int			   draws = 0;
	if ( kind == EncodedIdentifier( TYPE_ENABLE ) ) {
		if ( instruction.memberCount != 1 ) {
			return false;
		}
	} else if ( kind == EncodedIdentifier( TYPE_PATH ) ) {
		icarusMember_t path;
		if ( instruction.memberCount != 2 || !script.ReadMember( instruction, 1, path ) ||
			 !ScriptText( path.Text( ) ) || !*path.Text( ) ) {
			return false;
		}
	} else if ( !FormatCamera( script, instruction, line, false, true ) ) {
		return false;
	} else if ( kind == EncodedIdentifier( TYPE_SHAKE ) ) {
		for ( int i = 1; i < instruction.memberCount; ++i ) {
			icarusMember_t operand;
			if ( !script.ReadMember( instruction, i, operand ) ) {
				return false;
			}
			if ( operand.type == ID_RANDOM ) {
				++draws;
			}
		}
	}
	idStr::snPrintf( line, sizeof( line ), "%s%s\tsys.println( \"JKX_ICARUS_SERVER_UNSUPPORTED CAMERA at %d\" );\n",
					 draws > 0 ? "\tsys.random( 1 );\n" : "", draws > 1 ? "\tsys.random( 1 );\n" : "",
					 instruction.offset );
	return true;
}

static const char *ReadInstantCameraBegin( const icarusView_t &script, int offset, int end, int &after ) {
	icarusInstruction_t first;
	icarusInstruction_t second;
	if ( offset >= end || !script.ReadInstruction( offset, first ) || first.nextOffset >= end ||
		 !script.ReadInstruction( first.nextOffset, second ) || second.nextOffset > end ) {
		return NULL;
	}
	const char *moveTag	  = InstantCameraTag( script, first, false );
	const char *firstTag  = moveTag != NULL ? moveTag : InstantCameraTag( script, first, true );
	const char *secondTag = InstantCameraTag( script, second, moveTag != NULL );
	if ( firstTag == NULL || secondTag == NULL || strcmp( firstTag, secondTag ) != 0 ) {
		return NULL;
	}
	after = second.nextOffset;
	return firstTag;
}

// The authored opener configures its fade, lens and tagged cut in one game tic.
static const char *ReadCameraBegin( const icarusView_t &script, int offset, int end, icarusInstruction_t &fade,
									float &angle, int &after ) {
	icarusInstruction_t setup[ 3 ];
	if ( offset >= end || !script.ReadInstruction( offset, fade ) ||
		 CameraCommand( script, fade ) != EncodedIdentifier( TYPE_FADE ) || fade.nextOffset >= end ||
		 !script.ReadInstruction( fade.nextOffset, setup[ 0 ] ) || setup[ 0 ].nextOffset >= end ||
		 !script.ReadInstruction( setup[ 0 ].nextOffset, setup[ 1 ] ) || setup[ 1 ].nextOffset > end ) {
		return NULL;
	}
	// Cinematic2 applies instant ZOOM after MOVE/PAN. Cinematic1/3 do so before.
	const bool zoomFirst = CameraCommand( script, setup[ 0 ] ) == EncodedIdentifier( TYPE_ZOOM );
	const bool haveThird = setup[ 1 ].nextOffset < end && script.ReadInstruction( setup[ 1 ].nextOffset, setup[ 2 ] ) &&
						   setup[ 2 ].nextOffset <= end;
	if ( !zoomFirst && ( !haveThird || CameraCommand( script, setup[ 2 ] ) != EncodedIdentifier( TYPE_ZOOM ) ) ) {
		// The perimeter gun cut retains Raven's default lens after the initial fade.
		angle = 90.0f;
		return ReadInstantCameraBegin( script, fade.nextOffset, end, after );
	}
	if ( !haveThird ) {
		return NULL;
	}
	const icarusInstruction_t &zoom		 = setup[ zoomFirst ? 0 : 2 ];
	const icarusInstruction_t &first	 = setup[ zoomFirst ? 1 : 0 ];
	const icarusInstruction_t &second	 = setup[ zoomFirst ? 2 : 1 ];
	double					   seconds;
	if ( CameraCommand( script, zoom ) != EncodedIdentifier( TYPE_ZOOM ) ||
		 !ReadCameraZoom( script, zoom, angle, seconds ) || seconds != 0.0 ) {
		return NULL;
	}
	const char *tag		  = InstantCameraTag( script, first, false );
	const bool	moveFirst = tag != NULL;
	if ( !moveFirst ) {
		tag = InstantCameraTag( script, first, true );
	}
	const char *other = InstantCameraTag( script, second, moveFirst );
	if ( tag == NULL || other == NULL || strcmp( tag, other ) != 0 ) {
		return NULL;
	}
	after = setup[ 2 ].nextOffset;
	return tag;
}

static bool IsIndefiniteAnimationHold( const icarusView_t &script, const icarusInstruction_t &instruction,
									   bool upperOnly = false ) {
	icarusMember_t field;
	icarusMember_t duration;
	return instruction.opcode == ID_SET && instruction.flags == 0 && instruction.memberCount == 2 &&
		   script.ReadMember( instruction, 0, field ) && field.Text( ) != NULL &&
		   AsciiEqual( field.Text( ), upperOnly ? "set_anim_holdtime_upper" : "set_anim_holdtime_both" ) &&
		   script.ReadMember( instruction, 1, duration ) &&
		   ( ( duration.Text( ) != NULL && strcmp( duration.Text( ), "-1" ) == 0 ) ||
			 ( duration.type == TK_FLOAT && ReadU32( duration.data ) == 0xbf800000u ) );
}

static const char *AnimationMethod( const char *field ) {
	if ( AsciiEqual( field, "set_anim_upper" ) ) {
		return "jkxPlayUpperAnim";
	} else if ( AsciiEqual( field, "set_anim_lower" ) ) {
		return "jkxPlayLowerAnim";
	} else if ( AsciiEqual( field, "set_anim_both" ) ) {
		return "playBodyAnim";
	} else {
		return NULL;
	}
}

// GET is evaluated on the affected receiver at SET time. The same TASK
// can run again after a callback replaces its parameter.
static int AnimationParameter( const icarusView_t &script, const icarusInstruction_t &instruction, const char *&play ) {
	icarusMember_t field;
	if ( instruction.opcode != ID_SET || instruction.flags || instruction.memberCount != 4 ||
		 !script.ReadMember( instruction, 0, field ) || !field.Text( ) ) {
		return 0;
	}
	play = AnimationMethod( field.Text( ) );
	return play ? SourceParameterSlot( ReadTypedGet( script, instruction, TK_STRING, 4, 1 ) ) : 0;
}

static const char *BodyClip( const icarusView_t &script, const icarusInstruction_t &instruction, const char *&play ) {
	icarusMember_t field;
	icarusMember_t clip;
	if ( instruction.opcode != ID_SET || instruction.flags != 0 || instruction.memberCount != 2 ||
		 !script.ReadMember( instruction, 0, field ) || field.Text( ) == NULL ||
		 !script.ReadMember( instruction, 1, clip ) || !ScriptText( clip.Text( ) ) || clip.Text( )[ 0 ] == '\0' ) {
		return NULL;
	}
	play = AnimationMethod( field.Text( ) );
	return play ? clip.Text( ) : NULL;
}

static bool FormatTimedBodyAnimation( const icarusView_t &script, const icarusInstruction_t &instruction, int end,
									  int &offset, char ( &line )[ 384 ], bool taskBody ) {
	const char		   *play = NULL;
	const char		   *clip = BodyClip( script, instruction, play );
	icarusInstruction_t hold;
	icarusMember_t		field;
	icarusMember_t		duration;
	int					milliseconds;
	if ( clip == NULL || offset >= end || !script.ReadInstruction( offset, hold ) || hold.nextOffset > end ||
		 hold.opcode != ID_SET || hold.flags != 0 || hold.memberCount != 2 || !script.ReadMember( hold, 0, field ) ||
		 !AnimationHoldField( field.Text( ) ) || !script.ReadMember( hold, 1, duration ) ||
		 !AnimationHoldDuration( duration, milliseconds, script.AcademySource( ) ) ) {
		return false;
	}
	if ( milliseconds == 0 ) {
		return false;
	}
	if ( milliseconds == -1 && !AsciiEqual( field.Text( ), "set_anim_holdtime_lower" ) ) {
		const char *event = AsciiEqual( field.Text( ), "set_anim_holdtime_upper" ) ? "jkxHoldUpperAnim" : "jkxHoldAnim";
		idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.%s( \"%s\" ) || !owner.%s() ) { return%s; }\n", play,
						 clip, event, taskBody ? " 0" : "" );
	} else {
		idStr::snPrintf( line, sizeof( line ),
						 "\tif ( !owner.%s( \"%s\" ) || !owner.jkxSetActor( \"%s\", %d ) ) { return%s; }\n%s", play,
						 clip, field.Text( ), milliseconds, taskBody ? " 0" : "",
						 AnimationHoldWait( field.Text( ), taskBody && milliseconds > 0 ) );
	}
	offset = hold.nextOffset;
	return true;
}

static bool FormatAnimation( const icarusView_t &script, const icarusInstruction_t &instruction, char ( &line )[ 384 ],
							 bool taskBody, bool arena = false ) {
	const bool upperHold = IsIndefiniteAnimationHold( script, instruction, true );
	if ( upperHold || IsIndefiniteAnimationHold( script, instruction ) ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.%s() ) { return%s; }\n",
						 upperHold ? "jkxHoldUpperAnim" : "jkxHoldAnim", taskBody ? " 0" : "" );
		return true;
	}
	const char *play = NULL;
	const char *clip = BodyClip( script, instruction, play );
	if ( clip == NULL ) {
		const int slot = AnimationParameter( script, instruction, play );
		if ( !slot ) {
			return false;
		}
		// Q3_Set acknowledges unrecognized names without scheduling a wait.
		idStr::snPrintf( line, sizeof( line ), "\towner.%s( owner.getKey( \"source_parm%d\" ) );\n", play, slot );
		return true;
	}
	if ( arena ) {
		idStr::snPrintf( line, sizeof( line ), "\towner.%s( \"%s\" );\n", play, clip );
		return true;
	}
	// Both campaign task managers advance after SET. Only an explicit
	// barrier joins the animation, never a following unrelated command.
	const char *channel = !strcmp( play, "jkxPlayLowerAnim" )	? "set_anim_holdtime_lower"
						  : !strcmp( play, "jkxPlayUpperAnim" ) ? "set_anim_holdtime_upper"
																: "set_anim_holdtime_both";
	const char *wait	= AnimationHoldWait( channel, !arena && taskBody );
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.%s( \"%s\" ) ) { return%s; }\n%s", play, clip,
					 taskBody ? " 0" : "", wait );
	return true;
}

static const char *LoopSoundGetter( const icarusView_t &script, const icarusInstruction_t &instruction ) {
	icarusMember_t field;
	if ( instruction.opcode != ID_SET || instruction.flags || instruction.memberCount != 4 ||
		 !script.ReadMember( instruction, 0, field ) || !field.Text( ) ||
		 !AsciiEqual( field.Text( ), "set_loopsound" ) ) {
		return NULL;
	}
	const char *source = ReadTypedGet( script, instruction, TK_STRING, 4, 1 );
	return source && ( SourceParameterSlot( source ) || RegisterName( source ) ) ? source : NULL;
}

static bool FormatLoopSound( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
							 char ( &line )[ 384 ], bool taskBody, icarusSound_t sound, void *context ) {
	icarusMember_t sample;
	if ( const char *source = LoopSoundGetter( script, instruction ) ) {
		idStr::snPrintf( line, sizeof( line ),
						 "\tif ( !owner.jkxSetScriptField( \"GET:SET_LOOPSOUND\", \"%s\" ) ) { return%s; }\n", source,
						 taskBody ? " 0" : "" );
		return true;
	}
	if ( field == NULL || !AsciiEqual( field, "set_loopsound" ) || instruction.memberCount != 2 ||
		 !script.ReadMember( instruction, 1, sample ) || !ScriptText( sample.Text( ) ) ||
		 sample.Text( )[ 0 ] == '\0' ) {
		return false;
	}
	char path[ 128 ] = { };
	if ( !AsciiEqual( sample.Text( ), "null" ) && !AsciiEqual( sample.Text( ), "none" ) &&
		 ( sound == NULL || !sound( sample.Text( ), instruction.offset, ICARUS_SOUND_LOOP, path, context ) ||
		   !ScriptText( path ) || path[ 0 ] == '\0' ) ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxLoopSound( \"%s\" ) ) { return%s; }\n", path,
					 taskBody ? " 0" : "" );
	return true;
}

static bool FormatVideo( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
						 char ( &line )[ 384 ], bool taskBody ) {
	if ( field == NULL ) {
		return false;
	}
	const bool play	  = AsciiEqual( field, "set_video_play" );
	const bool fadeIn = AsciiEqual( field, "set_video_fade_in" );
	if ( !play && !fadeIn && !AsciiEqual( field, "set_video_fade_out" ) ) {
		return false;
	}
	icarusMember_t member;
	if ( instruction.memberCount != 2 || !script.ReadMember( instruction, 1, member ) ||
		 !ScriptText( member.Text( ) ) ) {
		return false;
	}
	if ( play ) {
		char		path[ 128 ];
		const char *input  = member.Text( );
		const int	length = int( strlen( input ) );
		for ( int i = 0; i <= length; ++i ) {
			path[ i ] = char( idGameDirPolicy::LowerASCII( static_cast<unsigned char>( input[ i ] ) ) );
		}
		if ( length >= 4 && strcmp( path + length - 4, ".roq" ) == 0 ) {
			path[ length - 4 ] = '\0';
		}
		const char *name = strlen( path ) >= 6 && memcmp( path, "video/", 6 ) == 0 ? path + 6 : path;
		const char *prefix = script.AcademySource( ) ? "jk3_" : "";
		if ( !jkx::IsMovieName( name ) || strlen( prefix ) + strlen( name ) > jkx::MAX_MOVIE_NAME ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.jkxVideoPlay( \"%s%s\" ) ) { return%s; }\n", prefix, name,
						 taskBody ? " 0" : "" );
	} else {
		const bool enabled = AsciiEqual( member.Text( ), "true" );
		if ( !enabled && !AsciiEqual( member.Text( ), "false" ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.jkxVideoFade( \"%s\", %d ) ) { return%s; }\n",
						 fadeIn ? "in" : "out", enabled ? 1 : 0, taskBody ? " 0" : "" );
	}
	return true;
}

static bool FormatCinematicSkip( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
								 char ( &line )[ 384 ], bool taskBody ) {
	icarusMember_t member;
	if ( field == NULL || !AsciiEqual( field, "set_cinematic_skipscript" ) || instruction.memberCount != 2 ||
		 !script.ReadMember( instruction, 1, member ) || !ScriptText( member.Text( ) ) ) {
		return false;
	}
	// Both Q3_SetCinematicSkipScript implementations clear the active
	// callback for NONE and NULL. Keep playback consistent with precaching.
	const char *dependency	= script.LiteralDependency( instruction );
	char path[ 512 ] = { };
	if ( dependency && !CanonicalIcarusPath( dependency, path ) ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.jkxRegisterCinematicSkip( \"%s\" ) ) { return%s; }\n", path,
					 taskBody ? " 0" : "" );
	return true;
}

static bool FormatCameraGroupSet( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
								  char ( &line )[ 384 ], bool taskBody ) {
	if ( field == NULL || instruction.memberCount != 2 ) {
		return false;
	}
	icarusMember_t operand;
	if ( !script.ReadMember( instruction, 1, operand ) ) {
		return false;
	}
	const char *text = operand.Text( );
	if ( AsciiEqual( field, "set_camera_group_tag" ) && ScriptText( text ) ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.jkxCameraFollowTag( \"%s\" ) ) { return%s; }\n", text,
						 taskBody ? " 0" : "" );
		return true;
	}
	if ( AsciiEqual( field, "set_camera_group" ) && ScriptText( text ) && text[ 0 ] != '\0' ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.jkxCameraGroup( owner, \"%s\" ) ) { return%s; }\n", text,
						 taskBody ? " 0" : "" );
		return true;
	}
	if ( !AsciiEqual( field, "set_camera_group_z_ofs" ) || text == NULL ) {
		return false;
	}
	char	   *end	   = NULL;
	const float offset = strtof( text, &end );
	if ( end == text || *end != '\0' || !( offset >= -4096.0f && offset <= 4096.0f ) ) {
		return false;
	}
	const float magnitude = offset < 0.0f ? -offset : offset;
	const int milliOffset = int( magnitude * 1000.0f + 0.5f );
	idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.jkxCameraFollowOffset( %s%d.%03d ) ) { return%s; }\n",
					 offset < 0.0f ? "-" : "", milliOffset / 1000, milliOffset % 1000, taskBody ? " 0" : "" );
	return true;
}

static bool SpatialRead( const char *name );
static bool ComparisonName( const char *name, bool arena );

static bool SpatialComponents( const icarusView_t &script, const icarusInstruction_t &instruction, bool arena,
							   char ( &args )[ 3 ][ 72 ], int next = 2, int components = 3 ) {
	for ( int i = 0; i < components; ++i ) {
		icarusMember_t op;
		if ( next >= instruction.memberCount || !script.ReadMember( instruction, next++, op ) || op.length != 4 ) {
			return false;
		}
		if ( op.type == ID_GET ) {
			icarusMember_t type, source;
			if ( next + 2 > instruction.memberCount || ReadU32( op.data ) != EncodedIdentifier( ID_GET ) ||
				 !script.ReadMember( instruction, next++, type ) || type.type != TK_FLOAT || type.length != 4 ||
				 ReadU32( type.data ) != EncodedIdentifier( TK_FLOAT ) ||
				 !script.ReadMember( instruction, next++, source ) || !ComparisonName( source.Text( ), arena ) ||
				 strlen( source.Text( ) ) > 64 ) {
				return false;
			}
			idStr::snPrintf( args[ i ], sizeof( args[ i ] ), "GET:%s", source.Text( ) );
			continue;
		}
		const bool random = op.type == ID_RANDOM;
		if ( !random && op.type != TK_FLOAT ) {
			return false;
		}
		float values[ 2 ];
		for ( int n = 0; n < ( random ? 2 : 1 ); ++n ) {
			if ( random && ( next >= instruction.memberCount || !script.ReadMember( instruction, next++, op ) ||
							 op.type != TK_FLOAT || op.length != 4 ) ) {
				return false;
			}
			const uint32_t bits = ReadU32( op.data );
			memcpy( &values[ n ], &bits, sizeof( float ) );
			if ( !( values[ n ] >= -2147483648.0f && values[ n ] < 2147483648.0f ) ) {
				return false;
			}
		}
		if ( random ) {
			idStr::snPrintf( args[ i ], sizeof( args[ i ] ), "RANDOM:%.9g %.9g", double( values[ 0 ] ),
							 double( values[ 1 ] ) );
		} else {
			idStr::snPrintf( args[ i ], sizeof( args[ i ] ), "%.9g", double( values[ 0 ] ) );
		}
		for ( char *at = args[ i ]; *at; ++at ) {
			if ( *at == ',' ) {
				*at = '.';
			}
		}
	}
	return next == instruction.memberCount;
}

static const char *ScriptOperand( const char *source, int type, bool arena );

static const char *SpatialTag( const icarusView_t &script, const icarusInstruction_t &instruction, int index,
							   const char *&mode, int trailingMembers = 0 ) {
	icarusMember_t op, tag, selector;
	if ( instruction.memberCount != index + 3 + trailingMembers || !script.ReadMember( instruction, index, op ) ||
		 op.type != ID_TAG || op.length != 4 || ReadU32( op.data ) != EncodedIdentifier( ID_TAG ) ||
		 !script.ReadMember( instruction, index + 1, tag ) || !ScriptText( tag.Text( ) ) || !*tag.Text( ) ||
		 !script.ReadMember( instruction, index + 2, selector ) || selector.type != TK_FLOAT || selector.length != 4 ) {
		return NULL;
	}
	const uint32_t type = ReadU32( selector.data );
	if ( type != EncodedIdentifier( TYPE_ORIGIN ) && type != EncodedIdentifier( TYPE_ANGLES ) ) {
		return NULL;
	}
	mode = type == EncodedIdentifier( TYPE_ORIGIN ) ? "O" : "A";
	return tag.Text( );
}

static bool FormatSpatialSet( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
							  char ( &line )[ 384 ], bool taskBody, const char *placement = NULL, bool arena = false ) {
	icarusMember_t operand;
	const bool	   teleport = field && AsciiEqual( field, "set_teleport_dest" );
	const bool	   origin	= teleport || ( field && AsciiEqual( field, "set_origin" ) );
	const bool	   saber	= field && script.AcademySource( ) && AsciiEqual( field, "set_saber_origin" );
	if ( !field || ( !origin && !saber && !AsciiEqual( field, "set_angles" ) ) ||
		 !script.ReadMember( instruction, 1, operand ) ) {
		return false;
	}
	if ( ( teleport && ( operand.type == ID_GET || operand.type == ID_TAG ) ) ||
		 ( !saber && instruction.memberCount > 5 && operand.type == TK_VECTOR && operand.length == 4 &&
		   ReadU32( operand.data ) == EncodedIdentifier( TK_VECTOR ) ) ) {
		char args[ 3 ][ 72 ] = { };
		if ( operand.type == ID_TAG ) {
			const char *mode = NULL;
			const char *tag	 = SpatialTag( script, instruction, 1, mode );
			if ( !tag || strlen( tag ) >= sizeof( args[ 0 ] ) ) {
				return false;
			}
			idStr::Copynz( args[ 0 ], tag, sizeof( args[ 0 ] ) );
			idStr::Copynz( args[ 1 ], mode, sizeof( args[ 1 ] ) );
		} else if ( operand.type == ID_GET ) {
			const char *source = ReadTypedGet( script, instruction, TK_VECTOR, 4, 1 );
			if ( !source ) {
				source = ScriptOperand( ReadTypedGet( script, instruction, TK_STRING, 4, 1 ), TK_STRING, arena );
				idStr::Copynz( args[ 1 ], "S", sizeof( args[ 1 ] ) );
			} else if ( !SpatialRead( source ) ) {
				return false;
			}
			if ( !source || strlen( source ) > 64 ) {
				return false;
			}
			idStr::Copynz( args[ 0 ], source, sizeof( args[ 0 ] ) );
		} else if ( !SpatialComponents( script, instruction, arena, args ) ) {
			return false;
		}
		char vector[ 272 ];
		idStr::snPrintf( vector, sizeof( vector ), "owner.jkxGetScriptVector( \"%s\", \"%s\", \"%s\" )", args[ 0 ],
						 args[ 1 ], args[ 2 ] );
		int length;
		if ( teleport && placement ) {
			length = idStr::snPrintf( line, sizeof( line ),
									  "\tif ( !jkxIcarusPlace( owner, \"%s\", 0, %s ) ) { return%s; }\n", placement,
									  vector, taskBody ? " 0" : "" );
		} else if ( teleport ) {
			length = idStr::snPrintf( line, sizeof( line ), "\tif ( !jkxIcarusTeleport( owner, %s ) ) { return%s; }\n",
									  vector, taskBody ? " 0" : "" );
		} else {
			length = idStr::snPrintf( line, sizeof( line ), "\towner.%s( %s );\n",
									  origin ? "jkxSetScriptOrigin" : "jkxSetScriptAngles", vector );
		}
		return length > 0 && length < int( sizeof( line ) );
	}
	if ( !origin && !saber && instruction.memberCount == 4 && operand.type == ID_TAG && operand.length == 4 &&
		 ReadU32( operand.data ) == EncodedIdentifier( ID_TAG ) ) {
		icarusMember_t tag;
		icarusMember_t selector;
		if ( !script.ReadMember( instruction, 2, tag ) || !ScriptText( tag.Text( ) ) || tag.length < 2 ||
			 tag.length > 64 || !script.ReadMember( instruction, 3, selector ) || selector.type != TK_FLOAT ||
			 selector.length != 4 || ReadU32( selector.data ) != EncodedIdentifier( TYPE_ANGLES ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\tif ( !jkxIcarusTagAngles( owner, \"%s\" ) ) { return%s; }\n",
						 tag.Text( ), taskBody ? " 0" : "" );
		return true;
	}
	float components[ 3 ];
	if ( instruction.memberCount == 2 && operand.Text( ) ) {
		// A spatial value may be a quoted three-component operand rather than a TK_VECTOR.
		char trailing;
		if ( sscanf( operand.Text( ), "%f %f %f %c", &components[ 0 ], &components[ 1 ], &components[ 2 ],
					 &trailing ) != 3 ) {
			return false;
		}
	} else if ( instruction.memberCount == 5 && operand.type == TK_VECTOR && operand.length == 4 &&
				ReadU32( operand.data ) == EncodedIdentifier( TK_VECTOR ) ) {
		for ( int i = 0; i < 3; ++i ) {
			icarusMember_t axis;
			if ( !script.ReadMember( instruction, i + 2, axis ) || axis.type != TK_FLOAT || axis.length != 4 ) {
				return false;
			}
			const uint32_t bits = ReadU32( axis.data );
			memcpy( &components[ i ], &bits, sizeof( bits ) );
		}
	} else {
		return false;
	}
	const float limit = origin || saber ? 131072.0f : 3600.0f;
	for ( float value : components ) {
		if ( !( value >= -limit && value <= limit ) ) {
			return false;
		}
	}
	if ( teleport && placement ) {
		idStr::snPrintf( line, sizeof( line ),
						 "\tif ( !jkxIcarusPlace( owner, \"%s\", 0, '%.6f %.6f %.6f' ) ) { return%s; }\n", placement,
						 components[ 0 ], components[ 1 ], components[ 2 ], taskBody ? " 0" : "" );
	} else if ( teleport ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( !jkxIcarusTeleport( owner, '%.6f %.6f %.6f' ) ) { return%s; }\n",
						 components[ 0 ], components[ 1 ], components[ 2 ], taskBody ? " 0" : "" );
	} else if ( saber ) {
		idStr::snPrintf( line, sizeof( line ), "\towner.jkxSetSaberOrigin( '%.6f %.6f %.6f' );\n", components[ 0 ],
						 components[ 1 ], components[ 2 ] );
	} else if ( origin ) {
		idStr::snPrintf( line, sizeof( line ), "\towner.jkxSetScriptOrigin( '%.6f %.6f %.6f' );\n", components[ 0 ],
						 components[ 1 ], components[ 2 ] );
	} else {
		idStr::snPrintf( line, sizeof( line ), "\tjkxIcarusSetAngles( owner, '%.6f %.6f %.6f' );\n", components[ 0 ],
						 components[ 1 ], components[ 2 ] );
	}
	return true;
}

static bool FormatTaggedOrigin( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
								char ( &line )[ 384 ], bool taskBody ) {
	icarusMember_t tag;
	icarusMember_t name;
	icarusMember_t position;
	const bool	   saber = field && script.AcademySource( ) && AsciiEqual( field, "set_saber_origin" );
	if ( field == NULL || ( !saber && !AsciiEqual( field, "set_origin" ) ) || instruction.memberCount != 4 ||
		 !script.ReadMember( instruction, 1, tag ) || tag.type != ID_TAG || tag.length != 4 ||
		 ReadU32( tag.data ) != EncodedIdentifier( ID_TAG ) || !script.ReadMember( instruction, 2, name ) ||
		 !ScriptText( name.Text( ) ) || name.Text( )[ 0 ] == '\0' || !script.ReadMember( instruction, 3, position ) ||
		 position.type != TK_FLOAT || position.length != 4 ||
		 ReadU32( position.data ) != EncodedIdentifier( TYPE_ORIGIN ) ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( !%s( owner, \"%s\" ) ) { return%s; }\n",
					 saber ? "jkxIcarusSetTaggedSaberOrigin" : "jkxIcarusSetTaggedOrigin", name.Text( ),
					 taskBody ? " 0" : "" );
	return true;
}

static bool FormatNamedTarget( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
							   char ( &line )[ 384 ], bool taskBody, bool arena, bool waitFacing = true ) {
	if ( field == NULL ) {
		return false;
	}
	const char *event = NULL;
	if ( AsciiEqual( field, "set_viewtarget" ) ) {
		event = "jkxViewTarget";
	} else if ( !arena && AsciiEqual( field, "set_enemy" ) ) {
		event = "setNamedEnemy";
	} else if ( AsciiEqual( field, "set_viewentity" ) ) {
		event = "jkxSetViewEntity";
	} else if ( AsciiEqual( field, "set_capture" ) ) {
		event = "setCaptureGoal";
	} else if ( AsciiEqual( field, "set_watchtarget" ) ) {
		event = "jkxWatchTarget";
	} else if ( AsciiEqual( field, "set_look_target" ) ) {
		event = "jkxLookTarget";
	}
	if ( !event ) {
		return false;
	}
	char expression[ 192 ];
	if ( !arena && instruction.memberCount == 4 ) {
		const char *name = ReadTypedGet( script, instruction, TK_STRING, 4, 1 );
		if ( !SourceParameterSlot( name ) && !RegisterName( name ) ) {
			return false;
		}
		idStr::snPrintf( expression, sizeof( expression ), "owner.jkxGetTextVar( \"%s\", %d )", name,
						 jkx::SCRIPT_TEXT_OPERAND );
	} else {
		icarusMember_t target;
		if ( instruction.memberCount != 2 || !script.ReadMember( instruction, 1, target ) ||
			 !ScriptText( target.Text( ) ) || !*target.Text( ) ) {
			return false;
		}
		idStr::snPrintf( expression, sizeof( expression ), "\"%s\"", target.Text( ) );
	}
	if ( AsciiEqual( field, "set_capture" ) ) {
		// Q3_SetCaptureGoal reports a missing target and then lets the sequence continue.
		idStr::snPrintf( line, sizeof( line ), "\tsetActorCaptureGoal( owner, %s );\n", expression );
		return true;
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.%s( %s ) ) { return%s; }\n%s", event, expression,
					 taskBody ? " 0" : "",
					 waitFacing && AsciiEqual( field, "set_viewtarget" ) ? "\tjkxIcarusWaitFacing( owner );\n" : "" );
	return true;
}

static const char *MissionStatusKey( const char *name ) {
	return jkx::ScriptStatusText( name );
}

static bool FormatObjective( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
							 char ( &line )[ 384 ], bool taskBody ) {
	if ( field == NULL || instruction.memberCount != 2 ) {
		return false;
	}
	if ( AsciiEqual( field, "set_end_screendissolve" ) ) {
		// Both SP Q3_Set switches dispatch endscreendissolve regardless of the operand.
		idStr::snPrintf( line, sizeof( line ),
						 "\towner.jkxSetScriptField( \"SET_END_SCREENDISSOLVE\", \"start\" );\n" );
		return true;
	}
	if ( AsciiEqual( field, "set_closingcredits" ) ) {
		idStr::snPrintf( line, sizeof( line ), "\tsys.setcvar( \"cg_endcredits\", \"1\" );\n" );
		return true;
	}
	const int action = jkx::ScriptObjectiveAction( field, script.AcademySource( ) );
	if ( action < 0 ) {
		return false;
	}
	if ( action == jkx::OBJECTIVE_CLEAR_ALL ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxObjective( \"\", 4 ) ) { return%s; }\n",
						 taskBody ? " 0" : "" );
		return true;
	}
	const bool	   fail	  = action == jkx::OBJECTIVE_MISSION_FAILED;
	const bool	   status = action == jkx::OBJECTIVE_STATUS_TEXT;
	icarusMember_t objective;
	if ( !script.ReadMember( instruction, 1, objective ) || !ScriptText( objective.Text( ) ) ||
		 objective.Text( )[ 0 ] == '\0' ) {
		return false;
	}
	const char *id = objective.Text( );
	if ( status ) {
		id = MissionStatusKey( id );
		if ( !id ) {
			return false;
		}
	} else if ( script.AcademySource( ) ) {
		if ( !AcademyMissionId( id, fail ) ) {
			return false;
		}
	} else if ( fail ) {
		int i = 0;
		while ( CampaignFailureKey( i ) && idStr::Icmp( id, CampaignFailureKey( i ) ) ) {
			++i;
		}
		if ( !CampaignFailureKey( i ) ) {
			return false;
		}
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxObjective( \"%s\", %d ) ) { return%s; }\n", id, action,
					 taskBody ? " 0" : "" );
	return true;
}

// Consecutive SETs in one cinematic tick select an unlit display hilt.
// Do not consume a later ignition, a different blade, or a gameplay equip.
static bool ReadUnlitHilt( const icarusView_t &script, int begin, int end, int &after ) {
	const char *const fields[] = { "set_weapon", "set_saberactive", "set_saber1bladeoff" };
	const char *const values[] = { "wp_saber", "false" };
	int				  at	   = begin;
	for ( int i = 0; i < 3; ++i ) {
		icarusInstruction_t op;
		icarusMember_t		field;
		icarusMember_t		value;
		if ( at >= end || !script.ReadInstruction( at, op ) || op.nextOffset > end || op.opcode != ID_SET || op.flags ||
			 op.memberCount != 2 || !script.ReadMember( op, 0, field ) || !field.Text( ) ||
			 !AsciiEqual( field.Text( ), fields[ i ] ) || !script.ReadMember( op, 1, value ) ) {
			return false;
		}
		if ( i < 2 ) {
			if ( !value.Text( ) || !AsciiEqual( value.Text( ), values[ i ] ) ) {
				return false;
			}
		} else if ( value.type != TK_FLOAT || value.length != 4 || ReadU32( value.data ) != 0 ) {
			return false;
		}
		at = op.nextOffset;
	}
	after = at;
	return true;
}

static bool FormatCinematicHandProp( const icarusView_t &script, const icarusInstruction_t &instruction,
									 const char *field, char ( &line )[ 384 ], bool taskBody ) {
	if ( !field || instruction.memberCount != 2 ) {
		return false;
	}
	const int	   hand = jkx::ScriptPropHand( field );
	icarusMember_t operand;
	if ( hand < 0 || !script.ReadMember( instruction, 1, operand ) || !operand.Text( ) ) {
		return false;
	}
	const char *prop = jkx::ScriptHandProp( field, operand.Text( ), script.AcademySource( ) );
	if ( !prop ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxCinematicHandProp( %d, \"%s\" ) ) { return%s; }\n", hand,
					 prop, taskBody ? " 0" : "" );
	return true;
}

static bool FormatCrystalProperty( const icarusView_t &script, const icarusInstruction_t &instruction,
								   const char *field, const scriptBlock_t *blocks, int count, char ( &line )[ 384 ],
								   bool taskBody ) {
	if ( field == NULL || instruction.memberCount != 2 ) {
		return false;
	}
	const scriptBlock_t *receiver = NULL;
	for ( int i = 0; i < count; ++i ) {
		const scriptBlock_t &block = blocks[ i ];
		if ( block.opcode == ID_AFFECT && instruction.offset >= block.begin && instruction.offset < block.end &&
			 ( receiver == NULL || block.begin > receiver->begin ) ) {
			receiver = &block;
		}
	}
	if ( !receiver || receiver->receiverParm || receiver->receiverVariable ) {
		return false;
	}
	const bool moving = AsciiEqual( receiver->name, "cinematic3_crystal" );
	if ( !moving && !AsciiEqual( receiver->name, "cin3_deskcrystal" ) ) {
		return false;
	}
	icarusMember_t operand;
	if ( !script.ReadMember( instruction, 1, operand ) ) {
		return false;
	}
	const char *invisible = operand.Text( );
	if ( AsciiEqual( field, "set_invisible" ) && invisible != NULL &&
		 ( AsciiEqual( invisible, "true" ) || AsciiEqual( invisible, "false" ) ) ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxCrystalProperty( 1, %d ) ) { return%s; }\n",
						 AsciiEqual( invisible, "true" ) ? 1 : 0, taskBody ? " 0" : "" );
		return true;
	}
	return false;
}

static void FormatSolid( char ( &line )[ 384 ], int offset, bool taskBody, const char *placement ) {
	if ( placement ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( !jkxIcarusPlace( owner, \"%s\", 1, '0 0 0' ) ) { return%s; }\n",
						 placement, taskBody ? " 0" : "" );
	} else {
		// SolidifyOwner waits one Raven FRAMETIME on each blocked
		// attempt. A Q4 script frame varies with the simulation tick.
		idStr::snPrintf( line, sizeof( line ),
						 "\tfloat solid%d = owner.jkxTrySolid();\n"
						 "\twhile ( solid%d == 0 ) { sys.wait( 0.1 ); if ( !owner ) { return%s; } solid%d = "
						 "owner.jkxRetrySolid(); }\n"
						 "\tif ( solid%d < 0 ) { return%s; }\n",
						 offset, offset, taskBody ? " 0" : "", offset, offset, taskBody ? " 0" : "" );
	}
}

static bool FormatBrushSet( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
							char ( &line )[ 384 ], bool taskBody, const char *placement = NULL ) {
	if ( field == NULL || instruction.memberCount != 2 ) {
		return false;
	}
	const bool invisible = AsciiEqual( field, "set_invisible" );
	const bool portal	 = AsciiEqual( field, "set_adjust_area_portals" );
	if ( portal || invisible || AsciiEqual( field, "set_solid" ) ) {
		icarusMember_t operand;
		if ( !script.ReadMember( instruction, 1, operand ) || operand.Text( ) == NULL ) {
			return false;
		}
		const bool enabled = AsciiEqual( operand.Text( ), "true" );
		if ( !enabled && !AsciiEqual( operand.Text( ), "false" ) ) {
			return false;
		}
		if ( portal ) {
			// Moving away from POS1 opens the portal. Setting the flag alone does not.
			idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"adjust_area_portals\", \"%d\" );\n",
							 enabled ? 1 : 0 );
		} else if ( invisible ) {
			idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxSetInvisible( %d ) ) { return%s; }\n",
							 enabled ? 1 : 0, taskBody ? " 0" : "" );
		} else if ( enabled ) {
			FormatSolid( line, instruction.offset, taskBody, placement );
		} else {
			idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxMakeNonSolid() ) { return%s; }\n",
							 taskBody ? " 0" : "" );
		}
		return true;
	}
	const bool disableShader = AsciiEqual( field, "set_disable_shader_anim" );
	const bool loopAnim		 = AsciiEqual( field, "set_loop_anim" );
	const bool setMode		 = AsciiEqual( field, "set_shader_anim" );
	const bool setVisible = AsciiEqual( field, "set_func_usable_visible" );
	const bool setEnd	  = AsciiEqual( field, "set_endframe" );
	const bool setStart	  = AsciiEqual( field, "set_startframe" );
	const bool toggle		 = setMode || setVisible || disableShader || loopAnim;
	if ( !toggle && !setStart && !setEnd && !AsciiEqual( field, "set_animframe" ) ) {
		return false;
	}
	icarusMember_t operand;
	if ( !script.ReadMember( instruction, 1, operand ) ) {
		return false;
	}
	int value;
	if ( toggle ) {
		const char *text = operand.Text( );
		if ( text == NULL || ( !AsciiEqual( text, "true" ) && !AsciiEqual( text, "false" ) ) ) {
			return false;
		}
		value = AsciiEqual( text, "true" ) ? 1 : 0;
	} else {
		if ( operand.type != TK_FLOAT ) {
			return false;
		}
		const uint32_t bits = ReadU32( operand.data );
		float		   authored;
		memcpy( &authored, &bits, sizeof( authored ) );
		if ( !( authored >= 0 && authored <= 65535 ) ) {
			return false;
		}
		value = int( authored );
	}
	if ( setVisible ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxSetBrushVisible( %d ) ) { return%s; }\n", value,
						 taskBody ? " 0" : "" );
		return true;
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxSetBrushFrame( %d, %d ) ) { return%s; }\n",
					 disableShader ? 4
					 : loopAnim	   ? 5
					 : setMode	   ? 1
					 : setStart	   ? 3
					 : setEnd	   ? 2
								   : 0,
					 value, taskBody ? " 0" : "" );
	return true;
}

static bool MotionVector( const icarusView_t &script, const icarusInstruction_t &instruction, int index, float limit,
						  float values[ 3 ] ) {
	icarusMember_t marker;
	if ( !script.ReadMember( instruction, index, marker ) || marker.type != TK_VECTOR || marker.length != 4 ||
		 ReadU32( marker.data ) != EncodedIdentifier( TK_VECTOR ) ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		icarusMember_t component;
		if ( !script.ReadMember( instruction, index + axis + 1, component ) || component.type != TK_FLOAT ||
			 component.length != 4 ) {
			return false;
		}
		const uint32_t bits = ReadU32( component.data );
		memcpy( &values[ axis ], &bits, sizeof( bits ) );
		if ( !( values[ axis ] >= -limit && values[ axis ] <= limit ) ) {
			return false;
		}
	}
	return true;
}

static bool FormatLiteralMotion( const icarusView_t &script, const icarusInstruction_t &instruction,
								 char ( &line )[ 384 ], bool taskBody, const char *moveWait ) {
	const bool move		= instruction.opcode == ID_MOVE;
	const bool rotate	= !move || instruction.memberCount == 9;
	const int  duration = move && rotate ? 8 : 4;
	double	   seconds;
	float	   origin[ 3 ];
	float	   angles[ 3 ] = { };
	if ( instruction.memberCount != duration + 1 || !WaitSeconds( script, instruction, duration, seconds ) ||
		 ( move && !MotionVector( script, instruction, 0, 131072, origin ) ) ||
		 ( rotate && !MotionVector( script, instruction, move ? 4 : 0, 3600, angles ) ) ) {
		return false;
	}
	int milliDegrees[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		milliDegrees[ axis ] = int( std::round( double( angles[ axis ] ) * 1000.0 ) );
	}
	const int milliseconds = int( seconds * 1000.0 + 0.5 );
	if ( move ) {
		idStr::snPrintf( line, sizeof( line ),
						 "\tif ( !owner.jkxLerpMover( '%.9f %.9f %.9f', '%d %d %d', %d, %d.%03d ) ) { return%s; }\n%s",
						 origin[ 0 ], origin[ 1 ], origin[ 2 ], milliDegrees[ 0 ], milliDegrees[ 1 ], milliDegrees[ 2 ],
						 rotate ? 1 : 0, milliseconds / 1000, milliseconds % 1000, taskBody ? " 0" : "", moveWait );
	} else {
		idStr::snPrintf( line, sizeof( line ),
						 "\tif ( !owner.jkxRotateMover( '%d %d %d', %d.%03d ) ) { return%s; }\n%s", milliDegrees[ 0 ],
						 milliDegrees[ 1 ], milliDegrees[ 2 ], milliseconds / 1000, milliseconds % 1000,
						 taskBody ? " 0" : "", moveWait );
	}
	return true;
}

static bool ReadZeroMoveAngles( const icarusView_t &script, const icarusInstruction_t &instruction ) {
	icarusMember_t marker;
	const int	   first = instruction.memberCount - 5;
	if ( ( first != 3 && first != 5 ) || !script.ReadMember( instruction, first, marker ) || marker.type != TK_VECTOR ||
		 marker.length != 4 || ReadU32( marker.data ) != EncodedIdentifier( TK_VECTOR ) ) {
		return false;
	}
	for ( int index = first + 1; index < first + 4; ++index ) {
		icarusMember_t angle;
		if ( !script.ReadMember( instruction, index, angle ) || angle.type != TK_FLOAT || angle.length != 4 ||
			 ( ReadU32( angle.data ) & 0x7fffffffu ) != 0 ) {
			return false;
		}
	}
	return true;
}

static int ReadMoveTagParameter( const icarusView_t &script, const icarusInstruction_t &instruction ) {
	icarusMember_t getToken;
	icarusMember_t stringToken;
	icarusMember_t parameter;
	if ( ( instruction.memberCount != 6 && instruction.memberCount != 10 ) ||
		 !script.ReadMember( instruction, 1, getToken ) || getToken.type != ID_GET || getToken.length != 4 ||
		 ReadU32( getToken.data ) != EncodedIdentifier( ID_GET ) || !script.ReadMember( instruction, 2, stringToken ) ||
		 stringToken.type != TK_FLOAT || ReadU32( stringToken.data ) != EncodedIdentifier( TK_STRING ) ||
		 !script.ReadMember( instruction, 3, parameter ) ) {
		return 0;
	}
	return SourceParameterSlot( parameter.Text( ) );
}

static bool FormatVectorMove( const icarusView_t &script, const icarusInstruction_t &op, char ( &line )[ 384 ],
							  bool taskBody, const char *moveWait ) {
	const char *source = ReadTypedGet( script, op, TK_VECTOR, 4 );
	double		seconds;
	if ( !SpatialRead( source ) || !WaitSeconds( script, op, 3, seconds ) ) {
		return false;
	}
	const int milliseconds = int( seconds * 1000.0 + 0.5 );
	const int written =
		idStr::snPrintf( line, sizeof( line ),
						 "\tvector jkxFrom%d = owner.jkxGetScriptVector( \"%s\", \"\", \"\" );\n"
						 "\tif ( jkxFrom%d_x > 131072 ) { return%s; }\n"
						 "\tif ( !owner.jkxLerpMover( jkxFrom%d, '0 0 0', 0, %d.%03d ) ) { return%s; }\n%s",
						 op.offset, source, op.offset, taskBody ? " 0" : "", op.offset, milliseconds / 1000,
						 milliseconds % 1000, taskBody ? " 0" : "", moveWait );
	return written > 0 && written < int( sizeof( line ) );
}

static bool FormatMusicStateSet( const icarusView_t &script, const icarusInstruction_t &instruction,
								 char ( &line )[ 384 ], bool							taskBody ) {
	icarusMember_t value;
	if ( instruction.memberCount != 2 || !script.ReadMember( instruction, 1, value ) ) {
		return false;
	}
	const char *policy = jkx::ScriptMusicState( value.Text( ) );
	if ( policy == NULL ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ),
					 "\tentity jkxMusic%d = sys.getEntity( \"music_controller\" );\n"
					 "\tif ( !jkxMusic%d ) { sys.println( \"JKX_MUSIC_CONTROLLER_MISSING at %d\" ); return%s; }\n"
					 "\tjkxMusic%d.setKey( \"music_request\", \"%s\" );\n",
					 instruction.offset, instruction.offset, instruction.offset, taskBody ? " 0" : "",
					 instruction.offset, policy );
	return true;
}

static bool HasMusicStateCondition( const icarusView_t &script ) {
	int					offset = icarusView_t::FIRST_INSTRUCTION;
	icarusInstruction_t instruction;
	while ( script.ReadInstruction( offset, instruction ) ) {
		icarusMember_t field;
		icarusMember_t first;
		if ( instruction.opcode == ID_IF && instruction.memberCount == 5 &&
			 script.ReadMember( instruction, 0, first ) &&
			 script.ReadMember( instruction, first.type == ID_GET ? 2 : 4, field ) && field.Text( ) != NULL &&
			 AsciiEqual( field.Text( ), "set_music_state" ) ) {
			return true;
		}
		offset = instruction.nextOffset;
	}
	return false;
}

// EvaluateConditional prints both operands to three decimals before Q3_Evaluate
// parses them. Fold literal formatting here and defer dynamic values to the VM.
static bool ConditionNumber( const icarusMember_t &member, char ( &number )[ 48 ] ) {
	if ( member.type != TK_FLOAT || member.length != 4 ) {
		return false;
	}
	const uint32_t bits = ReadU32( member.data );
	float		   value;
	memcpy( &value, &bits, sizeof( value ) );
	if ( !std::isfinite( value ) ) {
		return false;
	}
	idStr::snPrintf( number, sizeof( number ), "%.3f", double( value ) );
	char *end = number + strlen( number );
	while ( end > number && end[ -1 ] == '0' ) {
		*--end = '\0';
	}
	if ( end > number && ( end[ -1 ] == '.' || end[ -1 ] == ',' ) ) {
		*--end = '\0';
	}
	char *comma = strchr( number, ',' );
	if ( comma ) {
		*comma = '.';
	}
	return true;
}

static bool DeferredField( const char *field ) {
	return field && ( AsciiEqual( field, "set_usescript" ) || AsciiEqual( field, "set_delayedscript" ) );
}

static bool BehaviorRead( const char *field ) {
	const jkx::campaignBehaviorField_t *slot = jkx::CampaignBehaviorField( field );
	return DeferredField( field ) || ( slot && slot->readable );
}

static bool TargetRead( const char *field, bool arena ) {
	if ( arena ) {
		return AsciiEqual( field, "set_target" ) || AsciiEqual( field, "set_targetname" );
	}
	return AsciiEqual( field, "set_target" ) || AsciiEqual( field, "set_target2" ) ||
		   AsciiEqual( field, "set_targetname" ) || AsciiEqual( field, "set_remove_target" ) ||
		   AsciiEqual( field, "set_paintarget" ) || AsciiEqual( field, "set_camera_group" ) ||
		   AsciiEqual( field, "set_capture" ) || AsciiEqual( field, "set_watchtarget" ) ||
		   AsciiEqual( field, "set_look_target" );
}

static bool SpatialRead( const char *name ) {
	return name && ( RegisterName( name ) || SourceParameterSlot( name ) || AsciiEqual( name, "set_origin" ) ||
					 AsciiEqual( name, "set_angles" ) );
}

static bool FormatTextCondition( const icarusView_t &script, const icarusInstruction_t &instruction,
								 char ( &line )[ 384 ], bool							arena ) {
	const bool vector = instruction.memberCount == 8;
	if ( !vector && instruction.memberCount != 5 ) {
		return false;
	}
	icarusMember_t args[ 8 ];
	for ( int i = 0; i < instruction.memberCount; ++i ) {
		if ( !script.ReadMember( instruction, i, args[ i ] ) ) {
			return false;
		}
	}
	const int			  get	  = args[ 0 ].type == ID_GET ? 0 : instruction.memberCount - 3;
	const int			  literal = get ? 0 : 4;
	const icarusMember_t &op	  = args[ get ? get - 1 : 3 ];
	const char			 *name	  = args[ get + 2 ].Text( );
	const uint32_t		  type	  = vector ? TK_VECTOR : TK_STRING;
	if ( args[ get ].type != ID_GET || args[ get ].length != 4 ||
		 ReadU32( args[ get ].data ) != EncodedIdentifier( ID_GET ) || args[ get + 1 ].type != TK_FLOAT ||
		 ReadU32( args[ get + 1 ].data ) != EncodedIdentifier( type ) ||
		 ( !( vector ? SpatialRead( name ) : RegisterName( name ) ) &&
		   !( !vector && name &&
			  ( BehaviorRead( name ) || AsciiEqual( name, "set_enemy" ) || TargetRead( name, arena ) ||
				( AsciiEqual( name, "set_fullname" ) && ( !script.AcademySource( ) || arena ) ) ) ) ) ||
		 ( op.type != TK_EQUALS && op.type != TK_NOT ) || op.length != 4 || ReadU32( op.data ) != 0 ) {
		return false;
	}
	if ( !arena && !vector && args[ literal ].type == TK_FLOAT ) {
		// Both SP evaluators reject a string/number comparison before
		// applying the operator, including !=. The ELSE still runs.
		char number[ 48 ];
		if ( !ConditionNumber( args[ literal ], number ) ) {
			return false;
		}
		idStr::Copynz( line, "\tif ( 0 ) { // incompatible STRING and FLOAT operands\n", sizeof( line ) );
		return true;
	}
	if ( args[ literal ].type != type ) {
		return false;
	}
	char text[ 148 ];
	if ( vector ) {
		char numbers[ 3 ][ 48 ];
		if ( args[ literal ].length != 4 || ReadU32( args[ literal ].data ) != EncodedIdentifier( TK_VECTOR ) ) {
			return false;
		}
		for ( int i = 0; i < 3; ++i ) {
			if ( !ConditionNumber( args[ literal + 1 + i ], numbers[ i ] ) ) {
				return false;
			}
		}
		idStr::snPrintf( text, sizeof( text ), "%s %s %s", numbers[ 0 ], numbers[ 1 ], numbers[ 2 ] );
	} else {
		if ( !ScriptText( args[ literal ].Text( ) ) ) {
			return false;
		}
		idStr::Copynz( text, args[ literal ].Text( ), sizeof( text ) );
	}
	// A failed GET is false even for !=, so compare against the expected
	// equality result rather than negating a possibly failed lookup.
	idStr::snPrintf( line, sizeof( line ), "\tif ( owner.jkxTestTextVar( \"%s\", %d, \"%s\" ) == %d ) {\n", name,
					 vector ? 2 : 1, text, op.type == TK_EQUALS ? 1 : 0 );
	return true;
}

static bool ComparisonName( const char *name, bool arena ) {
	return name && ( RegisterName( name ) || ActorScalar( name ) || ActorCombatRead( name, arena ) ||
					 AsciiEqual( name, "set_count" ) || SourceParameterSlot( name ) != 0 );
}

static const char *ScriptOperand( const char *source, int type, bool arena ) {
	if ( !source ) {
		return NULL;
	}
	if ( type == TK_FLOAT ) {
		return ComparisonName( source, arena ) ? source : NULL;
	}
	if ( type == TK_VECTOR ) {
		return SpatialRead( source ) ? source : NULL;
	}
	return RegisterName( source ) || SourceParameterSlot( source ) || BehaviorRead( source ) ||
				   TargetRead( source, arena ) || ( !arena && AsciiEqual( source, "set_enemy" ) )
			   ? source
			   : NULL;
}

// CTaskManager::Get resolves the typed operand before Q3_Set decides how
// the destination is stored. The destination may be declared by another RUN.
static const char *RegisterOperand( const icarusView_t &script, const icarusInstruction_t &instruction, int type,
									bool arena ) {
	icarusMember_t field;
	if ( instruction.opcode != ID_SET || instruction.memberCount != 4 || instruction.flags ||
		 !script.ReadMember( instruction, 0, field ) ||
		 !( RegisterName( field.Text( ) ) || SourceParameterSlot( field.Text( ) ) ) ) {
		return NULL;
	}
	return ScriptOperand( ReadTypedGet( script, instruction, type, 4, 1 ), type, arena );
}

struct computedOperand_t {
	char mode;
	char value[ 128 ];
};

// GetSet accepts GET in the name position too. Pass source names separately
// from literals so "GET:..." in an authored value cannot turn into a lookup.
static bool FormatComputedField( const icarusView_t &script, const icarusInstruction_t &instruction,
								 char ( &line )[ 384 ], bool taskBody, bool arena, computedOperand_t *worker = NULL,
								 const char *fixed = NULL ) {
	if ( instruction.opcode != ID_SET || instruction.flags ||
		 ( instruction.memberCount != 4 && instruction.memberCount != 6 &&
		   ( instruction.memberCount < 7 || instruction.memberCount > 13 || !( instruction.memberCount & 1 ) ) ) ) {
		return false;
	}
	const char *name  = fixed ? fixed
							  : ScriptOperand( ReadTypedGet( script, instruction, TK_STRING, instruction.memberCount ),
											   TK_STRING, arena );
	const int	first = fixed ? 1 : 3;
	const int	count = instruction.memberCount;
	icarusMember_t operand;
	if ( !name || !script.ReadMember( instruction, first, operand ) ) {
		return false;
	}
	const char *value = operand.Text( );
	const char *mode  = "L";
	char		number[ 224 ];
	char		args[ 3 ][ 72 ];
	if ( count == first + 3 && operand.type == ID_RANDOM ) {
		if ( !SpatialComponents( script, instruction, arena, args, first, 1 ) ) {
			return false;
		}
		mode  = "R";
		value = args[ 0 ];
	} else if ( count == first + 3 && operand.type == ID_TAG ) {
		value = SpatialTag( script, instruction, first, mode );
	} else if ( instruction.memberCount > 7 ) {
		if ( operand.type != TK_VECTOR || operand.length != 4 ||
			 ReadU32( operand.data ) != EncodedIdentifier( TK_VECTOR ) ||
			 !SpatialComponents( script, instruction, arena, args, 4 ) || strchr( args[ 0 ], '|' ) ||
			 strchr( args[ 1 ], '|' ) || strchr( args[ 2 ], '|' ) ) {
			return false;
		}
		idStr::snPrintf( number, sizeof( number ), "%s|%s|%s", args[ 0 ], args[ 1 ], args[ 2 ] );
		mode  = "X";
		value = number;
	} else if ( count == first + 3 ) {
		value					  = NULL;
		const int		  types[] = { TK_FLOAT, TK_STRING, TK_VECTOR };
		const char *const modes[] = { "F", "S", "V" };
		for ( int i = 0; i < 3; ++i ) {
			value = ScriptOperand( ReadTypedGet( script, instruction, types[ i ], count, first ), types[ i ], arena );
			if ( value ) {
				mode = modes[ i ];
				break;
			}
		}
	} else if ( instruction.memberCount == 7 ) {
		float point[ 3 ];
		if ( !MotionVector( script, instruction, 3, 131072, point ) ) {
			return false;
		}
		idStr::snPrintf( number, sizeof( number ), "%.6f %.6f %.6f", point[ 0 ], point[ 1 ], point[ 2 ] );
		for ( char *at = number; *at; ++at ) {
			if ( *at == ',' ) {
				*at = '.';
			}
		}
		mode  = "P";
		value = number;
	} else if ( ( operand.type == TK_INT || operand.type == TK_FLOAT ) && operand.length == 4 ) {
		const uint32_t bits = ReadU32( operand.data );
		float		   scalar;
		memcpy( &scalar, &bits, sizeof( scalar ) );
		if ( operand.type == TK_INT ) {
			scalar = float( int32_t( bits ) );
		}
		if ( !std::isfinite( scalar ) ) {
			return false;
		}
		idStr::snPrintf( number, sizeof( number ), "%.6f", double( scalar ) );
		for ( char *at = number; *at; ++at ) {
			if ( *at == ',' ) {
				*at = '.';
			}
		}
		value = number;
	}
	if ( !ScriptText( value ) ) {
		return false;
	}
	if ( fixed ) {
		const int length = idStr::snPrintf(
			line, sizeof( line ), "\tif ( !owner.jkxSetScriptField( \"VALUE:%s:%s\", \"%s\" ) ) { return%s; }\n", mode,
			name, value, taskBody ? " 0" : "" );
		return length > 0 && length < int( sizeof( line ) );
	}
	if ( worker ) {
		worker->mode = *mode;
		idStr::Copynz( worker->value, value, sizeof( worker->value ) );
	}
	const int length =
		idStr::snPrintf( line, sizeof( line ),
						 "\tfloat jkxField%d = owner.jkxSetScriptField( \"FIELD:%s:%s\", \"%s\" );\n"
						 "\tif ( !jkxField%d ) { return%s; }\n",
						 instruction.offset, mode, name, value, instruction.offset, taskBody ? " 0" : "" );
	return length > 0 && length < int( sizeof( line ) );
}

static bool WriteAdvanceFightTask( int offset, const scriptBlock_t *group, const char *stem, idFile *file,
								   icarusTranslation_t &result ) {
	char line[ 384 ];
	if ( group ) {
		idStr::snPrintf( line, sizeof( line ),
						 "\towner.setKey( \"script_behavior_%s_%d\", owner.getKey( \"advanceFightSerial\" ) );\n", stem,
						 group->offset );
	} else {
		idStr::snPrintf(
			line, sizeof( line ),
			"\tstring jkxAdvance%d = owner.getKey( \"advanceFightSerial\" );\n"
			"\twhile ( !!owner && owner.getHealth() > 0 && owner.getFloatKey( \"advanceFightPending\" ) && "
			"owner.getKey( \"advanceFightSerial\" ) == jkxAdvance%d ) { sys.waitFrame(); }\n",
			offset, offset );
	}
	return ScriptWrite( file, line, result );
}

static bool FormatRegisterCopy( const icarusView_t &script, const icarusInstruction_t &instruction,
								char ( &line )[ 384 ], bool taskBody, bool arena ) {
	if ( !arena && instruction.opcode == ID_SET && instruction.memberCount == 6 && !instruction.flags ) {
		icarusMember_t field, tag, selector;
		const char	  *source = ReadTypedGet( script, instruction, TK_STRING, 6, 2 );
		if ( !script.ReadMember( instruction, 0, field ) || !RegisterName( field.Text( ) ) ||
			 !script.ReadMember( instruction, 1, tag ) || tag.type != ID_TAG || tag.length != 4 ||
			 ReadU32( tag.data ) != EncodedIdentifier( ID_TAG ) ||
			 ( !SourceParameterSlot( source ) && !RegisterName( source ) ) ||
			 !script.ReadMember( instruction, 5, selector ) || selector.type != TK_FLOAT || selector.length != 4 ) {
			return false;
		}
		const uint32_t type = ReadU32( selector.data );
		if ( type != EncodedIdentifier( TYPE_ORIGIN ) && type != EncodedIdentifier( TYPE_ANGLES ) ) {
			return false;
		}
		const int length = idStr::snPrintf(
			line, sizeof( line ), "\tif ( !owner.jkxSetScriptField( \"TAG:%s:%s\", \"%s\" ) ) { return%s; }\n",
			type == EncodedIdentifier( TYPE_ORIGIN ) ? "O" : "A", field.Text( ), source, taskBody ? " 0" : "" );
		return length > 0 && length < int( sizeof( line ) );
	}
	const int types[] = { TK_FLOAT, TK_STRING, TK_VECTOR };
	for ( int i = 0; i < 3; ++i ) {
		if ( const char *source = RegisterOperand( script, instruction, types[ i ], arena ) ) {
			icarusMember_t field;
			script.ReadMember( instruction, 0, field );
			const int length = idStr::snPrintf( line, sizeof( line ),
												"\tif ( !owner.jkxTextVar( \"%s\", %d, \"%s\" ) ) { return%s; }\n",
												field.Text( ), 4 + i, source, taskBody ? " 0" : "" );
			return length > 0 && length < int( sizeof( line ) );
		}
	}
	return false;
}

// CTaskManager::Wait uses the same float GET as a condition, except that
// the receiver must be queried again on every pending frame.
static const char *ReadWaitGet( const icarusView_t &script, const icarusInstruction_t &instruction, bool arena ) {
	const char *name = ReadTypedGet( script, instruction, TK_FLOAT, 3 );
	return ComparisonName( name, arena ) ? name : NULL;
}

static bool ActivationNumber( const char *field ) {
	return field && ( AsciiEqual( field, "set_count" ) || AsciiEqual( field, "set_wait" ) ||
					  AsciiEqual( field, "set_delayscripttime" ) || AsciiEqual( field, "set_missionstatustime" ) );
}

// CTaskManager::Get resolves the operand on the executing receiver. Keep
// its spelling through a wait or an AFFECT and draw RANDOM only at SET.
static bool FormatFacingGet( const icarusView_t &script, const icarusInstruction_t &op, const char *field,
							 char ( &line )[ 384 ], bool taskBody, bool waitFacing ) {
	if ( !field || ( !AsciiEqual( field, "set_dpitch" ) && !AsciiEqual( field, "set_dyaw" ) ) ) {
		return false;
	}
	const char *source = ReadTypedGet( script, op, TK_FLOAT, 4, 1 );
	if ( !ComparisonName( source, false ) ) {
		return false;
	}
	// Q3_Set installs TID_ANGLE_FACE for both axes. A task group owns the
	// wait when present. Resolve the authored float again on every iteration.
	const int length = idStr::snPrintf(
		line, sizeof( line ), "\tif ( !owner.jkxSetScriptField( \"GET:%s\", \"%s\" ) ) { return%s; }\n%s", field,
		source, taskBody ? " 0" : "", waitFacing ? "\tjkxIcarusWaitFacing( owner );\n" : "" );
	return length > 0 && length < int( sizeof( line ) );
}

static bool FormatActorExpression( const icarusView_t &script, const icarusInstruction_t &op, const char *field,
								   char ( &line )[ 384 ], bool taskBody, bool arena ) {
	if ( !field || op.memberCount != 4 || op.opcode != ID_SET || op.flags ) {
		return false;
	}
	if ( !arena && FormatFacingGet( script, op, field, line, taskBody, true ) ) {
		return true;
	}
	if ( jkx::ImmediateScriptField( field, script.AcademySource( ), arena ) != jkx::immediateSet_t::Unsupported ) {
		return FormatComputedField( script, op, line, taskBody, arena, NULL, field );
	}
	const char *source = NULL;
	if ( ActorNumberField( field ) || ( !arena && ActivationNumber( field ) ) ) {
		const bool stub = arena && ServerMovementStub( field );
		if ( arena && !stub && !ServerActorScalar( field ) ) {
			return false;
		}
		source = ReadTypedGet( script, op, TK_FLOAT, 4, 1 );
		if ( !source ) {
			icarusMember_t opnd;
			if ( !script.ReadMember( op, 1, opnd ) || opnd.type != ID_RANDOM ) {
				return false;
			}
			float range[ 2 ];
			for ( int i = 0; i < 2; ++i ) {
				if ( !script.ReadMember( op, 2 + i, opnd ) || opnd.type != TK_FLOAT || opnd.length != 4 ) {
					return false;
				}
				const uint32_t bits = ReadU32( opnd.data );
				memcpy( &range[ i ], &bits, sizeof( float ) );
				if ( !( range[ i ] >= -2147483648.0f && range[ i ] < 2147483648.0f ) ) {
					return false;
				}
			}
			if ( stub ) {
				// TaskManager evaluates RANDOM before the server rejects the axis.
				idStr::snPrintf( line, sizeof( line ),
								 "\tsys.random( 1 );\n\tsys.println( \"JKX_ICARUS_SERVER_UNSUPPORTED %s at %d\" );\n",
								 field, op.offset );
				return true;
			}
			idStr::snPrintf(
				line, sizeof( line ),
				"\tif ( !owner.jkxSetScriptActorValue( \"%s\", %.9g + sys.random( %.9g ) ) ) { return%s; }\n", field,
				double( range[ 0 ] ), double( range[ 1 ] - range[ 0 ] ), taskBody ? " 0" : "" );
			for ( char *at = line; *at; ++at ) {
				if ( *at == ',' && at[ 1 ] >= '0' && at[ 1 ] <= '9' ) {
					*at = '.';
				}
			}
			return true;
		}
		if ( !ComparisonName( source, arena ) ) {
			return false;
		}
	} else if ( !arena && ( AsciiEqual( field, "set_animframe" ) || AsciiEqual( field, "set_startframe" ) ||
							AsciiEqual( field, "set_endframe" ) ) ) {
		// The panel state can be a declared float in another script. The
		// switch scripts use the same GET with a receiver-local parameter.
		source = ReadTypedGet( script, op, TK_FLOAT, 4, 1 );
		if ( !ComparisonName( source, arena ) ) {
			return false;
		}
	} else if ( AsciiEqual( field, "set_copy_origin" ) ) {
		source = ReadTypedGet( script, op, TK_STRING, 4, 1 );
		if ( !source || !( RegisterName( source ) || SourceParameterSlot( source ) || BehaviorRead( source ) ||
						   TargetRead( source, arena ) || ( !arena && AsciiEqual( source, "set_enemy" ) ) ) ) {
			return false;
		}
	} else if ( AsciiEqual( field, "set_origin" ) || AsciiEqual( field, "set_angles" ) ) {
		source = ReadTypedGet( script, op, TK_VECTOR, 4, 1 );
		if ( !SpatialRead( source ) ) {
			return false;
		}
	} else {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxSetScriptField( \"GET:%s\", \"%s\" ) ) { return%s; }\n",
					 field, source, taskBody ? " 0" : "" );
	return true;
}

static bool FormatCondition( const icarusView_t &script, const icarusInstruction_t &instruction, char ( &line )[ 384 ],
							 bool taskBody, bool arena ) {
	if ( FormatTextCondition( script, instruction, line, arena ) ) {
		return true;
	}
	if ( instruction.memberCount == 7 ) {
		const char *names[ 2 ];
		for ( int i = 0; i < 2; ++i ) {
			icarusMember_t get;
			icarusMember_t type;
			icarusMember_t field;
			if ( !script.ReadMember( instruction, i * 4, get ) || get.type != ID_GET || get.length != 4 ||
				 ReadU32( get.data ) != EncodedIdentifier( ID_GET ) ||
				 !script.ReadMember( instruction, i * 4 + 1, type ) || type.type != TK_FLOAT || type.length != 4 ||
				 ReadU32( type.data ) != EncodedIdentifier( TK_FLOAT ) ||
				 !script.ReadMember( instruction, i * 4 + 2, field ) ) {
				return false;
			}
			names[ i ] = field.Text( );
			if ( !ComparisonName( names[ i ], arena ) ) {
				return false;
			}
		}
		icarusMember_t op;
		if ( !script.ReadMember( instruction, 3, op ) || op.type < TK_GREATER_THAN || op.type > TK_NOT ||
			 op.length != 4 || ReadU32( op.data ) != 0 ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\tif ( owner.jkxCompareActorValues( \"%s\", %u, \"%s\" ) > 0 ) {\n",
						 names[ 0 ], op.type, names[ 1 ] );
		return true;
	}
	icarusMember_t args[ 5 ];
	if ( instruction.memberCount != 5 && instruction.memberCount != 3 ) {
		return false;
	}
	for ( int i = 0; i < instruction.memberCount; ++i ) {
		if ( !script.ReadMember( instruction, i, args[ i ] ) ) {
			return false;
		}
	}
	const char *const comparisons[] = { ">", "<", "==", "!=" };
	if ( instruction.memberCount == 3 ) {
		char left[ 48 ];
		char right[ 48 ];
		if ( args[ 1 ].type < TK_GREATER_THAN || args[ 1 ].type > TK_NOT || args[ 1 ].length != 4 ||
			 ReadU32( args[ 1 ].data ) != 0 || !ConditionNumber( args[ 0 ], left ) ||
			 !ConditionNumber( args[ 2 ], right ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\tif ( %s %s %s ) {\n", left,
						 comparisons[ args[ 1 ].type - TK_GREATER_THAN ], right );
		return true;
	}
	// Either side may be a three-member GET or RANDOM. Move it to the left
	// without changing the relation or evaluating any operand more than once.
	if ( args[ 2 ].type == ID_GET || args[ 2 ].type == ID_RANDOM ) {
		const icarusMember_t literal = args[ 0 ];
		const icarusMember_t op		 = args[ 1 ];
		args[ 0 ]					 = args[ 2 ];
		args[ 1 ]					 = args[ 3 ];
		args[ 2 ]					 = args[ 4 ];
		args[ 3 ]					 = op;
		args[ 4 ]					 = literal;
		if ( op.type == TK_GREATER_THAN || op.type == TK_LESS_THAN ) {
			args[ 3 ].type = op.type == TK_GREATER_THAN ? TK_LESS_THAN : TK_GREATER_THAN;
		}
	}
	char number[ 48 ];
	if ( args[ 0 ].type == ID_RANDOM ) {
		if ( args[ 0 ].length != 4 || args[ 1 ].type != TK_FLOAT || args[ 2 ].type != TK_FLOAT ||
			 !ConditionNumber( args[ 4 ], number ) || args[ 3 ].type < TK_GREATER_THAN || args[ 3 ].type > TK_NOT ||
			 args[ 3 ].length != 4 || ReadU32( args[ 3 ].data ) != 0 ) {
			return false;
		}
		float	  values[ 3 ];
		const int indices[] = { 1, 2, 4 };
		for ( int i = 0; i < 3; ++i ) {
			const uint32_t bits = ReadU32( args[ indices[ i ] ].data );
			memcpy( &values[ i ], &bits, sizeof( float ) );
			if ( !( values[ i ] >= -1000000.0f && values[ i ] <= 1000000.0f ) ) {
				return false;
			}
		}
		idStr::snPrintf( line, sizeof( line ), "\tif ( sys.jkxIcarusFloat( %.9g + sys.random( %.9g ) ) %s %s ) {\n",
						 double( values[ 0 ] ), double( values[ 1 ] - values[ 0 ] ),
						 comparisons[ args[ 3 ].type - TK_GREATER_THAN ], number );
		for ( char *at = line; *at != '\0'; ++at ) {
			if ( *at == ',' ) {
				*at = '.';
			}
		}
		return true;
	}
	// Both Q3_GetString tables expose SET_ANIM_BOTH only. Q3_Evaluate
	// accepts a string on either side of the equality comparison.
	if ( args[ 0 ].type == ID_GET && args[ 2 ].Text( ) && AsciiEqual( args[ 2 ].Text( ), "set_anim_both" ) ) {
		const icarusMember_t &type		 = args[ 1 ];
		const icarusMember_t &comparison = args[ 3 ];
		const icarusMember_t &literal	 = args[ 4 ];
		if ( args[ 0 ].length != 4 || ReadU32( args[ 0 ].data ) != EncodedIdentifier( ID_GET ) ||
			 type.type != TK_FLOAT || type.length != 4 || ReadU32( type.data ) != EncodedIdentifier( TK_STRING ) ||
			 ( comparison.type != TK_EQUALS && comparison.type != TK_NOT ) || comparison.length != 4 ||
			 ReadU32( comparison.data ) != 0 || literal.type != TK_STRING || !ScriptText( literal.Text( ) ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\tif ( owner.jkxMatchAnimBoth( \"%s\" ) == %d ) {\n", literal.Text( ),
						 comparison.type == TK_EQUALS ? 1 : 0 );
		return true;
	}
	if ( args[ 2 ].Text( ) != NULL && AsciiEqual( args[ 2 ].Text( ), "set_music_state" ) ) {
		const char *policy = jkx::ScriptMusicState( args[ 4 ].Text( ) );
		if ( args[ 0 ].type != ID_GET || args[ 0 ].length != 4 ||
			 ReadU32( args[ 0 ].data ) != EncodedIdentifier( ID_GET ) || args[ 1 ].type != TK_FLOAT ||
			 args[ 1 ].length != 4 || ReadU32( args[ 1 ].data ) != EncodedIdentifier( TK_STRING ) ||
			 ( args[ 3 ].type != TK_EQUALS && args[ 3 ].type != TK_NOT ) || args[ 3 ].length != 4 ||
			 ReadU32( args[ 3 ].data ) != 0 || policy == NULL ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ),
						 "\tentity jkxMusic%d = sys.getEntity( \"music_controller\" );\n"
						 "\tif ( !jkxMusic%d ) { sys.println( \"JKX_MUSIC_CONTROLLER_MISSING at %d\" ); return%s; }\n"
						 "\tif ( jkxIcarusMusicState( jkxMusic%d ) %s \"%s\" ) {\n",
						 instruction.offset, instruction.offset, instruction.offset, taskBody ? " 0" : "",
						 instruction.offset, args[ 3 ].type == TK_EQUALS ? "==" : "!=", policy );
		return true;
	}
	if ( args[ 0 ].type == ID_GET && args[ 0 ].length == 4 &&
		 ReadU32( args[ 0 ].data ) == EncodedIdentifier( ID_GET ) && args[ 1 ].type == TK_FLOAT &&
		 ReadU32( args[ 1 ].data ) == EncodedIdentifier( TK_STRING ) && args[ 2 ].Text( ) != NULL &&
		 AsciiEqual( args[ 2 ].Text( ), "set_location" ) &&
		 ( args[ 3 ].type == TK_EQUALS || args[ 3 ].type == TK_NOT ) && args[ 3 ].length == 4 &&
		 ReadU32( args[ 3 ].data ) == 0 && ScriptText( args[ 4 ].Text( ) ) && args[ 4 ].Text( )[ 0 ] != '\0' ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( owner.jkxMatchLocation( \"%s\" ) == %d ) {\n", args[ 4 ].Text( ),
						 args[ 3 ].type == TK_EQUALS ? 1 : 0 );
		return true;
	}
	if ( args[ 0 ].type != ID_GET || args[ 0 ].length != 4 ||
		 ReadU32( args[ 0 ].data ) != EncodedIdentifier( ID_GET ) || args[ 1 ].type != TK_FLOAT ||
		 ReadU32( args[ 1 ].data ) != EncodedIdentifier( TK_FLOAT ) || !FloatVariableName( args[ 2 ].Text( ) ) ||
		 args[ 3 ].type < TK_GREATER_THAN || args[ 3 ].type > TK_NOT || args[ 3 ].length != 4 ||
		 ReadU32( args[ 3 ].data ) != 0 || args[ 4 ].type != TK_FLOAT ) {
		return false;
	}
	if ( !ConditionNumber( args[ 4 ], number ) ) {
		return false;
	}
	if ( AsciiEqual( args[ 2 ].Text( ), "set_count" ) ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( owner.jkxGetCount() %s %s ) {\n",
						 comparisons[ args[ 3 ].type - TK_GREATER_THAN ], number );
		return true;
	}
	if ( script.AcademySource( ) && AsciiEqual( args[ 2 ].Text( ), "set_objective_lightside" ) ) {
		idStr::snPrintf( line, sizeof( line ),
						 "\tentity alignmentPlayer%d = sys.getEntity( \"player1\" );\n"
						 "\tif ( !alignmentPlayer%d ) { return%s; }\n"
						 "\tif ( alignmentPlayer%d.getFloatKey( \"obj_alignment\" ) %s %s ) {\n",
						 instruction.offset, instruction.offset, taskBody ? " 0" : "", instruction.offset,
						 comparisons[ args[ 3 ].type - TK_GREATER_THAN ], number );
		return true;
	}
	if ( AsciiEqual( args[ 2 ].Text( ), "set_skill" ) ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( sys.strToFloat( sys.getcvar( \"g_skill\" ) ) %s %s ) {\n",
						 comparisons[ args[ 3 ].type - TK_GREATER_THAN ], number );
		return true;
	}
	// A failed GET makes the condition false, so an ELSE can still run.
	idStr::snPrintf( line, sizeof( line ), "\tif ( owner.jkxTestFloatVar( \"%s\", %u, %s ) > 0 ) {\n",
					 args[ 2 ].Text( ), args[ 3 ].type, number );
	return true;
}

static icarusSoundMode_t VoiceSoundMode( const char *channel ) {
	if ( channel != NULL && AsciiEqual( channel, "chan_voice_atten" ) ) {
		return ICARUS_SOUND_ATTENUATED;
	}
	if ( channel != NULL && AsciiEqual( channel, "chan_voice_global" ) ) {
		return ICARUS_SOUND_GLOBAL;
	}
	return ICARUS_SOUND_DEFAULT;
}

static bool IsVoiceChannel( const char *channel ) {
	return channel != NULL &&
		   ( AsciiEqual( channel, "chan_voice" ) || VoiceSoundMode( channel ) != ICARUS_SOUND_DEFAULT );
}

static const char *ArenaRoffName( const icarusView_t &script, const icarusInstruction_t &instruction ) {
	icarusMember_t operation;
	icarusMember_t path;
	if ( instruction.memberCount != 2 || !script.ReadMember( instruction, 0, operation ) || !operation.Text( ) ||
		 !AsciiEqual( operation.Text( ), "play_roff" ) || !script.ReadMember( instruction, 1, path ) ||
		 !ScriptText( path.Text( ) ) || !*path.Text( ) || strstr( path.Text( ), ".." ) ) {
		return NULL;
	}
	return path.Text( );
}

static int RoffClipIndex( const icarusView_t &script, const icarusInstruction_t &instruction ) {
	icarusMember_t type;
	icarusMember_t path;
	if ( instruction.opcode != ID_PLAY || instruction.flags != 0 || instruction.memberCount != 2 ||
		 !script.ReadMember( instruction, 0, type ) || type.Text( ) == NULL ||
		 !AsciiEqual( type.Text( ), "play_roff" ) || !script.ReadMember( instruction, 1, path ) ||
		 path.Text( ) == NULL ) {
		return -1;
	}
	if ( AsciiEqual( path.Text( ), "roff/cinematic3_crystal_rotate" ) ) {
		return 0;
	}
	if ( AsciiEqual( path.Text( ), "roff/cinematic3_crystal_lower" ) ) {
		return 1;
	}
	return -1;
}

static bool IsHallRoffAffect( const icarusView_t &script, const icarusInstruction_t &instruction,
							  const scriptBlock_t *blocks, int count ) {
	icarusMember_t kind;
	icarusMember_t path;
	if ( instruction.flags != 0 || instruction.memberCount != 2 || !script.ReadMember( instruction, 0, kind ) ||
		 kind.Text( ) == NULL || !AsciiEqual( kind.Text( ), "play_roff" ) ||
		 !script.ReadMember( instruction, 1, path ) || path.Text( ) == NULL ) {
		return false;
	}
	for ( int i = count - 1; i >= 0; --i ) {
		const scriptBlock_t &block = blocks[ i ];
		if ( block.opcode != ID_AFFECT || block.begin != instruction.offset || block.end != instruction.nextOffset ||
			 block.receiverVariable || block.receiverParm || block.insertLoopClear || block.insertPresentation ) {
			continue;
		}
		for ( const hallRoffBinding_t &binding : HALL_ROFF_BINDINGS ) {
			if ( AsciiEqual( block.name, binding.alias ) && AsciiEqual( path.Text( ), binding.literal ) ) {
				return true;
			}
		}
	}
	return false;
}

static int FlightClipIndex( const icarusView_t &script, const icarusInstruction_t &play, const scriptBlock_t *blocks,
							int count ) {
	icarusMember_t operation;
	icarusMember_t path;
	if ( play.opcode != ID_PLAY || play.flags != 0 || play.memberCount != 2 ||
		 !script.ReadMember( play, 0, operation ) || !operation.Text( ) ||
		 !AsciiEqual( operation.Text( ), "play_roff" ) || !script.ReadMember( play, 1, path ) || !path.Text( ) ) {
		return -1;
	}
	for ( int i = count - 1; i >= 0; --i ) {
		const scriptBlock_t &block = blocks[ i ];
		if ( block.opcode != ID_AFFECT || block.begin > play.offset || block.end < play.nextOffset ) {
			continue;
		}
		if ( block.receiverVariable || block.receiverParm ) {
			return -1;
		}
		for ( const flightBinding_t &flight : FLIGHT_BINDINGS ) {
			if ( flight.academy == script.AcademySource( ) && AsciiEqual( block.name, flight.alias ) &&
				 AsciiEqual( path.Text( ), flight.literal ) ) {
				return flight.slot;
			}
		}
		break;
	}
	return -1;
}

static int BoundRoffClipIndex( const icarusView_t &script, const icarusInstruction_t &play, const scriptBlock_t *blocks,
							   int count ) {
	const int flight = FlightClipIndex( script, play, blocks, count );
	if ( flight >= 0 ) {
		return flight;
	}
	const int crystalClip = RoffClipIndex( script, play );
	if ( crystalClip >= 0 ) {
		return crystalClip;
	}
	icarusMember_t operation;
	icarusMember_t path;
	if ( play.opcode != ID_PLAY || play.flags != 0 || play.memberCount != 2 ||
		 !script.ReadMember( play, 0, operation ) || operation.Text( ) == NULL ||
		 !AsciiEqual( operation.Text( ), "play_roff" ) || !script.ReadMember( play, 1, path ) || path.Text( ) == NULL ||
		 !AsciiEqual( path.Text( ), "kejim_post/roff/tom_hall2b" ) ) {
		return -1;
	}
	for ( int i = 0; i < count; ++i ) {
		const scriptBlock_t &task = blocks[ i ];
		if ( task.opcode != ID_TASK || task.begin != play.offset || task.end != play.nextOffset ||
			 !AsciiEqual( task.name, "hall2b" ) ) {
			continue;
		}
		for ( int j = 0; j < i; ++j ) {
			const scriptBlock_t &affect = blocks[ j ];
			if ( affect.opcode != ID_AFFECT || affect.begin != task.parentBegin || affect.begin != task.offset ||
				 affect.receiverVariable || affect.receiverParm || affect.insertLoopClear ||
				 affect.insertPresentation || !AsciiEqual( affect.name, "hall2b" ) ) {
				continue;
			}
			int offset = task.after;
			if ( MatchNamedCommand( script, offset, ID_DO, "hall2b" ) &&
				 MatchNamedCommand( script, offset, ID_WAIT, "hall2b" ) &&
				 MatchNamedCommand( script, offset, ID_USE, "hall2b" ) &&
				 MatchNamedCommand( script, offset, ID_USE, "hall2_exp1" ) &&
				 MatchNamedCommand( script, offset, ID_USE, "hall2_chunk1" ) &&
				 MatchNamedCommand( script, offset, ID_USE, "sound1" ) && offset == affect.end ) {
				return 0;
			}
		}
	}
	return -1;
}

static const char *ReadNavGoal( const icarusView_t &script, const icarusInstruction_t &instruction ) {
	icarusMember_t field;
	icarusMember_t goal;
	if ( instruction.opcode != ID_SET || instruction.flags != 0 || instruction.memberCount != 2 ||
		 !script.ReadMember( instruction, 0, field ) || field.Text( ) == NULL ||
		 !AsciiEqual( field.Text( ), "set_navgoal" ) || !script.ReadMember( instruction, 1, goal ) ||
		 !ScriptText( goal.Text( ) ) || goal.Text( )[ 0 ] == '\0' ) {
		return NULL;
	}
	return goal.Text( );
}

static int ReadNavGoalParameter( const icarusView_t &script, const icarusInstruction_t &instruction ) {
	icarusMember_t field;
	icarusMember_t getToken;
	icarusMember_t type;
	icarusMember_t parameter;
	if ( instruction.opcode != ID_SET || instruction.flags != 0 || instruction.memberCount != 4 ||
		 !script.ReadMember( instruction, 0, field ) || field.Text( ) == NULL ||
		 !AsciiEqual( field.Text( ), "set_navgoal" ) || !script.ReadMember( instruction, 1, getToken ) ||
		 getToken.type != ID_GET || getToken.length != 4 || ReadU32( getToken.data ) != EncodedIdentifier( ID_GET ) ||
		 !script.ReadMember( instruction, 2, type ) || type.type != TK_FLOAT || type.length != 4 ||
		 ReadU32( type.data ) != EncodedIdentifier( TK_STRING ) || !script.ReadMember( instruction, 3, parameter ) ) {
		return 0;
	}
	return SourceParameterSlot( parameter.Text( ) );
}

struct navGoalTask_t {
	const char *literal;
	int			parameter;
	int			movementOffset;

	bool IsValid( ) const {
		return literal != NULL || parameter != 0;
	}
};

static navGoalTask_t SingleNavGoalTask( const icarusView_t &script, const scriptBlock_t &task ) {
	icarusInstruction_t movement;
	int					offset = task.begin;
	while ( offset < task.end && script.ReadInstruction( offset, movement ) && !movement.flags ) {
		if ( movement.nextOffset == task.end ) {
			return { ReadNavGoal( script, movement ), ReadNavGoalParameter( script, movement ), offset };
		}
		// Gait changes complete synchronously. Only the final navigation
		// request contributes a pending movement ID to this group.
		icarusMember_t field;
		if ( movement.opcode != ID_SET || movement.memberCount != 2 || !script.ReadMember( movement, 0, field ) ||
			 !field.Text( ) ||
			 ( !AsciiEqual( field.Text( ), "set_walking" ) && !AsciiEqual( field.Text( ), "set_running" ) ) ) {
			break;
		}
		offset = movement.nextOffset;
	}
	return { };
}

static bool FormatParameterNavGoal( const icarusView_t &script, const icarusInstruction_t &instruction,
									char ( &line )[ 384 ], bool							   taskBody ) {
	const int parameter = ReadNavGoalParameter( script, instruction );
	char	  expression[ 192 ];
	if ( parameter == 0 ) {
		const char *name = ReadTypedGet( script, instruction, TK_STRING, 4, 1 );
		if ( !RegisterName( name ) ) {
			return false;
		}
		idStr::snPrintf( expression, sizeof( expression ), "owner.jkxGetTextVar( \"%s\", 1 )", name );
	} else {
		idStr::snPrintf( expression, sizeof( expression ), "owner.getKey( \"source_parm%d\" )", parameter );
	}
	const int offset  = instruction.offset;
	const int written = idStr::snPrintf(
		line, sizeof( line ),
		"\tif ( !owner ) { return%s; }\n"
		"\tstring jkxNavGoal%d = %s;\n"
		"\tif ( jkxNavGoal%d == \"\" || !jkxIcarusWaitForNavGoal( owner, jkxNavGoal%d ) ) { return%s; }\n",
		taskBody ? " 0" : "", offset, expression, offset, offset, taskBody ? " 0" : "" );
	return written > 0 && written < int( sizeof( line ) );
}

static const scriptBlock_t *FindLocalTask( const scriptBlock_t *blocks, int count, int scope, int offset,
										   const char *name ) {
	scope = TaskScope( blocks, count, scope );
	// AddTaskGroup reinitializes an existing group and ParseTask replaces
	// its sequence. Routing finishes before the first DO or named WAIT.
	for ( int i = count - 1; i >= 0; --i ) {
		const scriptBlock_t &block = blocks[ i ];
		if ( block.opcode == ID_TASK && block.offset < offset && strcmp( block.name, name ) == 0 &&
			 TaskScope( blocks, count, block.parentBegin ) == scope ) {
			return &block;
		}
	}
	return NULL;
}

enum taskChannel_t {
	TASK_MOVE	  = 1,
	TASK_ROTATE	  = 2,
	TASK_VOICE	  = 4,
	TASK_NAV	  = 8,
	TASK_UPPER	  = 16,
	TASK_LOWER	  = 32,
	TASK_LOCATION = 64,
	TASK_FACING	  = 128,
	TASK_BEHAVIOR = 256,
	TASK_ROFF	  = 512,
	TASK_FRAME	  = 1024,
	TASK_SOLID	  = 2048,
	TASK_TELEPORT	= 4096,
	TASK_ANIM_FRAME = 8192
};

static int PlacementChannel( const char *field ) {
	if ( !field ) {
		return 0;
	}
	return AsciiEqual( field, "set_solid" ) ? TASK_SOLID : AsciiEqual( field, "set_teleport_dest" ) ? TASK_TELEPORT : 0;
}

// All three angle orders supersede TID_ANGLE_FACE on the receiver.
// A location test remains independent even if the actor is turning.
static int MovementTaskChannel( const char *field ) {
	if ( !field ) {
		return 0;
	}
	if ( AsciiEqual( field, "set_location" ) ) {
		return TASK_LOCATION;
	}
	return AsciiEqual( field, "set_dyaw" ) || AsciiEqual( field, "set_dpitch" ) || AsciiEqual( field, "set_viewtarget" )
			   ? TASK_FACING
			   : 0;
}

static int AnimationTaskChannels( const char *field ) {
	if ( !field ) {
		return 0;
	}
	if ( AsciiEqual( field, "set_anim_upper" ) || AsciiEqual( field, "set_anim_holdtime_upper" ) ) {
		return TASK_UPPER;
	}
	if ( AsciiEqual( field, "set_anim_lower" ) || AsciiEqual( field, "set_anim_holdtime_lower" ) ) {
		return TASK_LOWER;
	}
	return AsciiEqual( field, "set_anim_both" ) || AsciiEqual( field, "set_anim_holdtime_both" )
			   ? TASK_UPPER | TASK_LOWER
			   : 0;
}

// Q3_Set retires the command at the bottom of its switch unless it
// assigns an asynchronous task ID and returns early. Keep that distinction
// separate from operand validation in WriteIcarusBody. An immediate SET
// (weapon, objective, target, etc.) must not erase a preceding assignment.
// ParseRun and the receiving group must agree about which IDs can escape.
static int CommandTaskChannels( const icarusView_t &script, const icarusInstruction_t &op ) {
	icarusMember_t first;
	switch ( op.opcode ) {
		case ID_SET: {
			if ( !script.ReadMember( op, 0, first ) ) {
				return -1;
			}
			if ( !first.Text( ) ) {
				// Reserve possible joins. Only a reached SET can claim one.
				return first.type == ID_GET ? TASK_FRAME | TASK_ANIM_FRAME | TASK_SOLID | TASK_BEHAVIOR | TASK_NAV |
												  TASK_FACING | TASK_UPPER | TASK_LOWER | TASK_TELEPORT | TASK_LOCATION
											: -1;
			}
			const char *field = first.Text( );
			if ( AsciiEqual( field, "set_navgoal" ) ) {
				return TASK_NAV;
			}
			// Q3_SetTempBState always reports completion. Only a primary
			// behavior can defer TID_BSTATE (BS_ADVANCE_FIGHT).
			if ( AsciiEqual( field, "set_behavior_state" ) ) {
				return TASK_BEHAVIOR;
			}
			if ( AsciiEqual( field, "set_endframe" ) ) {
				return TASK_FRAME;
			}
			if ( AsciiEqual( field, "set_animframe" ) ) {
				return TASK_ANIM_FRAME;
			}
			return AnimationTaskChannels( field ) | MovementTaskChannel( field ) | PlacementChannel( field );
		}
		case ID_PLAY:
			return ArenaRoffName( script, op ) ? TASK_ROFF : -1;
		case ID_MOVE:
			// MOVE with angles owns one command ID. The mover retires
			// that assignment when either half is replaced.
			return TASK_MOVE;
		case ID_ROTATE:
			return TASK_ROTATE;
		case ID_SOUND:
			if ( !script.ReadMember( op, 0, first ) || !first.Text( ) ) {
				return -1;
			}
			return IsVoiceChannel( first.Text( ) ) ? TASK_VOICE : 0;
		default:
			// CAMERA completes on issue. WAIT and WAITSIGNAL suspend the
			// sequencer itself and leave no pending ID once DO returns.
			return 0;
	}
}

// MarkTask assigns commands to the innermost active group. A DO inside
// this group starts a different one. Only an explicit WAIT joins it.
// An AFFECT merely dispatches its sequence. Remote moves and animations
// belong to the other sequencer and never delay this group's completion.
static int TaskChannels( const icarusView_t &script, const scriptBlock_t &task, const scriptBlock_t *blocks,
						 int count ) {
	int channels = 0;
	for ( int at = task.begin; at < task.end; ) {
		icarusInstruction_t op;
		if ( !script.ReadInstruction( at, op ) || op.flags || op.nextOffset > task.end ) {
			return -1;
		}
		at = op.nextOffset;
		if ( op.opcode == ID_AFFECT || op.opcode == ID_TASK ) {
			int i = 0;
			while ( i < count && blocks[ i ].offset != op.offset ) {
				++i;
			}
			if ( i == count || blocks[ i ].after <= op.offset || blocks[ i ].after > task.end ) {
				return -1;
			}
			at = blocks[ i ].after;
			continue;
		}
		const int parts = CommandTaskChannels( script, op );
		if ( parts < 0 ) {
			return -1;
		}
		channels |= parts;
	}
	return channels;
}

// CheckDo borrows the receiver's retained sequence and installs one
// return link per group. Calling an active group again would overwrite
// that link. Validate the longest call chain before emitting any script.
static bool ResolveTaskCalls( const icarusView_t &script, scriptBlock_t *blocks, int count, scriptBlock_t &task,
							  icarusTranslation_t &result, int depth ) {
	if ( depth >= MAX_SCRIPT_DEPTH || task.callDepth < 0 ) {
		return false;
	}
	if ( task.callDepth ) {
		return task.callDepth + depth <= MAX_SCRIPT_DEPTH;
	}
	task.callDepth = -1;
	int longest	   = 1;
	for ( int at = task.begin; at < task.end; ) {
		icarusInstruction_t op;
		if ( !script.ReadInstruction( at, op ) ) {
			return false;
		}
		at = op.nextOffset;
		if ( op.opcode == ID_AFFECT || op.opcode == ID_TASK ) {
			int i = 0;
			while ( i < count && blocks[ i ].offset != op.offset ) {
				++i;
			}
			if ( i == count || blocks[ i ].after <= op.offset ) {
				return false;
			}
			at = blocks[ i ].after;
			continue;
		}
		icarusMember_t name;
		if ( ( op.opcode != ID_DO && op.opcode != ID_WAIT ) || op.memberCount != 1 ||
			 !script.ReadMember( op, 0, name ) || !name.Text( ) ) {
			continue;
		}
		result.offset = op.offset;
		result.opcode				= op.opcode;
		const scriptBlock_t *target = FindLocalTask( blocks, count, task.begin, icarusView_t::MAX_BYTES, name.Text( ) );
		if ( !target ) {
			// A previous, independently invoked program may own the retained
			// sequence. Only locally resolved calls participate in this graph.
			continue;
		}
		scriptBlock_t &child = blocks[ target - blocks ];
		if ( child.channels ) {
			child.receiverGroup = true;
		}
		if ( op.opcode == ID_DO ) {
			if ( !ResolveTaskCalls( script, blocks, count, child, result, depth + 1 ) ) {
				return false;
			}
			child.calledByTask = true;
			if ( longest <= child.callDepth ) {
				longest = child.callDepth + 1;
			}
		}
	}
	task.callDepth = longest;
	return true;
}

static const char *MotionTaskChannel( const icarusView_t &script, const scriptBlock_t &block ) {
	icarusInstruction_t op;
	if ( block.opcode != ID_TASK || !script.ReadInstruction( block.begin, op ) || op.nextOffset != block.end ) {
		return NULL;
	}
	if ( op.opcode == ID_MOVE ) {
		return "script_move_task";
	}
	return op.opcode == ID_ROTATE ? "script_rotate_task" : NULL;
}

// ParseTask registers the task with the receiving sequencer. A subsequent
// AFFECT on that same entity can DO and join it from a new script thread.
// Only receiver-owned assignments can be joined without the original stack.
static const scriptBlock_t *PreviousMotionTask( const icarusView_t &script, const scriptBlock_t *blocks, int count,
												int scope, const char *name ) {
	const scriptBlock_t *receiver = NULL;
	scope						  = TaskScope( blocks, count, scope );
	for ( int i = count - 1; i >= 0; --i ) {
		const scriptBlock_t &block = blocks[ i ];
		if ( block.opcode != ID_AFFECT ) {
			continue;
		}
		if ( !receiver ) {
			if ( block.begin == scope ) {
				receiver = &block;
			}
			continue;
		}
		if ( block.receiverVariable || receiver->receiverVariable || block.receiverParm || receiver->receiverParm ||
			 block.parentBegin != receiver->parentBegin || idStr::Icmp( block.name, receiver->name ) ) {
			continue;
		}
		const scriptBlock_t *task = FindLocalTask( blocks, count, block.begin, block.end, name );
		if ( task ) {
			return task->receiverGroup || MotionTaskChannel( script, *task ) ? task : NULL;
		}
	}
	return NULL;
}

// A named WAIT may occur in a fresh INSERT thread on the original actor.
// Its caller's Q4 locals do not cross the thread boundary. Join only an
// already dispatched goal on that receiver. Its parameter may have changed since DO.
static const scriptBlock_t *InsertedNavGoal( const icarusView_t &script, const scriptBlock_t *blocks, int count,
											 int scope, const char *name ) {
	const scriptBlock_t *receiver = NULL;
	int					 before	  = 0;
	for ( int i = count - 1; i >= 0; --i ) {
		const scriptBlock_t &block = blocks[ i ];
		if ( block.begin != scope ) {
			continue;
		}
		scope = block.parentBegin;
		if ( block.opcode != ID_AFFECT ) {
			continue;
		}
		if ( receiver == NULL ) {
			if ( !block.insertPresentation ) {
				return NULL;
			}
			receiver = &block;
		} else if ( !block.receiverVariable && !receiver->receiverVariable && !block.receiverParm &&
					!receiver->receiverParm && idStr::Icmp( block.name, receiver->name ) == 0 ) {
			const scriptBlock_t *task = FindLocalTask( blocks, count, block.begin, before, name );
			if ( !task ) {
				return NULL;
			}
			int start = task->after;
			if ( !MatchNamedCommand( script, start, ID_DO, name ) || start > before ) {
				return NULL;
			}
			return SingleNavGoalTask( script, *task ).IsValid( ) ? task : NULL;
		}
		before = block.offset;
	}
	return NULL;
}

struct runBinding_t {
	idList<icarusRoffRequest_t> *motions;
	icarusRunLoad_t load;
	void		   *loadContext;
	uint64_t	   *work;
	char path[ 512 ];
	char stem[ 81 ];
	bool complete;
	bool						 deferredRoot;
	bool						 mayFlush;
	bool modelCallbacks;
	bool arenaUse;
	bool						 routesTasks;
	int	 depthBelow;
	int	 routeDraws;
};

#include "Q3CameraPath.inl"

static bool IsModelUseCallback( const icarusView_t &script, const icarusInstruction_t &instruction ) {
	icarusMember_t field;
	return script.AcademySource( ) && instruction.opcode == ID_SET && instruction.memberCount == 2 &&
		   instruction.flags == 0 && script.ReadMember( instruction, 0, field ) && field.Text( ) != NULL &&
		   AsciiEqual( field.Text( ), "set_usescript" ) && script.LiteralDependency( instruction ) != NULL;
}

static bool ServerBehaviorField( const char *field ) {
	return field && ( AsciiEqual( field, "set_behavior_state" ) || AsciiEqual( field, "set_temp_bstate" ) ||
					  AsciiEqual( field, "set_default_bstate" ) );
}

static bool ActivationField( const char *field, bool arena ) {
	return field &&
		   ( ( arena && ServerBehaviorField( field ) ) || AsciiEqual( field, "set_remove_target" ) ||
			 AsciiEqual( field, "set_count" ) || AsciiEqual( field, "set_wait" ) || AsciiEqual( field, "set_target" ) ||
			 AsciiEqual( field, "set_targetname" ) || AsciiEqual( field, "set_usescript" ) ||
			 AsciiEqual( field, "set_delayedscript" ) || AsciiEqual( field, "set_delayscripttime" ) ||
			 AsciiEqual( field, "set_target2" ) || AsciiEqual( field, "set_paintarget" ) ||
			 ( !arena && AsciiEqual( field, "set_missionstatustime" ) ) );
}

// CTaskManager::Set evaluates GET on the executing receiver, after any
// outstanding waits. The source name, not the current contents, is linked.
static const char *ActivationGetter( const icarusView_t &script, const icarusInstruction_t &op, bool arena,
									 bool targets ) {
	icarusMember_t field;
	icarusMember_t get;
	icarusMember_t type;
	icarusMember_t source;
	if ( op.opcode != ID_SET || op.memberCount != 4 || op.flags || !script.ReadMember( op, 0, field ) ||
		 ( !ActivationField( field.Text( ), arena ) && !jkx::BehaviorSetter( field.Text( ), arena ) ) ||
		 !script.ReadMember( op, 1, get ) || get.type != ID_GET || get.length != 4 ||
		 ReadU32( get.data ) != EncodedIdentifier( ID_GET ) || !script.ReadMember( op, 2, type ) ||
		 type.type != TK_FLOAT || type.length != 4 || ReadU32( type.data ) != EncodedIdentifier( TK_STRING ) ||
		 !script.ReadMember( op, 3, source ) ) {
		return NULL;
	}
	const char *name = source.Text( );
	if ( !DeferredField( field.Text( ) ) && !jkx::CampaignBehaviorField( field.Text( ) ) ) {
		if ( !targets || !TargetRead( field.Text( ), false ) || !name ) {
			return NULL;
		}
		if ( TargetRead( name, arena ) || ( !arena && AsciiEqual( name, "set_enemy" ) ) ) {
			return name;
		}
	}
	return ScriptOperand( name, TK_STRING, arena );
}

static bool ActivationOperand( const icarusView_t &script, const icarusInstruction_t &instruction, const char *field,
							   char ( &value )[ 128 ] ) {
	icarusMember_t operand;
	if ( instruction.memberCount != 2 || !script.ReadMember( instruction, 1, operand ) ) {
		return false;
	}
	if ( ScriptText( operand.Text( ) ) ) {
		idStr::snPrintf( value, sizeof( value ), "%s", operand.Text( ) );
		return true;
	}
	if ( operand.type == TK_FLOAT && operand.length == 4 && ActivationNumber( field ) ) {
		const uint32_t bits = ReadU32( operand.data );
		float		   number;
		memcpy( &number, &bits, sizeof( number ) );
		if ( number >= -2147483648.0 && number <= 2147483647.0 ) {
			idStr::snPrintf( value, sizeof( value ), "%.6f", number );
			return true;
		}
	}
	return false;
}

// Q3_SetBehaviorSet changes a future handler. Only list slots consumed
// by JKX. USE and DELAYED need the receiver-aware jkxSetScriptField path.
static const char *ActorBehaviorSlot( const char *field, bool arena = false ) {
	const jkx::campaignBehaviorField_t *slot = jkx::CampaignBehaviorField( field );
	return slot ? slot->Binding( arena ) : NULL;
}

static bool ClearHandler( const char *value ) {
	return value &&
		   ( !*value || AsciiEqual( value, "null" ) || AsciiEqual( value, "none" ) || AsciiEqual( value, "default" ) );
}

static bool BehaviorOrder( const char *value ) {
	return value && !idStr::Icmpn( value, "bs_", 3 ) && ScriptText( value );
}

static const char *ActorCallbackKey( const icarusView_t &script, const icarusInstruction_t &instruction ) {
	icarusMember_t field;
	if ( instruction.opcode != ID_SET || instruction.memberCount != 2 || instruction.flags ||
		 !script.ReadMember( instruction, 0, field ) || !field.Text( ) ) {
		return NULL;
	}
	const char *value = script.LiteralDependency( instruction );
	if ( !value || ClearHandler( value ) || BehaviorOrder( value ) ) {
		return NULL;
	}
	if ( DeferredField( field.Text( ) ) ) {
		return AsciiEqual( field.Text( ), "set_usescript" ) ? "function" : "delayed_function";
	}
	return ActorBehaviorSlot( field.Text( ) );
}

static bool CanonicalRunPath( const icarusView_t &script, const icarusInstruction_t &instruction,
							  char ( &path )[ 512 ] ) {
	const char *dependency = script.LiteralDependency( instruction );
	if ( !dependency ) {
		return false;
	}
	if ( instruction.opcode != ID_RUN ) {
		return ActorCallbackKey( script, instruction ) != NULL && CanonicalIcarusPath( dependency, path );
	}
	if ( instruction.flags != 0 || instruction.memberCount != 1 || !CanonicalIcarusPath( dependency, path ) ) {
		return false;
	}
	// ParseRun strips the source extension before LoadFile looks up the
	// compiled program. As in OpenJK, a dot in a directory is not a suffix.
	const char *dot = strrchr( dependency, '.' );
	if ( !dot || strchr( dot, '/' ) || strchr( dot, '\\' ) ) {
		return true;
	}
	char	  stem[ 512 ];
	const int length = int( dot - dependency );
	memcpy( stem, dependency, length );
	stem[ length ] = '\0';
	return CanonicalIcarusPath( stem, path );
}

static int FindRunBinding( const idList<runBinding_t> &bindings, const char *path ) {
	for ( int i = 0; i < bindings.Num( ); ++i ) {
		if ( strcmp( bindings[ i ].path, path ) == 0 ) {
			return i;
		}
	}
	return -1;
}

// Bind only orders that actually suspended. Academy can accept a named
// goal without assigning TID_MOVE_NAV. A later WAIT must not restart it.
static bool WriteTaskNavigation( const icarusView_t &script, const icarusInstruction_t &op, const scriptBlock_t &task,
								 const char *stem, idFile *file, icarusTranslation_t &result ) {
	char		line[ 512 ];
	const char *goal = ReadNavGoal( script, op );
	if ( goal ) {
		idStr::snPrintf( line, sizeof( line ), "\tfloat jkxOrder%d = owner.jkxStartNavGoal( \"%s\" );\n", op.offset,
						 goal );
	} else if ( const char *name = ReadTypedGet( script, op, TK_STRING, 4, 1 ); RegisterName( name ) ) {
		idStr::snPrintf( line, sizeof( line ),
						 "\tfloat jkxOrder%d = owner.jkxStartNavGoal( owner.jkxGetTextVar( \"%s\", 1 ) );\n", op.offset,
						 name );
	} else {
		const int slot = ReadNavGoalParameter( script, op );
		if ( !slot ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ),
						 "\tfloat jkxOrder%d = owner.jkxStartNavGoal( owner.getKey( \"source_parm%d\" ) );\n",
						 op.offset, slot );
	}
	if ( !ScriptWrite( file, line, result ) ) {
		return false;
	}
	idStr::snPrintf(
		line, sizeof( line ),
		"\tif ( jkxOrder%d < 0 ) { return 0; }\n"
		"\tif ( jkxOrder%d == 0 ) { owner.setKey( \"navtask_%s_%d\", owner.getKey( \"navgoal_serial\" ) ); }\n"
		"\telse { owner.setKey( \"navtask_%s_%d\", \"\" ); }\n",
		op.offset, op.offset, stem, task.offset, stem, task.offset );
	return ScriptWrite( file, line, result );
}

static bool WriteAnimationSlots( idFile *file, icarusTranslation_t &result, const scriptBlock_t &task, const char *stem,
								 int parts ) {
	char line[ 384 ];
	for ( int bit = TASK_UPPER; bit <= TASK_LOWER; bit <<= 1 ) {
		if ( parts & bit ) {
			idStr::snPrintf(
				line, sizeof( line ),
				"\t\tif ( owner.getKey( \"anim_task_%s\" ) == owner.getKey( \"anim_task_serial\" ) ) {\n"
				"\t\t\towner.setKey( \"script_%s_%s_%d\", owner.getKey( \"anim_task_serial\" ) );\n\t\t}\n",
				bit == TASK_UPPER ? "upper" : "lower", bit == TASK_UPPER ? "upper" : "lower", stem, task.offset );
			if ( !ScriptWrite( file, line, result ) ) {
				return false;
			}
		}
	}
	return ScriptWrite( file, "\t}\n", result );
}

static bool WriteTaskAnimation( const icarusView_t &script, const icarusInstruction_t &op, const char *field,
								const scriptBlock_t &task, const char *stem, bool arena, idFile *file,
								icarusTranslation_t &result ) {
	char		line[ 384 ];
	const char *play = NULL;
	const char *clip = BodyClip( script, op, play );
	if ( clip ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( owner.%s( \"%s\" ) ) {\n", play, clip );
	} else if ( const int slot = AnimationParameter( script, op, play ) ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( owner.%s( owner.getKey( \"source_parm%d\" ) ) ) {\n", play,
						 slot );
	} else {
		icarusMember_t operand;
		int			   duration = 0;
		if ( !AnimationHoldField( field ) || op.memberCount != 2 || !script.ReadMember( op, 1, operand ) ||
			 ( !arena && !AnimationHoldDuration( operand, duration, script.AcademySource( ) ) ) ) {
			return false;
		}
		if ( duration == -1 && !AsciiEqual( field, "set_anim_holdtime_lower" ) ) {
			idStr::snPrintf( line, sizeof( line ), "\tif ( owner.%s() ) {\n",
							 AsciiEqual( field, "set_anim_holdtime_upper" ) ? "jkxHoldUpperAnim" : "jkxHoldAnim" );
		} else {
			idStr::snPrintf( line, sizeof( line ), "\tif ( owner.jkxSetActor( \"%s\", %d ) ) {\n", field, duration );
		}
	}
	if ( !ScriptWrite( file, line, result ) ) {
		return false;
	}
	return WriteAnimationSlots( file, result, task, stem, AnimationTaskChannels( field ) );
}

static bool WriteFacingSlot( idFile *file, icarusTranslation_t &result, const scriptBlock_t *group, const char *stem,
							 bool arena ) {
	char line[ 384 ];
	if ( arena && !ScriptWrite( file, "\tjkxIcarusArenaFacing( owner );\n", result ) ) {
		return false;
	}
	if ( group ) {
		idStr::snPrintf( line, sizeof( line ),
						 "\towner.setKey( \"script_facing_%s_%d\", owner.getKey( \"face_serial\" ) );\n", stem,
						 group->offset );
	} else if ( !arena ) {
		return ScriptWrite( file, "\tjkxIcarusWaitFacing( owner );\n", result );
	} else {
		idStr::snPrintf( line, sizeof( line ),
						 "\tjkxIcarusJoinArenaFacing( owner, owner.getKey( \"face_serial\" ) );\n" );
	}
	return ScriptWrite( file, line, result );
}

static bool WriteComputedWorker( idFile *file, icarusTranslation_t &result, const scriptBlock_t *group,
								 const char *stem, int offset, bool taskBody, bool arena,
								 const computedOperand_t &arg ) {
	char		line[ 512 ];
	const char *failed = taskBody ? " 0" : "";
	if ( strchr( "VPXOASL", arg.mode ) ) {
		if ( arg.mode == 'P' ) {
			idStr::snPrintf( line, sizeof( line ), "\tif ( jkxField%d == %d ) {\n\tvector jkxDest%d = '%s';\n", offset,
							 int( jkx::COMPUTED_SET_TELEPORT ), offset, arg.value );
		} else {
			const char mode[] = { arg.mode == 'V' ? char( 0 ) : arg.mode, 0 };
			idStr::snPrintf(
				line, sizeof( line ),
				"\tif ( jkxField%d == %d ) {\n\tvector jkxDest%d = owner.jkxGetScriptVector( \"%s\", \"%s\", \"\" );\n",
				offset, int( jkx::COMPUTED_SET_TELEPORT ), offset, arg.value, mode );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
		if ( group ) {
			idStr::snPrintf(
				line, sizeof( line ),
				"\tif ( !jkxIcarusPlace( owner, \"script_teleport_%s_%d\", 0, jkxDest%d ) ) { return%s; }\n\t}\n", stem,
				group->offset, offset, failed );
		} else {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( !jkxIcarusTeleport( owner, jkxDest%d ) ) { return%s; }\n\t}\n", offset, failed );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	if ( !arena && ( arg.mode == 'L' || arg.mode == 'S' ) ) {
		if ( arg.mode == 'S' ) {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( jkxField%d == %d ) {\n\tstring jkxLabel%d = owner.jkxGetTextVar( \"%s\", %d );\n",
							 offset, int( jkx::COMPUTED_SET_LOCATION ), offset, arg.value, jkx::SCRIPT_TEXT_OPERAND );
		} else {
			idStr::snPrintf( line, sizeof( line ), "\tif ( jkxField%d == %d ) {\n\tstring jkxLabel%d = \"%s\";\n",
							 offset, int( jkx::COMPUTED_SET_LOCATION ), offset, arg.value );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
		if ( group ) {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( jkxLabel%d != \"\" && owner.jkxMatchLocation( jkxLabel%d ) != 1 ) {\n"
							 "\t\towner.setKey( \"script_location_%s_%d\", jkxIcarusStartLocation( owner, jkxLabel%d ) "
							 ");\n\t}\n\t}\n",
							 offset, offset, stem, group->offset, offset );
		} else {
			// Script logical operators need not short-circuit. A failed
			// GET must never start a poll for an empty location.
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( jkxLabel%d != \"\" ) { if ( !jkxIcarusWaitLocation( owner, jkxLabel%d ) ) { "
							 "return%s; } }\n\t}\n",
							 offset, offset, failed );
		}
	} else {
		return true;
	}
	return ScriptWrite( file, line, result );
}

static bool WriteComputedAssignment( idFile *file, icarusTranslation_t &result, const scriptBlock_t *group,
									 const char *stem, int offset, bool taskBody, bool arena ) {
	char line[ 384 ];
	if ( !arena ) {
		// The native event issued the command already. Join only a pending
		// navgoal, using the accepted name and serial on this receiver.
		if ( group ) {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( jkxField%d == %d ) { owner.setKey( \"navtask_%s_%d\", owner.getKey( "
							 "\"navgoal_serial\" ) ); }\n",
							 offset, int( jkx::COMPUTED_SET_NAV ), stem, group->offset );
		} else {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( jkxField%d == %d ) { if ( !jkxIcarusJoinNavGoal( owner, owner.getKey( "
							 "\"navgoal_task\" ), 0, \"\" ) ) { return%s; } }\n",
							 offset, int( jkx::COMPUTED_SET_NAV ), taskBody ? " 0" : "" );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( jkxField%d == %d ) {\n", offset, int( jkx::COMPUTED_SET_FACING ) );
	if ( !ScriptWrite( file, line, result ) || !WriteFacingSlot( file, result, group, stem, arena ) ||
		 !ScriptWrite( file, "\t}\n", result ) ) {
		return false;
	}
	if ( group ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( jkxField%d == %d ) {\n", offset, int( jkx::COMPUTED_SET_ANIM ) );
		if ( !ScriptWrite( file, line, result ) ||
			 !WriteAnimationSlots( file, result, *group, stem, TASK_UPPER | TASK_LOWER ) ) {
			return false;
		}
		// Record only the channel issued by this SET. An unrelated property
		// or a failed GET must not replace an earlier pending assignment.
		idStr::snPrintf(
			line, sizeof( line ),
			"\tif ( jkxField%d == %d ) { owner.setKey( \"script_frame_%s_%d\", owner.getKey( \"%s\" ) ); }\n", offset,
			int( jkx::COMPUTED_SET_END_FRAME ), stem, group->offset, arena ? "anim_task_frame" : "anim_serial" );
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ),
						 "\tif ( jkxField%d == %d ) { owner.setKey( \"script_animframe_%s_%d\", \"1\" ); }\n", offset,
						 int( jkx::COMPUTED_SET_ANIM_FRAME ), stem, group->offset );
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	idStr::snPrintf( line, sizeof( line ), "\tif ( jkxField%d == %d ) {\n", offset, int( jkx::COMPUTED_SET_SOLID ) );
	if ( !ScriptWrite( file, line, result ) ) {
		return false;
	}
	char placement[ 192 ];
	if ( group ) {
		idStr::snPrintf( placement, sizeof( placement ), "script_solid_%s_%d", stem, group->offset );
	}
	FormatSolid( line, offset, taskBody, group ? placement : NULL );
	if ( !ScriptWrite( file, line, result ) ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ), "\t}\n\tif ( jkxField%d == %d ) {\n", offset,
					 int( jkx::COMPUTED_SET_ADVANCE ) );
	return ScriptWrite( file, line, result ) && WriteAdvanceFightTask( offset, group, stem, file, result ) &&
		   ScriptWrite( file, "\t}\n", result );
}

// Each previous assignment completes independently on replacement. Reset
// only this group's markers before re-entry, never stop the actual mover
// or sound. A WAIT before the first DO has no pending assignments.
static bool WriteTaskOrder( const icarusView_t &script, const icarusInstruction_t &op, const char *field,
							const scriptBlock_t *group, const char *stem, bool arena, bool taskBody, idFile *file,
							icarusTranslation_t &result ) {
	char line[ 384 ];
	if ( !arena && MovementTaskChannel( field ) == TASK_LOCATION ) {
		icarusMember_t label;
		if ( !group || op.memberCount != 2 || !script.ReadMember( op, 1, label ) || !ScriptText( label.Text( ) ) ||
			 !*label.Text( ) ) {
			return false;
		}
		// Start polling on DO. A later WAIT may find the actor has already left.
		const int length = idStr::snPrintf(
			line, sizeof( line ),
			"\tif ( owner.jkxMatchLocation( \"%s\" ) != 1 ) {\n"
			"\t\towner.setKey( \"script_location_%s_%d\", jkxIcarusStartLocation( owner, \"%s\" ) );\n\t}\n",
			label.Text( ), stem, group->offset, label.Text( ) );
		return length > 0 && length < int( sizeof( line ) ) && ScriptWrite( file, line, result );
	}
	if ( !( !arena && FormatFacingGet( script, op, field, line, taskBody, false ) ) &&
		 !FormatActorSet( script, op, field, line, taskBody, arena, false ) &&
		 !FormatNamedTarget( script, op, field, line, taskBody, arena, false ) ) {
		return false;
	}
	if ( !ScriptWrite( file, line, result ) ) {
		return false;
	}
	return WriteFacingSlot( file, result, group, stem, arena );
}

// Q3_SetBState assigns a task only for a primary advance-and-fight
// order. A repeated order must release the first waiter even if the
// actor never left that behavior between commands.
static bool WriteBehaviorTask( const icarusView_t &script, const icarusInstruction_t &op, const scriptBlock_t *group,
							   const char *stem, idFile *file, icarusTranslation_t &result ) {
	icarusMember_t field;
	icarusMember_t value;
	if ( !script.ReadMember( op, 0, field ) || !field.Text( ) || !AsciiEqual( field.Text( ), "set_behavior_state" ) ||
		 !script.ReadMember( op, 1, value ) || !value.Text( ) || !AsciiEqual( value.Text( ), "bs_advance_fight" ) ) {
		return true;
	}
	return WriteAdvanceFightTask( op.offset, group, stem, file, result );
}

static bool WriteRoffTask( const scriptBlock_t &task, const char *stem, bool reset, bool arena, bool taskBody,
						   idFile *file, icarusTranslation_t &result ) {
	char line[ 768 ];
	if ( reset ) {
		idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"script_roff_%s_%d\", \"\" );\n", stem, task.offset );
	} else {
		// SP G_Roff completes the movement slot. Academy's server stops
		// the trajectory without delivering that callback. In either mode
		// a newer assignment releases the old group, including a new PLAY.
		const char *active = arena ? "" : " && owner.getFloatKey( \"roff_active\" )";
		const int	length = idStr::snPrintf(
			line, sizeof( line ),
			"\twhile ( !!owner && owner.getKey( \"script_roff_%s_%d\" ) != \"\" && "
			"owner.getKey( \"script_roff_%s_%d\" ) == owner.getKey( \"roff_token\" ) && "
			"owner.getKey( \"roff_token\" ) == owner.getKey( \"roff_assignment\" )%s ) { sys.waitFrame(); }\n",
			stem, task.offset, stem, task.offset, active );
		if ( length <= 0 || length >= int( sizeof( line ) ) ) {
			return false;
		}
		if ( !arena ) {
			if ( !ScriptWrite( file, line, result ) ) {
				return false;
			}
			// Never dispatch post-motion breakage after a failed or cancelled track.
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( !!owner && owner.getKey( \"script_roff_%s_%d\" ) != \"\" && "
							 "owner.getKey( \"script_roff_%s_%d\" ) == owner.getKey( \"roff_assignment\" ) && "
							 "!owner.getFloatKey( \"roff_complete\" ) ) { return%s; }\n",
							 stem, task.offset, stem, task.offset, taskBody ? " 0" : "" );
		}
	}
	return ScriptWrite( file, line, result );
}

static bool WriteTaskChannels( const scriptBlock_t &task, const char *stem, bool reset, bool arena, bool taskBody,
							   idFile *file, icarusTranslation_t &result ) {
	char line[ 512 ];
	if ( !reset && !ScriptWrite( file, taskBody ? "\tif ( !owner ) { return 0; }\n" : "\tif ( !owner ) { return; }\n",
								 result ) ) {
		return false;
	}
	if ( ( task.channels & TASK_ROFF ) && !WriteRoffTask( task, stem, reset, arena, taskBody, file, result ) ) {
		return false;
	}
	for ( int bit = TASK_SOLID; bit <= TASK_TELEPORT; bit <<= 1 ) {
		if ( !( task.channels & bit ) ) {
			continue;
		}
		const char *part = bit == TASK_SOLID ? "solid" : "teleport";
		if ( reset ) {
			idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"script_%s_%s_%d\", \"0\" );\n", part, stem,
							 task.offset );
		} else {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( !!owner && owner.getFloatKey( \"script_%s_%s_%d\" ) > 0 ) { sys.waitForThread( "
							 "owner.getFloatKey( \"script_%s_%s_%d\" ) ); }\n",
							 part, stem, task.offset, part, stem, task.offset );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	if ( task.channels & TASK_ANIM_FRAME ) {
		// Raven Q3_Set returns after SET_ANIMFRAME without calling Completed
		// or assigning TID_ANIM_BOTH. Only an explicit WAIT on a group that
		// actually reached that command stays pending. A new DO resets it.
		if ( reset ) {
			idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"script_animframe_%s_%d\", \"\" );\n", stem,
							 task.offset );
		} else {
			idStr::snPrintf(
				line, sizeof( line ),
				"\twhile ( !!owner && owner.getKey( \"script_animframe_%s_%d\" ) != \"\" ) { sys.waitFrame(); }\n",
				stem, task.offset );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	if ( task.channels & TASK_FRAME ) {
		if ( reset ) {
			idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"script_frame_%s_%d\", \"\" );\n", stem,
							 task.offset );
		} else if ( arena ) {
			// No model playback callback on the server. An explicit WAIT
			// follows the slot only until replacement or receiver removal.
			idStr::snPrintf( line, sizeof( line ),
							 "\twhile ( !!owner && owner.getKey( \"script_frame_%s_%d\" ) != \"\" && "
							 "owner.getKey( \"anim_task_frame\" ) == owner.getKey( \"script_frame_%s_%d\" ) ) "
							 "{ sys.waitFrame(); }\n",
							 stem, task.offset, stem, task.offset );
		} else {
			idStr::snPrintf( line, sizeof( line ),
							 "\twhile ( !!owner && owner.getKey( \"script_frame_%s_%d\" ) != \"\" && "
							 "owner.getKey( \"anim_serial\" ) == owner.getKey( \"script_frame_%s_%d\" ) && "
							 "owner.getFloatKey( \"anim_pending\" ) ) { sys.waitFrame(); }\n",
							 stem, task.offset, stem, task.offset );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	if ( task.channels & TASK_BEHAVIOR ) {
		if ( reset ) {
			idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"script_behavior_%s_%d\", \"\" );\n", stem,
							 task.offset );
		} else {
			idStr::snPrintf(
				line, sizeof( line ),
				"\twhile ( !!owner && owner.getHealth() > 0 && owner.getFloatKey( \"advanceFightPending\" ) && "
				"owner.getKey( \"script_behavior_%s_%d\" ) != \"\" && owner.getKey( \"script_behavior_%s_%d\" ) == "
				"owner.getKey( \"advanceFightSerial\" ) ) { sys.waitFrame(); }\n",
				stem, task.offset, stem, task.offset );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	if ( !arena && ( task.channels & TASK_LOCATION ) ) {
		if ( reset ) {
			idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"script_location_%s_%d\", \"0\" );\n", stem,
							 task.offset );
		} else {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( owner.getFloatKey( \"script_location_%s_%d\" ) > 0 ) { sys.waitForThread( "
							 "owner.getFloatKey( \"script_location_%s_%d\" ) ); }\n",
							 stem, task.offset, stem, task.offset );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	if ( task.channels & TASK_FACING ) {
		if ( reset ) {
			idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"script_facing_%s_%d\", \"\" );\n", stem,
							 task.offset );
		} else {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( !!owner ) { %s( owner, owner.getKey( \"script_facing_%s_%d\" ) ); }\n",
							 arena ? "jkxIcarusJoinArenaFacing" : "jkxIcarusJoinFacing", stem, task.offset );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	if ( !arena && ( task.channels & TASK_NAV ) ) {
		if ( reset ) {
			idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"navtask_%s_%d\", \"\" );\n", stem, task.offset );
		} else {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( !owner ) { return%s; }\n"
							 "\tif ( !jkxIcarusJoinNavGoal( owner, owner.getKey( \"navgoal_task\" ), 0, "
							 "\"navtask_%s_%d\" ) ) { return%s; }\n",
							 taskBody ? " 0" : "", stem, task.offset, taskBody ? " 0" : "" );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	for ( int bit = TASK_UPPER; bit <= TASK_LOWER; bit <<= 1 ) {
		if ( !( task.channels & bit ) ) {
			continue;
		}
		const char *part = bit == TASK_UPPER ? "upper" : "lower";
		if ( reset ) {
			idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"script_%s_%s_%d\", \"\" );\n", part, stem,
							 task.offset );
		} else {
			// Server animation timers are visual only. Campaign tasks also
			// finish on timer expiry or script interruption.
			const char *timer = bit == TASK_UPPER ? " && owner.getFloatKey( \"anim_hold_until\" )"
												  : " && owner.getFloatKey( \"anim_hold_legs_until\" )";
			idStr::snPrintf(
				line, sizeof( line ),
				"\twhile ( !!owner && owner.getKey( \"script_%s_%s_%d\" ) != \"\" && "
				"owner.getKey( \"script_%s_%s_%d\" ) == owner.getKey( \"anim_task_%s\" )%s ) { sys.waitFrame(); }\n",
				part, stem, task.offset, part, stem, task.offset, part, arena ? "" : timer );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	for ( int bit = TASK_MOVE; bit <= TASK_ROTATE; bit <<= 1 ) {
		if ( !( task.channels & bit ) ) {
			continue;
		}
		const char *key = bit == TASK_MOVE ? "script_move_task" : "script_rotate_task";
		if ( reset ) {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( owner.getKey( \"%s\" ) == \"%s_%d\" ) { owner.setKey( \"%s\", \"\" ); }\n", key,
							 stem, task.offset, key );
		} else {
			idStr::snPrintf( line, sizeof( line ),
							 "\twhile ( !!owner && owner.getKey( \"%s\" ) == \"%s_%d\" ) { sys.waitFrame(); }\n", key,
							 stem, task.offset );
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	if ( task.channels & TASK_VOICE ) {
		idStr::snPrintf( line, sizeof( line ),
						 reset ? "\towner.setKey( \"script_voice_%s_%d\", \"\" );\n"
							   : "\twhile ( !!owner && owner.jkxVoicePlaying( owner.getFloatKey( "
								 "\"script_voice_%s_%d\" ) ) ) { sys.waitFrame(); }\n",
						 stem, task.offset );
		return ScriptWrite( file, line, result );
	}
	return true;
}

struct flushBoundary_t {
	int offset;
	int end;
};

// Q3_GetString returns the authored name, including spelling and path
// separators. Preserve it only after the executable binding was accepted.
static bool WriteBehaviorName( idFile *file, const char *field, const char *name, icarusTranslation_t &result ) {
	if ( !name || AsciiEqual( name, "null" ) ) {
		return true;
	}
	char escaped[ 256 ];
	int	 count = 0;
	for ( const char *at = name; *at; ++at ) {
		if ( count > int( sizeof( escaped ) ) - 3 || *at < 32 || *at == '"' ) {
			return false;
		}
		if ( *at == '\\' ) {
			escaped[ count++ ] = '\\';
		}
		escaped[ count++ ] = *at;
	}
	escaped[ count ] = '\0';
	char line[ 384 ];
	idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"scriptName_%s\", \"%s\" );\n", field, escaped );
	return ScriptWrite( file, line, result );
}

// CheckDo and Wait use the receiver's current group. Keep the direct call
// when it still identifies the last registration. A different callback
// may have installed a new sequence since this caller last ran.
static bool WriteGroupLookup( const char *name, const scriptBlock_t *task, const char *stem, bool academy,
							  bool taskBody, bool start, bool join, idFile *file, icarusTranslation_t &result ) {
	if ( !ScriptText( name ) || !*name ) {
		return false;
	}
	char		line[ 512 ];
	const char *failure = taskBody ? " 0" : "";
	idStr::snPrintf( line, sizeof( line ), "\tif ( !owner ) { return%s; }\n", failure );
	if ( !ScriptWrite( file, line, result ) ) {
		return false;
	}
	if ( task ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxTaskBound( \"%s\", \"%sicarus_group_%s_%d\" ) ) {\n",
						 name, academy ? "jk3::" : "", stem, task->offset );
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	if ( start ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.jkxCallTask( \"%s\", 0 ) ) { return%s; }\n", name,
						 failure );
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	if ( join ) {
		idStr::snPrintf( line, sizeof( line ), "\tif ( !jkxIcarusJoinGroup( owner, \"%s\" ) ) { return%s; }\n", name,
						 failure );
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	return !task || ScriptWrite( file, "\t} else {\n", result );
}

static bool WriteGroupWait( const icarusView_t &script, const scriptBlock_t &task, const char *stem, bool arena,
							bool taskBody, idFile *file, icarusTranslation_t &result ) {
	char		line[ 512 ];
	const char *channel = MotionTaskChannel( script, task );
	if ( task.receiverGroup ) {
		if ( !WriteTaskChannels( task, stem, false, arena, taskBody, file, result ) ) {
			return false;
		}
		idStr::snPrintf( line, sizeof( line ), "\tif ( !owner ) { return%s; }\n", taskBody ? " 0" : "" );
	} else if ( channel ) {
		idStr::snPrintf( line, sizeof( line ),
						 "\twhile ( !!owner && owner.getKey( \"%s\" ) == \"%s_%d\" ) { sys.waitFrame(); }\n"
						 "\tif ( !owner ) { return%s; }\n",
						 channel, stem, task.offset, taskBody ? " 0" : "" );
	} else {
		// Synchronous groups have already returned, including an empty
		// retained group that has not been started yet.
		return true;
	}
	return ScriptWrite( file, line, result );
}

// A retained group is callable after the registering thread has exited.
// Both entry points take only the receiver so the VM can push an ordinary
// call frame and preserve the original caller through a yield or save.
static bool WriteGroupFunctions( const icarusView_t &script, const scriptBlock_t &task, const char *stem, bool arena,
								 idFile *file, icarusTranslation_t &result ) {
	char line[ 512 ];
	idStr::snPrintf( line, sizeof( line ), "float icarus_group_%s_%d_do( entity owner ) {\n", stem, task.offset );
	if ( !ScriptWrite( file, line, result ) ) {
		return false;
	}
	const char *motion = MotionTaskChannel( script, task );
	idStr::snPrintf( line, sizeof( line ), "\tif ( !icarus_%s_task_%d( owner, 0 ) ) { return 0; }\n", stem,
					 task.offset );
	if ( !ScriptWrite( file, line, result ) ) {
		return false;
	}
	line[ 0 ] = '\0';
	if ( !task.receiverGroup && motion ) {
		idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"%s\", \"%s_%d\" );\n", motion, stem, task.offset );
	}
	if ( *line && !ScriptWrite( file, line, result ) ) {
		return false;
	}
	idStr::snPrintf( line, sizeof( line ), "\treturn 1;\n}\nfloat icarus_group_%s_%d_wait( entity owner ) {\n", stem,
					 task.offset );
	return ScriptWrite( file, line, result ) && WriteGroupWait( script, task, stem, arena, true, file, result ) &&
		   ScriptWrite( file, "\treturn 1;\n}\n", result );
}

// ParseTask runs during Route, including untaken branches. AddAffect
// changes sequencers while parsing, before either actor executes a DO.
// Reset the group's completion markers here and at DO, never on a loop
// iteration or when the deferred callback finally starts.
static bool WriteTaskRoute( const icarusView_t &script, const char *stem, idFile *file, icarusTranslation_t &result,
							scriptBlock_t *blocks, int count, int end, const idList<runBinding_t> *runs,
							bool &routesTasks ) {
	const bool arena						   = runs && runs->Num( ) && ( *runs )[ 0 ].arenaUse;
	bool	   registered[ MAX_SCRIPT_BLOCKS ] = { };
	char	   line[ 1024 ];
	// Emit inner receivers first. Within each scope preserve source order
	// so repeated declarations and synchronous RUNs replace the right name.
	for ( int scope = count - 1; scope >= -1; --scope ) {
		if ( scope >= 0 && blocks[ scope ].opcode != ID_AFFECT ) {
			continue;
		}
		int		  offset  = scope < 0 ? icarusView_t::FIRST_INSTRUCTION : blocks[ scope ].begin;
		const int stop	  = scope < 0 ? end : blocks[ scope ].end;
		bool	  emitted = false;
		int		  index	  = scope + 1;
		while ( offset < stop ) {
			icarusInstruction_t op;
			if ( !script.ReadInstruction( offset, op ) ) {
				return false;
			}
			offset					   = op.nextOffset;
			const runBinding_t	*child = NULL;
			const scriptBlock_t *block = NULL;
			if ( op.opcode == ID_RUN ) {
				result.offset = op.offset;
				result.opcode = op.opcode;
				char path[ 512 ];
				if ( !runs || !CanonicalRunPath( script, op, path ) ) {
					return false;
				}
				const int target = FindRunBinding( *runs, path );
				if ( target < 0 ) {
					return false;
				}
				child = &( *runs )[ target ];
				if ( !child->routesTasks ) {
					continue;
				}
			} else if ( op.opcode == ID_TASK || op.opcode == ID_AFFECT ) {
				while ( index < count && blocks[ index ].offset < op.offset ) {
					++index;
				}
				if ( index == count || blocks[ index ].offset != op.offset ) {
					return false;
				}
				block = &blocks[ index ];
				if ( op.opcode == ID_AFFECT ) {
					offset = block->after;
				}
			} else {
				continue;
			}
			if ( !emitted ) {
				if ( scope < 0 ) {
					idStr::snPrintf( line, sizeof( line ),
									 "void icarus_register_%s( entity owner, entity keeper, string group ) {\n", stem );
				} else {
					idStr::snPrintf(
						line, sizeof( line ),
						"void icarus_register_%s_affect_%d( entity owner, entity keeper, string group ) {\n", stem,
						blocks[ scope ].offset );
				}
				if ( !ScriptWrite( file, line, result ) ||
					 !ScriptWrite( file, "\tif ( !owner ) { return; }\n", result ) ) {
					return false;
				}
				emitted = true;
			}
			if ( child || op.opcode == ID_AFFECT ) {
				// A retained task can run after this thread has returned. Propagate
				// its receiver and binding through nested AFFECT and RUN scopes.
				char context[ 128 ] = "keeper, group";
				for ( int i = count - 1; i > scope; --i ) {
					scriptBlock_t &task = blocks[ i ];
					if ( task.opcode == ID_TASK && task.begin <= op.offset && task.end > op.offset ) {
						task.retainsRoutes = true;
						idStr::snPrintf( context, sizeof( context ), "owner, \"%s_%d\"", stem, task.offset );
						break;
					}
				}
				if ( child ) {
					idStr::snPrintf( line, sizeof( line ), "\ticarus_register_%s( owner, %s );\n", child->stem,
									 context );
				} else {
					char target[ 160 ];
					AffectTarget( *block, target );
					char receiver[ 512 ];
					idStr::snPrintf( receiver, sizeof( receiver ), "owner.jkxRouteAffect( %s, \"%s:%d\", %s )", target,
									 stem, block->offset, context );
					if ( registered[ index ] ) {
						idStr::snPrintf( line, sizeof( line ), "\ticarus_register_%s_affect_%d( %s, %s );\n", stem,
										 block->offset, receiver, context );
					} else {
						idStr::snPrintf( line, sizeof( line ), "\t%s;\n", receiver );
					}
				}
			} else {
				idStr::snPrintf( line, sizeof( line ), "\towner.jkxBindTask( \"%s\", \"%sicarus_group_%s_%d\" );\n",
								 block->name, script.AcademySource( ) ? "jk3::" : "", stem, block->offset );
				if ( !ScriptWrite( file, line, result ) ) {
					return false;
				}
				if ( ( block->receiverGroup || MotionTaskChannel( script, *block ) ) &&
					 !WriteTaskChannels( *block, stem, true, arena, false, file, result ) ) {
					return false;
				}
				continue;
			}
			if ( !ScriptWrite( file, line, result ) ) {
				return false;
			}
		}
		if ( emitted && !ScriptWrite( file, "}\n", result ) ) {
			return false;
		}
		if ( scope < 0 ) {
			routesTasks = emitted;
		} else {
			registered[ scope ] = emitted;
		}
	}
	return true;
}

static bool WriteIcarusBody( const icarusView_t &script, const char *stem, idFile *file, icarusTranslation_t &result,
							 icarusSound_t sound, void *context, const scriptBlock_t *blocks, int count, int begin,
							 int end, bool root, bool taskBody, const idList<runBinding_t> *runs,
							 const idList<flushBoundary_t> *boundaries, int branch = 0, bool actorPatrol = false,
							 const scriptBlock_t *group = NULL ) {
	bool				detach	   = false;
	bool				childFlush = false;
	int					offset = begin;
	char				line[ 384 ];
	bool				pendingMovie = false;
	icarusInstruction_t instruction;
	const bool			arena = runs && runs->Num( ) && ( *runs )[ 0 ].arenaUse;
	// CheckDo starts MOVE before the next command. Only a group joined
	// by WAIT must suspend the caller while native movement completes.
	const char *moveWait = taskBody && !group ? "\tif ( jkxWaitVoice ) { sys.waitFor( owner ); }\n" : "";
	while ( offset < end && script.ReadInstruction( offset, instruction ) ) {
		result.offset = offset;
		result.opcode = instruction.opcode;
		offset		  = instruction.nextOffset;
		if ( instruction.flags != 0 ) {
			return false;
		}
		if ( instruction.opcode == ID_EOF && instruction.memberCount == 0 && root && instruction.nextOffset == end ) {
			break;
		}
		if ( pendingMovie ) {
			icarusMember_t field;
			const char	  *name =
				instruction.opcode == ID_SET && script.ReadMember( instruction, 0, field ) ? field.Text( ) : NULL;
			if ( name == NULL || ( !AsciiEqual( name, "set_video_play" ) && !AsciiEqual( name, "set_video_fade_in" ) &&
								   !AsciiEqual( name, "set_video_fade_out" ) ) ) {
				// Let the session consume the movie and its trailing fade flags before bridge actions.
				if ( instruction.opcode != ID_WAIT && !ScriptWrite( file, "\tsys.waitFrame();\n", result ) ) {
					return false;
				}
				pendingMovie = false;
			}
		}
		// Recheck the actor whenever a preceding timed or navigation wait returns.
		if ( actorPatrol && !root &&
			 !ScriptWrite( file, "\tif ( !owner || owner.getHealth() <= 0 ) { return; }\n", result ) ) {
			return false;
		}
		if ( instruction.opcode == ID_LOOP ) {
			int index = 0;
			while ( index < count && blocks[ index ].offset != instruction.offset ) {
				++index;
			}
			float iterations;
			float maximum;
			if ( index == count || !ReadLoopRange( script, instruction, iterations, maximum ) ) {
				return false;
			}
			const bool indefinite = iterations <= -1 || maximum <= -1;
			const bool rootPatrol = actorPatrol && root && indefinite;
			// Raven enters the body immediately. Only throttle an unbounded
			// back edge that made no simulation progress (e.g. a skipped IF).
			const bool guard = indefinite && !StartsWithTimedWait( script, offset );
			if ( guard ) {
				idStr::snPrintf( line, sizeof( line ), "\tfloat jkxLoopFrame%d = -1;\n", instruction.offset );
				if ( !ScriptWrite( file, line, result ) ) {
					return false;
				}
			}
			if ( instruction.memberCount == 3 && ( iterations < 0 || maximum < 0 ) ) {
				// CheckLoop truncates toward zero and decrements only positive
				// counts. A negative fraction above -1 therefore runs once.
				idStr::snPrintf( line, sizeof( line ), "\tfloat jkxLoop%d = %.9g + sys.random( %.9g );\n",
								 instruction.offset, iterations, maximum - iterations );
				for ( char *at = line; *at; ++at ) {
					if ( *at == ',' ) {
						*at = '.';
					}
				}
				if ( !ScriptWrite( file, line, result ) ) {
					return false;
				}
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( jkxLoop%d <= -1 ) { jkxLoop%d = -1; } else if ( jkxLoop%d < 1 ) { jkxLoop%d = "
								 "1; } else { jkxLoop%d = sys.floor( jkxLoop%d ); }\n"
								 "\twhile ( !!owner%s && jkxLoop%d != 0 ) {\n\tif ( jkxLoop%d > 0 ) { jkxLoop%d = "
								 "jkxLoop%d - 1; }\n",
								 instruction.offset, instruction.offset, instruction.offset, instruction.offset,
								 instruction.offset, instruction.offset, rootPatrol ? " && owner.getHealth() > 0" : "",
								 instruction.offset, instruction.offset, instruction.offset, instruction.offset );
			} else if ( instruction.memberCount == 3 ) {
				idStr::snPrintf( line, sizeof( line ),
								 "\tfloat jkxLoop%d = sys.floor( %.9g + sys.random( %.9g ) );\n"
								 "\tif ( jkxLoop%d < 1 ) { jkxLoop%d = 1; }\n"
								 "\twhile ( !!owner && jkxLoop%d > 0 ) {\n\tjkxLoop%d = jkxLoop%d - 1;\n",
								 instruction.offset, iterations, maximum - iterations, instruction.offset,
								 instruction.offset, instruction.offset, instruction.offset, instruction.offset );
				for ( char *at = line; *at; ++at ) {
					if ( *at == ',' ) {
						*at = '.';
					}
				}
			} else if ( rootPatrol ) {
				idStr::snPrintf( line, sizeof( line ), "\twhile ( !!owner && owner.getHealth() > 0 ) {\n" );
			} else if ( iterations < 0 ) {
				idStr::snPrintf( line, sizeof( line ), "\twhile ( !!owner ) {\n" );
			} else {
				idStr::snPrintf( line, sizeof( line ),
								 "\tfloat jkxLoop%d = 0;\n\twhile ( !!owner && jkxLoop%d < %d ) {\n"
								 "\tjkxLoop%d = jkxLoop%d + 1;\n",
								 instruction.offset, instruction.offset, int( iterations ), instruction.offset,
								 instruction.offset );
			}
			if ( !ScriptWrite( file, line, result ) ) {
				return false;
			}
			if ( guard ) {
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( jkxLoopFrame%d == sys.jkxScriptFrame() ) {\n"
								 "\t\tsys.waitFrame();\n\t\tif ( !owner%s ) { return%s; }\n\t}\n"
								 "\tjkxLoopFrame%d = sys.jkxScriptFrame();\n",
								 instruction.offset, rootPatrol ? " || owner.getHealth() <= 0" : "",
								 taskBody ? " 0" : "", instruction.offset );
				if ( !ScriptWrite( file, line, result ) ) {
					return false;
				}
			}
			const scriptBlock_t &body = blocks[ index ];
			if ( !WriteIcarusBody( script, stem, file, result, sound, context, blocks, count, body.begin, body.end,
								   false, taskBody, runs, boundaries, ID_LOOP, actorPatrol, group ) ) {
				return false;
			}
			++result.instructions;
			offset = body.after;
			continue;
		}
		if ( instruction.opcode == ID_IF || instruction.opcode == ID_ELSE ) {
			int index = 0;
			while ( index < count && blocks[ index ].offset != instruction.offset ) {
				++index;
			}
			if ( index == count ) {
				return false;
			}
			if ( instruction.opcode == ID_IF ) {
				if ( !FormatCondition( script, instruction, line, taskBody, arena ) ||
					 !ScriptWrite( file, line, result ) ) {
					return false;
				}
			} else if ( !ScriptWrite( file, "\telse {\n", result ) ) {
				return false;
			}
			const scriptBlock_t &body = blocks[ index ];
			if ( !WriteIcarusBody( script, stem, file, result, sound, context, blocks, count, body.begin, body.end,
								   false, taskBody, runs, boundaries, instruction.opcode, false, group ) ) {
				return false;
			}
			++result.instructions;
			offset = body.after;
			continue;
		}
		if ( instruction.opcode == ID_AFFECT || instruction.opcode == ID_TASK ) {
			int index = 0;
			while ( index < count && blocks[ index ].offset != instruction.offset ) {
				++index;
			}
			if ( index == count ) {
				return false;
			}
			const scriptBlock_t &block = blocks[ index ];
			offset					   = block.after;
			if ( block.opcode == ID_TASK ) {
				continue;
			}
			char target[ 160 ];
			AffectTarget( block, target );
			char dispatch[ 512 ];
			if ( block.insertLoopClear ) {
				idStr::snPrintf( dispatch, sizeof( dispatch ),
								 "\tif ( !owner.jkxInsertLoopClear( %s, \"%s:%d\" ) ) { return%s; }\n", target, stem,
								 block.offset, taskBody ? " 0" : "" );
			} else {
				idStr::snPrintf( dispatch, sizeof( dispatch ),
								 "\towner.%s( %s, \"%sicarus_%s_affect_%d\", \"%s:%d\" );\n",
								 block.insertPresentation ? "jkxInsertAffect" : "jkxAffect", target,
								 script.AcademySource( ) ? "jk3::" : "", stem, block.offset, stem, block.offset );
			}
			if ( !ScriptWrite( file, dispatch, result ) ) {
				return false;
			}
			++result.instructions;
			continue;
		} else if ( instruction.opcode == ID_DO ) {
			icarusMember_t		name;
			icarusInstruction_t wait;
			if ( instruction.memberCount != 1 || !script.ReadMember( instruction, 0, name ) || name.Text( ) == NULL ) {
				return false;
			}
			const bool			 joined = JoinedTaskWait( script, offset, end, name.Text( ), wait );
			const scriptBlock_t *task = FindLocalTask( blocks, count, begin, icarusView_t::MAX_BYTES, name.Text( ) );
			if ( !taskBody && !task ) {
				task = PreviousMotionTask( script, blocks, count, begin, name.Text( ) );
			}
			const bool consumeWait = joined && task && !task->receiverGroup && !MotionTaskChannel( script, *task );
			if ( !WriteGroupLookup( name.Text( ), task, stem, script.AcademySource( ), taskBody, true, consumeWait,
									file, result ) ) {
				return false;
			}
			if ( !task ) {
				++result.instructions;
				continue;
			}
			const scriptBlock_t &taskBlock = *task;
			const char			*failureValue = taskBody ? " 0" : "";
			if ( taskBlock.receiverGroup ) {
				// Even an adjacent WAIT must join after all channels start.
				idStr::snPrintf( line, sizeof( line ), "\tif ( !icarus_%s_task_%d( owner, 0 ) ) { return%s; }\n", stem,
								 taskBlock.offset, failureValue );
			} else if ( consumeWait ) {
				idStr::snPrintf( line, sizeof( line ), "\tif ( !icarus_%s_task_%d( owner, 1 ) ) { return%s; }\n", stem,
								 taskBlock.offset, failureValue );
				offset = wait.nextOffset;
			} else if ( MotionTaskChannel( script, taskBlock ) ) {
				// A later WAIT can be in another AFFECT thread. Record the
				// dispatched definition on its receiver, never on the caller.
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( !icarus_%s_task_%d( owner, 0 ) ) { return%s; }\n"
								 "\towner.setKey( \"%s\", \"%s_%d\" );\n",
								 stem, taskBlock.offset, failureValue, MotionTaskChannel( script, taskBlock ), stem,
								 taskBlock.offset );
			} else if ( !taskBlock.channels ) {
				idStr::snPrintf( line, sizeof( line ), "\tif ( !icarus_%s_task_%d( owner, 0 ) ) { return%s; }\n", stem,
								 taskBlock.offset, failureValue );
			} else {
				return false;
			}
			if ( !ScriptWrite( file, line, result ) ) {
				return false;
			}
			idStr::Copynz( line, "\t}\n", sizeof( line ) );
		} else if ( arena && instruction.opcode == ID_PLAY ) {
			const char *path = ArenaRoffName( script, instruction );
			if ( !path ) {
				return false;
			}
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( !owner || owner.jkxStartNamedRoff( \"%s\" ) <= 0 ) { return%s; }\n", path,
							 taskBody ? " 0" : "" );
		} else if ( instruction.opcode == ID_PLAY ) {
			const int flight = FlightClipIndex( script, instruction, blocks, count );
			if ( !taskBody && flight >= 0 ) {
				idStr::snPrintf( line, sizeof( line ), "\tif ( !owner || owner.jkxStartRoff( %d ) <= 0 ) { return; }\n",
								 flight );
				if ( !ScriptWrite( file, line, result ) ) {
					return false;
				}
				++result.instructions;
				continue;
			}
			if ( !taskBody && IsHallRoffAffect( script, instruction, blocks, count ) ) {
				if ( !ScriptWrite( file, "\tif ( !owner || owner.jkxStartRoff( 0 ) <= 0 ) { return; }\n", result ) ) {
					return false;
				}
				++result.instructions;
				continue;
			}
			const int clipIndex = BoundRoffClipIndex( script, instruction, blocks, count );
			if ( ( !taskBody || group ) && clipIndex < 0 && runs && runs->Num( ) && ( *runs )[ 0 ].motions ) {
				const char			*path	  = ArenaRoffName( script, instruction );
				const scriptBlock_t *receiver = NULL;
				for ( int i = count - 1; i >= 0; --i ) {
					if ( blocks[ i ].opcode == ID_AFFECT && blocks[ i ].begin <= instruction.offset &&
						 blocks[ i ].end >= instruction.nextOffset ) {
						receiver = &blocks[ i ];
						break;
					}
				}
				// A literal AFFECT binds this track to the receiver, even when
				// its BSP entity is exported later than the calling script.
				idList<icarusRoffRequest_t> &requests = *( *runs )[ 0 ].motions;
				if ( receiver ? receiver->receiverParm || receiver->receiverVariable : !root ) {
					return false;
				}
				const char *alias = receiver ? receiver->name : "";
				if ( !path || instruction.flags || path[ 0 ] == '/' ||
					 strlen( path ) >= sizeof( icarusRoffRequest_t::path ) ||
					 strlen( alias ) >= sizeof( icarusRoffRequest_t::receiver ) ||
					 strspn( path, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_/-" ) !=
						 strlen( path ) ) {
					return false;
				}
				// Multiple runners can play the same track. Each playback is
				// independent, but the receiver only needs one clip binding.
				int slot = 0;
				for ( ; slot < requests.Num( ); ++slot ) {
					if ( !idStr::Icmp( requests[ slot ].receiver, alias ) &&
						 !idStr::Icmp( requests[ slot ].path, path ) ) {
						break;
					}
				}
				if ( slot == requests.Num( ) ) {
					if ( slot >= 64 ) {
						return false;
					}
					icarusRoffRequest_t &request = requests.Alloc( );
					request.ownerFunction[ 0 ]	 = '\0';
					idStr::Copynz( request.receiver, alias, sizeof( request.receiver ) );
					idStr::Copynz( request.path, path, sizeof( request.path ) );
				}
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( !owner || owner.jkxStartNamedRoff( \"%s\" ) <= 0 ) { return%s; }\n", path,
								 taskBody ? " 0" : "" );
			} else if ( group && clipIndex >= 0 ) {
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( !owner || owner.jkxStartRoff( %d ) <= 0 ) { return 0; }\n", clipIndex );
			} else if ( taskBody && clipIndex >= 0 ) {
				// Bodies with ungrouped operations keep their inline join.
				idStr::snPrintf(
					line, sizeof( line ),
					"\tfloat jkxMotion%d = owner.jkxStartRoff( %d );\n"
					"\tif ( jkxMotion%d <= 0 ) { return 0; }\n"
					"\tif ( jkxWaitVoice ) {\n"
					"\t\twhile ( !!owner && owner.jkxRoffStatus( jkxMotion%d ) > 0 ) { sys.waitFrame(); }\n"
					"\t\tif ( !owner || owner.jkxRoffStatus( jkxMotion%d ) < 0 ) { return 0; }\n"
					"\t}\n",
					instruction.offset, clipIndex, instruction.offset, instruction.offset, instruction.offset );
			} else {
				return false;
			}
		} else if ( arena && instruction.opcode == ID_CAMERA ) {
			if ( !FormatArenaCamera( script, instruction, line ) ) {
				return false;
			}
		} else if ( instruction.opcode == ID_CAMERA ) {
			if ( CameraCommand( script, instruction ) == EncodedIdentifier( TYPE_PATH ) ) {
				if ( !runs || !runs->Num( ) ||
					 !WriteCameraPath( script, instruction, ( *runs )[ 0 ], file, result, taskBody ) ) {
					return false;
				}
				continue;
			}
			if ( CameraCommand( script, instruction ) == EncodedIdentifier( TYPE_ENABLE ) ) {
				icarusInstruction_t fade;
				float				angle;
				int					after;
				const char		   *tag =
					instruction.memberCount == 1 ? ReadCameraBegin( script, offset, end, fade, angle, after ) : NULL;
				if ( tag != NULL ) {
					if ( !FormatCamera( script, fade, line, taskBody ) || !ScriptWrite( file, line, result ) ) {
						return false;
					}
					++result.instructions;
				} else {
					tag = instruction.memberCount == 1 ? ReadInstantCameraBegin( script, offset, end, after ) : NULL;
					if ( tag == NULL ) {
						if ( instruction.memberCount != 1 ) {
							return false;
						}
						tag	  = "";
						after = offset;
					} else {
						result.instructions += 2;
					}
					// Raven resets the cinematic FOV on CAMERA ENABLE.
					angle = 90.0f;
				}
				const int milliDegrees = int( angle * 1000.0f + 0.5f );
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( !sys.jkxCameraBegin( \"%s\", %d.%03d ) ) { return%s; }\n", tag,
								 milliDegrees / 1000, milliDegrees % 1000, taskBody ? " 0" : "" );
				offset = after;
			} else {
				const char		   *moveTag = InstantCameraTag( script, instruction, false );
				const char		   *panTag	= moveTag == NULL ? InstantCameraTag( script, instruction, true ) : NULL;
				icarusInstruction_t next;
				const char		   *first  = moveTag != NULL ? moveTag : panTag;
				const char		   *second = first != NULL && offset < end && script.ReadInstruction( offset, next )
												 ? InstantCameraTag( script, next, moveTag != NULL )
												 : NULL;
				if ( second != NULL && strcmp( first, second ) == 0 ) {
					idStr::snPrintf( line, sizeof( line ), "\tif ( !sys.jkxCameraCut( \"%s\" ) ) { return%s; }\n",
									 first, taskBody ? " 0" : "" );
					offset = next.nextOffset;
				} else if ( !FormatCamera( script, instruction, line, taskBody ) ) {
					return false;
				}
			}
		} else if ( instruction.opcode == ID_ROTATE ) {
			if ( !FormatLiteralMotion( script, instruction, line, taskBody, moveWait ) ) {
				icarusMember_t token;
				icarusMember_t tag;
				icarusMember_t kind;
				double		   seconds;
				if ( instruction.memberCount != 4 || !script.ReadMember( instruction, 0, token ) ||
					 token.type != ID_TAG || token.length != 4 ||
					 ReadU32( token.data ) != EncodedIdentifier( ID_TAG ) ||
					 !script.ReadMember( instruction, 1, tag ) || !ScriptText( tag.Text( ) ) || tag.length < 2 ||
					 tag.length > 64 || !script.ReadMember( instruction, 2, kind ) || kind.type != TK_FLOAT ||
					 kind.length != 4 || ReadU32( kind.data ) != EncodedIdentifier( TYPE_ANGLES ) ||
					 !WaitSeconds( script, instruction, 3, seconds ) ) {
					return false;
				}
				const int duration = int( seconds * 1000.0 + 0.5 );
				idStr::snPrintf(
					line, sizeof( line ),
					"\tentity rotationTag%d = sys.jkxOwnerTag( owner, \"%s\" );\n"
					"\tif ( !rotationTag%d ) { return%s; }\n"
					"\tif ( !owner.jkxRotateMover( rotationTag%d.getAngles() * 1000, %d.%03d ) ) { return%s; }\n%s",
					instruction.offset, tag.Text( ), instruction.offset, taskBody ? " 0" : "", instruction.offset,
					duration / 1000, duration % 1000, taskBody ? " 0" : "", moveWait );
			}
		} else if ( instruction.opcode == ID_MOVE &&
					( FormatLiteralMotion( script, instruction, line, taskBody, moveWait ) ||
					  ( !arena && FormatVectorMove( script, instruction, line, taskBody, moveWait ) ) ) ) {
			// The common writer emits the move below.
		} else if ( instruction.opcode == ID_MOVE ) {
			icarusMember_t tagToken;
			icarusMember_t lookup;
			double		   seconds		 = 0;
			const int	   parameter   = ReadMoveTagParameter( script, instruction );
			const int	   lookupIndex = parameter != 0 ? 4 : 2;
			const bool	   zeroAngles	 = ReadZeroMoveAngles( script, instruction );
			const char	  *duration		 = arena ? NULL : ReadTypedGet( script, instruction, TK_FLOAT, 9, 6 );
			const bool	   taggedAngles	 = !arena && ( instruction.memberCount == 7 || RegisterName( duration ) );
			const bool	   literalAngles = !arena && !zeroAngles && instruction.memberCount == 8;
			const int	   durationIndex = instruction.memberCount - 1;
			if ( ( instruction.memberCount != lookupIndex + ( zeroAngles || literalAngles ? 6 : 2 ) &&
				   !taggedAngles ) ||
				 ( arena && zeroAngles && parameter ) || !script.ReadMember( instruction, 0, tagToken ) ||
				 tagToken.type != ID_TAG || tagToken.length != 4 ||
				 ReadU32( tagToken.data ) != EncodedIdentifier( ID_TAG ) ||
				 !script.ReadMember( instruction, lookupIndex, lookup ) || lookup.type != TK_FLOAT ||
				 lookup.length != 4 || ReadU32( lookup.data ) != EncodedIdentifier( TYPE_ORIGIN ) ||
				 ( !duration && !WaitSeconds( script, instruction, durationIndex, seconds ) ) ) {
				return false;
			}
			const int milliseconds = int( seconds * 1000.0 + 0.5 );
			if ( literalAngles ) {
				// MOVE can take its destination from a tag while keeping the
				// author's explicit facing. Only the position is resolved at run time.
				const char *mode   = NULL;
				const char *origin = SpatialTag( script, instruction, 0, mode, 5 );
				float		angles[ 3 ];
				if ( !origin || !MotionVector( script, instruction, 3, 3600, angles ) ) {
					return false;
				}
				const int at	 = instruction.offset;
				const int length = idStr::snPrintf(
					line, sizeof( line ), "\tvector jkxFrom%d = owner.jkxGetScriptVector( \"%s\", \"O\", \"\" );\n", at,
					origin );
				if ( length <= 0 || length >= int( sizeof( line ) ) || !ScriptWrite( file, line, result ) ) {
					return false;
				}
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( jkxFrom%d_x > 131072 ) { return%s; }\n"
								 "\tif ( !owner.jkxLerpMover( jkxFrom%d, '%d %d %d', 1, %d.%03d ) ) { return%s; }\n%s",
								 at, taskBody ? " 0" : "", at, int( std::round( double( angles[ 0 ] ) * 1000 ) ),
								 int( std::round( double( angles[ 1 ] ) * 1000 ) ),
								 int( std::round( double( angles[ 2 ] ) * 1000 ) ), milliseconds / 1000,
								 milliseconds % 1000, taskBody ? " 0" : "", moveWait );
			} else if ( taggedAngles ) {
				const char *mode   = NULL;
				const char *origin = SpatialTag( script, instruction, 0, mode, duration ? 6 : 4 );
				const char *angles = SpatialTag( script, instruction, 3, mode, duration ? 3 : 1 );
				if ( !origin || !angles || *mode != 'A' ) {
					return false;
				}
				const int at = instruction.offset;
				const int length =
					idStr::snPrintf( line, sizeof( line ),
									 "\tvector jkxFrom%d = owner.jkxGetScriptVector( \"%s\", \"O\", \"\" );\n"
									 "\tvector jkxTurn%d = owner.jkxGetScriptVector( \"%s\", \"A\", \"\" );\n",
									 at, origin, at, angles );
				if ( length <= 0 || length >= int( sizeof( line ) ) || !ScriptWrite( file, line, result ) ) {
					return false;
				}
				char time[ 128 ];
				if ( duration ) {
					idStr::snPrintf( time, sizeof( time ), "owner.jkxGetFloatVar( \"%s\" ) * 0.001", duration );
				} else {
					idStr::snPrintf( time, sizeof( time ), "%d.%03d", milliseconds / 1000, milliseconds % 1000 );
				}
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( jkxFrom%d_x > 131072 || jkxTurn%d_x > 131072 ) { return%s; }\n"
								 "\tif ( !owner.jkxLerpMover( jkxFrom%d, jkxTurn%d * 1000, 1, %s ) ) { return%s; }\n%s",
								 at, at, taskBody ? " 0" : "", at, at, time, taskBody ? " 0" : "", moveWait );
			} else if ( parameter && zeroAngles ) {
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( !owner.jkxMoveToTagZeroAngles( owner.getKey( \"source_parm%d\" ), %d.%03d ) ) "
								 "{ return%s; }\n%s",
								 parameter, milliseconds / 1000, milliseconds % 1000, taskBody ? " 0" : "", moveWait );
			} else if ( parameter != 0 ) {
				// A Raven MOVE starts immediately. Only a joined native task
				// waits for completion here; standalone source WAIT is separate.
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( !owner.jkxMoveToTagParameter( %d, %d.%03d ) ) { return%s; }\n%s", parameter,
								 milliseconds / 1000, milliseconds % 1000, taskBody ? " 0" : "", moveWait );
			} else {
				icarusMember_t tag;
				if ( !script.ReadMember( instruction, 1, tag ) || !ScriptText( tag.Text( ) ) ||
					 tag.Text( )[ 0 ] == '\0' ) {
					return false;
				}
				idStr::snPrintf( line, sizeof( line ), "\tif ( !owner.%s( \"%s\", %d.%03d ) ) { return%s; }\n%s",
								 zeroAngles ? "jkxMoveToTagZeroAngles" : "jkxMoveToTag", tag.Text( ),
								 milliseconds / 1000, milliseconds % 1000, taskBody ? " 0" : "",
								 !taskBody && !script.AcademySource( ) ? "\tsys.waitFor( owner );\n" : moveWait );
			}
		} else if ( instruction.opcode == ID_WAIT ) {
			icarusMember_t name;
			if ( instruction.memberCount == 1 && script.ReadMember( instruction, 0, name ) && name.Text( ) != NULL ) {
				const scriptBlock_t *task =
					FindLocalTask( blocks, count, begin, icarusView_t::MAX_BYTES, name.Text( ) );
				if ( !task && !taskBody ) {
					task = PreviousMotionTask( script, blocks, count, begin, name.Text( ) );
				}
				if ( task == NULL ) {
					task = script.AcademySource( ) && !taskBody
							   ? InsertedNavGoal( script, blocks, count, begin, name.Text( ) )
							   : NULL;
				}
				if ( !WriteGroupLookup( name.Text( ), task, stem, script.AcademySource( ), taskBody, false, true, file,
										result ) ||
					 ( task && ( !WriteGroupWait( script, *task, stem, arena, taskBody, file, result ) ||
								 !ScriptWrite( file, "\t}\n", result ) ) ) ) {
					return false;
				}
				++result.instructions;
				continue;
			}
			const int waitSlot = ReadSourceWaitParm( script, instruction );
			const char *variable = ReadWaitGet( script, instruction, arena );
			double minimum;
			double maximum;
			if ( waitSlot != 0 ) {
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( !owner ) { return%s; }\n"
								 "\tif ( !owner.jkxWaitForParm( %d ) ) { return%s; }\n",
								 taskBody ? " 0" : "", waitSlot, taskBody ? " 0" : "" );
			} else if ( variable ) {
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( !owner ) { return%s; }\n"
								 "\tif ( !owner.jkxWaitForVariable( \"%s\" ) ) { return%s; }\n",
								 taskBody ? " 0" : "", variable, taskBody ? " 0" : "" );
			} else if ( instruction.memberCount == 1 && WaitMilliseconds( script, instruction, 0, minimum ) ) {
				idStr::snPrintf( line, sizeof( line ), "\tsys.jkxWaitMS( %.9f );\n", minimum );
			} else {
				icarusMember_t first;
				if ( instruction.memberCount != 3 || !script.ReadMember( instruction, 0, first ) ||
					 first.type != ID_RANDOM || !WaitMilliseconds( script, instruction, 1, minimum ) ||
					 !WaitMilliseconds( script, instruction, 2, maximum ) ) {
					return false;
				}
				idStr::snPrintf( line, sizeof( line ), "\tsys.jkxWaitMS( %.9f + sys.random( %.9f ) );\n", minimum,
								 maximum - minimum );
			}
			for ( char *at = line; *at != '\0'; ++at ) {
				if ( *at == ',' ) {
					*at = '.';
				}
			}
			if ( branch || taskBody ) {
				if ( !ScriptWrite( file, line, result ) ) {
					return false;
				}
				idStr::snPrintf( line, sizeof( line ), "\tif ( !owner ) { return%s; }\n", taskBody ? " 0" : "" );
			}
		} else if ( instruction.opcode == ID_SET || instruction.opcode == ID_DECLARE ||
					instruction.opcode == ID_FREE ) {
			icarusMember_t field;
			const char	  *fieldName =
				instruction.opcode == ID_SET && script.ReadMember( instruction, 0, field ) ? field.Text( ) : NULL;
			const bool navGoal = fieldName != NULL && AsciiEqual( fieldName, "set_navgoal" );
			if ( instruction.opcode == ID_SET && !fieldName ) {
				computedOperand_t arg;
				if ( !FormatComputedField( script, instruction, line, taskBody, arena, &arg ) ||
					 !ScriptWrite( file, line, result ) ||
					 !WriteComputedWorker( file, result, group, stem, instruction.offset, taskBody, arena, arg ) ||
					 !WriteComputedAssignment( file, result, group, stem, instruction.offset, taskBody, arena ) ) {
					return false;
				}
				++result.instructions;
				continue;
			} else if ( root && script.AcademySource( ) && fieldName &&
						AsciiEqual( fieldName, "set_collidable_roffs" ) ) {
				icarusMember_t value;
				if ( instruction.memberCount != 2 || !script.ReadMember( instruction, 1, value ) || !value.Text( ) ||
					 ( !AsciiEqual( value.Text( ), "true" ) && !AsciiEqual( value.Text( ), "false" ) ) ) {
					return false;
				}
				// Academy ships the instruction but Q3_Set has no handler for it.
				idStr::snPrintf( line, sizeof( line ), "\t// SET_COLLIDABLE_ROFFS has no Academy SP setter.\n" );
			} else if ( group && PlacementChannel( fieldName ) ) {
				const bool solid = PlacementChannel( fieldName ) == TASK_SOLID;
				char	   key[ 192 ];
				idStr::snPrintf( key, sizeof( key ), "script_%s_%s_%d", solid ? "solid" : "teleport", stem,
								 group->offset );
				if ( !( solid ? FormatBrushSet( script, instruction, fieldName, line, taskBody, key )
							  : FormatSpatialSet( script, instruction, fieldName, line, taskBody, key, arena ) ) ) {
					return false;
				}
			} else if ( navGoal && arena ) {
				idStr::snPrintf( line, sizeof( line ),
								 "\tsys.println( \"JKX_ICARUS_SERVER_UNSUPPORTED SET_NAVGOAL at %d\" );\n",
								 instruction.offset );
			} else if ( ( group && !arena && MovementTaskChannel( fieldName ) ) ||
						( arena && MovementTaskChannel( fieldName ) == TASK_FACING ) ) {
				if ( !WriteTaskOrder( script, instruction, fieldName, group, stem, arena, taskBody, file, result ) ) {
					return false;
				}
				++result.instructions;
				continue;
			} else if ( group && ( navGoal || AnimationTaskChannels( fieldName ) ) ) {
				const bool written =
					navGoal ? WriteTaskNavigation( script, instruction, *group, stem, file, result )
							: WriteTaskAnimation( script, instruction, fieldName, *group, stem, arena, file, result );
				if ( !written ) {
					return false;
				}
				++result.instructions;
				continue;
			} else if ( navGoal ) {
				const char *goal = ReadNavGoal( script, instruction );
				if ( goal != NULL ) {
					idStr::snPrintf( line, sizeof( line ),
									 "\tif ( !jkxIcarusWaitForNavGoal( owner, \"%s\" ) ) { return%s; }\n", goal,
									 taskBody ? " 0" : "" );
				} else if ( !FormatParameterNavGoal( script, instruction, line, taskBody ) ) {
					return false;
				}
			} else if ( !arena && script.AcademySource( ) && instruction.memberCount == 2 && fieldName &&
						AsciiEqual( fieldName, "set_vehicle" ) ) {
				// Q3_Set forwards the target to Use. It never forces a mount.
				icarusMember_t target;
				if ( !script.ReadMember( instruction, 1, target ) || !ScriptText( target.Text( ) ) ) {
					return false;
				}
				idStr::snPrintf( line, sizeof( line ), "\towner.useNamedTarget( \"%s\", \"SET_VEHICLE\" );\n",
								 target.Text( ) );
			} else if ( !arena && instruction.memberCount == 2 && fieldName &&
						AsciiEqual( fieldName, "set_music_state" ) ) {
				if ( !FormatMusicStateSet( script, instruction, line, taskBody ) ) {
					return false;
				}
			} else if ( !arena && script.AcademySource( ) && !taskBody && !root && fieldName &&
						AsciiEqual( fieldName, "set_weapon" ) &&
						ReadUnlitHilt( script, instruction.offset, end, offset ) ) {
				idStr::snPrintf( line, sizeof( line ),
								 "\tif ( !owner.jkxCinematicHandProp( 1, \"saber\" ) ) { return; }\n" );
				result.instructions += 2;
			} else if ( !arena && FormatTimedBodyAnimation( script, instruction, end, offset, line, taskBody ) ) {
				++result.instructions;
			} else if ( runs && runs->Num( ) && ( *runs )[ 0 ].modelCallbacks &&
						IsModelUseCallback( script, instruction ) &&
						!ClearHandler( script.LiteralDependency( instruction ) ) &&
						!BehaviorOrder( script.LiteralDependency( instruction ) ) ) {
				char path[ 512 ];
				if ( !CanonicalRunPath( script, instruction, path ) ) {
					return false;
				}
				const int target = FindRunBinding( *runs, path );
				if ( target < 0 ) {
					return false;
				}
				idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"function\", \"jk3::icarus_%s\" );\n",
								 ( *runs )[ target ].stem );
				if ( !ScriptWrite( file, line, result ) ||
					 !WriteBehaviorName( file, fieldName, script.LiteralDependency( instruction ), result ) ) {
					return false;
				}
				++result.instructions;
				continue;
			} else if ( !arena && ActivationNumber( fieldName ) && instruction.memberCount == 4 ) {
				if ( !FormatActorExpression( script, instruction, fieldName, line, taskBody, arena ) ) {
					return false;
				}
			} else if ( ActivationField( fieldName, arena ) ||
						( instruction.memberCount == 4 && jkx::BehaviorSetter( fieldName, arena ) ) ) {
				char		value[ 128 ] = { };
				const char *name		 = NULL;
				const char *prefix		 = "";
				if ( const char *getter = ActivationGetter( script, instruction, arena, true ) ) {
					// Mark the field, not the operand. A literal target may itself start with GET:.
					if ( DeferredField( fieldName ) || ActorBehaviorSlot( fieldName ) ) {
						idStr::snPrintf( value, sizeof( value ), "GET:%s", getter );
					} else {
						prefix = "GET:";
						idStr::Copynz( value, getter, sizeof( value ) );
					}
				} else if ( DeferredField( fieldName ) ) {
					icarusMember_t operand;
					if ( instruction.memberCount != 2 || !script.ReadMember( instruction, 1, operand ) ) {
						return false;
					}
					name = operand.Text( );
					if ( BehaviorOrder( name ) ) {
						idStr::Copynz( value, name, sizeof( value ) );
					} else if ( !ClearHandler( name ) ) {
						char path[ 512 ];
						if ( !runs || !CanonicalRunPath( script, instruction, path ) ) {
							return false;
						}
						const int target = FindRunBinding( *runs, path );
						if ( target < 0 ) {
							return false;
						}
						idStr::snPrintf( value, sizeof( value ), "%sicarus_%s", script.AcademySource( ) ? "jk3::" : "",
										 ( *runs )[ target ].stem );
					}
				} else if ( !ActivationOperand( script, instruction, fieldName, value ) ) {
					return false;
				}
				idStr::snPrintf(
					line, sizeof( line ),
					"\tif ( !owner ) { return%s; }\n\tif ( !owner.jkxSetScriptField( \"%s%s\", \"%s\" ) ) { "
					"return%s; }\n",
					taskBody ? " 0" : "", prefix, fieldName, value, taskBody ? " 0" : "" );
				if ( name ) {
					if ( !ScriptWrite( file, line, result ) || !WriteBehaviorName( file, fieldName, name, result ) ) {
						return false;
					}
					++result.instructions;
					continue;
				}
			} else if ( const char *slot = ActorBehaviorSlot( fieldName, arena ) ) {
				icarusMember_t operand;
				if ( instruction.memberCount != 2 || instruction.flags ||
					 !script.ReadMember( instruction, 1, operand ) ) {
					return false;
				}
				const char *value = operand.Text( );
				if ( ClearHandler( value ) || BehaviorOrder( value ) ) {
					idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"%s\", \"%s\" );\n", slot,
									 ClearHandler( value ) ? "" : value );
				} else {
					char path[ 512 ];
					if ( !runs || !CanonicalRunPath( script, instruction, path ) ) {
						return false;
					}
					const int target = FindRunBinding( *runs, path );
					if ( target < 0 ) {
						return false;
					}
					idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"%s\", \"%sicarus_%s\" );\n", slot,
									 script.AcademySource( ) ? "jk3::" : "", ( *runs )[ target ].stem );
				}
				if ( !ScriptWrite( file, line, result ) ||
					 !WriteBehaviorName( file, fieldName, AsciiEqual( value, "null" ) ? "" : value, result ) ) {
					return false;
				}
				++result.instructions;
				continue;
			} else if ( !FormatActorExpression( script, instruction, fieldName, line, taskBody, arena ) &&
						!FormatActorSet( script, instruction, fieldName, line, taskBody, arena ) &&
						!FormatSecurityKey( script, instruction, fieldName, line ) &&
						!FormatRailCenter( script, instruction, fieldName, line ) &&
						!FormatTriggerInactive( script, instruction, fieldName, line, taskBody ) &&
						!FormatCrystalProperty( script, instruction, fieldName, blocks, count, line, taskBody ) &&
						!FormatBrushSet( script, instruction, fieldName, line, taskBody ) &&
						!FormatCinematicHandProp( script, instruction, fieldName, line, taskBody ) &&
						!FormatObjective( script, instruction, fieldName, line, taskBody ) &&
						!FormatTaggedOrigin( script, instruction, fieldName, line, taskBody ) &&
						!FormatSpatialSet( script, instruction, fieldName, line, taskBody, NULL, arena ) &&
						!FormatNamedTarget( script, instruction, fieldName, line, taskBody, arena ) &&
						!FormatCameraGroupSet( script, instruction, fieldName, line, taskBody ) &&
						!FormatLoopSound( script, instruction, fieldName, line, taskBody, sound, context ) &&
						!FormatCinematicSkip( script, instruction, fieldName, line, taskBody ) &&
						!FormatVideo( script, instruction, fieldName, line, taskBody ) &&
						!FormatAnimation( script, instruction, line, taskBody, arena ) &&
						!FormatLiteralMoverZOffset( script, instruction, fieldName, line, taskBody ) &&
						!FormatRegisterCopy( script, instruction, line, taskBody, arena ) &&
						!FormatSourceParmSet( script, instruction, fieldName, line, taskBody ) &&
						!FormatRegisterWrite( script, instruction, line, taskBody ) ) {
				return false;
			}
			pendingMovie |= fieldName != NULL && AsciiEqual( fieldName, "set_video_play" );
		} else if ( instruction.opcode == ID_SOUND ) {
			icarusMember_t channel;
			icarusMember_t sample;
			if ( instruction.memberCount != 2 || !script.ReadMember( instruction, 0, channel ) ||
				 !script.ReadMember( instruction, 1, sample ) || channel.Text( ) == NULL || sample.Text( ) == NULL ) {
				return false;
			}
			const bool voice = IsVoiceChannel( channel.Text( ) );
			const bool				announcer	= AsciiEqual( channel.Text( ), "chan_announcer" );
			char	   path[ 128 ] = { };
			const icarusSoundMode_t mode		= arena		  ? ICARUS_SOUND_ARENA
												  : announcer ? ICARUS_SOUND_GLOBAL
															  : VoiceSoundMode( channel.Text( ) );
			// Both SP games replace the current voice with a silent sample during
			// cleanup. Keep real playback inside tasks which can wait for it.
			if ( !arena && !taskBody && voice &&
				 ( AsciiEqual( sample.Text( ), "sound/null.wav" ) ||
				   AsciiEqual( sample.Text( ), "sound/effects/null.wav" ) ) ) {
				if ( !ScriptWrite( file, "\towner.stopSound( 1, 0 );\n", result ) ) {
					return false;
				}
				++result.instructions;
				continue;
			}
			// Q3_PlaySound sends non-voice channels to G_Sound, except for
			// announcer broadcasts. They don't acquire a pending voice task.
			const bool effect =
				arena ? AsciiEqual( channel.Text( ), "chan_auto" ) : *channel.Text( ) && ScriptText( channel.Text( ) );
			if ( sound == NULL || ( !voice && !announcer && !effect ) ||
				 !sound( sample.Text( ), instruction.offset, mode, path, context ) || !ScriptText( path ) ) {
				return false;
			}
			if ( path[ 0 ] == '\0' ) {
				if ( arena ) {
					return false;
				}
				idStr::snPrintf( line, sizeof( line ), "\t// Missing retail %s cue at source byte %d.\n%s",
								 voice ? "voice" : "sound", instruction.offset,
								 voice && taskBody && !group ? "\tif ( !jkxWaitVoice ) { return 0; }\n" : "" );
			} else if ( voice || arena ) {
				// Raven's CTaskManager::Go advances immediately. A group join follows
				// the issued cue, never a later replacement on the same actor.
				char call[ 192 ];
				if ( arena ) {
					idStr::snPrintf( call, sizeof( call ), "owner.jkxArenaSound( \"%s\", \"%s\" )", path,
									 channel.Text( ) );
				} else {
					idStr::snPrintf( call, sizeof( call ), "owner.jkxVoice( \"%s\", %d )", path, int( mode ) );
				}
				if ( voice && group ) {
					idStr::snPrintf(
						line, sizeof( line ),
						"\tif ( %s ) { owner.setKey( \"script_voice_%s_%d\", owner.getKey( \"voiceTaskToken\" ) ); }\n",
						call, stem, group->offset );
				} else if ( voice && taskBody ) {
					idStr::snPrintf( line, sizeof( line ),
									 "\tfloat jkxCue%d = %s;\n\tif ( !jkxWaitVoice ) { return jkxCue%d; }\n\twhile ( "
									 "!!owner && owner.jkxVoicePlaying( jkxCue%d ) ) { sys.waitFrame(); }\n",
									 instruction.offset, call, instruction.offset, instruction.offset );
				} else {
					idStr::snPrintf( line, sizeof( line ), "\t%s;\n", call );
				}
			} else {
				idStr::snPrintf( line, sizeof( line ), "\towner.startSoundShader( \"%s\", 0 );\n", path );
			}
		} else if ( instruction.opcode == ID_SIGNAL || instruction.opcode == ID_WAITSIGNAL ) {
			icarusMember_t member;
			char		   signal[ 192 ];
			if ( !arena && instruction.memberCount == 3 ) {
				const char *name = ReadTypedGet( script, instruction, TK_STRING, 3 );
				if ( !RegisterName( name ) && !SourceParameterSlot( name ) ) {
					return false;
				}
				// CTaskManager::WaitSignal re-evaluates GET on every poll.
				idStr::snPrintf( signal, sizeof( signal ), "owner.jkxGetTextVar( \"%s\", %d )", name,
								 jkx::SCRIPT_TEXT_OPERAND );
			} else if ( instruction.memberCount != 1 || !script.ReadMember( instruction, 0, member ) ||
						!ScriptText( member.Text( ) ) || !member.Text( )[ 0 ] || strlen( member.Text( ) ) > 127 ) {
				return false;
			} else {
				idStr::snPrintf( signal, sizeof( signal ), "\"%s\"", member.Text( ) );
			}
			if ( instruction.opcode == ID_SIGNAL ) {
				idStr::snPrintf( line, sizeof( line ), "\towner.jkxScriptSignal( %s, 1 );\n", signal );
			} else {
				idStr::snPrintf( line, sizeof( line ),
								 "\twhile ( !!owner && !owner.jkxScriptSignal( %s, 0 ) ) { sys.waitFrame(); }\n"
								 "\tif ( !owner ) { return%s; }\n",
								 signal, taskBody ? " 0" : "" );
			}
		} else if ( instruction.opcode == ID_FLUSH ) {
			// CSequencer::Flush cuts the return link, not the commands still
			// queued in this sequence. A routed RUN has no native call frame,
			// so stop emitting at the end of that particular invocation.
			if ( instruction.flags || instruction.memberCount ) {
				return false;
			}
			detach = true;
			for ( int i = 0; boundaries && i < boundaries->Num( ); ++i ) {
				const flushBoundary_t &boundary = ( *boundaries )[ i ];
				if ( boundary.offset == instruction.offset ) {
					if ( boundary.end < offset || boundary.end > end ) {
						return false;
					}
					end		   = boundary.end;
					childFlush = true;
					break;
				}
			}
			idStr::snPrintf( line, sizeof( line ), "\tif ( !owner ) { return%s; }\n\towner.jkxFlushActor();\n",
							 taskBody ? " 0" : "" );
		} else if ( instruction.opcode == ID_RUN ) {
			char path[ 512 ];
			if ( runs == NULL || !CanonicalRunPath( script, instruction, path ) ) {
				return false;
			}
			const int target = FindRunBinding( *runs, path );
			if ( target < 0 || !( *runs )[ target ].complete ) {
				return false;
			}
			const runBinding_t &child = ( *runs )[ target ];
			idStr::snPrintf( line, sizeof( line ), "\tif ( !owner ) { return%s; }\n\ticarus_%s%s( owner );\n",
							 taskBody ? " 0" : "", child.routeDraws || child.routesTasks ? "routed_" : "", child.stem );
		} else if ( ( instruction.opcode == ID_USE ||
					  ( ( !arena || script.AcademySource( ) ) && instruction.opcode == ID_REMOVE ) ) &&
					instruction.memberCount == 3 ) {
			const int slot = ReadSourceParmGet( script, instruction, TK_STRING );
			// CTaskManager::Use and Remove resolve GET after any frame wait.
			const char *name = StringUseVariable( script, instruction );
			if ( !slot && !name ) {
				return false;
			}
			char expression[ 128 ];
			if ( slot ) {
				idStr::snPrintf( expression, sizeof( expression ), "owner.getKey( \"source_parm%d\" )", slot );
			} else {
				idStr::snPrintf( expression, sizeof( expression ), "owner.jkxGetTextVar( \"%s\", 1 )", name );
			}
			const int written = idStr::snPrintf(
				line, sizeof( line ), "\tif ( !owner ) { return%s; }\n\towner.%s( %s, \"%s:%d\" );\n",
				taskBody ? " 0" : "", instruction.opcode == ID_USE ? "useNamedTarget" : "removeNamedTarget", expression,
				stem, instruction.offset );
			if ( written <= 0 || written >= int( sizeof( line ) ) ) {
				return false;
			}
		} else if ( instruction.opcode == ID_PRINT || instruction.opcode == ID_USE || instruction.opcode == ID_KILL ||
					instruction.opcode == ID_REMOVE ) {
			icarusMember_t member;
			if ( instruction.memberCount != 1 || !script.ReadMember( instruction, 0, member ) ||
				 ( instruction.opcode != ID_PRINT && !ScriptText( member.Text( ) ) ) ) {
				return false;
			}
			if ( instruction.opcode != ID_PRINT ) {
				if ( instruction.opcode != ID_USE && member.Text( )[ 0 ] == '\0' ) {
					return false;
				}
				const char *event = instruction.opcode == ID_USE
										? "useNamedTarget"
										: ( instruction.opcode == ID_KILL ? "jkxKill" : "removeNamedTarget" );
				idStr::snPrintf( line, sizeof( line ), "\towner.%s( \"%s\", \"%s:%d\" );\n", event, member.Text( ),
								 stem, instruction.offset );
			} else if ( !FormatPrint( member.Text( ), line, arena ) ) {
				return false;
			}
		} else {
			return false;
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
		if ( instruction.opcode == ID_SET && !WriteBehaviorTask( script, instruction, group, stem, file, result ) ) {
			return false;
		}
		if ( instruction.opcode == ID_SET &&
			 ( arena || ( group && ( group->channels & ( TASK_FRAME | TASK_ANIM_FRAME ) ) ) ) ) {
			icarusMember_t field;
			const bool	   named = script.ReadMember( instruction, 0, field ) && field.Text( );
			if ( named && group && ( group->channels & TASK_ANIM_FRAME ) &&
				 AsciiEqual( field.Text( ), "set_animframe" ) ) {
				idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"script_animframe_%s_%d\", \"1\" );\n", stem,
								 group->offset );
				if ( !ScriptWrite( file, line, result ) ) {
					return false;
				}
			}
			// Only the reached ENDFRAME owns TID_ANIM_BOTH. Capturing at
			// DO return can steal a replacement issued during a later wait.
			if ( named && AsciiEqual( field.Text( ), "set_endframe" ) ) {
				if ( arena &&
					 !ScriptWrite( file, "\towner.jkxSetScriptActorValue( \"SET_ENDFRAME\", 0 );\n", result ) ) {
					return false;
				}
				if ( group ) {
					idStr::snPrintf( line, sizeof( line ),
									 "\towner.setKey( \"script_frame_%s_%d\", owner.getKey( \"%s\" ) );\n", stem,
									 group->offset, arena ? "anim_task_frame" : "anim_serial" );
					if ( !ScriptWrite( file, line, result ) ) {
						return false;
					}
				}
			}
		}
		if ( group && instruction.opcode == ID_PLAY ) {
			idStr::snPrintf( line, sizeof( line ),
							 "\towner.setKey( \"script_roff_%s_%d\", owner.getKey( \"roff_token\" ) );\n", stem,
							 group->offset );
			if ( !ScriptWrite( file, line, result ) ) {
				return false;
			}
		}
		if ( group && ( instruction.opcode == ID_MOVE || instruction.opcode == ID_ROTATE ) ) {
			const char *key = instruction.opcode == ID_MOVE ? "script_move_task" : "script_rotate_task";
			idStr::snPrintf( line, sizeof( line ), "\towner.setKey( \"%s\", \"%s_%d\" );\n", key, stem, group->offset );
			if ( !ScriptWrite( file, line, result ) ) {
				return false;
			}
		}
		++result.instructions;
	}
	// CheckLoop retains the sequence until the last iteration. An inner
	// RUN or IF instead detaches before the loop can take its back edge.
	// TASK_END pops the current group first. A zero result then unwinds
	// synchronous DO callers, including a DO nested inside another task.
	if ( detach && taskBody ) {
		return ScriptWrite( file, branch == ID_LOOP && !childFlush ? "}\n\treturn 0;\n" : "\treturn 0;\n}\n", result );
	}
	if ( detach && branch ) {
		return ScriptWrite( file, branch == ID_LOOP && !childFlush ? "}\n\treturn;\n" : "\treturn;\n}\n", result );
	}
	return ScriptWrite( file, taskBody && !branch ? "\treturn 1;\n}\n" : "}\n", result );
}
} // namespace

// Both SP Q3_SetOriginOffset implementations accept a brush as a mover.
// The ordinary translator still validates operands and duration. Keep the
// owner check separate so an actor-only command cannot reach a brush.
bool icarusView_t::BrushOwnerOperation( const icarusInstruction_t &op, bool &motion ) const {
	switch ( op.opcode ) {
		case ID_MOVE:
		case ID_ROTATE:
			motion = true;
			return true;
		case ID_SET: {
			icarusMember_t field, value;
			if ( !ReadMember( op, 0, field ) || !field.Text( ) ) {
				return false;
			}
			if ( AsciiEqual( field.Text( ), "set_z_offset" ) ) {
				motion = true;
				return true;
			}
			return AsciiEqual( field.Text( ), "set_invincible" ) ||
				   ( op.memberCount == 2 && AsciiEqual( field.Text( ), "set_usescript" ) &&
					 ReadMember( op, 1, value ) && value.Text( ) && AsciiEqual( value.Text( ), "null" ) );
		}
		case ID_CAMERA:
			return CameraCommand( *this, op ) == EncodedIdentifier( TYPE_SHAKE );
		case ID_USE:
		case ID_SOUND:
		case ID_WAIT:
		case ID_PRINT:
		case ID_KILL:
		case ID_REMOVE:
		case ID_EOF:
			return true;
		default:
			return false;
	}
}

const char *icarusView_t::LiteralAnimation( const icarusInstruction_t &instruction ) const {
	const char *play = NULL;
	return BodyClip( *this, instruction, play );
}

bool CanonicalIcarusPath( const char *value, char ( &out )[ 512 ] ) {
	if ( value == NULL || value[ 0 ] == '\0' ) {
		return false;
	}
	char normalized[ 512 ];
	int	 count = 0;
	int	 start = 0;
	while ( true ) {
		if ( count == int( sizeof( normalized ) ) ) {
			return false;
		}
		const char c = value[ count ];
		if ( c == '\0' || c == '/' || c == '\\' ) {
			normalized[ count ] = '\0';
			if ( !idGameDirPolicy::IsPortableSegment( normalized + start ) ) {
				return false;
			}
			if ( c == '\0' ) {
				break;
			}
			normalized[ count ] = '/';
			start				= count + 1;
		} else {
			normalized[ count ] = char( idGameDirPolicy::LowerASCII( static_cast<unsigned char>( c ) ) );
		}
		++count;
	}
	const char	*prefix		  = count >= 8 && memcmp( normalized, "scripts/", 8 ) == 0 ? "" : "scripts/";
	const char	*suffix		  = count >= 4 && strcmp( normalized + count - 4, ".ibi" ) == 0 ? "" : ".ibi";
	const size_t prefixLength = strlen( prefix );
	const size_t suffixLength = strlen( suffix );
	if ( prefixLength + count + suffixLength >= sizeof( out ) ) {
		return false;
	}
	memcpy( out, prefix, prefixLength );
	memcpy( out + prefixLength, normalized, count );
	memcpy( out + prefixLength + count, suffix, suffixLength + 1 );
	return true;
}

// These guarded events belong to the map script, not each RUN or actor callback.
bool WriteIcarusDeclarations( idFile *file, icarusTranslation_t &result ) {
	if ( !ScriptWrite(
			 file,
			 "#ifndef JKX_NATIVE_TASK_GROUPS\n#define JKX_NATIVE_TASK_GROUPS\n"
			 "scriptEvent entity jkxRouteAffect( string target, string source, entity keeper, string group );\n"
			 "scriptEvent void jkxTaskRoutes( string group );\n"
			 "scriptEvent void jkxBindTask( string name, string binding );\n"
			 "scriptEvent float jkxTaskBound( string name, string binding );\n"
			 "scriptEvent float jkxCallTask( string name, float join );\n"
			 "float jkxIcarusJoinGroup( entity owner, string name ) {\n"
			 "\tfloat status;\n"
			 "\twhile ( !!owner ) {\n"
			 "\t\tstatus = owner.jkxCallTask( name, 1 );\n"
			 "\t\tif ( status >= 0 ) { return status; }\n"
			 "\t\tsys.waitFrame();\n"
			 "\t}\n\treturn 0;\n}\n#endif\n",
			 result ) ||
		 !ScriptWrite( file, waitDeclaration, result ) ) {
		return false;
	}
	if ( !ScriptWrite(
			 file,
			 "#ifndef JKX_NATIVE_SIGNAL_EVENT\n#define JKX_NATIVE_SIGNAL_EVENT\n"
			 "scriptEvent float jkxScriptSignal( string name, float publish );\n#endif\n"
			 "#ifndef JKX_NATIVE_CAMERA_EVENTS\n#define JKX_NATIVE_CAMERA_EVENTS\n"
			 "scriptEvent float jkxGetCount();\n"
			 "scriptEvent void jkxDamageEntity( float amount );\n"
			 "scriptEvent void jkxFlushActor();\n"
			 "scriptEvent float jkxRegisterCinematicSkip( string sourceScript );\n"
			 "scriptEvent float jkxVideoPlay( string name );\n"
			 "scriptEvent float jkxVideoFade( string direction, float enabled );\n"
			 "scriptEvent float jkxVoice( string shader, float mode );\n"
			 "scriptEvent float jkxVoicePlaying( float token );\n"
			 "scriptEvent float jkxArenaSound( string shader, string channel );\n"
			 "scriptEvent void jkxArenaPrint( string text );\n"
			 "scriptEvent void jkxSetInterface( float enabled );\n"
			 "scriptEvent void jkxSetDisplayText( string field, string value );\n"
			 "scriptEvent void jkxFreeze( string name, float frozen );\n"
			 "scriptEvent void jkxTimeScale( float scale );\n"
			 "scriptEvent float jkxCameraPanTagDirection( string tag, vector direction, float seconds );\n"
			 "scriptEvent float jkxCameraPanDirection( vector destination, vector direction, float seconds );\n"
			 "scriptEvent float jkxCameraDistance( float distance, float initialLerp );\n"
			 "scriptEvent float jkxCameraRoll( float angle, float seconds );\n"
			 "scriptEvent float jkxCameraFollowTag( string tag );\n"
			 "scriptEvent float jkxCameraCut( string tag );\n"
			 "scriptEvent float jkxCameraBegin( string tag, float angle );\n"
			 "scriptEvent float jkxCameraVector( float pan, vector destination, float seconds );\n"
			 "scriptEvent float jkxCameraMove( string tag, float seconds );\n"
			 "scriptEvent float jkxCameraPan( string tag, float seconds );\n"
			 "scriptEvent float jkxCameraZoom( float angle, float seconds );\n"
			 "scriptEvent float jkxCameraSample( vector position, vector rotation, float interval, float cut, vector "
			 "lens, float duration, float accelerated );\n"
			 "scriptEvent float jkxCameraShake( float amplitude, float milliseconds );\n"
			 "scriptEvent float jkxCameraGroup( entity owner, string group );\n"
			 "scriptEvent float jkxCameraFollow( string group, float speed, float initialLerp );\n"
			 "scriptEvent float jkxCameraFollowOffset( float offset );\n"
			 "scriptEvent float jkxCameraTrack( string corner, float speed, float initialLerp );\n#endif\n"
			 "#ifndef JKX_NATIVE_LOOP_SOUND_EVENT\n#define JKX_NATIVE_LOOP_SOUND_EVENT\n"
			 "scriptEvent float jkxLoopSound( string sample );\n#endif\n"
			 "#ifndef JKX_NATIVE_USE_EVENT\n#define JKX_NATIVE_USE_EVENT\n"
			 "scriptEvent void useNamedTarget( string target, string source );\n#endif\n"
			 "#ifndef JKX_NATIVE_MOVER_EVENT\n#define JKX_NATIVE_MOVER_EVENT\n"
			 "scriptEvent float jkxMoveToTag( string tag, float seconds );\n"
			 "scriptEvent float jkxLerpMover( vector origin, vector milliDegrees, float useAngles, float seconds "
			 ");\nscriptEvent float jkxRotateMover( vector milliDegrees, float seconds );\n"
			 "scriptEvent float jkxSetMoverZOffset( float offset );\n"
			 "scriptEvent float jkxMoveToTagZeroAngles( string tag, float seconds );\n"
			 "scriptEvent float jkxMoveToTagParameter( float parameter, float seconds );\n"
			 "scriptEvent float jkxStartNamedRoff( string path );\nscriptEvent float jkxStartRoff( float clip );\n"
			 "scriptEvent float jkxRoffStatus( float token );\n"
			 "scriptEvent float jkxCrystalProperty( float property, float value );\n#endif\n"
			 "#ifndef JKX_NATIVE_CINEMATIC_HAND_PROP_EVENT\n#define JKX_NATIVE_CINEMATIC_HAND_PROP_EVENT\n"
			 "scriptEvent float jkxCinematicHandProp( float hand, string prop );\n#endif\n"
			 "#ifndef JKX_NATIVE_SCRIPT_FIELD_EVENT\n#define JKX_NATIVE_SCRIPT_FIELD_EVENT\n"
			 "scriptEvent float jkxSetScriptField( string field, string value );\n#endif\n"
			 "#ifndef JKX_NATIVE_REMOVE_EVENT\n#define JKX_NATIVE_REMOVE_EVENT\n"
			 "scriptEvent void removeNamedTarget( string target, string source );\n#endif\n"
			 "#ifndef JKX_NATIVE_KILL_EVENT\n#define JKX_NATIVE_KILL_EVENT\n"
			 "scriptEvent void jkxKill( string target, string source );\n"
			 "scriptEvent void jkxCleanDamagingEnts();\n#endif\n"
			 "#ifndef JKX_NATIVE_EXPRESSION_EVENTS\n#define JKX_NATIVE_EXPRESSION_EVENTS\n"
			 "scriptEvent float jkxIcarusFloat( float value );\n"
			 "scriptEvent float jkxSetScriptParm( float slot, string value );\n"
			 "scriptEvent float jkxTextVar( string name, float operation, string value );\n"
			 "scriptEvent float jkxTestTextVar( string name, float kind, string literal );\n"
			 "scriptEvent string jkxGetTextVar( string name, float kind );\n#endif\n"
			 "#ifndef JKX_NATIVE_FLOAT_VAR_EVENT\n#define JKX_NATIVE_FLOAT_VAR_EVENT\n"
			 "scriptEvent float jkxFloatVar( string name, float operation, float value );\n"
			 "scriptEvent float jkxGetFloatVar( string name );\n"
			 "scriptEvent float jkxWaitForParm( float slot );\n"
			 "scriptEvent float jkxTestFloatVar( string name, float comparison, float value );\n#endif\n"
			 "#ifndef JKX_NATIVE_LOCATION_EVENT\n#define JKX_NATIVE_LOCATION_EVENT\n"
			 "scriptEvent string jkxGetLocation();\n#endif\n"
			 "#ifndef JKX_NATIVE_MATCH_LOCATION\n#define JKX_NATIVE_MATCH_LOCATION\n"
			 "scriptEvent float jkxMatchLocation( string label );\n"
			 "float jkxIcarusLocationRequest( entity owner ) {\n"
			 " float request = owner.getFloatKey( \"location_request\" ) + 1;\n"
			 " if ( request > 16777215 ) { request = 1; }\n"
			 " owner.setKey( \"location_request\", request );\n return request;\n}\n"
			 "float jkxIcarusPollLocation( entity owner, string label, float request ) {\n"
			 " while ( !!owner ) {\n"
			 "  if ( owner.getFloatKey( \"location_request\" ) != request ) { return 1; }\n"
			 "  if ( owner.jkxMatchLocation( label ) == 1 ) { return 1; }\n"
			 "  sys.waitFrame();\n }\n return 0;\n}\n"
			 "float jkxIcarusWaitLocation( entity owner, string label ) {\n"
			 " if ( !owner ) { return 0; }\n"
			 " if ( owner.jkxMatchLocation( label ) == 1 ) { return 1; }\n"
			 " return jkxIcarusPollLocation( owner, label, jkxIcarusLocationRequest( owner ) );\n}\n#endif\n"
			 "#ifndef JKX_NATIVE_MATCH_ANIM_EVENT\n#define JKX_NATIVE_MATCH_ANIM_EVENT\n"
			 "scriptEvent float jkxMatchAnimBoth( string clip );\n#endif\n"
			 "#ifndef JKX_SECURITY_KEY\n#define JKX_SECURITY_KEY\n"
			 "scriptEvent void jkxSecurityKey( string message );\n#endif\n"
			 "#ifndef JKX_RAIL_CENTER\n#define JKX_RAIL_CENTER\n"
			 "scriptEvent void jkxRailCenter( string track, float locked );\n#endif\n"
			 "#ifndef JKX_NATIVE_TRIGGER_INACTIVE\n#define JKX_NATIVE_TRIGGER_INACTIVE\n"
			 "scriptEvent float jkxSetTriggerInactive( float inactive );\n#endif\n"
			 "#ifndef JKX_MOVER_LOCK\n#define JKX_MOVER_LOCK\nscriptEvent void lock( float state );\n#endif\n"
			 "#ifndef JKX_NATIVE_ACTOR_SET_EVENT\n#define JKX_NATIVE_ACTOR_SET_EVENT\n"
			 "scriptEvent float setNamedEnemy( string target );\n"
			 "scriptEvent float jkxSetActor( string field, float value );\n"
			 "scriptEvent float jkxFacingDone();\n"
			 "void jkxIcarusJoinFacing( entity owner, string token ) {\n"
			 " while ( !!owner && token != \"\" && token == owner.getKey( \"face_serial\" ) ) {\n"
			 "  if ( owner.jkxFacingDone() ) { return; }\n sys.waitFrame();\n }\n}\n"
			 "void jkxIcarusWaitFacing( entity owner ) {\n"
			 " if ( !!owner ) { jkxIcarusJoinFacing( owner, owner.getKey( \"face_serial\" ) ); }\n}\n"
			 "scriptEvent float setNamedLeader( string target );\n"
			 "scriptEvent float jkxGetArmor();\n#endif\n"
			 "#ifndef JKX_NATIVE_TELEPORT\n#define JKX_NATIVE_TELEPORT\n"
			 "scriptEvent vector jkxGetScriptVector( string x, string y, string z );\n"
			 "scriptEvent float jkxTryTeleport( vector dest );\n"
			 "float jkxIcarusClaimTeleport( entity owner ) {\n"
			 " float request = owner.getFloatKey( \"navgoal_serial\" ) + 1;\n"
			 " if ( request > 16777215 ) { request = 1; }\n"
			 " owner.setKey( \"navgoal_serial\", request );\n"
			 " owner.setKey( \"script_move_task\", \"\" );\n"
			 " owner.setKey( \"script_move_with_angles\", \"0\" );\n"
			 " owner.setKey( \"roff_assignment\", \"\" );\n"
			 " return request;\n}\n"
			 "float jkxIcarusTeleport( entity owner, vector dest ) {\n"
			 "\tfloat moved = owner.jkxTryTeleport( dest );\n"
			 "\tfloat request = 0;\n"
			 "\tif ( moved == 0 ) { request = jkxIcarusClaimTeleport( owner ); }\n"
			 "\twhile ( moved == 0 ) {\n"
			 "\t\tsys.wait( 0.1 );\n\t\tif ( !owner ) { return 0; }\n"
			 "\t\tif ( owner.getFloatKey( \"navgoal_serial\" ) != request ) { return 1; }\n"
			 "\t\tmoved = owner.jkxTryTeleport( dest );\n\t}\n"
			 "\treturn moved > 0;\n}\n#endif\n"
			 "#ifndef JKX_NATIVE_FIND_TAG\n#define JKX_NATIVE_FIND_TAG\n"
			 "scriptEvent entity jkxFindTag( string tag );\nscriptEvent entity jkxOwnerTag( entity owner, string tag "
			 ");\n#endif\n"
			 "#ifndef JKX_NATIVE_TAGGED_ORIGIN\n#define JKX_NATIVE_TAGGED_ORIGIN\n"
			 "scriptEvent float jkxCompareActorValues( string left, float comparison, string right );\n"
			 "scriptEvent float jkxSetScriptActorValue( string field, float value );\n"
			 "scriptEvent void jkxCopyScriptOrigin( string target );\n"
			 "scriptEvent void jkxSetScriptFullName( string value );\n"
			 "scriptEvent void jkxSetScriptAngles( vector angles );\n"
			 "scriptEvent void jkxSetScriptOrigin( vector origin );\n"
			 "scriptEvent void jkxSetSaberOrigin( vector origin );\n"
			 "void jkxIcarusSetAngles( entity owner, vector angles ) {\n"
			 "\towner.jkxSetScriptAngles( angles );\n}\n"
			 "float jkxIcarusTagAngles( entity owner, string tag ) {\n"
			 "\tentity marker = sys.jkxOwnerTag( owner, tag );\n"
			 "\tif ( !owner || !marker ) { return 0; }\n"
			 "\tjkxIcarusSetAngles( owner, marker.getAngles() );\n\treturn 1;\n}\n"
			 "float jkxIcarusSetTaggedSaberOrigin( entity owner, string tag ) {\n"
			 "\tentity marker = sys.jkxOwnerTag( owner, tag );\n"
			 "\tif ( !owner || !marker ) { return 0; }\n"
			 "\towner.jkxSetSaberOrigin( marker.getOrigin() );\n\treturn 1;\n}\n"
			 "float jkxIcarusSetTaggedOrigin( entity owner, string tag ) {\n"
			 "\tentity marker = sys.jkxOwnerTag( owner, tag );\n"
			 "\tif ( !owner || !marker ) {\n"
			 "\t\tsys.println( \"JKX_TAGGED_ORIGIN_INVALID: \" + tag );\n"
			 "\t\treturn 0;\n\t}\n"
			 "\towner.jkxSetScriptOrigin( marker.getOrigin() );\n"
			 "\treturn 1;\n}\n#endif\n"
			 "#ifndef JKX_NATIVE_ANIM_EVENT\n#define JKX_NATIVE_ANIM_EVENT\n"
			 "scriptEvent float playBodyAnim( string clip );\n"
			 "scriptEvent float jkxPlayUpperAnim( string clip );\n"
			 "scriptEvent float jkxPlayLowerAnim( string clip );\n"
			 "scriptEvent float jkxHoldAnim();\n"
			 "scriptEvent float jkxHoldUpperAnim();\n"
			 "scriptEvent float scriptedDone();\n"
			 "#endif\n"
			 "#ifndef JKX_NATIVE_LOOK_TARGET_EVENT\n#define JKX_NATIVE_LOOK_TARGET_EVENT\n"
			 "scriptEvent float jkxLookTarget( string target );\n"
			 "scriptEvent float jkxViewTarget( string target );\n"
			 "scriptEvent float jkxSetViewEntity( string target );\n"
			 "scriptEvent float jkxWatchTarget( string target );\n#endif\n"
			 "#ifndef JKX_NATIVE_OBJECTIVE_EVENT\n#define JKX_NATIVE_OBJECTIVE_EVENT\n"
			 "scriptEvent float jkxObjective( string id, float action );\n#endif\n"
			 "#ifndef JKX_NATIVE_SOLIDITY_EVENT\n#define JKX_NATIVE_SOLIDITY_EVENT\n"
			 "scriptEvent float jkxSetInvisible( float invisible );\n"
			 "scriptEvent float jkxTrySolid();\n#endif\n#ifndef JKX_NATIVE_RETRY_SOLID_EVENT\n#define "
			 "JKX_NATIVE_RETRY_SOLID_EVENT\nscriptEvent float jkxRetrySolid();\n#endif\n"
			 "#ifndef JKX_NATIVE_BRUSH_FRAME_EVENT\n#define JKX_NATIVE_BRUSH_FRAME_EVENT\n"
			 "scriptEvent float jkxSetBrushFrame( float setMode, float value );\n"
			 "scriptEvent float jkxMakeNonSolid();\n"
			 "scriptEvent float jkxSetBrushVisible( float value );\n#endif\n",
			 result ) ) {
		return false;
	}
	return true;
}

static bool WriteIcarusLinkedScript( const icarusView_t &script, const char *stem, idFile *file,
									 icarusTranslation_t &result, icarusSound_t sound, void *context,
									 const idList<runBinding_t> *runs, bool actorPatrol = false, int routeDraws = -1,
									 const idList<flushBoundary_t> *boundaries = NULL, runBinding_t *binding = NULL,
									 bool declarationsWritten = false ) {
	result = icarusTranslation_t( );
	if ( script.Error( ) != ICARUS_OK || stem == NULL || stem[ 0 ] == '\0' || strlen( stem ) > 80 ) {
		return false;
	}
	for ( const char *at = stem; *at != '\0'; ++at ) {
		if ( !( ( *at >= 'a' && *at <= 'z' ) || ( *at >= 'A' && *at <= 'Z' ) || ( *at >= '0' && *at <= '9' ) ||
				*at == '_' ) ) {
			return false;
		}
	}
	scriptBlock_t blocks[ MAX_SCRIPT_BLOCKS ];
	int			  count		 = 0;
	int			  end		 = 0;
	bool		  hasNavGoal = false;
	const bool	  arena		 = runs && runs->Num( ) && ( *runs )[ 0 ].arenaUse;
	bool		  dissolve	 = false;
	if ( !CollectScriptBlocks( script, blocks, count, end, hasNavGoal, result, actorPatrol, arena,
							   arena ? NULL : &dissolve ) ) {
		// Outcast CSequencer::ParseAffect rejects a numeric receiver before
		// routing its body. The unmatched block end returns before Prime.
		// Preserve the diagnostic and the caller's activation, never issue
		// the enclosed orders on the caller or coerce a number to a name.
		icarusInstruction_t first;
		if ( !arena && !script.AcademySource( ) && result.offset == icarusView_t::FIRST_INSTRUCTION &&
			 script.ReadInstruction( result.offset, first ) && first.opcode == ID_AFFECT && !first.flags &&
			 ReadSourceParmGet( script, first, TK_FLOAT, 4 ) ) {
			char rejected[ 384 ];
			idStr::snPrintf( rejected, sizeof( rejected ),
							 "void icarus_%s( entity owner ) { sys.warning( \"ICARUS AFFECT expected a string "
							 "receiver, got FLOAT\" ); }\n",
							 stem );
			return ScriptWrite( file, rejected, result );
		}
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		scriptBlock_t &block = blocks[ i ];
		if ( block.opcode == ID_TASK ) {
			block.channels = TaskChannels( script, block, blocks, count );
			if ( block.channels < 0 ) {
				result.offset = block.offset;
				result.opcode = block.opcode;
				return false;
			}
			// A nonzero hold replaces the previous animation task immediately.
			// Track even a lone BOTH by its two assignments so a later WAIT
			// cannot follow the replacement pose or freeze it again.
			block.receiverGroup = block.channels && !MotionTaskChannel( script, block );
		}
	}
	for ( int i = 0; i < count; ++i ) {
		if ( blocks[ i ].opcode == ID_TASK && !ResolveTaskCalls( script, blocks, count, blocks[ i ], result, 0 ) ) {
			return false;
		}
	}
	char line[ 384 ];
	if ( !declarationsWritten && !WriteIcarusDeclarations( file, result ) ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		if ( !blocks[ i ].receiverGroup || !( blocks[ i ].channels & ( TASK_SOLID | TASK_TELEPORT ) ) ) {
			continue;
		}
		// MoveOwner and SolidifyOwner are separate deferred assignments. Attempt
		// placement during SET and retain only the blocked retry for a later WAIT.
		if ( !ScriptWrite(
				 file,
				 "#ifndef JKX_TASK_PLACEMENT\n#define JKX_TASK_PLACEMENT\n"
				 "void jkxIcarusRetryPlacement( entity owner, string slot, float request, float solid, vector dest ) "
				 "{\n"
				 " float status = 0;\n"
				 " while ( status == 0 ) {\n"
				 "  sys.wait( 0.1 );\n"
				 "  if ( !owner || owner.getFloatKey( slot ) != request ) { return; }\n"
				 "  if ( solid ) { status = owner.jkxRetrySolid(); } else { status = owner.jkxTryTeleport( dest ); }\n"
				 " }\n}\n"
				 "float jkxIcarusPlace( entity owner, string key, float solid, vector dest ) {\n"
				 " float status; float request; float worker; string slot;\n"
				 " if ( !owner ) { return 0; }\n"
				 " if ( solid ) { slot = \"solid_request\"; status = owner.jkxTrySolid(); }\n"
				 " else { slot = \"navgoal_serial\"; status = owner.jkxTryTeleport( dest ); }\n"
				 " if ( status != 0 ) { return status > 0; }\n"
				 " if ( solid ) {\n"
				 "  request = owner.getFloatKey( slot ) + 1;\n"
				 "  if ( request > 16777215 ) { request = 1; }\n"
				 "  owner.setKey( slot, request );\n"
				 " } else { request = jkxIcarusClaimTeleport( owner ); }\n"
				 " worker = thread jkxIcarusRetryPlacement( owner, slot, request, solid, dest );\n"
				 " owner.setKey( key, worker );\n return 1;\n}\n#endif\n",
				 result ) ) {
			return false;
		}
		break;
	}
	if ( arena ) {
		if ( !ScriptWrite(
				 file,
				 "#ifndef JKX_ARENA_FACING\n#define JKX_ARENA_FACING\n"
				 // Raven's server stubs still take the mover's angle task without issuing a turn.
				 "void jkxIcarusArenaFacing( entity owner ) {\n"
				 " float request = owner.getFloatKey( \"face_serial\" ) + 1;\n"
				 " if ( request > 16777215 ) { request = 1; }\n"
				 " owner.setKey( \"face_serial\", request );\n owner.setKey( \"face_pending\", request );\n"
				 " owner.setKey( \"script_rotate_task\", \"\" );\n"
				 " if ( owner.getFloatKey( \"script_move_with_angles\" ) ) {\n"
				 "  owner.setKey( \"script_move_task\", \"\" );\n owner.setKey( \"script_move_with_angles\", \"0\" "
				 ");\n "
				 "}\n}\n"
				 "void jkxIcarusJoinArenaFacing( entity owner, string token ) {\n"
				 " while ( !!owner && token != \"\" && token == owner.getKey( \"face_pending\" ) ) { sys.waitFrame(); "
				 "}\n}\n"
				 "#endif\n",
				 result ) ) {
			return false;
		}
	} else {
		for ( int i = 0; i < count; ++i ) {
			if ( blocks[ i ].receiverGroup && ( blocks[ i ].channels & TASK_LOCATION ) ) {
				if ( !ScriptWrite( file,
								   "#ifndef JKX_LOCATION_WORKER\n#define JKX_LOCATION_WORKER\n"
								   "float jkxIcarusStartLocation( entity owner, string label ) {\n"
								   " float request = jkxIcarusLocationRequest( owner );\n"
								   " float worker = thread jkxIcarusPollLocation( owner, label, request );\n"
								   " return worker;\n}\n"
								   "#endif\n",
								   result ) ) {
					return false;
				}
				break;
			}
		}
	}
	if ( !ScriptWrite( file,
					   "#ifndef JKX_NATIVE_CAPTURE_GOAL\n#define JKX_NATIVE_CAPTURE_GOAL\n"
					   "scriptEvent float setCaptureGoal( string target );\n"
					   "float setActorCaptureGoal( entity actor, string target ) {\n"
					   "\treturn actor.setCaptureGoal( target );\n}\n#endif\n",
					   result ) ) {
		return false;
	}
	if ( HasMusicStateCondition( script ) &&
		 !ScriptWrite(
			 file,
			 "#ifndef JKX_NATIVE_MUSIC_STATE\n#define JKX_NATIVE_MUSIC_STATE\n"
			 "string jkxIcarusMusicState( entity score ) {\n"
			 "\tstring requested = score.getKey( \"music_request\" );\n"
			 "\tif ( requested == \"DM_EXPLORE\" || requested == \"dm_explore\" ) { return \"DM_EXPLORE\"; }\n"
			 "\tif ( requested == \"DM_ACTION\" || requested == \"dm_action\" ) { return \"DM_ACTION\"; }\n"
			 "\tif ( requested == \"DM_SILENCE\" || requested == \"dm_silence\" ) { return \"DM_SILENCE\"; }\n"
			 "\tif ( requested == \"DM_BOSS\" || requested == \"dm_boss\" ) { return \"DM_BOSS\"; }\n"
			 "\tif ( requested == \"DM_DEATH\" || requested == \"dm_death\" ) { return \"DM_DEATH\"; }\n"
			 "\tstring state = score.getKey( \"music_state\" );\n"
			 "\tif ( state == \"action\" ) { return \"DM_ACTION\"; }\n"
			 "\tif ( state == \"silence\" ) { return \"DM_SILENCE\"; }\n"
			 "\tif ( state == \"death\" || state == \"dead_silence\" ) { return \"DM_DEATH\"; }\n"
			 "\treturn \"DM_EXPLORE\";\n}\n#endif\n",
			 result ) ) {
		return false;
	}
	bool hasAffect = false;
	bool hasInsert = false;
	bool hasPresentationInsert = false;
	for ( int i = 0; i < count; ++i ) {
		hasAffect |= blocks[ i ].opcode == ID_AFFECT && !blocks[ i ].insertLoopClear;
		hasInsert |= blocks[ i ].insertLoopClear;
		hasPresentationInsert |= blocks[ i ].insertPresentation;
	}
	if ( hasAffect &&
		 !ScriptWrite( file,
					   "#ifndef JKX_NATIVE_AFFECT_EVENT\n#define JKX_NATIVE_AFFECT_EVENT\n"
					   "scriptEvent void jkxAffect( string target, string callback, string source );\n#endif\n",
					   result ) ) {
		return false;
	}
	if ( hasPresentationInsert &&
		 !ScriptWrite( file,
					   "#ifndef JKX_NATIVE_INSERT_AFFECT_EVENT\n#define JKX_NATIVE_INSERT_AFFECT_EVENT\n"
					   "scriptEvent void jkxInsertAffect( string target, string callback, string source );\n#endif\n",
					   result ) ) {
		return false;
	}
	if ( hasInsert &&
		 !ScriptWrite( file,
					   "#ifndef JKX_NATIVE_INSERT_LOOP_CLEAR_EVENT\n#define JKX_NATIVE_INSERT_LOOP_CLEAR_EVENT\n"
					   "scriptEvent float jkxInsertLoopClear( string target, string source );\n#endif\n",
					   result ) ) {
		return false;
	}
	if ( hasNavGoal &&
		 !ScriptWrite(
			 file,
			 "#ifndef JKX_NATIVE_NAVGOAL_EVENT\n#define JKX_NATIVE_NAVGOAL_EVENT\n"
			 "scriptEvent float jkxStartNavGoal( string goal );\n"
			 "scriptEvent float jkxNavGoalStatus( string goal );\n"
			 "float jkxIcarusJoinNavGoal( entity owner, string goal, float status, string groupKey ) {\n"
			 "\tif ( !owner ) { return 0; }\n"
			 "\tstring serial = owner.getKey( \"navgoal_serial\" );\n"
			 "\tif ( groupKey != \"\" && ( serial == \"\" || owner.getKey( groupKey ) != serial ) ) { return 1; }\n"
			 "\twhile ( status == 0 ) {\n"
			 "\t\tsys.waitFrame();\n"
			 "\t\tif ( !owner ) { return 0; }\n"
			 "\t\tif ( owner.getKey( \"navgoal_serial\" ) != serial ) { return 1; }\n"
			 "\t\tif ( groupKey != \"\" && owner.getKey( groupKey ) != serial ) { return 1; }\n"
			 "\t\tstatus = owner.jkxNavGoalStatus( goal );\n"
			 "\t}\n"
			 "\tif ( status > 0 && groupKey != \"\" ) { owner.setKey( groupKey, \"\" ); }\n"
			 "\treturn status > 0;\n}\n"
			 "float jkxIcarusWaitForNavGoal( entity owner, string goal ) {\n"
			 "\tif ( !owner ) { return 0; }\n"
			 "\tfloat status = owner.jkxStartNavGoal( goal );\n"
			 "\treturn jkxIcarusJoinNavGoal( owner, goal, status, \"\" );\n"
			 "}\n#endif\n",
			 result ) ) {
		return false;
	}
	if ( script.AcademySource( ) && !ScriptWrite( file, "namespace jk3 {\n", result ) ) {
		return false;
	}
	bool routesTasks = false;
	if ( !WriteTaskRoute( script, stem, file, result, blocks, count, end, runs, routesTasks ) ) {
		return false;
	}
	if ( binding ) {
		binding->routesTasks = routesTasks;
	}
	// Later AFFECT blocks are emitted first. Declare independent mover
	// tasks before those callers, preserving statement order inside each body.
	for ( int i = 0; i < count; ++i ) {
		const scriptBlock_t &block = blocks[ i ];
		if ( block.calledByTask || ( block.opcode == ID_TASK && block.parentBegin != icarusView_t::FIRST_INSTRUCTION &&
									 ( block.receiverGroup || MotionTaskChannel( script, block ) ) ) ) {
			idStr::snPrintf( line, sizeof( line ), "float icarus_%s_task_%d( entity owner, float jkxWaitVoice );\n",
							 stem, block.offset );
			if ( !ScriptWrite( file, line, result ) ) {
				return false;
			}
		}
	}
	for ( int i = count - 1; i >= 0; --i ) {
		const scriptBlock_t &block = blocks[ i ];
		if ( block.opcode == ID_IF || block.opcode == ID_ELSE || block.opcode == ID_LOOP || block.insertLoopClear ) {
			continue;
		}
		const bool task = block.opcode == ID_TASK;
		idStr::snPrintf( line, sizeof( line ), "%s icarus_%s_%s_%d( entity owner%s ) {\n", task ? "float" : "void",
						 stem, task ? "task" : "affect", block.offset, task ? ", float jkxWaitVoice" : "" );
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
		if ( task && block.retainsRoutes ) {
			idStr::snPrintf( line, sizeof( line ),
							 "\tif ( !owner ) { return 0; }\n\towner.jkxTaskRoutes( \"%s_%d\" );\n", stem,
							 block.offset );
			if ( !ScriptWrite( file, line, result ) ) {
				return false;
			}
		}
		if ( ( block.receiverGroup && ( !ScriptWrite( file, "\tif ( !owner ) { return 0; }\n", result ) ||
										!WriteTaskChannels( block, stem, true, arena, task, file, result ) ) ) ||
			 !WriteIcarusBody( script, stem, file, result, sound, context, blocks, count, block.begin, block.end, false,
							   task, runs, boundaries, 0, false, block.receiverGroup ? &block : NULL ) ) {
			return false;
		}
	}
	// ParseLoop samples during routing, even under an untaken IF. CheckLoop
	// replaces that count on every entry. The linker already counted these
	// draws recursively, including repeated calls to the same RUN target.
	const bool routed = routeDraws > 0 || ( routesTasks && binding && binding != &( *runs )[ 0 ] );
	if ( routeDraws < 0 ) {
		routeDraws = 0;
		for ( int i = 0; i < count; ++i ) {
			if ( blocks[ i ].opcode != ID_LOOP ) {
				continue;
			}
			icarusInstruction_t loop;
			if ( !script.ReadInstruction( blocks[ i ].offset, loop ) ) {
				return false;
			}
			if ( loop.memberCount == 3 ) {
				++routeDraws;
			}
		}
	}
	// RUN calls the routed body directly. A deferred callback to this file
	// enters through its public name and gets a fresh route.
	if ( routed ) {
		idStr::snPrintf( line, sizeof( line ), "void icarus_routed_%s( entity owner ) {\n", stem );
		if ( !ScriptWrite( file, line, result ) ||
			 ( dissolve &&
			   !ScriptWrite( file, "\towner.jkxSetScriptField( \"SET_END_SCREENDISSOLVE\", \"arm\" );\n", result ) ) ||
			 !WriteIcarusBody( script, stem, file, result, sound, context, blocks, count,
							   icarusView_t::FIRST_INSTRUCTION, end, true, false, runs, boundaries, 0, actorPatrol ) ) {
			return false;
		}
	}
	idStr::snPrintf( line, sizeof( line ), "void icarus_%s( entity owner ) {\n", stem );
	if ( !ScriptWrite( file, line, result ) ||
		 ( dissolve && !routed &&
		   !ScriptWrite( file, "\towner.jkxSetScriptField( \"SET_END_SCREENDISSOLVE\", \"arm\" );\n", result ) ) ) {
		return false;
	}
	for ( int i = 0; i < routeDraws; ++i ) {
		if ( !ScriptWrite( file, "\tsys.random( 1 );\n", result ) ) {
			return false;
		}
	}
	if ( routesTasks ) {
		idStr::snPrintf( line, sizeof( line ), "\ticarus_register_%s( owner, owner, \"\" );\n", stem );
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	}
	if ( routed ) {
		idStr::snPrintf( line, sizeof( line ), "\ticarus_routed_%s( owner );\n}\n", stem );
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
	} else if ( !WriteIcarusBody( script, stem, file, result, sound, context, blocks, count,
								  icarusView_t::FIRST_INSTRUCTION, end, true, false, runs, boundaries, 0,
								  actorPatrol ) ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		if ( blocks[ i ].opcode == ID_TASK && !WriteGroupFunctions( script, blocks[ i ], stem, arena, file, result ) ) {
			return false;
		}
	}
	return !script.AcademySource( ) || ScriptWrite( file, "}\n", result );
}

// Arena callbacks run on their own authoritative receiver. Campaign task,
// actor and AFFECT events do not have an instance-safe multiplayer owner.
// Check the entire program before the common translator writes any output.
bool ArenaUseScript( const icarusView_t &script, icarusTranslation_t &failure ) {
	failure = icarusTranslation_t( );
	if ( !script.AcademySource( ) || script.Error( ) != ICARUS_OK || !script.Count( ) ) {
		return false;
	}
	bool checkLoops = false;
	int offset = icarusView_t::FIRST_INSTRUCTION;
	for ( int i = 0; i < script.Count( ); ++i ) {
		icarusInstruction_t op;
		if ( !script.ReadInstruction( offset, op ) ) {
			return false;
		}
		icarusMember_t first;
		bool		   supported = op.opcode == ID_EOF && !op.memberCount && i == script.Count( ) - 1;
		if ( op.opcode == ID_PRINT && op.memberCount == 1 && script.ReadMember( op, 0, first ) ) {
			char line[ 384 ];
			supported = FormatPrint( first.Text( ), line, true );
		} else if ( op.opcode == ID_SOUND && op.memberCount == 2 && script.ReadMember( op, 0, first ) ) {
			icarusMember_t sample;
			supported = ScriptText( first.Text( ) ) && *first.Text( ) && script.ReadMember( op, 1, sample ) &&
						ScriptText( sample.Text( ) ) && *sample.Text( );
		} else if ( op.opcode == ID_SET && script.ReadMember( op, 0, first ) && first.type == ID_GET ) {
			char line[ 384 ];
			supported = FormatComputedField( script, op, line, false, true );
		} else if ( ActivationGetter( script, op, true, true ) || LoopSoundGetter( script, op ) ) {
			supported = true;
		} else if ( op.opcode == ID_SET && op.memberCount == 4 && script.ReadMember( op, 0, first ) && first.Text( ) &&
					AnimationMethod( first.Text( ) ) ) {
			const char *play = NULL;
			supported		 = AnimationParameter( script, op, play ) != 0;
		} else if ( op.opcode == ID_SET && op.memberCount == 4 && script.ReadMember( op, 0, first ) && first.Text( ) &&
					( jkx::ImmediateScriptField( first.Text( ), true, true ) != jkx::immediateSet_t::Unsupported ||
					  ActorNumberField( first.Text( ) ) || AsciiEqual( first.Text( ), "set_origin" ) ||
					  AsciiEqual( first.Text( ), "set_angles" ) || AsciiEqual( first.Text( ), "set_copy_origin" ) ) ) {
			char line[ 384 ];
			supported = FormatActorExpression( script, op, first.Text( ), line, false, true );
		} else if ( op.opcode == ID_SET && ( ReadNavGoal( script, op ) || ReadNavGoalParameter( script, op ) ) ) {
			supported = true;
		} else if ( op.opcode == ID_SET && script.ReadMember( op, 0, first ) && first.Text( ) &&
					( AsciiEqual( first.Text( ), "set_origin" ) || AsciiEqual( first.Text( ), "set_teleport_dest" ) ||
					  AsciiEqual( first.Text( ), "set_angles" ) ) ) {
			char line[ 384 ];
			supported = ( op.memberCount >= 5 || op.memberCount == 2 ||
						  ( op.memberCount == 4 && AsciiEqual( first.Text( ), "set_teleport_dest" ) ) ) &&
						FormatSpatialSet( script, op, first.Text( ), line, false, NULL, true );
		} else if ( op.opcode == ID_SET && op.memberCount == 2 && script.ReadMember( op, 0, first ) ) {
			const char	  *field = first.Text( );
			icarusMember_t value;
			// LOCKED/UNLOCKED also use SET_INACTIVE, but require a door owner.
			supported = field &&
						( AsciiEqual( field, "set_player_usable" ) || AsciiEqual( field, "set_func_usable_visible" ) ||
						  AsciiEqual( field, "set_inactive" ) ) &&
						script.ReadMember( op, 1, value ) && value.Text( ) &&
						( AsciiEqual( value.Text( ), "true" ) || AsciiEqual( value.Text( ), "false" ) );
			if ( field && AsciiEqual( field, "set_z_offset" ) ) {
				char line[ 384 ];
				supported = FormatLiteralMoverZOffset( script, op, field, line, false );
			} else if ( jkx::BehaviorSetter( field, true ) ) {
				supported = script.ReadMember( op, 1, value ) &&
							( BehaviorOrder( value.Text( ) ) || ActorCallbackKey( script, op ) != NULL ||
							  ClearHandler( value.Text( ) ) );
			} else if ( field && ( AsciiEqual( field, "set_solid" ) || AsciiEqual( field, "set_invisible" ) ) ) {
				char line[ 384 ];
				supported = FormatBrushSet( script, op, field, line, false );
			} else if ( field && ( AsciiEqual( field, "set_anim_both" ) || AsciiEqual( field, "set_anim_upper" ) ||
								   AsciiEqual( field, "set_anim_lower" ) ) ) {
				char line[ 384 ];
				supported = FormatAnimation( script, op, line, false );
			} else if ( field && AsciiEqual( field, "set_loopsound" ) ) {
				supported = script.ReadMember( op, 1, value ) && ScriptText( value.Text( ) ) && *value.Text( );
			} else if ( field && AsciiEqual( field, "set_capture" ) ) {
				char line[ 384 ];
				supported = FormatNamedTarget( script, op, field, line, false, true );
			} else if ( field && AsciiEqual( field, "set_navgoal" ) ) {
				// The shipped server acknowledges this setter without assigning a goal.
				supported = ReadNavGoal( script, op ) != NULL;
			} else if ( ServerActorField( field ) ) {
				char line[ 384 ];
				supported = FormatActorSet( script, op, field, line, false, true );
			} else if ( ActivationField( field, true ) ) {
				char literal[ 128 ];
				supported = ActivationOperand( script, op, field, literal );
			}
		} else if ( op.opcode == ID_CAMERA ) {
			char line[ 384 ];
			supported = FormatArenaCamera( script, op, line );
		} else if ( op.opcode == ID_PLAY ) {
			supported = ArenaRoffName( script, op ) != NULL;
		} else if ( op.opcode == ID_MOVE || op.opcode == ID_ROTATE ) {
			// The body writer checks the literal, tag and parameter encodings.
			supported = op.memberCount >= 4 && op.memberCount <= 9;
		} else if ( op.opcode == ID_AFFECT ) {
			scriptBlock_t receiver = { };
			supported			   = ReadAffect( script, op, receiver, true );
		} else if ( op.opcode == ID_WAIT ) {
			double minimum;
			double maximum;
			supported = ( op.memberCount == 1 && WaitMilliseconds( script, op, 0, minimum ) ) ||
						ReadSourceWaitParm( script, op ) != 0 || ReadWaitGet( script, op, true ) ||
						( op.memberCount == 1 && script.ReadMember( op, 0, first ) && ScriptText( first.Text( ) ) ) ||
						( op.memberCount == 3 && script.ReadMember( op, 0, first ) && first.type == ID_RANDOM &&
						  WaitMilliseconds( script, op, 1, minimum ) && WaitMilliseconds( script, op, 2, maximum ) );
		} else if ( op.opcode == ID_TASK || op.opcode == ID_DO || op.opcode == ID_SIGNAL ||
					op.opcode == ID_WAITSIGNAL ) {
			supported = op.memberCount == 1 && script.ReadMember( op, 0, first ) && ScriptText( first.Text( ) );
		} else if ( op.opcode == ID_FLUSH ) {
			supported = !op.memberCount;
		} else if ( op.opcode == ID_RUN ) {
			char path[ 512 ];
			supported = CanonicalRunPath( script, op, path );
		} else if ( op.opcode == ID_KILL || op.opcode == ID_REMOVE ) {
			supported = op.memberCount == 1 && script.ReadMember( op, 0, first ) && ScriptText( first.Text( ) ) &&
						*first.Text( );
			if ( script.AcademySource( ) && op.opcode == ID_REMOVE && op.memberCount == 3 ) {
				supported = ReadSourceParmGet( script, op, TK_STRING ) != 0 || StringUseVariable( script, op ) != NULL;
			}
		} else if ( op.opcode == ID_USE ) {
			supported = ( op.memberCount == 1 && script.ReadMember( op, 0, first ) && ScriptText( first.Text( ) ) ) ||
						ReadSourceParmGet( script, op, TK_STRING ) != 0 || StringUseVariable( script, op ) != NULL;
		} else if ( op.opcode == ID_LOOP ) {
			float minimum;
			float maximum;
			supported = ReadLoopRange( script, op, minimum, maximum );
			checkLoops |= supported && ( minimum <= -1 || maximum <= -1 || Max( minimum, maximum ) > MAX_LOOP_BURST );
		} else if ( op.opcode == ID_BLOCK_END || op.opcode == ID_ELSE ) {
			supported = !op.memberCount;
		} else if ( op.opcode == ID_IF ) {
			char line[ 384 ];
			supported = FormatCondition( script, op, line, false, true );
			// Campaign-only property getters have no arena receiver.
			for ( int n = 0; supported && n < op.memberCount; ++n ) {
				icarusMember_t operand;
				supported = script.ReadMember( op, n, operand );
				if ( supported && operand.type == ID_GET ) {
					icarusMember_t name;
					supported =
						n + 2 < op.memberCount && script.ReadMember( op, n + 2, name ) && name.Text( ) &&
						( ComparisonName( name.Text( ), true ) || BehaviorRead( name.Text( ) ) ||
						  TargetRead( name.Text( ), true ) || SpatialRead( name.Text( ) ) ||
						  AsciiEqual( name.Text( ), "set_anim_both" ) || AsciiEqual( name.Text( ), "set_fullname" ) ||
						  AsciiEqual( name.Text( ), "set_enemy" ) );
				}
			}
		}
		if ( !supported && ( op.opcode == ID_SET || op.opcode == ID_DECLARE || op.opcode == ID_FREE ) ) {
			char line[ 384 ];
			supported =
				FormatRegisterCopy( script, op, line, false, true ) || FormatRegisterWrite( script, op, line, false );
		}
		if ( !supported || op.flags ) {
			failure.offset = offset;
			failure.opcode = op.opcode;
			return false;
		}
		offset = op.nextOffset;
	}
	if ( checkLoops ) {
		scriptBlock_t		blocks[ MAX_SCRIPT_BLOCKS ];
		int					count	= 0;
		int					end		= 0;
		bool				navGoal = false;
		icarusTranslation_t check;
		if ( !CollectScriptBlocks( script, blocks, count, end, navGoal, check, false, true ) ) {
			failure = check;
			return false;
		}
	}
	return true;
}

bool WriteIcarusScript( const icarusView_t &script, const char *stem, idFile *file, icarusTranslation_t &result,
						icarusSound_t sound, void *context, bool actorSpawn ) {
	return WriteIcarusLinkedScript( script, stem, file, result, sound, context, NULL, actorSpawn );
}

bool WriteIcarusActorPatrolScript( const icarusView_t &script, const char *stem, idFile *file,
								   icarusTranslation_t &result ) {
	result = icarusTranslation_t( );
	// Admit only the two authored root patrol shapes with joined movement and delays.
	const uint32_t twoPoint[]	  = { ID_LOOP, ID_TASK, ID_SET,		  ID_BLOCK_END, ID_DO,	 ID_WAIT, ID_WAIT,
									  ID_TASK, ID_SET,	ID_BLOCK_END, ID_DO,		ID_WAIT, ID_WAIT, ID_BLOCK_END };
	const int	   twoMembers[] = { 1, 1, 4, 0, 1, 1, 3, 1, 4, 0, 1, 1, 3, 0 };
	const uint32_t threePoint[]	  = { ID_TASK, ID_SET,		 ID_BLOCK_END, ID_TASK, ID_SET,	 ID_BLOCK_END, ID_TASK,
									  ID_SET,  ID_BLOCK_END, ID_LOOP,	   ID_DO,	ID_WAIT, ID_WAIT,	   ID_DO,
									  ID_WAIT, ID_WAIT,		 ID_DO,		   ID_WAIT, ID_WAIT, ID_BLOCK_END };
	const int  threeMembers[] = { 1, 4, 0, 1, 4, 0, 1, 4, 0, 1, 1, 1, 3, 1, 1, 3, 1, 1, 3, 0 };
	const bool three		  = script.Count( ) == int( sizeof( threePoint ) / sizeof( threePoint[ 0 ] ) );
	if ( !three && script.Count( ) != int( sizeof( twoPoint ) / sizeof( twoPoint[ 0 ] ) ) ) {
		return false;
	}
	const uint32_t *opcodes = three ? threePoint : twoPoint;
	const int	   *members = three ? threeMembers : twoMembers;
	int offset = icarusView_t::FIRST_INSTRUCTION;
	for ( int index = 0; index < script.Count( ); ++index ) {
		icarusInstruction_t instruction;
		if ( !script.ReadInstruction( offset, instruction ) ) {
			return false;
		}
		result.offset = offset;
		result.opcode = instruction.opcode;
		if ( instruction.flags != 0 || instruction.opcode != opcodes[ index ] ||
			 instruction.memberCount != members[ index ] ) {
			return false;
		}
		if ( instruction.opcode == ID_LOOP ) {
			int iterations;
			if ( !ReadLiteralLoopCount( script, instruction, iterations ) || iterations != -1 ) {
				return false;
			}
		} else if ( instruction.opcode == ID_SET ) {
			icarusMember_t field;
			if ( !script.ReadMember( instruction, 0, field ) || field.Text( ) == NULL ||
				 !AsciiEqual( field.Text( ), "set_navgoal" ) ||
				 ( three && ReadNavGoalParameter( script, instruction ) != index / 3 + 1 ) ) {
				return false;
			}
		} else if ( three && instruction.opcode == ID_WAIT && instruction.memberCount == 3 &&
					ReadSourceWaitParm( script, instruction ) != 4 ) {
			return false;
		}
		offset = instruction.nextOffset;
	}
	return WriteIcarusLinkedScript( script, stem, file, result, NULL, NULL, NULL, true );
}

bool WriteIcarusTimedUseCycle( const icarusView_t &script, int runner, idFile *file, icarusTranslation_t &result,
							   const idList<const char *> *absentTargets ) {
	result = icarusTranslation_t( );
	icarusInstruction_t instruction;
	int					iterations;
	if ( script.Count( ) < 4 || script.Count( ) > 64 ||
		 !script.ReadInstruction( icarusView_t::FIRST_INSTRUCTION, instruction ) || instruction.opcode != ID_LOOP ||
		 instruction.flags != 0 || !ReadLiteralLoopCount( script, instruction, iterations ) || iterations != -1 ) {
		return false;
	}
	// Both SP games check SVF_INACTIVE in GEntity_UseFunc, but G_RunThink
	// continues the owner's existing ICARUS tasks. A wait can outlive
	// the owner, so guard each resumed phase against entity removal.
	char line[ 384 ];
	idStr::snPrintf( line, sizeof( line ),
					 "#ifndef JKX_NATIVE_USE_EVENT\n#define JKX_NATIVE_USE_EVENT\n"
					 "scriptEvent void useNamedTarget( string target, string source );\n#endif\n"
					 "void icarus_runner_%d( entity owner ) {\n"
					 "\twhile ( !!owner ) {\n",
					 runner );
	if ( !ScriptWrite( file, waitDeclaration, result ) || !ScriptWrite( file, line, result ) ) {
		return false;
	}
	bool waited		   = false;
	bool used		   = false;
	bool usedSinceWait = false;
	for ( int offset = instruction.nextOffset; script.ReadInstruction( offset, instruction );
		  offset	 = instruction.nextOffset ) {
		result.offset = offset;
		result.opcode = instruction.opcode;
		if ( instruction.flags != 0 ) {
			return false;
		}
		if ( instruction.opcode == ID_BLOCK_END ) {
			icarusInstruction_t trailing;
			return waited && used && instruction.memberCount == 0 &&
				   !script.ReadInstruction( instruction.nextOffset, trailing ) &&
				   ScriptWrite( file, "\t}\n}\n", result );
		}
		double		   milliseconds;
		icarusMember_t target;
		if ( instruction.opcode == ID_WAIT && ( !waited || usedSinceWait ) && instruction.memberCount == 1 &&
			 WaitMilliseconds( script, instruction, 0, milliseconds ) && milliseconds > 0 ) {
			idStr::snPrintf( line, sizeof( line ),
							 "\t\tsys.jkxWaitMS( %.9f );\n"
							 "\t\tif ( !owner ) { return; }\n",
							 milliseconds );
			for ( char *at = line; *at != '\0'; ++at ) {
				if ( *at == ',' ) {
					*at = '.';
				}
			}
			waited		  = true;
			usedSinceWait = false;
		} else if ( instruction.opcode == ID_USE && instruction.memberCount == 1 &&
					script.ReadMember( instruction, 0, target ) && ScriptText( target.Text( ) ) &&
					target.Text( )[ 0 ] != '\0' ) {
			bool absent = false;
			for ( int i = 0; absentTargets != NULL && i < absentTargets->Num( ); ++i ) {
				absent |= AsciiEqual( target.Text( ), ( *absentTargets )[ i ] );
			}
			if ( absent ) {
				idStr::snPrintf( line, sizeof( line ), "\t\t// Source target \"%s\" has no receiver.\n",
								 target.Text( ) );
			} else {
				idStr::snPrintf( line, sizeof( line ), "\t\towner.useNamedTarget( \"%s\", \"runner_%d:%d\" );\n",
								 target.Text( ), runner, offset );
			}
			used = true;
			usedSinceWait = true;
		} else {
			return false;
		}
		if ( !ScriptWrite( file, line, result ) ) {
			return false;
		}
		++result.instructions;
	}
	return false;
}

namespace {
static const int MAX_RUN_DEPENDENCIES = 16;
static const int MAX_RUN_DEPTH		  = 8;
static const int MAX_RUN_INPUT		  = 1024 * 1024;
static const int MAX_RUN_OUTPUT		  = 2 * 1024 * 1024;

class icarusRunOutput_t : public idFile {
public:
	idList<unsigned char> bytes;

	int Write( const void *buffer, int length ) override {
		const int offset = bytes.Num( );
		if ( length <= 0 || length > MAX_RUN_OUTPUT - offset ) {
			return 0;
		}
		if ( offset + length > bytes.NumAllocated( ) ) {
			int capacity = bytes.NumAllocated( ) * 2 + 4096;
			if ( capacity < offset + length ) {
				capacity = offset + length;
			}
			bytes.Resize( capacity < MAX_RUN_OUTPUT ? capacity : MAX_RUN_OUTPUT );
		}
		bytes.SetNum( offset + length, false );
		memcpy( bytes.Ptr( ) + offset, buffer, length );
		return length;
	}
};

static_assert( MAX_RUN_DEPENDENCIES < 32 );

struct taskFiles_t {
	const char *name;
	uint32_t	files;
};

struct runSource_t {
	idList<unsigned char> bytes;
	icarusView_t		  view;
	uint32_t			  direct		  = 0;
	uint32_t			  subtree		  = 0;
	uint32_t			  channelPrograms = 0;
	uint32_t			  taskChildren	  = 0;
	bool				  taskScope		  = false;
	bool				  importsTasks	  = false;
	bool				  ownerMotion	  = false;
};

struct runLink_t {
	idList<runBinding_t> bindings;
	icarusRunOutput_t	 output;
	icarusTranslation_t &result;
	char ( &failurePath )[ 512 ];
	uint64_t	   &remainingWork;
	const char	   *rootStem;
	icarusRunLoad_t load;
	void		   *loadContext;
	icarusSound_t	sound;
	void		   *soundContext;
	bool			actorSpawn;
	bool			arenaUse;
	int				instructions = 0;
	runSource_t			sources[ MAX_RUN_DEPENDENCIES + 1 ];
	idList<int>			emissionOrder;
	idList<taskFiles_t> taskFiles;
	icarusBehaviorSources_t behaviors;
};

static int CompareTaskNames( const taskFiles_t *a, const taskFiles_t *b ) {
	return strcmp( a->name, b->name );
}

// Preserve ordinary RUN function boundaries unless a name crosses a call
// edge. A deferred handler starts its own route, even in the same graph.
static void ResolveTaskScopes( runLink_t &link ) {
	link.taskFiles.Sort( CompareTaskNames );
	int names = 0;
	for ( int i = 0; i < link.taskFiles.Num( ); ++i ) {
		const taskFiles_t &task = link.taskFiles[ i ];
		if ( names && !strcmp( task.name, link.taskFiles[ names - 1 ].name ) ) {
			link.taskFiles[ names - 1 ].files |= task.files;
		} else {
			link.taskFiles[ names++ ] = task;
		}
	}
	// All synchronous ancestors of FLUSH must share its return chain.
	// Deferred handlers get a separate route even when also reached by RUN.
	uint32_t flushing = 0;
	uint32_t shared = 0;
	// ParseRun changes the sequence, not the current group. Commands
	// reached inside a TASK still contribute their IDs to that receiver.
	for ( int i = 0; i < link.bindings.Num( ); ++i ) {
		shared |= link.sources[ i ].taskChildren;
	}
	for ( int i = 1; i < link.bindings.Num( ); ++i ) {
		if ( link.bindings[ i ].mayFlush ) {
			flushing |= 1u << i;
		}
	}
	for ( int i = 1; i < link.bindings.Num( ); ++i ) {
		if ( link.sources[ i ].subtree & flushing ) {
			shared |= 1u << i;
		}
	}
	for ( int root = 0; root < link.bindings.Num( ); ++root ) {
		if ( root && !link.bindings[ root ].deferredRoot ) {
			continue;
		}
		const uint32_t route = link.sources[ root ].subtree;
		for ( int i = 0; i < names; ++i ) {
			const uint32_t files = link.taskFiles[ i ].files & route;
			if ( !( files & ( files - 1 ) ) ) {
				continue;
			}
			for ( int j = 1; j < link.bindings.Num( ); ++j ) {
				const uint32_t subtree = link.sources[ j ].subtree;
				if ( ( route & ( 1u << j ) ) && ( files & subtree ) && ( files & ~subtree ) ) {
					shared |= 1u << j;
				}
			}
		}
	}
	for ( int i = 0; i < link.bindings.Num( ); ++i ) {
		link.sources[ i ].taskScope	   = ( shared & ( 1u << i ) ) != 0;
		link.sources[ i ].importsTasks = ( shared & link.sources[ i ].direct ) != 0;
	}
}

static bool LinkIcarusRun( runLink_t &link, const icarusView_t &script, int index, int depth );

static bool LoadLinkedProgram( runLink_t &link, const char *path, bool deferred, bool academy, int depth ) {
	idList<unsigned char> &bytes = link.sources[ link.bindings.Num( ) ].bytes;
	if ( !link.load( path, bytes, MAX_RUN_INPUT, link.loadContext ) || bytes.Num( ) > MAX_RUN_INPUT ||
		 uint64_t( bytes.Num( ) ) * 3 > link.remainingWork ) {
		return false;
	}
	link.remainingWork -= uint64_t( bytes.Num( ) ) * 3;
	icarusView_t child;
	if ( !child.Open( bytes.Ptr( ), bytes.Num( ), bspSettings_t( ), academy ) ) {
		idStr::snPrintf( link.failurePath, sizeof( link.failurePath ), "%s", path );
		link.result.offset = child.ErrorOffset( );
		link.result.opcode = 0;
		return false;
	}
	runBinding_t binding = { };
	binding.deferredRoot = deferred;
	idStr::snPrintf( binding.path, sizeof( binding.path ), "%s", path );
	idStr::snPrintf( binding.stem, sizeof( binding.stem ), "%s_run_%d", link.rootStem, link.bindings.Num( ) );
	const int childIndex = link.bindings.Append( binding );
	if ( !LinkIcarusRun( link, child, childIndex, depth ) ) {
		return false;
	}
	return true;
}

// Q3_GetString reads the current targetname of referenced actors. It
// does not return the spelling that originally selected the actor.
static const char *BehaviorValueSource( const char *name, bool arena ) {
	if ( !name || BehaviorRead( name ) || !ScriptOperand( name, TK_STRING, arena ) ) {
		return NULL;
	}
	if ( !arena && ( AsciiEqual( name, "set_capture" ) || AsciiEqual( name, "set_enemy" ) ||
					 AsciiEqual( name, "set_watchtarget" ) || AsciiEqual( name, "set_look_target" ) ) ) {
		return "SET_TARGETNAME";
	}
	return name;
}

static bool LinkIcarusRun( runLink_t &link, const icarusView_t &script, int index, int depth ) {
	// ParseRun inherits the caller's receiver. Check each newly loaded program
	// before resolving its children so a RUN cannot introduce SP-only events.
	if ( link.arenaUse && !ArenaUseScript( script, link.result ) ) {
		idStr::snPrintf( link.failurePath, sizeof( link.failurePath ), "%s", link.bindings[ index ].path );
		return false;
	}
	if ( script.Error( ) != ICARUS_OK || script.Count( ) > 2048 ) {
		link.result.offset = script.ErrorOffset( );
		return false;
	}
	runSource_t &source = link.sources[ index ];
	source.view			= script;
	icarusInstruction_t instruction;
	int					offset	  = icarusView_t::FIRST_INSTRUCTION;
	int					taskDepth = 0;
	int					affectDepth = 0;
	while ( script.ReadInstruction( offset, instruction ) ) {
		offset = instruction.nextOffset;
		// AFFECT transfers motion to a different receiver. RUN inherits
		// the caller, including when a task defined here is invoked later.
		if ( instruction.opcode == ID_AFFECT ||
			 ( affectDepth && ( instruction.opcode == ID_IF || instruction.opcode == ID_ELSE ||
								instruction.opcode == ID_TASK || instruction.opcode == ID_LOOP ) ) ) {
			++affectDepth;
		} else if ( affectDepth && instruction.opcode == ID_BLOCK_END ) {
			--affectDepth;
		} else if ( !affectDepth && !source.ownerMotion ) {
			script.BrushOwnerOperation( instruction, source.ownerMotion );
		}
		if ( instruction.opcode == ID_TASK ||
			 ( taskDepth && ( instruction.opcode == ID_IF || instruction.opcode == ID_ELSE ||
							  instruction.opcode == ID_LOOP || instruction.opcode == ID_AFFECT ) ) ) {
			++taskDepth;
		} else if ( taskDepth && instruction.opcode == ID_BLOCK_END ) {
			--taskDepth;
		}
		// A synchronous leaf or a private declaration keeps its own public
		// entry. Only reachable channel producers need the caller's task ID.
		if ( !taskDepth && CommandTaskChannels( script, instruction ) > 0 ) {
			source.channelPrograms |= 1u << index;
		}
		icarusMember_t group;
		if ( ( instruction.opcode == ID_TASK || instruction.opcode == ID_DO || instruction.opcode == ID_WAIT ) &&
			 instruction.memberCount == 1 && script.ReadMember( instruction, 0, group ) && group.Text( ) ) {
			link.taskFiles.Append( { group.Text( ), 1u << index } );
		}
		if ( instruction.opcode == ID_LOOP && instruction.memberCount == 3 ) {
			++link.bindings[ index ].routeDraws;
		}
		if ( instruction.opcode == ID_FLUSH && ( instruction.flags || instruction.memberCount ) ) {
			return false;
		}
		if ( instruction.opcode == ID_FLUSH || instruction.opcode == ID_DO ) {
			// CheckDo links the receiver's current task, even if a different
			// callback registered it. A zero return (missing task or CheckFlush)
			// must also stop the RUN caller, not just its child function.
			link.bindings[ index ].mayFlush = true;
		}
		if ( instruction.opcode == ID_SET && ( instruction.memberCount == 4 || instruction.memberCount == 6 ) &&
			 ReadTypedGet( script, instruction, TK_STRING, instruction.memberCount ) ) {
			// GetSet evaluates the property name before its data. Either
			// operand can arrive through a separately registered runner.
			const char *field = BehaviorValueSource(
				ReadTypedGet( script, instruction, TK_STRING, instruction.memberCount ), link.arenaUse );
			const bool	   indirect = instruction.memberCount == 6;
			icarusMember_t literal;
			const char	  *value = indirect ? ReadTypedGet( script, instruction, TK_STRING, 6, 3 )
								   : script.ReadMember( instruction, 3, literal ) ? literal.Text( )
																				  : NULL;
			if ( indirect ) {
				value = BehaviorValueSource( value, link.arenaUse );
			}
			if ( field && value && *value ) {
				icarusBehaviorDestination_t &entry = link.behaviors.destinations.Alloc( );
				entry.assignment				   = { field, value, indirect };
				entry.arena						   = link.arenaUse;
			}
		} else if ( const char *loop = LoopSoundGetter( script, instruction ) ) {
			link.behaviors.loopGetters.Append( loop );
		} else if ( const char *getter = ActivationGetter( script, instruction, link.arenaUse, false ) ) {
			// Copying another behavior uses its existing binding directly.
			if ( const char *source = BehaviorValueSource( getter, link.arenaUse ) ) {
				link.behaviors.getters.Append( source );
			}
		} else if ( instruction.opcode == ID_SET && instruction.memberCount == 4 ) {
			const char *source =
				BehaviorValueSource( ReadTypedGet( script, instruction, TK_STRING, 4, 1 ), link.arenaUse );
			icarusMember_t field;
			if ( source && script.ReadMember( instruction, 0, field ) && field.Text( ) &&
				 ( SourceParameterSlot( field.Text( ) ) || RegisterName( field.Text( ) ) ||
				   TargetRead( field.Text( ), link.arenaUse ) ) ) {
				icarusBehaviorValue_t &entry = link.behaviors.values.Alloc( );
				entry.name					 = field.Text( );
				entry.value					 = source;
				entry.indirect				 = true;
			}
		} else if ( instruction.opcode == ID_SET && instruction.memberCount == 2 ) {
			icarusMember_t field;
			icarusMember_t literal;
			if ( script.ReadMember( instruction, 0, field ) && field.Text( ) &&
				 ( SourceParameterSlot( field.Text( ) ) || RegisterName( field.Text( ) ) ||
				   TargetRead( field.Text( ), link.arenaUse ) ) &&
				 script.ReadMember( instruction, 1, literal ) && ScriptText( literal.Text( ) ) && *literal.Text( ) ) {
				icarusBehaviorValue_t &entry = link.behaviors.values.Alloc( );
				entry.name					 = field.Text( );
				entry.value					 = literal.Text( );
			}
		}
		// SET changes a future callback, so rebinding a handler to itself is legal.
		// Keep RUN synchronous and reject cycles on its active call chain.
		const bool deferred = ActorCallbackKey( script, instruction ) != NULL;
		if ( instruction.opcode != ID_RUN && !deferred ) {
			continue;
		}
		char path[ 512 ];
		link.result.offset = instruction.offset;
		link.result.opcode = instruction.opcode;
		idStr::snPrintf( link.failurePath, sizeof( link.failurePath ), "%s", link.bindings[ index ].path );
		const uint64_t lookupWork = uint64_t( link.bindings.Num( ) ) + 1;
		if ( lookupWork > link.remainingWork || !CanonicalRunPath( script, instruction, path ) ) {
			return false;
		}
		link.remainingWork -= lookupWork;
		const int existing = FindRunBinding( link.bindings, path );
		if ( existing >= 0 ) {
			const runBinding_t &child = link.bindings[ existing ];
			// Q3_SetBehaviorSet only replaces the handler for the next use. A
			// switch can point back to its first handler without recursing.
			// Actual RUN calls must still have a completed callee.
			if ( deferred ) {
				link.bindings[ existing ].deferredRoot = true;
				continue;
			}
			if ( !child.complete || depth + 1 + child.depthBelow > MAX_RUN_DEPTH ) {
				return false;
			}
			// Bind code once, but ParseRun routes every occurrence, even if a
			// previous RUN has already loaded this same file.
			if ( instruction.opcode == ID_RUN ) {
				source.ownerMotion |= !affectDepth && link.sources[ existing ].ownerMotion;
				source.direct |= 1u << existing;
				source.subtree |= link.sources[ existing ].subtree;
				if ( taskDepth ) {
					source.taskChildren |= link.sources[ existing ].channelPrograms;
				} else if ( link.sources[ existing ].channelPrograms ) {
					source.channelPrograms |= link.sources[ existing ].channelPrograms | ( 1u << index );
				}
				link.bindings[ index ].routeDraws += child.routeDraws;
			}
			if ( child.depthBelow >= link.bindings[ index ].depthBelow ) {
				link.bindings[ index ].depthBelow = 1 + child.depthBelow;
			}
			continue;
		}
		if ( depth == MAX_RUN_DEPTH || link.bindings.Num( ) > MAX_RUN_DEPENDENCIES ) {
			return false;
		}
		const int childIndex = link.bindings.Num( );
		if ( !LoadLinkedProgram( link, path, deferred, script.AcademySource( ), depth + 1 ) ) {
			return false;
		}
		const int childDepth = link.bindings[ childIndex ].depthBelow;
		if ( instruction.opcode == ID_RUN ) {
			source.ownerMotion |= !affectDepth && link.sources[ childIndex ].ownerMotion;
			source.direct |= 1u << childIndex;
			source.subtree |= link.sources[ childIndex ].subtree;
			if ( taskDepth ) {
				source.taskChildren |= link.sources[ childIndex ].channelPrograms;
			} else if ( link.sources[ childIndex ].channelPrograms ) {
				source.channelPrograms |= link.sources[ childIndex ].channelPrograms | ( 1u << index );
			}
			link.bindings[ index ].routeDraws += link.bindings[ childIndex ].routeDraws;
		}
		if ( childDepth >= link.bindings[ index ].depthBelow ) {
			link.bindings[ index ].depthBelow = 1 + childDepth;
		}
	}
	idStr::snPrintf( link.failurePath, sizeof( link.failurePath ), "%s", link.bindings[ index ].path );
	if ( link.bindings[ index ].routeDraws > 2048 ) {
		return false;
	}
	source.subtree |= 1u << index;
	link.emissionOrder.Append( index );
	link.bindings[ index ].complete = true;
	return true;
}

// Standalone translation audits have no scene registry. Link discovered
// callbacks as deferred public entries, never synchronous RUN commands.
static bool LinkBehaviorPrograms( runLink_t &link ) {
	char path[ 512 ];
	while ( NextBehaviorProgram( link.behaviors, path, link.remainingWork ) ) {
		if ( !*path ) {
			return true;
		}
		const int existing = FindRunBinding( link.bindings, path );
		if ( existing >= 0 ) {
			link.bindings[ existing ].deferredRoot = true;
		} else {
			idStr::Copynz( link.failurePath, path, sizeof( link.failurePath ) );
			if ( link.bindings.Num( ) > MAX_RUN_DEPENDENCIES ||
				 !LoadLinkedProgram( link, path, true, link.sources[ 0 ].view.AcademySource( ), 0 ) ) {
				return false;
			}
		}
	}
	return false;
}

struct routedCommand_t {
	int program;
	int offset;
	int length;
};

// Raven ParseRun routes before execution. Each occurrence contributes its
// declarations in source order, even under a false IF. Keep the receiver's
// local completion slots together across RUN, but never route a future BSET.
static bool RouteTaskCommands( runLink_t &link, int index, idList<routedCommand_t> &commands, int &length, int depth,
							   idList<flushBoundary_t> &boundaries ) {
	const int			firstBoundary = boundaries.Num( );
	const icarusView_t &script	= link.sources[ index ].view;
	int					offset	= icarusView_t::FIRST_INSTRUCTION;
	int					nesting = 0;
	for ( int i = 0; i < script.Count( ); ++i ) {
		icarusInstruction_t op;
		if ( !script.ReadInstruction( offset, op ) ) {
			return false;
		}
		offset				= op.nextOffset;
		link.result.offset	= op.offset;
		link.result.opcode	= op.opcode;
		const int	   size = offset - op.offset;
		const uint64_t cost = uint64_t( size ) * 3;
		if ( cost > link.remainingWork || op.flags ) {
			return false;
		}
		link.remainingWork -= cost;
		// A malformed callee cannot close a block opened in its caller.
		if ( op.opcode == ID_BLOCK_END ) {
			if ( --nesting < 0 ) {
				return false;
			}
		} else if ( op.opcode == ID_IF || op.opcode == ID_ELSE || op.opcode == ID_LOOP || op.opcode == ID_AFFECT ||
					op.opcode == ID_TASK ) {
			++nesting;
		} else if ( op.opcode == ID_EOF ) {
			if ( op.memberCount || i + 1 != script.Count( ) ) {
				return false;
			}
			if ( depth ) {
				continue;
			}
		} else if ( depth && !nesting && op.opcode == ID_FLUSH ) {
			boundaries.Append( { length, 0 } );
		} else if ( op.opcode == ID_RUN ) {
			char path[ 512 ];
			if ( !CanonicalRunPath( script, op, path ) ) {
				return false;
			}
			const int child = FindRunBinding( link.bindings, path );
			if ( child < 0 || depth >= MAX_RUN_DEPTH ) {
				return false;
			}
			if ( link.sources[ child ].taskScope ) {
				idStr::snPrintf( link.failurePath, sizeof( link.failurePath ), "%s", path );
				if ( !RouteTaskCommands( link, child, commands, length, depth + 1, boundaries ) ) {
					return false;
				}
				idStr::snPrintf( link.failurePath, sizeof( link.failurePath ), "%s", link.bindings[ index ].path );
				continue;
			}
		}
		if ( commands.Num( ) >= 2048 || size > icarusView_t::MAX_BYTES - length ) {
			return false;
		}
		commands.Append( { index, op.offset, size } );
		length += size;
	}
	for ( int i = firstBoundary; i < boundaries.Num( ); ++i ) {
		if ( !boundaries[ i ].end ) {
			boundaries[ i ].end = length;
		}
	}
	return nesting == 0;
}

static bool EmitIcarusRun( runLink_t &link, int index, bool declarationsWritten ) {
	const runSource_t  &source	= link.sources[ index ];
	runBinding_t	   &binding = link.bindings[ index ];
	// A file can be reached by both RUN and a deferred handler. Only the
	// latter needs a separate public entry with a fresh receiver namespace.
	if ( index && source.taskScope && !binding.deferredRoot ) {
		return true;
	}
	idStr::snPrintf( link.failurePath, sizeof( link.failurePath ), "%s", binding.path );
	idList<routedCommand_t> commands;
	idList<flushBoundary_t> boundaries;
	idList<unsigned char>	bytes;
	icarusView_t			body = source.view;
	if ( source.importsTasks ) {
		int length = icarusView_t::FIRST_INSTRUCTION;
		if ( !RouteTaskCommands( link, index, commands, length, 0, boundaries ) ) {
			return false;
		}
		bytes.SetNum( length );
		int cursor = icarusView_t::FIRST_INSTRUCTION;
		memcpy( bytes.Ptr( ), source.view.Data( ), cursor );
		for ( int i = 0; i < commands.Num( ); ++i ) {
			const routedCommand_t &command = commands[ i ];
			memcpy( bytes.Ptr( ) + cursor, link.sources[ command.program ].view.Data( ) + command.offset,
					command.length );
			cursor += command.length;
		}
		if ( !body.Open( bytes.Ptr( ), length, bspSettings_t( ), source.view.AcademySource( ) ) ) {
			return false;
		}
	}
	if ( !WriteIcarusLinkedScript( body, binding.stem, &link.output, link.result, link.sound, link.soundContext,
								   &link.bindings, link.actorSpawn && index == 0, binding.routeDraws, &boundaries,
								   &binding, declarationsWritten ) ) {
		int cursor = icarusView_t::FIRST_INSTRUCTION;
		for ( int i = 0; i < commands.Num( ); ++i ) {
			const routedCommand_t &command = commands[ i ];
			if ( link.result.offset == cursor ) {
				link.result.offset = command.offset;
				idStr::snPrintf( link.failurePath, sizeof( link.failurePath ), "%s",
								 link.bindings[ command.program ].path );
				break;
			}
			cursor += command.length;
		}
		return false;
	}
	link.instructions += link.result.instructions;
	return true;
}
} // namespace

bool CollectBehaviorParameters( const entityView_t &entities, idList<icarusBehaviorValue_t> &values, uint64_t &work ) {
	if ( !entities.IsValid( ) ) {
		return false;
	}
	// Match WriteScriptParms' sparse source_parm fields, including its
	// first-key lookup. Both campaigns and Academy MP use MAX_QPATH bytes
	// in Q3_SetParm, reserving the last byte for the terminator.
	// A GET may also read a BSP target before any script assigns it. The
	// spawned NPC inherits NPC_target while the spawner retains target.
	static const char *const targets[][ 2 ] = {
		{ "target", "SET_TARGET" },	  { "NPC_target", "SET_TARGET" },	  { "targetname", "SET_TARGETNAME" },
		{ "target2", "SET_TARGET2" }, { "target3", "SET_REMOVE_TARGET" }, { "paintarget", "SET_PAINTARGET" } };
	const int	   slots = 16 + sizeof( targets ) / sizeof( targets[ 0 ] );
	const uint64_t scans = ( uint64_t( entities.PairCount( ) ) + entities.Count( ) ) * slots;
	if ( scans > work ) {
		return false;
	}
	work -= scans;
	for ( int slot = 1; slot <= slots; ++slot ) {
		char field[ 16 ];
		idStr::snPrintf( field, sizeof( field ), "SET_PARM%d", slot );
		const char *key = slot <= 16 ? field + 4 : targets[ slot - 17 ][ 0 ];
		for ( int i = 0; i < entities.Count( ); ++i ) {
			const entityString_t *parm = entities.Find( i, key );
			if ( !parm || !parm->length || ( slot > 16 && parm->length >= 512 ) ) {
				continue;
			}
			const char *text   = entities.StringData( *parm );
			const int	length = slot <= 16 && parm->length > 63 ? 63 : parm->length;
			if ( !text || uint64_t( length ) > work ) {
				return false;
			}
			work -= length;
			icarusBehaviorValue_t entry;
			entry.name = slot <= 16 ? field : targets[ slot - 17 ][ 1 ];
			char value[ 512 ];
			memcpy( value, text, length );
			value[ length ] = '\0';
			entry.value		= value;
			values.Append( entry );
		}
	}
	return true;
}

// A computed SET can just as easily name a health or target field. Only
// promote its string operand to a program candidate when a chain of
// assignments reaches an actual behavior field. Visit each register once.
static bool FindScriptDestination( const icarusBehaviorSources_t &sources, const icarusBehaviorDestination_t &dest,
								   bool loop, idStr &field, uint64_t &work ) {
	idList<idStr> names;
	names.Append( dest.assignment.name );
	for ( int i = 0; i < names.Num( ); ++i ) {
		const bool parm = !idStr::Icmpn( names[ i ], "set_", 4 );
		for ( int j = 0; j < sources.values.Num( ); ++j ) {
			if ( !work ) {
				return false;
			}
			--work;
			const icarusBehaviorValue_t &source = sources.values[ j ];
			if ( parm ? idStr::Icmp( source.name, names[ i ] ) : strcmp( source.name, names[ i ] ) ) {
				continue;
			}
			if ( source.indirect ) {
				int k = 0;
				for ( ; k < names.Num( ); ++k ) {
					if ( !work ) {
						return false;
					}
					--work;
					if ( !strcmp( source.value, names[ k ] ) ) {
						break;
					}
				}
				if ( k == names.Num( ) ) {
					names.Append( source.value );
				}
			} else if ( loop ? AsciiEqual( source.value, "set_loopsound" )
							 : DeferredField( source.value ) || jkx::BehaviorSetter( source.value, dest.arena ) ) {
				field = source.value;
				return true;
			}
		}
	}
	return true;
}

static bool ResolveBehaviorDestination( icarusBehaviorSources_t &sources, icarusBehaviorDestination_t &dest,
										uint64_t &work ) {
	if ( dest.resolved || dest.checked == sources.values.Num( ) ) {
		return true;
	}
	dest.checked = sources.values.Num( );
	// Preserve the original register: another callback can reuse the
	// destination for a loop sound after this program has been linked.
	icarusBehaviorValue_t assignment = dest.assignment;
	assignment.name					 = "";
	if ( !FindScriptDestination( sources, dest, false, assignment.name, work ) ) {
		return false;
	}
	if ( !*assignment.name ) {
		return true;
	}
	int k = 0;
	for ( ; k < sources.getters.Num( ); ++k ) {
		if ( !work ) {
			return false;
		}
		--work;
		if ( !strcmp( assignment.name, sources.getters[ k ] ) ) {
			break;
		}
	}
	if ( k == sources.getters.Num( ) ) {
		sources.getters.Append( assignment.name );
	}
	sources.values.Append( assignment );
	dest.resolved = true;
	return true;
}

static bool NextScriptSource( icarusBehaviorSources_t &sources, const idList<icarusBehaviorValue_t> &values,
							  char ( &path )[ 512 ], uint64_t &work, bool loop );

bool NextBehaviorProgram( icarusBehaviorSources_t &sources, char ( &path )[ 512 ], uint64_t &work ) {
	path[ 0 ] = '\0';
	for ( int i = 0; i < sources.destinations.Num( ); ++i ) {
		if ( !work ) {
			return false;
		}
		--work;
		if ( !ResolveBehaviorDestination( sources, sources.destinations[ i ], work ) ) {
			return false;
		}
	}
	return NextScriptSource( sources, sources.values, path, work, false );
}

static bool NextScriptSource( icarusBehaviorSources_t &sources, const idList<icarusBehaviorValue_t> &values,
							  char ( &path )[ 512 ], uint64_t &work, bool loop ) {
	// A newly linked program may introduce both new assignments and new
	// getters. Resume earlier getters at the first unread value only.
	if ( sources.scanned != values.Num( ) ) {
		sources.getter	= 0;
		sources.scanned = values.Num( );
	}
	for ( ; sources.getter < sources.getters.Num( ); ++sources.getter ) {
		if ( sources.getter == sources.positions.Num( ) ) {
			sources.positions.Append( 0 );
		}
		int		   &position = sources.positions[ sources.getter ];
		const idStr getter	 = sources.getters[ sources.getter ];
		const bool	parm	 = !idStr::Icmpn( getter, "set_", 4 );
		while ( position < sources.scanned ) {
			if ( !work ) {
				return false;
			}
			--work;
			const icarusBehaviorValue_t &entry = values[ position++ ];
			// Built-in fields use the case-insensitive set table. Declared
			// script variables retain their original spelling.
			if ( parm ? idStr::Icmp( entry.name, getter ) != 0 : strcmp( entry.name, getter ) != 0 ) {
				continue;
			}
			if ( entry.indirect ) {
				// Follow only copies reachable from a behavior assignment. A
				// cycle of registers is legal and does not recurse like RUN.
				const bool parameter = !idStr::Icmpn( entry.value, "set_", 4 );
				bool	   known	 = false;
				for ( int i = 0; i < sources.getters.Num( ); ++i ) {
					if ( !work ) {
						return false;
					}
					--work;
					if ( parameter ? !idStr::Icmp( entry.value, sources.getters[ i ] )
								   : !strcmp( entry.value, sources.getters[ i ] ) ) {
						known = true;
						break;
					}
				}
				if ( !known ) {
					sources.getters.Append( entry.value );
				}
				continue;
			}
			if ( loop ) {
				if ( !idStr::Icmpn( entry.value, "sound/", 6 ) && ScriptText( entry.value ) ) {
					idStr::Copynz( path, entry.value, sizeof( path ) );
					return true;
				}
				continue;
			}
			if ( !ClearHandler( entry.value ) && !BehaviorOrder( entry.value ) &&
				 CanonicalIcarusPath( entry.value, path ) ) {
				return true;
			}
		}
	}
	return true;
}

bool CollectIcarusLoops( const icarusBehaviorSources_t &sources, idList<idStr> &samples, uint64_t &work ) {
	// Only after linking the final callback do we know all of the possible
	// values. Keep traversal separate from the program cursor: a string
	// consumed by a sound setter is not an implicit RUN dependency.
	icarusBehaviorSources_t loops;
	loops.getters.Append( sources.loopGetters );
	for ( int i = 0; i < sources.destinations.Num( ); ++i ) {
		const icarusBehaviorDestination_t &dest = sources.destinations[ i ];
		idStr							   field;
		if ( !work ) {
			return false;
		}
		--work;
		if ( !FindScriptDestination( sources, dest, true, field, work ) ) {
			return false;
		}
		if ( *field ) {
			if ( dest.assignment.indirect ) {
				loops.getters.Append( dest.assignment.value );
			} else if ( !idStr::Icmpn( dest.assignment.value, "sound/", 6 ) ) {
				samples.Append( dest.assignment.value );
			}
		}
	}
	if ( !loops.getters.Num( ) ) {
		return true;
	}
	char path[ 512 ] = { };
	while ( NextScriptSource( loops, sources.values, path, work, true ) ) {
		if ( !*path ) {
			return true;
		}
		samples.Append( path );
		path[ 0 ] = '\0';
	}
	return false;
}

bool WriteIcarusScriptWithRuns( const icarusView_t &script, const char *sourcePath, const char *stem, idFile *file,
								icarusTranslation_t &result, char ( &failurePath )[ 512 ], uint64_t &remainingWork,
								icarusRunLoad_t load, void *loadContext, icarusSound_t sound, void *soundContext,
								bool actorSpawn, bool modelCallbacks, bool arenaUse,
								idList<icarusRoffRequest_t> *motions, idDict *behaviorPrograms,
								icarusBehaviorSources_t *sources, bool declarationsWritten ) {
	result			  = icarusTranslation_t( );
	failurePath[ 0 ]  = '\0';
	runBinding_t root = { };
	root.load			= load;
	root.loadContext	= loadContext;
	root.work			= &remainingWork;
	root.modelCallbacks = modelCallbacks;
	root.arenaUse		= arenaUse;
	root.motions		= motions;
	if ( load == NULL || stem == NULL || stem[ 0 ] == '\0' || strlen( stem ) > 64 ||
		 !CanonicalIcarusPath( sourcePath, root.path ) ) {
		return false;
	}
	idStr::snPrintf( root.stem, sizeof( root.stem ), "%s", stem );
	runLink_t link = { { },	 { },		  result, failurePath,	remainingWork, stem,
					   load, loadContext, sound,  soundContext, actorSpawn,	   arenaUse };
	link.bindings.Append( root );
	idStr::snPrintf( failurePath, sizeof( failurePath ), "%s", root.path );
	if ( !LinkIcarusRun( link, script, 0, 0 ) || ( !sources && !LinkBehaviorPrograms( link ) ) ) {
		return false;
	}
	ResolveTaskScopes( link );
	for ( int i = 0; i < link.emissionOrder.Num( ); ++i ) {
		const int index = link.emissionOrder[ i ];
		if ( !EmitIcarusRun( link, index, declarationsWritten || link.output.bytes.Num( ) != 0 ) ) {
			return false;
		}
	}
	if ( file != NULL &&
		 file->Write( link.output.bytes.Ptr( ), link.output.bytes.Num( ) ) != link.output.bytes.Num( ) ) {
		result.writeFailed = true;
		return false;
	}
	// Publish only emitted entry points after the entire translation succeeds.
	// An inlined task scope has no independent function to dispatch.
	if ( sources ) {
		sources->getters.Append( link.behaviors.getters );
		sources->loopGetters.Append( link.behaviors.loopGetters );
		sources->values.Append( link.behaviors.values );
		sources->destinations.Append( link.behaviors.destinations );
	}
	if ( behaviorPrograms ) {
		if ( link.behaviors.Dynamic( ) ) {
			behaviorPrograms->Set( "__dynamic", "1" );
		}
		for ( int i = 0; i < link.bindings.Num( ); ++i ) {
			const runBinding_t &binding = link.bindings[ i ];
			if ( i && link.sources[ i ].taskScope && !binding.deferredRoot ) {
				continue;
			}
			if ( !behaviorPrograms->FindKey( binding.path ) ) {
				char function[ 96 ];
				idStr::snPrintf( function, sizeof( function ), "%sicarus_%s", script.AcademySource( ) ? "jk3::" : "",
								 binding.stem );
				behaviorPrograms->Set( binding.path, function );
			}
		}
	}
	result.instructions = link.instructions;
	result.ownerMotion	= link.sources[ 0 ].ownerMotion;
	failurePath[ 0 ]	= '\0';
	return true;
}

} // namespace q3converter
