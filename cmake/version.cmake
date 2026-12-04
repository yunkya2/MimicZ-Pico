# Copyright (c) 2026 Yuichi Nakamura (@yunkya2)
#
# The MIT License (MIT)
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.

function(mimic_z_pico_get_version source_dir output_var)
    execute_process(COMMAND git describe --tags --exact-match HEAD
        WORKING_DIRECTORY "${source_dir}"
        OUTPUT_VARIABLE tag RESULT_VARIABLE tag_status
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    execute_process(COMMAND git status --porcelain --untracked-files=no
        WORKING_DIRECTORY "${source_dir}"
        OUTPUT_VARIABLE changes RESULT_VARIABLE status
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)

    if(tag_status STREQUAL "0" AND status STREQUAL "0" AND changes STREQUAL "")
        if(NOT tag MATCHES "^[A-Za-z0-9][A-Za-z0-9._-]*$")
            message(FATAL_ERROR "Release tag contains characters unsuitable for a filename: ${tag}")
        endif()
        set(version "${tag}")
    else()
        execute_process(COMMAND git rev-parse --short=8 HEAD
            WORKING_DIRECTORY "${source_dir}"
            OUTPUT_VARIABLE revision RESULT_VARIABLE revision_status
            OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        if(revision_status STREQUAL "0" AND NOT revision STREQUAL "")
            set(version "dev-${revision}")
        else()
            set(version "dev-unknown")
        endif()
    endif()

    set(${output_var} "${version}" PARENT_SCOPE)
endfunction()
