# SPDX-License-Identifier: GPL-3.0-or-later
function(guitarcomposer_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror
                               $<$<CXX_COMPILER_ID:GNU>:-Wno-maybe-uninitialized>)
    endif()
endfunction()

# JUCE headers are not -Wpedantic clean, so plugin code uses JUCE's recommended set. -Werror is
# applied to the target's own sources only, never to JUCE module sources compiled into it.
function(guitarcomposer_enable_plugin_warnings target)
    target_link_libraries(${target} PRIVATE juce::juce_recommended_warning_flags)
    get_target_property(sources ${target} SOURCES)
    list(FILTER sources INCLUDE REGEX "\\.cpp$")
    if(MSVC)
        set_source_files_properties(${sources} TARGET_DIRECTORY ${target} PROPERTIES COMPILE_OPTIONS /WX)
    else()
        set_source_files_properties(${sources} TARGET_DIRECTORY ${target} PROPERTIES COMPILE_OPTIONS -Werror)
    endif()
endfunction()
