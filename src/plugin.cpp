// Increased Stash Bag Size - native VISE plugin for GTA VI 1.0.2.1.
//
// Port of Peron4TheWin's ViceHook plugin (https://github.com/Peron4TheWin/IncreasedStashBagSize)
// to the VISE C ABI 1.6+ hook API. VISE's ViceHook compat layer reports
// hookInstall/hookRemove as unavailable, so the original .asi cannot install
// its hook under VISE; this version uses host->register_hook instead.
//
// How it works: the stash-bag capacity is computed from item volume
// categories. We detour the handler of the bulk item-tag lookup native
// ITEMDATABASE::_ITEMDATABASE_DOES_ITEM_HAVE_ANY_TAG (hash 0x3B4847F6025E2FB2,
// RVA 0x03E8CA20 in 1.0.2.1). For the 19-entry loot category query the game
// uses for stash bags, a matching loot item is reported as category 0 - the
// smallest volume bucket - so the capacity bar barely moves. Item values and
// drop rates are untouched.
//
// Always on, no menu, no config. VISE removes the hook automatically on
// shutdown / hot reload / quarantine.

#include <vise.hpp>

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>

// The detour runs on a game thread outside VISE's fault guard: a fault there
// crashes the game. Keep the original plugin's SEH guards on MSVC.
#if defined(_MSC_VER)
#define ISB_TRY __try
#define ISB_EXCEPT __except (1 /* EXCEPTION_EXECUTE_HANDLER */)
#else
#define ISB_TRY if (true)
#define ISB_EXCEPT else
#endif

