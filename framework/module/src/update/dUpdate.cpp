#include "update/dUpdate.h"

#include "game/dProcessTable.h"
#include "net/dAcConnection.h"
#include "nn/os/os_Thread.h"
#include "oml/framework/dProcessManager.h"
#include "sead/seadHeap.h"
#include "settings/dSettings.h"
#include "ssys/ma/dAllocator.h"
#include "ssys/ma/lyt/lyt_Api.h"
#include "update/dHttpsClient.h"
#include "update/dUpdateFiles.h"
#include "update/dUpdatePack.h"
#include "update/dUpdateStatus.h"

namespace leaf {
namespace update {
namespace {
const u32 STACK_SIZE = 0x7000;
const s32 THREAD_PRIORITY = 20; // (behind the threads of the game)
// how long the end of the game waits for it
const s64 END_TIME_MAX = 15LL * 1000 * 1000 * 1000;
const u32 PART_SIZE = 0x2000;
const u32 URL_SIZE = 200;
const char* const URL_GITHUB = "https://github.com/";
const char* const URL_LATEST = "/releases/latest";
const char URL_TAG[] = "/releases/tag/v";

// everything the thread needs, in the heap of the layouts
struct Work
{
    const Source* source;
    void (*function)(Work* work);
    State result; // (when it is over)
    nn::os::Thread* GetThread() { return reinterpret_cast<nn::os::Thread*>(threadMemory); }

    alignas(4) u8 threadMemory[sizeof(nn::os::Thread)];
    HttpsClient client;
    Pack pack;
    u8 part[PART_SIZE];
    alignas(8) u8 stack[STACK_SIZE];
};
Work* s_pWork = NULL;

struct Url
{
    Url() : length(0) { text[0] = 0; }
    Url& operator<<(const char* part)
    {
        while (*part != 0 && length < URL_SIZE - 1) {
            text[length++] = *part++;
        }
        text[length] = 0;
        return *this;
    }

