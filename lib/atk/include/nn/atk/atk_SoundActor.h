#pragma once

#include <nn/atk/atk_ExternalSoundPlayer.h>

namespace nn::atk {

class SoundArchivePlayer;

class SoundActor {
public:
    using ActorPlayer = detail::ExternalSoundPlayer;

    virtual ~SoundActor();

    ActorPlayer* detail_GetActorPlayer(int actorPlayerId) {
        if (static_cast<uint32_t>(actorPlayerId) >= 4)
            return nullptr;

#if NN_WARE_VER < NN_MAKE_VER(1, 0, 0)
        return &m_ActorPlayers[actorPlayerId];
#else
        return m_ActorPlayerList[actorPlayerId];
#endif
    }

    const detail::SoundActorParam& GetActorParam() const { return m_ActorParam; }

private:
    SoundArchivePlayer* m_ArchivePlayer;
    ActorPlayer m_ActorPlayers[4];
#if NN_WARE_VER >= NN_MAKE_VER(1, 0, 0)
    ActorPlayer* m_ActorPlayerList[4];
#endif
    detail::SoundActorParam m_ActorParam;
};

}  // namespace nn::atk
