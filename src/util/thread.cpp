#include "thread.h"
#include "util_likely.h"
#include "util_string.h"
#include "./log/log.h"

#include <algorithm>
#include <atomic>

#ifdef _WIN32

namespace dxvk {

  HANDLE createThreadRetrying(LPTHREAD_START_ROUTINE proc, void* arg, uint32_t retryMs) {
    DWORD start = ::GetTickCount();
    DWORD pause = 10;
    DWORD noted = 0;
    HANDLE handle;

    while (!(handle = ::CreateThread(nullptr, 0x100000, proc, arg,
        STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr))) {
      DWORD waited = ::GetTickCount() - start;

      if (waited >= retryMs)
        break;

      if (!noted || waited - noted >= 5000) {
        Logger::warn(str::format("DXVK: No thread could be created for ", waited, " ms, trying again"));
        noted = waited ? waited : 1;
      }

      ::Sleep(pause);
      pause = std::min<DWORD>(pause * 2, 1000);
    }

    return handle;
  }

}

namespace dxvk::this_thread {

  bool isInModuleDetachment() {
    using PFN_RtlDllShutdownInProgress = BOOLEAN (WINAPI *)();

    static auto RtlDllShutdownInProgress = reinterpret_cast<PFN_RtlDllShutdownInProgress>(
      ::GetProcAddress(::GetModuleHandleW(L"ntdll.dll"), "RtlDllShutdownInProgress"));

    return RtlDllShutdownInProgress();
  }

}

#else

namespace dxvk::this_thread {

  static std::atomic<uint32_t> g_threadCtr = { 0u };
  static thread_local uint32_t g_threadId  = 0u;

  // This implementation returns thread ids unique to the current instance.
  // ie. if you use this across multiple .so's then you might get conflicting ids.
  //
  // This isn't an issue for us, as it is only used by the spinlock implementation,
  // but may be for you if you use this elsewhere.
  uint32_t get_id() {
    if (unlikely(!g_threadId))
      g_threadId = ++g_threadCtr;

    return g_threadId;
  }

}

#endif
