#pragma once
#include <ntifs.h>
#include <ntdef.h>

// Kernel-side exports we need but can't include from headers directly.
extern "C"
{
    NTKERNELAPI NTSTATUS NTAPI PsSetThreadWin32Thread(
        PETHREAD thread, PVOID win32thread, PVOID* old_win32thread);
}

// gpKernelHandleTable and the session process are sourced at runtime
// by finding win32kbase.sys in the loaded module list and scanning its export table.
// Fill these in from your own initialization code.
inline PVOID g_kernel_handle_table = nullptr;
inline PEPROCESS g_session_process  = nullptr;

// TAG_THREAD_INFO is undocumented. Only the fields we actually use are defined here.
struct TAG_THREAD_INFO
{
    PVOID    unknown0;
    PVOID    unknown1;
    PETHREAD thread;
    // ... more fields follow in the actual structure
};

namespace dkom
{
    // Returns the TAG_THREAD_INFO entry for a given HWND from gpKernelHandleTable.
    // Indexes by the low 16 bits of the handle.
    // Caller must be attached to the session process via KeStackAttachProcess.
    inline TAG_THREAD_INFO* get_context(HWND hwnd)
    {
        if (!g_kernel_handle_table || !hwnd) return nullptr;

        const uint16_t word_change = static_cast<uint16_t>(
            reinterpret_cast<uintptr_t>(hwnd));

        // Each handle table entry is 24 bytes: (index + index*2) * 8 + base + 8.
        const uintptr_t entry_address =
            reinterpret_cast<uintptr_t>(g_kernel_handle_table)
            + static_cast<uintptr_t>(word_change + (word_change * 2u)) * 8u
            + 0x8u;

        return reinterpret_cast<TAG_THREAD_INFO*>(entry_address);
    }

    // Swaps the Win32 thread context of target_thread to win32thread_ctx.
    // This effectively redirects window messages for handles owned by target_thread.
    // Caller must be attached to the session process.
    inline NTSTATUS set_context(PETHREAD target_thread, PVOID win32thread_ctx)
    {
        PVOID old_ctx = nullptr;
        return PsSetThreadWin32Thread(target_thread, win32thread_ctx, &old_ctx);
    }
}
