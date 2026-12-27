// A game file through the engine, which also looks in its zip files. Only for the game's main thread. The caller frees it with free()
#include "hud.h"
#include "cl_util.h"
#include <stdlib.h>
#include <string.h>
unsigned char *cof_readfile( const char *name, int *size )
{
	unsigned char *f = gEngfuncs.COM_LoadFile( (char *)name, 5, size ), *o; if ( !f ) return 0;
	o = (unsigned char *)malloc( *size + 1 ); memcpy( o, f, *size ); gEngfuncs.COM_FreeFile( f ); return o;
}
