// Music and sound effects of the client: irrKlang's interface on top of miniaudio.
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_ENCODING
#define MA_NO_DEVICE_IO
#define MA_NO_GENERATION
#include "../third_party/miniaudio/miniaudio.h"
#include "include/irrKlang.h"
#include <mutex>
#include <vector>
#include <algorithm>
using namespace irrklang;
unsigned char *cof_readfile( const char *name, int *size );	// client_shims.cpp; free() it
namespace {
struct Engine; std::mutex gLock;
struct Sound : ISound {
	ma_sound s; ma_decoder *dec = 0; unsigned char *mem = 0; ~Sound() { if ( dec ) { ma_decoder_uninit( dec ); delete dec; } free( mem ); }
	 bool paused = false, stopped = false, held = false; Engine *e = 0;	// held: the game has the pointer and has not dropped it
	void stop() override { ma_sound_stop( &s ); stopped = true; }
	bool isFinished() const override { return stopped || ma_sound_at_end( &s ); }
	bool drop() override { std::lock_guard<std::mutex> l( gLock ); held = false; return true; }	// freed by the engine once it is over
	void setVolume( float v ) override { ma_sound_set_volume( &s, v ); }
	float getVolume() const override { return ma_sound_get_volume( &s ); }
	void setIsPaused( bool p ) override { if ( stopped || p == paused ) return; paused = p; if ( p ) ma_sound_stop( &s ); else ma_sound_start( &s ); }
	bool getIsPaused() const override { return paused; }
	bool setPlaybackSpeed( float v ) override { ma_sound_set_pitch( &s, v ); return true; }
};
struct Engine : ISoundEngine {
	ma_engine e; std::vector<Sound *> all; unsigned dev = 0; void ( *shut )( unsigned ) = 0;
	void sweep() {	// gLock is held. A sound the game still holds is never freed here
		all.erase( std::remove_if( all.begin(), all.end(), []( Sound *s ) { if ( s->held || !s->isFinished() ) return false; ma_sound_uninit( &s->s ); delete s; return true; } ), all.end() );
	}
	bool packed( Sound *s, const char *file ) {	// not on the disk by itself: it may be in one of the engine's zip files
		const char *p = strstr( file, "/sound/" ); int n = 0; if ( !p || !( s->mem = cof_readfile( p + 1, &n ) ) ) return false;
		ma_decoder *d = new ma_decoder; if ( ma_decoder_init_memory( s->mem, n, 0, d ) != MA_SUCCESS ) { delete d; return false; } s->dec = d; return ma_sound_init_from_data_source( &e, d, MA_SOUND_FLAG_NO_SPATIALIZATION, 0, &s->s ) == MA_SUCCESS;
	}
	ISound *play2D( const char *file, bool loop, bool startPaused, bool track ) override {
		Sound *s = new Sound; s->e = this; s->held = track;
		if ( ma_sound_init_from_file( &e, file, MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION, 0, 0, &s->s ) != MA_SUCCESS && !packed( s, file ) ) { delete s; return 0; }
		ma_sound_set_looping( &s->s, loop ); s->paused = startPaused; if ( !startPaused ) ma_sound_start( &s->s );
		std::lock_guard<std::mutex> l( gLock ); sweep(); all.push_back( s ); return track ? s : 0;
	}
	void setAllSoundsPaused( bool p ) override { std::lock_guard<std::mutex> l( gLock ); for ( Sound *s : all ) s->setIsPaused( p ); }
	void stopAllSounds() override { std::lock_guard<std::mutex> l( gLock ); for ( Sound *s : all ) s->stop(); }
	bool drop() override { if ( shut ) shut( dev ); { std::lock_guard<std::mutex> l( gLock ); for ( Sound *s : all ) { ma_sound_uninit( &s->s ); delete s; } all.clear(); } ma_engine_uninit( &e ); delete this; return true; }
};
}
// The sound goes out through SDL, which the engine has loaded already: the same on a PC and on an Xbox, whose apps may not open a sound device the usual way.
struct Spec { int freq; unsigned short format; unsigned char channels, silence; unsigned short samples, padding; unsigned size; void ( *callback )( void *, unsigned char *, int ); void *user; };
static void feed( void *u, unsigned char *out, int n ) { ma_engine_read_pcm_frames( (ma_engine *)u, out, n / 8, 0 ); }
ISoundEngine *irrklang::createIrrKlangDevice()
{
	Engine *e = new Engine; ma_engine_config c = ma_engine_config_init(); HMODULE m = GetModuleHandleA( "SDL2.dll" );
	auto open = m ? (unsigned( * )( const char *, int, const Spec *, Spec *, int ))GetProcAddress( m, "SDL_OpenAudioDevice" ) : 0; auto run = m ? (void( * )( unsigned, int ))GetProcAddress( m, "SDL_PauseAudioDevice" ) : 0; auto shut = m ? (void( * )( unsigned ))GetProcAddress( m, "SDL_CloseAudioDevice" ) : 0;
	c.noDevice = MA_TRUE; c.channels = 2; c.sampleRate = 48000;
	if ( !open || !run || ma_engine_init( &c, &e->e ) != MA_SUCCESS ) { delete e; return 0; }
	Spec want = {}, got = {}; want.freq = 48000; want.format = 0x8120; want.channels = 2; want.samples = 1024; want.callback = feed; want.user = &e->e;
	unsigned d = open( 0, 0, &want, &got, 0 ); if ( !d ) { ma_engine_uninit( &e->e ); delete e; return 0; }
	e->dev = d; e->shut = shut; run( d, 0 ); return e;
}
