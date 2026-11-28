#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "fifa2000_netplay_contract.h"
#include "fifa2000_netplay_host.h"
#include "netplay_host_profile.h"

/*
 * Host simulation catalog for online matches. It is qualification metadata,
 * not a gameplay change: the runtime owns CPU detection, the running image's
 * identity, overlay sealing, the capability exchange and the barrier before
 * the first guest cycle. The rule's qualification is the SHA-256 of the
 * contract in netplay/ (CMakeLists.txt reads it into
 * fifa2000_netplay_contract.h), which states the exact context two peers were
 * qualified in. The rule is offered only in that context, so any other host,
 * BIOS, session shape, renderer or aspect is refused before transport.
 */

#if defined(__APPLE__) && defined(__aarch64__)
static int host_context_qualified(const PSXModNetplayHostStartup* c) {
    /* A zero player count or occupied mask means every configured slot. */
    const int players = c->player_count ? c->player_count : c->slot_count;
    const uint32_t occupied = c->occupied_mask ? c->occupied_mask : 3u;
    return c->actual_executable_sha256 && c->cpu.architecture == PSX_HOST_ARCH_ARM64 &&
           c->fp_contract == FIFA2000_NETPLAY_FP_CONTRACT &&
           c->compiled_backends == PSX_HOST_BACKEND_ENHANCED &&
           c->available_backends == PSX_HOST_BACKEND_ENHANCED && c->interpreted_overlays_sealed == 1 &&
           c->builtin_linked_bios == 1 && c->builtin_bios_image_id &&
           strcmp(c->builtin_bios_image_id, FIFA2000_NETPLAY_BIOS_ID) == 0 &&
           c->builtin_bios_image_wordsum == FIFA2000_NETPLAY_BIOS_WORDSUM && c->slot_count == 2 &&
           players == 2 && occupied == 3u && (c->rollback == 0 || c->rollback == 1) &&
           !c->loading_enabled && !c->observer && !c->retained_texture_banks &&
           (c->renderer == 0 || c->renderer == 1) && c->aspect_index == FIFA2000_NETPLAY_ASPECT_INDEX;
}
#endif

int fifa2000_netplay_host_profiles(const PSXModNetplayHostStartup* context, PSXHostProfileCatalog* out) {
    if (!out) return 0;
    out->rules = NULL;
    out->count = 0;
#if defined(__APPLE__) && defined(__aarch64__)
    static const PSXHostProfileRule rule = {
        .profile = FIFA2000_NETPLAY_PROFILE,
        .revision = FIFA2000_NETPLAY_REVISION,
        .priority = 1,
        .flags = PSX_HOST_PROFILE_PORTABLE,
        .implementation_count = 1,
        .qualification = FIFA2000_NETPLAY_QUALIFICATION,
        .implementations = {{PSX_HOST_BACKEND_ENHANCED, 1u << PSX_HOST_ARCH_ARM64, 0}},
    };
    if (!context || !host_context_qualified(context)) return 0;
    out->rules = &rule;
    out->count = 1;
    return 1;
#else
    /* No other operating system or architecture has been qualified. */
    (void)context;
    return 0;
#endif
}
