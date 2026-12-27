// MP3FileInfo without id3lib: nothing is ever loaded, so there is nothing to free.
#include "../src/cl_dll/MP3FileInfo.h"
void MP3FileInfo::Free( void ) {}
