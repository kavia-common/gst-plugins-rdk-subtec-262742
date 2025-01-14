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

AC_INIT([GStreamer RDK SubTeC filters],[1.1.0],[ptrekels.contractor@libertyglobal.com],[gst-plugins-rdk-subtec])
AM_CONFIG_HEADER(cfg/config.h)
AC_CONFIG_MACRO_DIR([m4])
AC_CONFIG_AUX_DIR([cfg])
AM_INIT_AUTOMAKE([foreign no-dist-gzip dist-bzip2 1.9])
LT_INIT

dnl subdirectories.

dnl Checks for programs.
AC_PROG_CXX
AC_PROG_CC
AC_PROG_INSTALL
AC_PROG_LN_S
AC_PROG_CPP
AC_PROG_CXXCPP

dnl use pretty build output with automake >= 1.11
m4_ifdef([AM_SILENT_RULES],[AM_SILENT_RULES([yes])],
  [AM_DEFAULT_VERBOSITY=1
   AC_SUBST(AM_DEFAULT_VERBOSITY)])

dnl **********************************
dnl checks for dependencies
dnl **********************************
AC_HEADER_STDC

dnl Checks for header files.
AC_CHECK_HEADERS([limits.h memory.h stdlib.h string.h sys/socket.h unistd.h])

dnl Checks for typedefs, structures, and compiler characteristics.
dnl AC_CHECK_HEADER_STDBOOL
AC_TYPE_UINT8_T

dnl Checks for library functions.
AC_FUNC_MALLOC
AC_CHECK_FUNCS([memset strdup strerror])

PLUGIN_SRC=" "

AC_ARG_ENABLE([subtecfilter],
              AS_HELP_STRING([--enable-subtecfilter],[enable subtecfilter plugin (default is yes)]),
              [
                case "${enableval}" in
                 yes) PLUGIN_SRC="$PLUGIN_SRC subtecfilter/src";;
                 no)  AC_MSG_NOTICE([subtecfilter plugin is disabled]) ;;
                 *) AC_MSG_ERROR([bad value ${enableval} for --enable-subtecfilter]) ;;
                esac
              ],
              [PLUGIN_SRC="$PLUGIN_SRC subtecfilter/src"])
AC_ARG_ENABLE([subtecsink],
              AS_HELP_STRING([--enable-subtecsink],[enable subtecsink plugin (default is yes)]),
              [
                case "${enableval}" in
                 yes) PLUGIN_SRC="$PLUGIN_SRC subtecsink/src";;
                 no)  AC_MSG_NOTICE([subtecsink plugin is disabled]) ;;
                 *) AC_MSG_ERROR([bad value ${enableval} for --enable-subtecsink]) ;;
                esac
              ],
              [PLUGIN_SRC="$PLUGIN_SRC subtecsink/src"])

AC_ARG_ENABLE([soc-rpi],
              AS_HELP_STRING([--enable-soc-rpi],[enable rpi soc)]),
              [
                case "${enableval}" in
                 yes) SOC_RPI=true;;
                 no)  SOC_RPI=false;;
                 *) AC_MSG_ERROR([bad value ${enableval} for --enable-soc-rpi]) ;;
                esac
              ],
              [SOC_RPI=false])
AM_CONDITIONAL([SOC_RPI], [test x$SOC_RPI = xtrue])

dnl GStreamer version. Use 0.10 by default
AC_ARG_ENABLE(gstreamer1,
              AS_HELP_STRING([--enable-gstreamer1],
                             [Use GStreamer 1.x]), ,
              [enable_gstreamer1=auto])


AC_MSG_NOTICE([Look for Gstreamer-1.4])
PKG_CHECK_MODULES([GST], [gstreamer-1.0 >= 1.4], have_gst1="yes", have_gst1="no")
AS_IF([test "x$have_gst1" = "xyes"], [
    GST_MAJORMINOR=1.0
    PKG_CHECK_MODULES([GSTBASE], [gstreamer-base-1.0 >= 1.4])
    PKG_CHECK_MODULES([GSTRTP], [gstreamer-rtp-1.0 >= 1.4])
    PKG_CHECK_MODULES([GSTAUDIO], [gstreamer-audio-1.0 >= 1.4])
    PKG_CHECK_MODULES([GSTRIFF], [gstreamer-riff-1.0 >= 1.4])
    PKG_CHECK_MODULES([GSTTAG], [gstreamer-tag-1.0 >= 1.4])
    AC_DEFINE(USE_GST1, 1, [Build with GStreamer 1.x])
    ], [])

AS_IF([test "x$have_gst1" != "xyes"], [
  AC_MSG_NOTICE([GStreamer-1.4 not found; Looking for GStreamer-0.10 as alternate])
  GST_MAJORMINOR=0.10
  PKG_CHECK_MODULES([GST], [gstreamer-0.10 >= 0.10.28])
  PKG_CHECK_MODULES([GSTBASE], [gstreamer-base-0.10 >= 0.10.34])
  PKG_CHECK_MODULES([GSTRTP], [gstreamer-rtp-0.10 >= 0.10.34])
  PKG_CHECK_MODULES([GSTAUDIO], [gstreamer-audio-0.10 >= 0.10.34])
  PKG_CHECK_MODULES([GSTRIFF], [gstreamer-riff-0.10 >= 0.10.34])
  PKG_CHECK_MODULES([GSTTAG], [gstreamer-tag-0.10 >= 0.10.34])
], [])

plugindir="\$(libdir)/gstreamer-$GST_MAJORMINOR"
PKG_CHECK_MODULES([GLIB], [glib-2.0 >= 0.10.28])
PKG_CHECK_MODULES([CURL], [libcurl >= 7.19.6])
AC_SUBST(PLUGIN_SRC)
AC_SUBST(plugindir)
AC_SUBST(GST_MAJORMINOR)
AC_SUBST(SOC_RPI)

AC_CONFIG_FILES([Makefile
                 subtecfilter/src/Makefile
                 subtecsink/src/Makefile])

AC_OUTPUT