namespace {

constexpr const char* kName = "IncreasedStashBagSize";
constexpr const char* kVersion = "1.1.0-vise";
constexpr const char* kAuthor = "Peron4TheWin (VISE port)";

// Game build 1.0.2.1 (PE timestamp).
constexpr uint32_t kGameBuildTimestamp = 1794606036u;

// Handler of _ITEMDATABASE_DOES_ITEM_HAVE_ANY_TAG in 1.0.2.1 and its first
// bytes: push rsi; push rdi; sub rsp, 38h.
constexpr uint64_t kTagLookupHandlerRva = 0x03E8CA20u;
constexpr uint8_t kTagLookupHandlerStart[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x38};

// Loot category query: 0x13 (19) tag entries.
constexpr int32_t kLootCategoryCount = 0x13;

// Every game native handler takes one pointer to the call context:
//   +0x00 uint64_t* args
//   +0x08 uint64_t* results
using NativeHandler = void(void* call);

struct ModState {
    vise::Host host{nullptr};
    vise_handle_t hook{};
    NativeHandler* original = nullptr;
};

ModState g_mod;

// Runs on whichever game thread calls the native. Must not call natives or log.
void on_tag_lookup(void* call)
{
    int32_t* out_index = nullptr;

    ISB_TRY {
        const uint64_t* args = *static_cast<uint64_t* const*>(call);
        // Only the 19-entry loot category query used for stash bags.
        // args[3] is the out-pointer that receives the matched category index.
        if (args && static_cast<int32_t>(static_cast<uint32_t>(args[2])) == kLootCategoryCount &&
            args[3] >= 0x10000u)
            out_index = reinterpret_cast<int32_t*>(static_cast<uintptr_t>(args[3]));
    }
    ISB_EXCEPT {
        out_index = nullptr;
    }

    g_mod.original(call);

    if (!out_index)
        return;

    ISB_TRY {
        const uint64_t* results =
            *reinterpret_cast<uint64_t* const*>(static_cast<uint8_t*>(call) + 8);
        // Non-loot items (result false) stay untouched. Loot items get
        // category 0, the smallest volume bucket the capacity bar uses.
        if (results && results[0] != 0)
            *out_index = 0;
    }
    ISB_EXCEPT {
    }
}

const char* why(vise_status_t status)
{
    switch (status) {
    case VISE_ERR_NOT_FOUND:
        return "the handler starts with other bytes (patched by another mod?)";
    case VISE_ERR_NOT_SUPPORTED:
        return "the handler cannot be hooked (see vise.log)";
    case VISE_ERR_ALREADY_REGISTERED:
        return "another plugin already hooks this handler";
    case VISE_ERR_UNAVAILABLE:
        return "the handler is busy or patched by something else";
    case VISE_ERR_OUT_OF_MEMORY:
        return "VISE has no free hook slots";
    default:
        return "see vise.log";
    }
}

// Copies game memory without faulting on an unreadable address.
bool read_bytes(uint64_t address, uint8_t* out, size_t count)
{
    ISB_TRY {
        std::memcpy(out, reinterpret_cast<const void*>(static_cast<uintptr_t>(address)), count);
    }
    ISB_EXCEPT {
        return false;
    }
    return true;
}

void logf(vise_log_level_t level, const char* fmt, ...)
{
    char line[256];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    char full[300];
    std::snprintf(full, sizeof(full), "%s: %s", kName, line);
    g_mod.host.log(level, full);
}

} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    const vise::Host api(host);
    if (const auto status = api.check(); status != VISE_OK)
        return status;
    if (g_mod.host)
        return VISE_ERR_ALREADY_REGISTERED;
    if (const auto status = vise::fill_info(info, kName, kVersion, kAuthor); status != VISE_OK)
        return status;

    g_mod.host = api;

    // Offline SDK host, Linux build and VISE older than ABI 1.6 have no hooks.
    if (!api.has_hooks()) {
        logf(VISE_LOG_WARN, "this VISE host has no function hooks (need ABI 1.6+); mod inactive");
        return VISE_OK;
    }

    vise_target_image_info_v1 image{};
    image.size = sizeof(image);
    const bool have_image = api.target_image(&image) == VISE_OK;
    if (have_image && image.coff_timestamp != kGameBuildTimestamp) {
        logf(VISE_LOG_WARN, "game build timestamp %u, expected %u (1.0.2.1); mod inactive",
             image.coff_timestamp, kGameBuildTimestamp);
        return VISE_OK;
    }

    // `original` is written before the hook goes live.
    const auto status = api.register_hook(kTagLookupHandlerRva, &on_tag_lookup, &g_mod.original,
                                          &g_mod.hook, kTagLookupHandlerStart);
    if (status != VISE_OK) {
        logf(VISE_LOG_WARN, "no hook (status %d): %s; mod inactive", static_cast<int>(status),
             why(status));
        uint8_t b[16]{};
        if (have_image && read_bytes(image.base_address + kTagLookupHandlerRva, b, sizeof(b))) {
            logf(VISE_LOG_WARN,
                 "handler +0x%llX bytes: %02X %02X %02X %02X %02X %02X %02X %02X "
                 "%02X %02X %02X %02X %02X %02X %02X %02X (expected 56 57 48 83 EC 38)",
                 static_cast<unsigned long long>(kTagLookupHandlerRva), b[0], b[1], b[2], b[3],
                 b[4], b[5], b[6], b[7], b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
            if (b[0] == 0xE9 || b[0] == 0xE8 || (b[0] == 0xFF && b[1] == 0x25) ||
                (b[0] == 0x48 && b[1] == 0xB8) || (b[0] == 0x49 && b[1] == 0xBB))
                logf(VISE_LOG_WARN, "the handler starts with a jump: another mod has already "
                                    "hooked it. Try removing other mods one by one.");
        }
        return VISE_OK; // stay loaded, do nothing
    }

    logf(VISE_LOG_INFO, "installed: hooked item-tag lookup handler at +0x%llX",
         static_cast<unsigned long long>(kTagLookupHandlerRva));
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host)
{
    if (g_mod.host.get() != host)
        return;
    // VISE has already removed the hook. A call still inside the detour may be
    // finishing, so `original` is left intact (the trampoline is never freed).
    logf(VISE_LOG_INFO, "shutdown");
    g_mod.hook = {};
    g_mod.host = vise::Host(nullptr);
}
