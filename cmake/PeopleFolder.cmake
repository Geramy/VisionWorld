# The people files of an app. VW_PEOPLE_DIR may name several folders, the newest first: the first
# one whose format PersonFile.hpp knows is taken, so no app gets people that it cannot draw.
set(VW_PEOPLE_DIR "" CACHE STRING
    "What tools/avatar/pack_people.py wrote. Without it the others are simple figures")

# The number that `name` has in PersonFile.hpp.
function(vw_person_format name result)
    set(header "${PROJECT_SOURCE_DIR}/projects/VWClientCore/include/VWClientCore/Body/PersonFile.hpp")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${header}")
    file(STRINGS "${header}" line REGEX " ${name} = [0-9]+")
    string(REGEX REPLACE ".* ${name} = ([0-9]+).*" "\\1" number "${line}")
    if(NOT number MATCHES "^[0-9]+$")
        message(FATAL_ERROR "${name} is not in ${header}")
    endif()
    set(${result} ${number} PARENT_SCOPE)
endfunction()

function(vw_find_people result)
    vw_person_format(kVersion newest)
    vw_person_format(kOldestVersion oldest)
    set(${result} "" PARENT_SCOPE)
    foreach(folder IN LISTS VW_PEOPLE_DIR)
        file(GLOB people CONFIGURE_DEPENDS "${folder}/*.vwperson")
        set(is_known ON)
        foreach(person IN LISTS people)
            # After the mark of eight letters, the lowest byte first.
            file(READ "${person}" format OFFSET 8 LIMIT 1 HEX)
            math(EXPR format "0x${format}")
            if(format LESS oldest OR format GREATER newest)
                message(WARNING "${person} has format ${format}, this app knows ${oldest} to ${newest}")
                set(is_known OFF)
            endif()
        endforeach()
        if(people AND is_known)
            message(STATUS "People of ${folder}")
            file(GLOB others CONFIGURE_DEPENDS "${folder}/*.vwform" "${folder}/*.ktx")
            set(${result} ${people} ${others} PARENT_SCOPE)
            return()
        endif()
    endforeach()
    message(NOTICE "No people in this app: VW_PEOPLE_DIR is \"${VW_PEOPLE_DIR}\" and has no "
        ".vwperson files that it knows. The others will be simple figures.")
endfunction()
