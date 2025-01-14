##
##
## Copyright (C) 2023 Liberty Global Service B.V.
##
## This library is free software; you can redistribute it and/or
## modify it under the terms of the GNU Lesser General Public
## License as published by the Free Software Foundation;
## version 2.1 of the License.
##
## This library is distributed in the hope that it will be useful,
## but WITHOUT ANY WARRANTY; without even the implied warranty of
## MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
## Lesser General Public License for more details.
##
## You should have received a copy of the GNU Lesser General Public
## License along with this library; if not, write to the Free Software
## Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
##
##

cmake_minimum_required(VERSION 3.2)

#
# Directory with modules
#
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/")

#
# Extra compiler / linker options
#
IF(CMAKE_COMPILER_IS_GNUCXX)
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wextra -Werror -Wformat=2")
ENDIF(CMAKE_COMPILER_IS_GNUCXX)

#
# Packages to use
#
find_package(LibGStreamer REQUIRED)
find_package(LibGStreamerBase REQUIRED)
find_package(LibGlib REQUIRED)

#
# Include directories
#
include_directories(${LIBGSTREAMER_INCLUDE_DIRS})
include_directories(${LIBGSTREAMERBASE_INCLUDE_DIRS})
include_directories(${LIBGLIB_INCLUDE_DIRS})

#
# Documentation
#
set(DOXYGEN_PROJECT_NAME ${PROJECT_NAME})
set(DOXYGEN_INPUT_RECURSIVE "YES")
set(DOXYGEN_INPUT_FOLDERS
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
foreach(arg ${DOXYGEN_INPUT_FOLDERS})
    set(DOXYGEN_INPUT "${DOXYGEN_INPUT} ${arg}")
endforeach(arg ${foo})

# add a target to generate API documentation with Doxygen
find_package(Doxygen)
if(DOXYGEN_FOUND)
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile.in
        ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile @ONLY
    )
    add_custom_target(
        doc
        ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        COMMENT "Generating API documentation with Doxygen" VERBATIM
    )
endif(DOXYGEN_FOUND)

#
# Public headers
#
set(TTMLXML_FILTER_PUBLIC_HEADERS
    gststrttmlxmlfilter.h
)

#
# Sources to compile
#
set(TTMLXML_FILTER_SOURCES
    gststrttmlxmlfilter.cpp
)

#
# Targets
#
set(LIBRARY_NAME "gst-str-ttmlxml-filter")
add_library(${LIBRARY_NAME} SHARED ${TTMLXML_FILTER_SOURCES})
set_property(TARGET ${LIBRARY_NAME} PROPERTY CXX_STANDARD 11)
set_property(TARGET ${LIBRARY_NAME} PROPERTY PUBLIC_HEADER ${TTMLXML_FILTER_PUBLIC_HEADERS})
target_link_libraries(${LIBRARY_NAME} ${LIBGSTREAMER_LIBRARIES})
target_link_libraries(${LIBRARY_NAME} ${LIBGSTREAMERBASE_LIBRARIES})
target_link_libraries(${LIBRARY_NAME} ${LIBGLIB_LIBRARIES})

#
# Install rules
#
install (TARGETS ${LIBRARY_NAME}
         RUNTIME DESTINATION bin
         LIBRARY DESTINATION lib/gstreamer-1.0
         ARCHIVE DESTINATION lib/gstreamer-1.0
)

#------------------
#
# Public headers
#
set(SOCKET_SINK_PUBLIC_HEADERS
    gststrsocketsink.h
)

#
# Sources to compile
#
set(SOCKET_SINK_SOURCES
    gststrsocketsink.cpp
    Packet.cpp
)

#
# Targets
#
set(LIBRARY_NAME2 "gst-str-socket-sink")
add_library(${LIBRARY_NAME2} SHARED ${SOCKET_SINK_SOURCES})
set_property(TARGET ${LIBRARY_NAME2} PROPERTY CXX_STANDARD 11)
set_property(TARGET ${LIBRARY_NAME2} PROPERTY PUBLIC_HEADER ${SOCKET_SINK_PUBLIC_HEADERS})
target_link_libraries(${LIBRARY_NAME2} ${LIBGSTREAMER_LIBRARIES})
target_link_libraries(${LIBRARY_NAME2} ${LIBGSTREAMERBASE_LIBRARIES})
target_link_libraries(${LIBRARY_NAME2} ${LIBGLIB_LIBRARIES})

#
# Install rules
#
install (TARGETS ${LIBRARY_NAME2}
         RUNTIME DESTINATION bin
         LIBRARY DESTINATION lib/gstreamer-1.0
         ARCHIVE DESTINATION lib/gstreamer-1.0
)
