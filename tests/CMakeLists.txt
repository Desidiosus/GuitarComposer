# SPDX-License-Identifier: GPL-3.0-or-later
add_subdirectory(engine)

if(GUITARCOMPOSER_BUILD_PLUGIN)
    add_subdirectory(plugin)
endif()
