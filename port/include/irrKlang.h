// The part of irrKlang's interface Cry of Fear uses, implemented with miniaudio in port/sound.cpp.
#pragma once
namespace irrklang {
typedef float ik_f32;
struct ISound {
	virtual ~ISound() {}
	virtual void stop() = 0; virtual bool isFinished() const = 0; virtual bool drop() = 0;
	virtual void setVolume( ik_f32 v ) = 0; virtual ik_f32 getVolume() const = 0;
	virtual void setIsPaused( bool p = true ) = 0; virtual bool getIsPaused() const = 0; virtual bool setPlaybackSpeed( ik_f32 s = 1.0f ) = 0;
};
struct ISoundEngine {
	virtual ~ISoundEngine() {}
	virtual ISound *play2D( const char *file, bool loop = false, bool startPaused = false, bool track = false ) = 0;
	virtual void setAllSoundsPaused( bool p = true ) = 0; virtual void stopAllSounds() = 0; virtual bool drop() = 0; virtual bool isMultiThreaded() const { return true; }
};
ISoundEngine *createIrrKlangDevice();
}
