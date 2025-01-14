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
AM_CFLAGS = $(GST_CFLAGS)
AM_LDFLAGS = $(GST_LIBS) $(GSTBASE_LIBS)

plugin_LTLIBRARIES = libsubtecsink.la

libsubtecsink_la_SOURCES = gstsubtecsink.c
libsubtecsink_la_LDFLAGS = $(AM_LDFLAGS)
libsubtecsink_la_LDFLAGS += -module -avoid-version
