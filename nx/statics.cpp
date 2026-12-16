#include "radcore/radlinkedclass.h"
class radSoundClip;
class radSoundStreamPlayer;
class radSoundVoiceGcn;
template<> radSoundClip *radLinkedClass<radSoundClip>::s_pLinkedClassHead=nullptr;
template<> radSoundStreamPlayer *radLinkedClass<radSoundStreamPlayer>::s_pLinkedClassHead=nullptr;
template<> radSoundVoiceGcn *radLinkedClass<radSoundVoiceGcn>::s_pLinkedClassHead=nullptr;
