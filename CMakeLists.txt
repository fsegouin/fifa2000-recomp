cmake_minimum_required(VERSION 3.20)
set(PSXRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/psxrecomp" CACHE PATH
    "Path to psxrecomp")
if(NOT EXISTS "${PSXRECOMP_ROOT}/runtime/runtime.cmake")
    message(FATAL_ERROR
        "PSXRecomp runtime is missing: ${PSXRECOMP_ROOT}/runtime/runtime.cmake\n"
        "This project expects the psxrecomp framework checkout at ${PSXRECOMP_ROOT}.\n"
        "Run: git submodule update --init --recursive\n"
        "If psxrecomp/ is not a submodule, set -DPSXRECOMP_ROOT=<path-to-psxrecomp>.")
endif()

project(FIFA2000 LANGUAGES C CXX)

# --- Opt-in product surfaces (OFF by default in the framework) -------------
# Scaffold prompts / flags fill these. Without recomp-ui, PSX_RECOMP_UI is OFF.
# The wizard (WIZARD_CMAKE_BLOCK / ENABLE_SETUP_WIZARD) is the first-run disc
# picker; releases are compiled from generated/ C made from the packager's own
# disc with psxrecomp_cli.py generate (generated/ is never committed), so it
# never needs to generate or rebuild anything on a player's machine.
# recomp-ui submodule present (PSX_RECOMP_UI defaults ON).
# Online play: recomp-net and the launcher's NETPLAY page. A match runs the
# widescreen profile and host simulation catalog in src/mods, qualified by
# the contract in netplay/ (read below).
if(EXISTS "${PSXRECOMP_ROOT}/lib/recomp-net/CMakeLists.txt")
    set(PSX_NETPLAY ON CACHE BOOL "Link recomp-net and the netplay launcher" FORCE)
endif()
# First-run setup wizard: enable after testing:
# set(PSX_SETUP_WIZARD ON CACHE BOOL "…" FORCE)
include("${PSXRECOMP_ROOT}/runtime/runtime.cmake")

# This project's own mod catalog. The FRAMEWORK stages it -- together with its
# builtin psx.* packages -- into <exe-dir>/mods/bundled, and refuses to
# configure if a catalog exists here but is not declared. Shared Internal
# Resolution is included even with a builtin allowlist, enabled at 4x on fresh
# profiles, with 1x..32x choices; do not supply a title-local copy of that id.
# Never copy the catalog by hand: a framework rename of the staged directory
# silently breaks hand-copied catalogs.
set(PSX_PRELOADED_MODS "${CMAKE_CURRENT_SOURCE_DIR}/mods/preloaded")
if(NOT IS_DIRECTORY "${PSX_PRELOADED_MODS}")
    set(PSX_PRELOADED_MODS "NONE")
endif()

psxrecomp_add_game_runtime(psx-runtime
    PRELOADED_MODS_DIR "${PSX_PRELOADED_MODS}"
    ENABLE_NETPLAY_IF_PRESENT
    # Played over LAN or Direct IP. A loopback lobby keeps the launcher's
    # Online page off the framework's public default: it reaches only a lobby
    # server the player runs on this machine.
    NETPLAY_LOBBY_URL "ws://127.0.0.1:8765"
    # ENABLE_SETUP_WIZARD
    WINDOW_TITLE "FIFA2000"
    DEFAULT_GAME_CONFIG_PATH "game.toml"
    MAX_PLAYERS 2
    # PGXP hook flavor: sub-pixel vertex precision and perspective-correct
    # textures. Stays off until [video] or the player's PGXP settings arm it.
    PGXP
    # LAUNCHER_BOXART "${CMAKE_CURRENT_SOURCE_DIR}/launcher_assets/img/boxart.tga"
    APP_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/psxrecomp.ico"
    # Trusted plugins selected by the packages in mods/preloaded. Keep them
    # ahead of GEN_FULL_GLOB and CODEGEN_SETUP_SOURCES: the wrapper does not
    # parse EXTRAS_SOURCES, so after one of its list arguments these files
    # would join that list and be dropped from builds without recomp-ui.
    EXTRAS_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/mods/fifa2000_widescreen_plugin.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/mods/fifa2000_pitch_lines.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/mods/fifa2000_player_cull.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/mods/fifa2000_sky.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/mods/fifa2000_scoreboard.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/mods/fifa2000_netplay_host.c"
    # Game C generated locally from your disc (psxrecomp_cli.py generate); it
    # is gitignored. Configuring with -DPSXRECOMP_REQUIRE_GAME_C=ON makes a
    # checkout without it fail instead of building a setup host.
    GEN_MARKER "generated/SLES_023.15_dispatch.c"
    GEN_FULL_GLOB "generated/SLES_023.15_full_*.c"
    CODEGEN_SETUP_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/codegen_setup.c"
)

