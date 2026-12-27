// Stand-ins for the closed libraries of the client: Steam, DevIL (pictures) and Cg (its water shader is optional).
#define STB_IMAGE_IMPLEMENTATION
#include "../third_party/stb/stb_image.h"
#include <map>
unsigned char *cof_readfile( const char *name, int *size );
class ISteamFriends; class ISteamUser; class ISteamUserStats;
extern "C" { bool SteamAPI_Init() { return false; } void SteamAPI_Shutdown() {} ISteamFriends *SteamFriends() { return 0; } ISteamUser *SteamUser() { return 0; } ISteamUserStats *SteamUserStats() { return 0; }
void SteamAPI_UseBreakpadCrashHandler( const char *, const char *, const char *, bool, void *, void * ) {} }
namespace { struct Img { unsigned char *p = 0; int w = 0, h = 0, n = 0; }; std::map<unsigned, Img> gImg; unsigned gCur; }
extern "C" {
void __stdcall ilInit( void ) {}
void __stdcall ilBindImage( unsigned i ) { gCur = i; }
unsigned char __stdcall ilLoadImage( const char *f ) { Img &i = gImg[gCur]; if ( i.p ) stbi_image_free( i.p ); i.p = stbi_load( f, &i.w, &i.h, &i.n, 0 ); if ( !i.p ) { const char *g = strstr( f, "cryoffear/" ); int n = 0; unsigned char *m = cof_readfile( g ? g + 10 : f, &n ); if ( m ) i.p = stbi_load_from_memory( m, n, &i.w, &i.h, &i.n, 0 ); free( m ); } return i.p != 0; }
unsigned char *__stdcall ilGetData( void ) { return gImg[gCur].p; }
int __stdcall ilGetInteger( unsigned m ) { Img &i = gImg[gCur]; static const int fmt[] = { 0, 0x1909, 0x190A, 0x1907, 0x1908 }; return m == 0x0DE4 ? i.w : m == 0x0DE5 ? i.h : m == 0x0DE8 ? i.n : m == 0x0DEA ? fmt[i.n] : 0; }
// Cg does not exist for 64-bit apps on the Xbox: no context, so the game says its Cg effects are off
struct CGx; typedef CGx *H;
H cgCreateContext( void ) { return 0; }
H cgCreateProgramFromFile( H, int, const char *, int, const char *, const char ** ) { return 0; }
int cgGetError( void ) { return 1; }
const char *cgGetErrorString( int ) { return "Cg is not available"; }
H cgGetNamedParameter( H, const char * ) { return 0; }
int cgGLGetLatestProfile( int ) { return 6145; }	// CG_PROFILE_UNKNOWN
void cgGLSetOptimalOptions( int ) {}
void cgGLLoadProgram( H ) {}
void cgGLEnableProfile( int ) {}
void cgGLDisableProfile( int ) {}
void cgGLBindProgram( H ) {}
void cgGLSetParameter1f( H, float ) {}
void cgGLSetParameter4fv( H, const float * ) {}
void cgGLSetStateMatrixParameter( H, int, int ) {}
}
// ReCoF's crash reports, Discord status and frame profiler are left out
void RcCrash_Init( void ) {} void RcCrash_Frame( void ) {} void RcCrash_Shutdown( void ) {}
void RcDiscord_Init( void ) {} void RcDiscord_Frame( void ) {} void RcDiscord_Shutdown( void ) {}
void RcProf_Init( void ) {} void RcProf_Frame( void ) {} void RcProf_Shutdown( void ) {} void RcProf_Draw( void ) {} void RcProf_Push( int ) {} void RcProf_Pop( void ) {} void RcProf_PopIf( int ) {} void RcProf_Count( int ) {} void RcProf_LimiterPass( double * ) {}
