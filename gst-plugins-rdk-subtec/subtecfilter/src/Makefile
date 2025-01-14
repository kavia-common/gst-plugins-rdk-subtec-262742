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
TARGET_PLUGIN_NAME = libsubtecfilter
TARGET_LA_NAME     = ${TARGET_PLUGIN_NAME}.la
TARGET_SO_NAME     = ${TARGET_PLUGIN_NAME}.so
TARGET       = ${GSTREAMER_TOP}/${TARGET_LA_NAME}
TARGET_SO    = ${GSTREAMER_TOP}/${TARGET_SO_NAME}

SOURCES      = gst_subtecfilter.c 
SOURCES      += gst_subtecfilter_soc.c

OBJECTS := $(SOURCES:.c=.o)
LOBJECTS := $(SOURCES:.c=.lo)
