#ifndef USE_FMOD

#include <c_sound_noop.h>

#include <u_log.h>


uint32_t rumClientSound::Init()
{
  Logger::LogStandard( "Initializing no-op client audio" );
  rumSound::Init();
  return RESULT_SUCCESS;
}


float rumClientSound::GetVolume() const
{
  return super::GetVolume();
}


bool rumClientSound::InitData()
{
  return true;
}


void rumClientSound::OnMinMaxDistanceChanged( float i_fMin, float i_fMax )
{
}


bool rumClientSound::Play( float i_fVolume )
{
  SetVolume( i_fVolume );
  SetState( Playing_SoundState );
  const bool bManaged{ super::Play( i_fVolume ) };
  SetState( Stopped_SoundState );
  return bManaged;
}


bool rumClientSound::Play3D( const rumPosition& i_rcPos, float i_fVolume )
{
  SetVolume( i_fVolume );
  SetState( Playing_SoundState );
  const bool bManaged{ super::Play3D( i_rcPos, i_fVolume ) };
  SetState( Stopped_SoundState );
  return bManaged;
}


void rumClientSound::ScriptBind()
{
  rumSound::ScriptBind();

  HSQUIRRELVM pcVM{ Sqrat::DefaultVM::Get() };
  Sqrat::DerivedClass<rumClientSound, rumSound> cClientSound( pcVM, "rumClientSound" );
  Sqrat::RootTable( pcVM ).Bind( SCRIPT_SOUND_NATIVE_CLASS, cClientSound );
}


void rumClientSound::SetListenerPosition( int32_t i_iPosX, int32_t i_iPosY )
{
  rumSound::SetListenerPosition( rumPosition( i_iPosX, i_iPosY ) );
}


void rumClientSound::SetListenerPosition( const rumPosition& i_rcPos )
{
  rumSound::SetListenerPosition( i_rcPos );
}


void rumClientSound::SetVolume( float i_fVolume )
{
  super::SetVolume( i_fVolume );
}


void rumClientSound::Shutdown()
{
  rumSound::Shutdown();
}


void rumClientSound::Stop( float i_fFadeTime )
{
  super::Stop( i_fFadeTime );
}


void rumClientSound::Update()
{
}

#endif // !USE_FMOD