# The netplay host contract. Its SHA-256 is the catalog rule's qualification,
# so every peer must run a build made from the same contract; editing it
# re-runs configure and changes that identity.
set(_fifa_np_contract "${CMAKE_CURRENT_SOURCE_DIR}/netplay/fifa2000-ws169-macos-arm64.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${_fifa_np_contract}" "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")
file(READ "${_fifa_np_contract}" _fifa_np_json)
file(SHA256 "${_fifa_np_contract}" _fifa_np_sha256)
string(JSON _fifa_np_profile GET "${_fifa_np_json}" profile)
string(JSON _fifa_np_revision GET "${_fifa_np_json}" revision)
string(JSON _fifa_np_compatibility GET "${_fifa_np_json}" title_profile compatibility)
# The lobby lists rooms under the compatibility id, so only peers of the same
# release and simulation contract are seated together.
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" _fifa_np_version LIMIT_COUNT 1)
string(STRIP "${_fifa_np_version}" _fifa_np_version)
string(JSON _fifa_np_aspect GET "${_fifa_np_json}" title_profile aspect)
string(JSON _fifa_np_fp GET "${_fifa_np_json}" fp_contract)
string(JSON _fifa_np_bios_id GET "${_fifa_np_json}" bios image_id)
string(JSON _fifa_np_bios_wordsum GET "${_fifa_np_json}" bios image_wordsum)
# string(JSON) reads a null member as an empty string, and the rule's profile
# field holds 31 bytes: a contract that does not fit must stop configure.
string(LENGTH "${_fifa_np_profile}" _fifa_np_profile_length)
string(LENGTH "${_fifa_np_compatibility}-${_fifa_np_version}" _fifa_np_compatibility_length)
string(LENGTH "${_fifa_np_bios_wordsum}" _fifa_np_wordsum_length)
if(NOT _fifa_np_profile MATCHES "^[A-Za-z0-9._-]+$" OR _fifa_np_profile_length GREATER 31 OR
   NOT _fifa_np_compatibility MATCHES "^[A-Za-z0-9._-]+$" OR
   NOT _fifa_np_version MATCHES "^[A-Za-z0-9._-]+$" OR _fifa_np_compatibility_length GREATER 63 OR
   NOT _fifa_np_revision MATCHES "^[0-9]+$" OR NOT _fifa_np_fp MATCHES "^[0-9]+$" OR
   NOT _fifa_np_bios_id MATCHES "^[A-Za-z0-9._-]+$" OR
   NOT _fifa_np_bios_wordsum MATCHES "^[0-9A-Fa-f]+$" OR NOT _fifa_np_wordsum_length EQUAL 8)
    message(FATAL_ERROR "${_fifa_np_contract}: profile (at most 31 characters), revision, "
        "fp_contract, title_profile.compatibility (at most 63 bytes with VERSION), "
        "bios.image_id and bios.image_wordsum (8 hex digits) must all be set")
