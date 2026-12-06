# SPDX-License-Identifier: GPL-3.0-or-later
# The Archipelago layer. It uses the randomizer (psmodern_rando) as it is and
# never changes it.

# What a slot is to PSModern, without networking (IDs, slot data, placement).
add_library(psmodern_ap_core STATIC core/slot.cpp core/state.cpp core/game.cpp)
target_include_directories(psmodern_ap_core PUBLIC ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}
                           PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/json)
target_link_libraries(psmodern_ap_core PUBLIC psmodern_rando)

# Writes the apworld's data from the randomizer's catalog (see ap/README.md).
add_executable(psmodern_ap_export export/ap_export.cpp)
target_link_libraries(psmodern_ap_export PRIVATE psmodern_ap_core)

# Says whether the randomizer's logic can finish a placement the apworld wrote.
add_executable(psmodern_ap_check export/ap_check.cpp)
target_link_libraries(psmodern_ap_check PRIVATE psmodern_rando)

# The client: a connection to an Archipelago server (apclientpp and its
# header-only dependencies in third_party/, OpenSSL for wss://). Desktop
# only for now.
option(PSMODERN_ARCHIPELAGO "Build the Archipelago client" ON)
if(PSMODERN_ARCHIPELAGO AND NOT ANDROID)
  set(_ap_third ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
  # The library's one translation unit, as C++17 (websocketpp does not
  # compile as C++20).
  add_library(psmodern_ap_network STATIC client/network.cpp)
  set_target_properties(psmodern_ap_network PROPERTIES CXX_STANDARD 17)
  target_include_directories(psmodern_ap_network PUBLIC ${PROJECT_SOURCE_DIR})
  target_include_directories(psmodern_ap_network SYSTEM PRIVATE
    ${_ap_third}/apclientpp ${_ap_third}/wswrap/include ${_ap_third}/websocketpp
    ${_ap_third}/asio/include ${_ap_third}/json)
  target_compile_definitions(psmodern_ap_network PRIVATE AP_NO_SCHEMA ASIO_STANDALONE _WEBSOCKETPP_CPP11_THREAD_)
  target_compile_options(psmodern_ap_network PRIVATE -Wno-deprecated-declarations)
  find_package(Threads REQUIRED)
  target_link_libraries(psmodern_ap_network PRIVATE Threads::Threads)
  if(WIN32)
    target_compile_definitions(psmodern_ap_network PRIVATE _WIN32_WINNT=0x0601 WIN32_LEAN_AND_MEAN)
    target_link_libraries(psmodern_ap_network PRIVATE crypt32 ws2_32 mswsock)
  endif()
  find_package(OpenSSL)
  if(OpenSSL_FOUND)
    target_link_libraries(psmodern_ap_network PRIVATE OpenSSL::SSL OpenSSL::Crypto)
  else()
    message(WARNING "OpenSSL not found: the Archipelago client is built without wss://, which archipelago.gg rooms need")
    target_compile_definitions(psmodern_ap_network PRIVATE WSWRAP_NO_SSL)
  endif()
  # Archipelago servers compress messages (permessage-deflate) when the client can.
  find_package(ZLIB)
  if(ZLIB_FOUND)
    target_link_libraries(psmodern_ap_network PRIVATE ZLIB::ZLIB)
  else()
    target_compile_definitions(psmodern_ap_network PRIVATE WSWRAP_NO_COMPRESSION)
  endif()

  # The connection: slot data, scouts, the slot's folder.
  add_library(psmodern_ap_client STATIC client/connection.cpp client/link.cpp)
  target_link_libraries(psmodern_ap_client PUBLIC psmodern_ap_core PRIVATE psmodern_ap_network)
  add_executable(psmodern_ap_connect client/ap_connect.cpp)
  target_link_libraries(psmodern_ap_connect PRIVATE psmodern_ap_client)
endif()

# The game's ARCHIPELAGO entry: its screen, linked into the desktop game.
if(TARGET psmodern_ap_client AND TARGET psmodern)
  add_library(psmodern_ap_app STATIC app/archipelago_screen.cpp app/seed_layer.cpp)
  target_link_libraries(psmodern_ap_app PUBLIC psmodern_ap_client psmodern_app)
  target_link_libraries(psmodern PRIVATE psmodern_ap_app)
  target_compile_definitions(psmodern PRIVATE PSMODERN_ARCHIPELAGO)
endif()

# The client's tests (no server needed): IDs, slot data, placement, the
# catalog fingerprint against the apworld's data.py, the ARCHIPELAGO screen.
if(BUILD_TESTING AND TARGET psmodern_ap_app)
  add_executable(psmodern_ap_client_tests tests/ap_client_tests.cpp)
  target_link_libraries(psmodern_ap_client_tests PRIVATE psmodern_ap_app)
  target_compile_definitions(psmodern_ap_client_tests PRIVATE "PSMODERN_SOURCE_DIR=\"${PROJECT_SOURCE_DIR}\"")
  add_test(NAME ap_client COMMAND psmodern_ap_client_tests "${PSMODERN_ROM_US}")
  set_tests_properties(ap_client PROPERTIES SKIP_RETURN_CODE 77 LABELS "fast;rom")
endif()

# The in-game link against a real server (ap/tools/link_check.py drives it).
if(TARGET psmodern_ap_client)
  add_executable(psmodern_ap_link_check client/link_check.cpp)
  target_link_libraries(psmodern_ap_link_check PRIVATE psmodern_ap_client)
endif()

# The layer inside the running game, offline, on the first-dungeon recording.
if(BUILD_TESTING AND TARGET psmodern_ap_app)
  add_executable(psmodern_ap_session_tests tests/ap_session_tests.cpp)
  target_link_libraries(psmodern_ap_session_tests PRIVATE psmodern_ap_app psmodern_replay)
  if(PSMODERN_ROM_TESTS AND PSMODERN_ROM_US)
    add_test(NAME rom_us_ap_session COMMAND psmodern_ap_session_tests "${PSMODERN_ROM_US}"
             "${PROJECT_SOURCE_DIR}/recordings/us" "${CMAKE_CURRENT_BINARY_DIR}/ap-us")
    set_tests_properties(rom_us_ap_session PROPERTIES SKIP_RETURN_CODE 77 LABELS "rom;fast")
  endif()
endif()
