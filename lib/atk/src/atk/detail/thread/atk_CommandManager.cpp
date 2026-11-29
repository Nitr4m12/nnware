#include <nn/atk/atk_CommandManager.h>

#include <algorithm>

namespace nn::atk::detail {

CommandBuffer::CommandBuffer() = default;

CommandBuffer::~CommandBuffer() = default;

void CommandBuffer::Finalize() {}

void CommandBuffer::Initialize(void* commandBuffer, size_t commandBufferSize) {
    m_CommandMemoryAreaBegin = 0;
    m_CommandMemoryAreaEnd = 0;
    m_CommandMemoryAreaZeroFlag = false;

    m_CommandMemoryArea = static_cast<uint32_t*>(commandBuffer);
    m_CommandMemoryAreaSize = commandBufferSize / sizeof(uint32_t);
}

void* CommandBuffer::AllocMemory(size_t size) {
    if (m_CommandMemoryAreaZeroFlag)
        return nullptr;

    void* ptr{};

    const size_t count{(size + 3) / sizeof(uint32_t)};
    volatile uintptr_t curEnd{m_CommandMemoryAreaEnd};
    if (curEnd > m_CommandMemoryAreaBegin) {
        if (m_CommandMemoryAreaBegin + count > curEnd)
            return nullptr;

        ptr = m_CommandMemoryAreaBegin + m_CommandMemoryArea;
        m_CommandMemoryAreaBegin += count;
    } else if (m_CommandMemoryAreaBegin + count <= m_CommandMemoryAreaSize) {
        ptr = m_CommandMemoryAreaBegin + m_CommandMemoryArea;
        m_CommandMemoryAreaBegin += count;
    } else {
        if (count > curEnd)
            return nullptr;

        ptr = m_CommandMemoryArea;
        m_CommandMemoryAreaBegin = count;
    }

    Command* command{static_cast<Command*>(ptr)};
    if (command != nullptr) {
        if (m_CommandMemoryAreaBegin == curEnd)
            m_CommandMemoryAreaZeroFlag = true;

        command->memory_next = m_CommandMemoryAreaBegin;
    }

    return command;
}

void CommandBuffer::FreeMemory(Command* lastCommand) {
    m_CommandMemoryAreaEnd = lastCommand->memory_next;
    m_CommandMemoryAreaZeroFlag = false;
}

size_t CommandBuffer::GetCommandBufferSize() const {
    return m_CommandMemoryAreaSize * sizeof(uint32_t);
}

size_t CommandBuffer::GetAllocatableCommandSize() const {
    if (m_CommandMemoryAreaZeroFlag)
        return 0;

    size_t count{0};

    volatile uintptr_t curBegin{m_CommandMemoryAreaBegin};
    volatile uintptr_t curEnd{m_CommandMemoryAreaEnd};

    if (curEnd > curBegin)
        count = curEnd - curBegin;
    else
        count = std::max(m_CommandMemoryAreaSize - curBegin, static_cast<size_t>(curEnd));

    return count * sizeof(uint32_t);
}

size_t CommandBuffer::GetAllocatedCommandBufferSize() const {
    if (m_CommandMemoryAreaZeroFlag)
        return GetCommandBufferSize();

    size_t count{0};

    volatile uintptr_t curBegin{m_CommandMemoryAreaBegin};
    volatile uintptr_t curEnd{m_CommandMemoryAreaEnd};

    if (curEnd > curBegin)
        count = curBegin + (m_CommandMemoryAreaSize - curEnd);
    else
        count = curBegin - curEnd;

    return count * sizeof(uint32_t);
}

CommandManager::CommandManager() = default;

CommandManager::~CommandManager() {
    Finalize();
}

void CommandManager::Finalize() {
    if (m_IsInitializedSendMessageQueue) {
        os::FinalizeMessageQueue(&m_SendCommandQueue);
        m_IsInitializedSendMessageQueue = false;
    }

    if (m_IsInitializedRecvMessageQueue) {
        os::FinalizeMessageQueue(&m_RecvCommandQueue);
        m_IsInitializedRecvMessageQueue = false;
    }

    m_Available = false;
}

void CommandManager::Initialize(void* commandBuffer, size_t commandBufferSize,
                                ProcessCommandListFunc func) {
    m_pProcessCommandListFunc = func;
    m_pRequestProcessCommandFunc = nullptr;
    m_CommandBuffer.Initialize(commandBuffer, commandBufferSize);
    m_CommandListBegin = nullptr;
    m_CommandListEnd = nullptr;
    m_CommandTag = 0;

    if (!m_IsInitializedSendMessageQueue) {
        os::InitializeMessageQueue(&m_SendCommandQueue, m_SendCommandQueueBuffer,
                                   SendCommandQueueCount);
        m_IsInitializedSendMessageQueue = true;
    }

    if (!m_IsInitializedRecvMessageQueue) {
        os::InitializeMessageQueue(&m_RecvCommandQueue, m_RecvCommandQueueBuffer,
                                   RecvCommandQueueCount);
        m_IsInitializedRecvMessageQueue = true;
    }

    m_CommandListCount = 0;
    m_Available = true;
}

void* CommandManager::AllocMemory(size_t size, bool forceProcessCommandFlag) {
    void* ptr{TryAllocMemory(size)};
    if (ptr != nullptr) {
        ++m_AllocatedCommandCount;
        return ptr;
    }

    RecvCommandReply();
    ptr = TryAllocMemory(size);
    if (ptr != nullptr) {
        ++m_AllocatedCommandCount;
        return ptr;
    }

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
    if (!forceProcessCommandFlag)
        return nullptr;
#endif

    while (ptr == nullptr) {
#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        ProcessCommand();
#else
        if (m_CommandListBegin != nullptr) {
            uint32_t tag{FlushCommand(true, forceProcessCommandFlag)};
            WaitCommandReply(tag);
        } else {
            RecvCommandReplySync();
        }
#endif

        ptr = TryAllocMemory(size);
    }

    ++m_AllocatedCommandCount;
    return ptr;
}

void* CommandManager::TryAllocMemory(size_t size) {
    return m_CommandBuffer.AllocMemory(size);
}

void CommandManager::RecvCommandReply() {
    uintptr_t msg;
    while (os::TryReceiveMessageQueue(&msg, &m_RecvCommandQueue)) {
        Command* commandList{reinterpret_cast<Command*>(msg)};
        FinalizeCommandList(commandList);
    }
}

bool CommandManager::ProcessCommand() {
    uintptr_t msg;
    bool result{os::TryReceiveMessageQueue(&msg, &m_SendCommandQueue)};
    if (!result)
        return false;

    --m_CommandListCount;

    Command* commandList{reinterpret_cast<Command*>(msg)};
    if (commandList->id != InvalidCommand)
        m_pProcessCommandListFunc(commandList);

    os::SendMessageQueue(&m_RecvCommandQueue, msg);
#if NN_WARE_VER < NN_MAKE_VER(3, 5, 1)
    RecvCommandReply();
#endif
    return true;
}

uint32_t CommandManager::PushCommand(Command* command) {
    if (m_CommandListEnd != nullptr)
        m_CommandListEnd->next = command;
    else
        m_CommandListBegin = command;

    m_CommandListEnd = command;
    command->next = nullptr;
    return m_CommandTag;
}

uint32_t CommandManager::FlushCommand(bool forceFlag) {
    return FlushCommand(forceFlag, true);
}

uint32_t CommandManager::FlushCommand(bool forceFlag,
                                      [[maybe_unused]] bool forceProcessCommandFlag) {
    if (m_CommandListBegin == nullptr) {
        if (!forceFlag)
            return 0;

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        Command* command{AllocCommand<Command>()};
#else
        Command* command{AllocCommand<Command>(false)};
#endif
        command->id = InvalidCommand;
        PushCommand(command);
    }

    uintptr_t msg{reinterpret_cast<uintptr_t>(m_CommandListBegin)};
    uint32_t tag{m_CommandTag};
    ++m_CommandListCount;
    if (!os::TrySendMessageQueue(&m_SendCommandQueue, msg)) {
        if (!forceFlag)
            return 0;

        if (m_pRequestProcessCommandFunc != nullptr)
            m_pRequestProcessCommandFunc();

#if NN_WARE_VER < NN_MAKE_VER(3, 0, 0)
        if (forceProcessCommandFlag)
            ProcessCommand();
#endif

        os::SendMessageQueue(&m_SendCommandQueue, msg);
    }

    m_CommandListBegin->tag = tag;
    ++m_CommandTag;
    m_CommandListBegin = nullptr;
    m_CommandListEnd = nullptr;

    return tag;
}

void CommandManager::FinalizeCommandList(Command* commandList) {
    Command* command{commandList};

    m_FinishCommandTag = command->tag;
    while (commandList != nullptr) {
        command = commandList;
        --m_AllocatedCommandCount;
        commandList = command->next;
    }
    m_CommandBuffer.FreeMemory(command);
}

bool CommandManager::IsFinishCommand(uint32_t tag) const {
    const uint32_t limit{(tag - m_FinishCommandTag) >> 30};

    if (tag > m_FinishCommandTag)
        return limit != 0;

    return ((m_FinishCommandTag - tag) >> 30) == 0;
}

Command* CommandManager::RecvCommandReplySync() {
    uintptr_t msg;
    bool result{os::TryReceiveMessageQueue(&msg, &m_RecvCommandQueue)};

    if (!result) {
        if (m_pRequestProcessCommandFunc != nullptr)
            m_pRequestProcessCommandFunc();
        os::ReceiveMessageQueue(&msg, &m_RecvCommandQueue);
    }

    Command* commandList{reinterpret_cast<Command*>(msg)};
    FinalizeCommandList(commandList);
    return commandList;
}

void CommandManager::WaitCommandReply([[maybe_unused]] uint32_t tag) {
#if NN_WARE_VER < NN_MAKE_VER(3, 5, 1)
    while (ProcessCommand()) {
    };
#else
    while (RecvCommandReplySync()->tag != tag) {
    };
#endif
}

size_t CommandManager::GetCommandBufferSize() const {
    return m_CommandBuffer.GetCommandBufferSize();
}

size_t CommandManager::GetAllocatableCommandSize() const {
    return m_CommandBuffer.GetAllocatableCommandSize();
}

size_t CommandManager::GetAllocatedCommandBufferSize() const {
    return m_CommandBuffer.GetAllocatedCommandBufferSize();
}

int CommandManager::GetAllocatedCommandCount() const {
    return m_AllocatedCommandCount;
}

}  // namespace nn::atk::detail
