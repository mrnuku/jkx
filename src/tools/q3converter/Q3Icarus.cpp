// Original offline reader for Raven ICARUS 1.57 compiled blocks. See JKX-R05.
#include "Q3Icarus.h"

namespace q3converter {
namespace {
static uint32_t ReadU32( const unsigned char *bytes ) {
	return uint32_t( bytes[ 0 ] ) | ( uint32_t( bytes[ 1 ] ) << 8 ) | ( uint32_t( bytes[ 2 ] ) << 16 ) |
		   ( uint32_t( bytes[ 3 ] ) << 24 );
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

const char *icarusMember_t::Text( ) const {
	return type == 4 || type == 7 ? reinterpret_cast<const char *>( data ) : NULL;
}

bool icarusView_t::Open( const unsigned char *data, int length, const bspSettings_t &limits ) {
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
	const uint32_t type	  = ReadU32( bytes + cursor );
	const uint32_t length = ReadU32( bytes + cursor + 4 );
	cursor += 8;
	if ( length > 1024u * 1024u || length > uint32_t( size - cursor ) ||
		 ( ( type == 5 || type == 6 ) && length != 4 ) ) {
		return false;
	}
	const unsigned char *data = bytes + cursor;
	if ( ( type == 4 || type == 7 ) &&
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

const char *icarusView_t::LiteralDependency( const icarusInstruction_t &instruction ) const {
	if ( error != ICARUS_OK || instruction.offset < FIRST_INSTRUCTION || instruction.offset > size - 9 ||
		 instruction.memberCount == 0 || ( instruction.opcode != 26 && instruction.opcode != 32 ) ) {
		return NULL;
	}
	int			   cursor = instruction.offset + 9;
	icarusMember_t first;
	if ( !DecodeMember( cursor, first ) || first.Text( ) == NULL ) {
		return NULL;
	}
	const char *reference = first.Text( );
	if ( instruction.opcode == 26 ) {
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

} // namespace q3converter
