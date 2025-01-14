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
AM_CFLAGS = $(NEXUS_CFLAGS) $(GST_CFLAGS)
AM_LDFLAGS = $(GST_LIBS) $(GSTBASE_LIBS)

plugin_LTLIBRARIES = libsubtecfilter.la

if SOC_RPI
    FILTER_SOC_IMPL = gst_subtecfilter_soc_rpi.c
else
    FILTER_SOC_IMPL = gst_subtecfilter_soc.c
endif

libsubtecfilter_la_SOURCES = gst_subtecfilter.c ${FILTER_SOC_IMPL}
libsubtecfilter_la_LDFLAGS = $(AM_LDFLAGS)
libsubtecfilter_la_LDFLAGS += -module -avoid-version
