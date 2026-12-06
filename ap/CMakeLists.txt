# SPDX-License-Identifier: GPL-3.0-or-later
# The Archipelago layer. It uses the randomizer (psmodern_rando) as it is and
# never changes it.

# Writes the apworld's data from the randomizer's catalog (see ap/README.md).
add_executable(psmodern_ap_export export/ap_export.cpp)
target_link_libraries(psmodern_ap_export PRIVATE psmodern_rando)

# Says whether the randomizer's logic can finish a placement the apworld wrote.
add_executable(psmodern_ap_check export/ap_check.cpp)
target_link_libraries(psmodern_ap_check PRIVATE psmodern_rando)
