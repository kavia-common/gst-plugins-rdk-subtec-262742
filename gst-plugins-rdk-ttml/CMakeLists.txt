##############################################################################
# Copyright © 2018 Liberty Global B.V. and its Licensors.
# All rights reserved.
# Licensed by RDK Management, LLC under the terms of the RDK license.
# ============================================================================
# Liberty Global B.V. CONFIDENTIAL AND PROPRIETARY
# ============================================================================
# This file (and its contents) are the intellectual property of Liberty Global B.V.
# It may not be used, copied, distributed or otherwise disclosed in whole or in
# part without the express written permission of Liberty Global B.V.
# The RDK License agreement constitutes express written consent by Liberty Global.
# ============================================================================
# This software is the confidential and proprietary information of Liberty Global B.V.
# ("Confidential Information"). You shall not disclose this source code or
# such Confidential Information and shall use it only in accordance with the
# terms of the license agreement you entered into.
#
# LIBERTY GLOBAL B.V. MAKES NO REPRESENTATIONS OR WARRANTIES ABOUT THE
# SUITABILITY OF THE SOFTWARE, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT
# LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
# PARTICULAR PURPOSE, OR NON-INFRINGEMENT. LIBERTY GLOBAL B.V. SHALL NOT BE LIABLE FOR
# ANY DAMAGES SUFFERED BY LICENSEE NOR SHALL THEY BE RESPONSIBLE AS A RESULT
# OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.
##############################################################################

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
