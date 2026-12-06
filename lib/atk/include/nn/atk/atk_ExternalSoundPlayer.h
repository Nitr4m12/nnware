#pragma once

#include <nn/util/util_IntrusiveList.h>

#include <nn/atk/atk_BasicSound.h>

namespace nn::atk::detail {

class ExternalSoundPlayer {
public:
    using SoundList = util::IntrusiveList<
        BasicSound,
        util::IntrusiveListMemberNodeTraits<BasicSound, &BasicSound::m_ExtSoundPlayerPlayLink>>;

    ExternalSoundPlayer();
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    ~ExternalSoundPlayer();
#else
    virtual ~ExternalSoundPlayer();
#endif

    void StopAllSound(int fadeFrames);

    void PauseAllSound(bool flag, int fadeFrames);
    void PauseAllSound(bool flag, int fadeFrames, PauseMode pauseMode);

    int GetPlayingSoundCount() const { return m_SoundList.size(); }

    void SetPlayableSoundCount(int count);
    int GetPlayableSoundCount() const { return m_PlayableCount; }

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
    bool CanPlaySound(int startPriority);
#else
    virtual bool CanPlaySound(int startPriority);
#endif

    bool AppendSound(BasicSound* sound);
    void RemoveSound(BasicSound* sound);

    void Finalize(SoundActor* actor);

protected:
    BasicSound* GetLowestPrioritySound();

private:
    SoundList m_SoundList;
    int m_PlayableCount{1};
};
#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
static_assert(sizeof(ExternalSoundPlayer) == 0x18);
#else
static_assert(sizeof(ExternalSoundPlayer) == 0x20);
#endif

}  // namespace nn::atk::detail