    char text[URL_SIZE];
    u32 length;
};

// "https://github.com/<repository>/releases/latest" leads to ".../releases/tag/v<version>"
void Check(Work* work)
{
    HttpsClient& client = work->client;
    if (!client.Open()) {
        return;
    }
    const char* target = client.FindRedirect((Url() << URL_GITHUB << work->source->repository << URL_LATEST).text);
    if (target != NULL) {
        const Url tag = Url() << URL_GITHUB << work->source->repository << URL_TAG;
        const char* version = target + tag.length;
        if (std::memcmp(target, tag.text, tag.length) == 0 && strlen(version) < VERSION_SIZE &&
            IsNewer(version, work->source->version)) {
            std::memcpy(g_Status.version, version, strlen(version) + 1);
            work->result = STATE_FOUND;
        }
    }
    client.Close();
}

// the pack of this version of the game, up to the signature
bool ReadPack(Work* work)
{
    HttpsClient& client = work->client;
    Pack& pack = work->pack;
    const Url url = Url() << URL_GITHUB << work->source->repository << "/releases/download/v" << g_Status.version << "/update-"
                          << LeafTitleId << ".bin";
    if (!client.Get(url.text) || !client.Read(&pack.header, sizeof(pack.header)) ||
        !pack.IsHeaderValid(work->source->version) || !client.Read(pack.files, pack.GetListSize())) {
        return false;
    }
    u8 signature[Source::KEY_SIZE];
    return client.Read(signature, sizeof(signature)) && pack.IsSigned(signature, work->source->key);
}

bool Download(Work* work, UpdateFiles* files)
{
    const Pack& pack = work->pack;
    g_Status.totalSize = pack.header.dataSize;
    for (u32 i = 0; i < pack.header.fileNum; i++) {
        if (!files->Create(i)) {
            return false;
        }
        u32 rest = pack.files[i].size;
        while (rest != 0) {
            const u32 size = rest < PART_SIZE ? rest : PART_SIZE;
            if (g_Status.isCancelled || !work->client.Read(work->part, size) || !files->Write(work->part, size)) {
                return false;
            }
            rest -= size;
            g_Status.loadedSize = g_Status.loadedSize + size;
        }
        if (!files->Finish(i, work->part, PART_SIZE)) {
            return false;
        }
    }
    return true;
}

void Load(Work* work)
{
    HttpsClient& client = work->client;
    if (!client.Open()) {
        return;
    }
    if (!ReadPack(work)) {
        client.Close();
        return;
    }
    UpdateFiles files(work->pack);
    const bool isLoaded = files.IsMounted() && Download(work, &files);
    client.Close();
    if (isLoaded && !g_Status.isCancelled) {
        g_Status.state = STATE_INSTALLING;
        if (files.Install()) {
            work->result = STATE_INSTALLED;
            return;
        }
    }
    files.DeleteNewFiles();
}

void RunThread(uptr argument)
{
    Work* work = reinterpret_cast<Work*>(argument);
    work->function(work);
}

const nn::os::Thread::TypeInfo ARGUMENT_TYPE = {
    sizeof(uptr),
    [](const void* from, void* to) { *static_cast<uptr*>(to) = *static_cast<const uptr*>(from); },
    [](void*) {},
    [](void (*function)(uptr), const void* argument) { function(*static_cast<const uptr*>(argument)); },
};

// state: until the thread is over; then it is the result of the function, or failed if it has none
void Start(const Source& source, void (*function)(Work* work), State state, State failed)
{
    sead::Heap* heap = ssys::ma::lyt::GetAllocator()->m_pHeap;
    g_Status.state = failed;
    Work* work = static_cast<Work*>(heap->tryAlloc(sizeof(Work), alignof(Work)));
    if (work == NULL) {
        return;
    }
    std::memset(work, 0, sizeof(Work));
    work->source = &source;
    work->function = function;
    work->result = failed;
    work->client.Initialize(&g_Status.isCancelled);
    const uptr argument = reinterpret_cast<uptr>(work);
    g_Status.state = state;
    if (work->GetThread()
            ->TryInitializeAndStartImpl(ARGUMENT_TYPE, RunThread, &argument, reinterpret_cast<uptr>(work->stack + STACK_SIZE),
                                        THREAD_PRIORITY, nn::os::Thread::CORE_DEFAULT, false)
            .IsFailure()) {
        g_Status.state = failed;
        heap->free(work);
        return;
    }
    s_pWork = work;
}

// timeout: in nanoseconds
bool IsThreadOver(nn::os::Thread* thread, s64 timeout)
{
    // (WaitSynchronization1)
    register u32 r0 asm("r0") = thread->m_Handle;
    register u32 r1 asm("r1") = 0;
    register u32 r2 asm("r2") = static_cast<u32>(timeout);
    register u32 r3 asm("r3") = static_cast<u32>(timeout >> 32);
    asm volatile("svc 0x24" : "+r"(r0), "+r"(r1), "+r"(r2), "+r"(r3) : : "r12", "memory");
    return r0 == 0;
}

void UpdateThread()
{
    if (!IsThreadOver(s_pWork->GetThread(), 0)) {
        return;
    }
    s_pWork->GetThread()->~Thread();
    const State result = s_pWork->result;
    // (if it was too late to cancel, the player has to know that the files are new)
    g_Status.state = g_Status.isCancelled && result != STATE_INSTALLED ? STATE_OVER : result;
    ssys::ma::lyt::GetAllocator()->m_pHeap->free(s_pWork);
    s_pWork = NULL;
}

void EndThread()
{
    if (s_pWork == NULL) {
        return;
    }
    Cancel();
    if (IsThreadOver(s_pWork->GetThread(), END_TIME_MAX)) {
        UpdateThread();
    }
}
} // namespace

void Run(const Source& source)
{
    const bool isTitle =
        oml::framework::ProcessManager::Get()->FindProcess(game::PROC_BS_TITLE, NULL) != NULL;
    if (s_pWork != NULL) {
        // (the game may need the network soon)
        if (!isTitle) {
            Cancel();
        }
        UpdateThread();
        return;
    }
    if (g_Status.state == STATE_IDLE && isTitle && settings::g_MenuSettings.isUpdateIgnored == 0 &&
        net::AcConnection::s_pInstance != NULL && ssys::ma::lyt::GetAllocator() != NULL) {
        g_Status.end = EndThread;
        Start(source, Check, STATE_CHECKING, STATE_OVER);
    } else if (g_Status.state == STATE_FOUND && g_Status.isAccepted) {
        Start(source, Load, STATE_LOADING, STATE_FAILED);
    }
}
} // namespace update
} // namespace leaf
