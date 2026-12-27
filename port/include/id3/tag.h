// Stand-in for id3lib: the game creates its tag reader and never reads a tag with it.
#pragma once
#include <stdio.h>
#include <string.h>
class ID3_Tag; struct Mp3_Headerinfo; typedef int ID3_FrameID;
