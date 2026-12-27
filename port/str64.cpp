// 64-bit string offsets: the game keeps strings as a 32-bit distance from the engine's string base.
#include "extdll.h"
#include "util.h"
#include <limits.h>
#include <stddef.h>
int MakeString64( const char *str )
{
	if ( !str ) return 0;
	ptrdiff_t d = str - STRING( 0 );
	return d >= INT_MIN && d <= INT_MAX ? (int)d : ALLOC_STRING( str );
}
