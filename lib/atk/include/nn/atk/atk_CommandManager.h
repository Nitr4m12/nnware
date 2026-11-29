#pragma once

#include <atomic>
#include <nn/os/os_MessageQueue.h>

#include <nn/atk/atk_Command.h>

namespace nn::atk::detail {

class CommandBuffer {
public:
    CommandBuffer();
    // NOLINTNEXTLINE(performance-trivially-destructible)
    ~CommandBuffer();

    void Initialize(void* commandBuffer, size_t commandBufferSize);
    void Finalize();

    void* AllocMemory(size_t size);

    void FreeMemory(Command* lastCommand);

    size_t GetCommandBufferSize() const;
    size_t GetAllocatableCommandSize() const;
    size_t GetAllocatedCommandBufferSize() const;

private:
    uint32_t* m_CommandMemoryArea{};
    size_t m_CommandMemoryAreaSize{0};
    uintptr_t m_CommandMemoryAreaBegin{0};
    uintptr_t m_CommandMemoryAreaEnd{0};
    bool m_CommandMemoryAreaZeroFlag{true};
};
static_assert(sizeof(CommandBuffer) == 0x28);

class CommandManager {
public:
    using ProcessCommandListFunc = void (*)(Command*);
    using RequestProcessCommandFunc = void (*)();

    CommandManager();
    ~CommandManager();

    bool IsAvailable() const { return m_Available; }

    void Initialize(void* commandBuffer, size_t commandBufferSize, ProcessCommandListFunc func);
    void Finalize();

    void SetRequestProcessCommandFunc(RequestProcessCommandFunc func) {
        m_pRequestProcessCommandFunc = func;
    }

    template <typename CommandType>
    CommandType* AllocCommand() {
        return static_cast<CommandType*>(AllocMemory(sizeof(CommandType), true));
    }

    template <typename CommandType>
    CommandType* AllocCommand(bool forceProcessCommandFlag) {
        return static_cast<CommandType*>(AllocMemory(sizeof(CommandType), forceProcessCommandFlag));
    }

    uint32_t PushCommand(Command* command);

    uint32_t FlushCommand(bool forceFlag);
    uint32_t FlushCommand(bool forceFlag, bool forceProcessCommandFlag);

    void RecvCommandReply();
    Command* RecvCommandReplySync();

    void WaitCommandReply(uint32_t tag);

    bool IsFinishCommand(uint32_t tag) const;

    size_t GetCommandBufferSize() const;
    size_t GetAllocatableCommandSize() const;
    size_t GetAllocatedCommandBufferSize() const;

    int GetAllocatedCommandCount() const;

    uint32_t GetCommandListCount() const { return m_CommandListCount; }

    bool ProcessCommand();

private:
    void* AllocMemory(size_t size, bool forceProcessCommandFlag);
    void* TryAllocMemory(size_t size);

    void FinalizeCommandList(Command* commandList);

    static const int SendCommandQueueCount{32};
    static const int RecvCommandQueueCount{SendCommandQueueCount + 1};
    static const uint32_t InvalidCommand{0xffffffff};

    bool m_Available{false};
    ProcessCommandListFunc m_pProcessCommandListFunc{};
    RequestProcessCommandFunc m_pRequestProcessCommandFunc{};
    os::MessageQueueType m_SendCommandQueue;
    uintptr_t m_SendCommandQueueBuffer[SendCommandQueueCount];
    bool m_IsInitializedSendMessageQueue{false};
    os::MessageQueueType m_RecvCommandQueue;
    uintptr_t m_RecvCommandQueueBuffer[RecvCommandQueueCount];
    bool m_IsInitializedRecvMessageQueue{false};
    Command* m_CommandListBegin;
    Command* m_CommandListEnd;
    std::atomic_int m_CommandListCount;
    uint32_t m_CommandTag;
    uint32_t m_FinishCommandTag;
    CommandBuffer m_CommandBuffer;
    int m_AllocatedCommandCount;
};
static_assert(sizeof(CommandManager) == 0x310);

}  // namespace nn::atk::detail
