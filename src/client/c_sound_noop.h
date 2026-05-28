#pragma once

#ifndef USE_FMOD

#include <u_sound.h>


class rumClientSound : public rumSound
{
public:

  static uint32_t Init();
  static void ScriptBind();
  static void SetListenerPosition( int32_t i_iPosX, int32_t i_iPosY );
  static void SetListenerPosition( const rumPosition& i_rcPos );
  static void Shutdown();
  static void Update();

  float GetVolume() const override;
  void SetVolume( float i_fVolume ) override;

  bool Play( float i_fVolume ) override;
  bool Play3D( const rumPosition& i_rcPos, float i_fVolume ) override;
  void Stop( float i_fFadeTime ) override;

protected:

  bool InitData() override;
  void OnMinMaxDistanceChanged( float i_fMin, float i_fMax ) override;

private:

  using super = rumSound;
};

#endif // !USE_FMOD
