#pragma once

#include "nn/Result.h"
#include "types.h"

namespace nn::socket {
const s32 AF_INET = 2;
const s32 SOCK_STREAM = 1;

struct HostEnt
{
    char* name;
    char** aliases;
    u16 addressType;
    u16 length;
    u8** addresses; // (NULL at the end)
};
struct SockAddrIn
{
    u8 size;
    u8 family;
    u16 port;      // big endian
    u8 address[4];
};
struct PollFd
{
    s32 socket;
    s32 events;  // Poll...
    s32 results;
};
const s32 POLL_IN = 3;
const s32 POLL_OUT = 8;

// commands of Fcntl
const s32 FCNTL_SET_FLAGS = 4;
const s32 FLAG_NON_BLOCK = 4;

// the most that RecvFromSmall and SendToSmall take
const s32 SMALL_SIZE_MAX = 0x2000;

// the memory of the game for its sockets, with the values it gives to Initialize
const size_t MEMORY_SIZE = 0x50000;
const size_t MEMORY_SIZE_FOR_BUFFERS = 0x10000;
const s32 SESSION_MAX = 4;
extern u8 s_Memory[MEMORY_SIZE];

nn::Result Initialize(uptr memory, size_t size, size_t bufferSize, s32 sessionMax);
nn::Result Finalize();
HostEnt* GetHostByName(const char* name);
namespace detail {
// value gets the result, below 0 is an error
nn::Result Socket(s32* value, s32 family, s32 type, s32 protocol);
nn::Result Connect(s32* value, s32 socket, const u8* address, size_t addressSize);
nn::Result Fcntl(s32* value, s32 socket, s32 command, s32 argument);
nn::Result Poll(s32* value, PollFd* sockets, size_t count, s32 milliseconds);
nn::Result RecvFromSmall(s32* value, s32 socket, u8* buffer, s32 size, s32 flags, u8* address, size_t addressSize);
nn::Result SendToSmall(s32* value, s32 socket, const u8* data, s32 size, s32 flags, const u8* address, size_t addressSize);
nn::Result Close(s32* value, s32 socket);
// a result as an error below 0
s32 ConvertErrorResult(nn::Result result);
} // namespace detail
} // namespace nn::socket