endif()
# src/mods implements these contract values as code, so a contract stating
# others must not configure.
string(JSON _fifa_np_plugin GET "${_fifa_np_json}" title_profile plugin)
string(JSON _fifa_np_fit GET "${_fifa_np_json}" title_profile fit_to_window)
string(JSON _fifa_np_rollback GET "${_fifa_np_json}" title_profile rollback)
string(JSON _fifa_np_savestates GET "${_fifa_np_json}" title_profile savestates)
string(JSON _fifa_np_cpu_features GET "${_fifa_np_json}" required_optional_cpu_features)
string(JSON _fifa_np_players GET "${_fifa_np_json}" session players)
string(JSON _fifa_np_occupied GET "${_fifa_np_json}" session occupied_mask)
string(JSON _fifa_np_loading GET "${_fifa_np_json}" session loading)
string(JSON _fifa_np_observer GET "${_fifa_np_json}" session observer)
string(JSON _fifa_np_banks GET "${_fifa_np_json}" session retained_texture_banks)
if(NOT _fifa_np_plugin STREQUAL "fifa2000.widescreen" OR _fifa_np_fit OR
   NOT _fifa_np_rollback OR NOT _fifa_np_savestates OR NOT _fifa_np_cpu_features EQUAL 0 OR
   NOT _fifa_np_players EQUAL 2 OR NOT _fifa_np_occupied EQUAL 3 OR
   _fifa_np_loading OR _fifa_np_observer OR _fifa_np_banks)
    message(FATAL_ERROR "${_fifa_np_contract}: its title profile or session shape differs "
        "from the one src/mods/fifa2000_netplay_host.c and the widescreen profile implement")
endif()
set(_fifa_np_aspects "4:3" "16:9" "21:9")
list(FIND _fifa_np_aspects "${_fifa_np_aspect}" _fifa_np_aspect_index)
if(_fifa_np_aspect_index LESS 0)
    message(FATAL_ERROR "${_fifa_np_contract}: unsupported aspect ${_fifa_np_aspect}")
endif()
string(REGEX REPLACE "(..)" "0x\\1," _fifa_np_bytes "${_fifa_np_sha256}")
string(REGEX REPLACE ",$" "" _fifa_np_bytes "${_fifa_np_bytes}")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/fifa2000-netplay/fifa2000_netplay_contract.h"
    CONTENT "/* Generated from netplay/fifa2000-ws169-macos-arm64.json by CMakeLists.txt. */
#define FIFA2000_NETPLAY_PROFILE \"@_fifa_np_profile@\"
#define FIFA2000_NETPLAY_REVISION @_fifa_np_revision@u
#define FIFA2000_NETPLAY_COMPATIBILITY_ID \"@_fifa_np_compatibility@-@_fifa_np_version@\"
#define FIFA2000_NETPLAY_ASPECT_INDEX @_fifa_np_aspect_index@
#define FIFA2000_NETPLAY_FP_CONTRACT @_fifa_np_fp@u
#define FIFA2000_NETPLAY_BIOS_ID \"@_fifa_np_bios_id@\"
#define FIFA2000_NETPLAY_BIOS_WORDSUM 0x@_fifa_np_bios_wordsum@u
#define FIFA2000_NETPLAY_QUALIFICATION {@_fifa_np_bytes@}
" @ONLY)
target_include_directories(psx-runtime PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/fifa2000-netplay")

# Stage runtime configs next to the exe for direct build/ launches. Only copy
# files that exist, so POST_BUILD never fails when game_options.toml is absent.
foreach(_PSX_RUNTIME_CONFIG game.toml game_options.toml)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_PSX_RUNTIME_CONFIG}")
        add_custom_command(TARGET psx-runtime POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/${_PSX_RUNTIME_CONFIG}"
                "$<TARGET_FILE_DIR:psx-runtime>/${_PSX_RUNTIME_CONFIG}"
            COMMENT "Staging ${_PSX_RUNTIME_CONFIG}"
            VERBATIM)
    endif()
endforeach()
