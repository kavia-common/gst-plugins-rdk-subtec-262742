/*****************************************************************************
* Copyright © 2018 Liberty Global B.V. and its Licensors.
* All rights reserved.
* Licensed by RDK Management, LLC under the terms of the RDK license.
* ============================================================================
* Liberty Global B.V. CONFIDENTIAL AND PROPRIETARY
* ============================================================================
* This file (and its contents) are the intellectual property of Liberty Global B.V.
* It may not be used, copied, distributed or otherwise disclosed in whole or in
* part without the express written permission of Liberty Global B.V.
* The RDK License agreement constitutes express written consent by Liberty Global.
* ============================================================================
* This software is the confidential and proprietary information of Liberty Global B.V.
* ("Confidential Information"). You shall not disclose this source code or
* such Confidential Information and shall use it only in accordance with the
* terms of the license agreement you entered into.
*
* LIBERTY GLOBAL B.V. MAKES NO REPRESENTATIONS OR WARRANTIES ABOUT THE
* SUITABILITY OF THE SOFTWARE, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT
* LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
* PARTICULAR PURPOSE, OR NON-INFRINGEMENT. LIBERTY GLOBAL B.V. SHALL NOT BE LIABLE FOR
* ANY DAMAGES SUFFERED BY LICENSEE NOR SHALL THEY BE RESPONSIBLE AS A RESULT
* OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.
******************************************************************************/
#include "config.h"
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/un.h>

#include "gstsubtecsink.h"

GST_DEBUG_CATEGORY_STATIC (gst_subtecsink_debug);
#define GST_CAT_DEFAULT gst_subtecsink_debug

static GstStaticPadTemplate sinktemplate = GST_STATIC_PAD_TEMPLATE ("sink",
    GST_PAD_SINK,
    GST_PAD_ALWAYS,
    GST_STATIC_CAPS_ANY);

enum
{
  PROP_PATH = 1,
  PROP_MAX
};

#define gst_subtecsink_parent_class parent_class
G_DEFINE_TYPE (GstSubTeCSink, gst_subtecsink, GST_TYPE_BASE_SINK);

static void          gst_subtecsink_reopen_socket(GstSubTeCSink * mySink);
static void          gst_subtecsink_update_socket(GstSubTeCSink * mySink, const gchar* path);
static void          gst_subtecsink_close_socket(GstSubTeCSink * mySink);

static void          gst_subtecsink_set_property (GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);
static void          gst_subtecsink_get_property (GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);
static void          gst_subtecsink_dispose (GObject * obj);

static gboolean      gst_subtecsink_query (GstBaseSink * bsink, GstQuery * query);
static GstFlowReturn gst_subtecsink_render (GstBaseSink * sink, GstBuffer * buffer);
static gboolean      gst_subtecsink_start (GstBaseSink * basesink);
static gboolean      gst_subtecsink_stop (GstBaseSink * basesink);
static gboolean      gst_subtecsink_unlock (GstBaseSink * basesink);
static gboolean      gst_subtecsink_unlock_stop (GstBaseSink * basesink);
static gboolean      gst_subtecsink_event (GstBaseSink * sink, GstEvent * event);

static GstStateChangeReturn gst_subtecsink_change_state (GstElement *element, GstStateChange transition);

static void gst_subtecsink_class_init (GstSubTeCSinkClass * klass)
{
  GObjectClass     *gobject_class;
  GstElementClass  *gstelement_class;
  GstBaseSinkClass *gstbasesink_class;

  gobject_class     = G_OBJECT_CLASS (klass);
  gstelement_class  = GST_ELEMENT_CLASS (klass);
  gstbasesink_class = GST_BASE_SINK_CLASS (klass);

  gobject_class->set_property = gst_subtecsink_set_property;
  gobject_class->get_property = gst_subtecsink_get_property;
  gobject_class->dispose      = gst_subtecsink_dispose;
  
  gstelement_class->change_state = gst_subtecsink_change_state;

  gst_element_class_set_static_metadata(gstelement_class, "Unixsocket Sink", "Sink", "Writes data to unixsocket", "Liberty Global");
  gst_element_class_add_static_pad_template (gstelement_class, &sinktemplate);

  gstbasesink_class->render      = GST_DEBUG_FUNCPTR (gst_subtecsink_render);
  gstbasesink_class->start       = GST_DEBUG_FUNCPTR (gst_subtecsink_start);
  gstbasesink_class->stop        = GST_DEBUG_FUNCPTR (gst_subtecsink_stop);
  gstbasesink_class->unlock      = GST_DEBUG_FUNCPTR (gst_subtecsink_unlock);
  gstbasesink_class->unlock_stop = GST_DEBUG_FUNCPTR (gst_subtecsink_unlock_stop);
  gstbasesink_class->event       = GST_DEBUG_FUNCPTR (gst_subtecsink_event);
  gstbasesink_class->query       = GST_DEBUG_FUNCPTR (gst_subtecsink_query);

  g_object_class_install_property (gobject_class, PROP_PATH, g_param_spec_string ("location", "Full path to to unixsocket", "example '/tmp/socket''","none", G_PARAM_WRITABLE));
}

static void gst_subtecsink_init (GstSubTeCSink * mySink)
{
  mySink->fd = -1;
  mySink->location = g_strdup("");

  gst_base_sink_set_sync (GST_BASE_SINK (mySink), FALSE);
}

static void gst_subtecsink_dispose (GObject * obj)
{
  GstSubTeCSink *mySink = GST_SUBTECSINK (obj);

  gst_subtecsink_close_socket(mySink);
  g_free (mySink->location);
  mySink->location = NULL;

  G_OBJECT_CLASS (parent_class)->dispose (obj);
}

static GstStateChangeReturn gst_subtecsink_change_state (GstElement *element, GstStateChange transition)
{
  GstStateChangeReturn ret = GST_STATE_CHANGE_SUCCESS;
  GstSubTeCSink *mySink = GST_SUBTECSINK (element); 

  gst_base_sink_set_sync (GST_BASE_SINK (mySink), FALSE);
  gst_base_sink_set_async_enabled (GST_BASE_SINK (mySink), FALSE);

  g_print("[%s] subtecsink=%p State transition (from %s to %s) Start\n", __FUNCTION__, mySink,
          gst_element_state_get_name(GST_STATE_TRANSITION_CURRENT (transition)),
          gst_element_state_get_name(GST_STATE_TRANSITION_NEXT(transition)));
  switch (transition)
  {
    case GST_STATE_CHANGE_NULL_TO_READY:
      break;

    case GST_STATE_CHANGE_READY_TO_PAUSED:
      break;

    case GST_STATE_CHANGE_PAUSED_TO_PLAYING:
      break;

    default:
      break;
  }

  ret = GST_ELEMENT_CLASS (parent_class)->change_state (element, transition);
  if (ret == GST_STATE_CHANGE_FAILURE)
  {
    return ret;
  }

  // Transitions to lower state:
  switch (transition)
  {
    case GST_STATE_CHANGE_PLAYING_TO_PAUSED:
      break;

    case GST_STATE_CHANGE_PAUSED_TO_READY:
      break;

    case GST_STATE_CHANGE_READY_TO_NULL:
      break;

    default:
      break;
  }

  return ret;
}


static gboolean gst_subtecsink_query (GstBaseSink * bsink, GstQuery * query)
{
  gboolean res = FALSE;
  GstSubTeCSink *mySink;

  mySink = GST_SUBTECSINK (bsink);

  switch (GST_QUERY_TYPE (query)) {
    case GST_QUERY_FORMATS:
      gst_query_set_formats (query, 2, GST_FORMAT_DEFAULT, GST_FORMAT_BYTES);
      res = TRUE;
      break;
    default:
      res = GST_BASE_SINK_CLASS (parent_class)->query (bsink, query);
      break;

  }
  return res;
}

static GstFlowReturn gst_subtecsink_render (GstBaseSink * bsink, GstBuffer * buffer)
{
  GstFlowReturn flow = GST_FLOW_OK;
  GstSubTeCSink   *sink;
  guint8        n_mem;

  sink = GST_SUBTECSINK_CAST (bsink);

  n_mem = gst_buffer_n_memory (buffer);

  if (n_mem == 1) {
    guint8* buf;
    guint32 size;
    GstMapInfo map;

    gst_buffer_map (buffer, &map, GST_MAP_READ);
    buf = map.data;
    size = map.size;
    gst_buffer_unmap (buffer, &map);

    if (sink->fd < 0) {
      gst_subtecsink_reopen_socket(sink);
    }
    if (sink->fd >= 0) {
      gint ret;
      ret = write(sink->fd, buf, size);
      if (ret != size) {
        gst_subtecsink_reopen_socket(sink);
        if (sink->fd >= 0) {
          ret = write(sink->fd, buf, size);
          if (ret != size) {
            flow = GST_FLOW_ERROR;
          }
        }
      }
      if (flow == GST_FLOW_ERROR) {
        g_print("[%s] write error %d/%d\n", __FUNCTION__, ret, size);
      }
    } else {
       g_print("[%s]  cannot open socket:%s\n", __FUNCTION__, sink->location ? sink->location : "???");
      flow = GST_FLOW_ERROR;
    }
  } else {
    g_print("[%s] n_mem:%d > 1 not supported\n", __FUNCTION__, n_mem);
  }

  return flow;
}

static gboolean gst_subtecsink_start (GstBaseSink * basesink)
{
  GstSubTeCSink *mySink = GST_SUBTECSINK (basesink);

  return TRUE;
}

static gboolean gst_subtecsink_stop (GstBaseSink * basesink)
{
  GstSubTeCSink *mySink = GST_SUBTECSINK (basesink);

  return TRUE;
}

static gboolean gst_subtecsink_unlock (GstBaseSink * basesink)
{
  GstSubTeCSink *mySink = GST_SUBTECSINK (basesink);

  GST_LOG_OBJECT (mySink, "Flushing");
  GST_OBJECT_LOCK (mySink);

  GST_OBJECT_UNLOCK(mySink);

  return TRUE;
}

static gboolean gst_subtecsink_unlock_stop (GstBaseSink * basesink)
{
  GstSubTeCSink *mySink = GST_SUBTECSINK (basesink);

  GST_LOG_OBJECT (mySink, "No longer flushing");
  GST_OBJECT_LOCK (mySink);
  GST_OBJECT_UNLOCK (mySink);

  return TRUE;
}

static gint gst_subtecsink_create_socket(const gchar* path)
{
  gint sock_fd = -1;
  struct sockaddr_un sock_addr;

  if ((strlen(path)) && (strlen(path) < sizeof(sock_addr.sun_path))) {
    sock_fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK, 0);
    if (sock_fd == -1) {
      g_print("[%s] Failed to create socket: %s\n", __FUNCTION__, path);
      return sock_fd;
    }

    memset(&sock_addr, 0, sizeof(sock_addr));
    sock_addr.sun_family = AF_UNIX;
    strncpy(sock_addr.sun_path, path, sizeof(sock_addr.sun_path) - 1);
    if (connect(sock_fd, (const struct sockaddr*)&sock_addr, sizeof(struct sockaddr_un)) != 0) {
      g_print("[%s] Failure during connection to socket [path = %s], errno = %d\n", __FUNCTION__, path, errno);
      close(sock_fd);
      sock_fd = -1;
    } else {
      g_print("[%s] Created socket: %s\n", __FUNCTION__, path);
    }
  }

  return sock_fd;
}

static void gst_subtecsink_update_socket(GstSubTeCSink * mySink, const gchar* path)
{
  gint sock_fd = -1;

  if (strcmp(path, mySink->location)) {
    sock_fd = gst_subtecsink_create_socket(path);

    GST_OBJECT_LOCK (mySink);
    gst_subtecsink_close_socket(mySink);
    mySink->fd = sock_fd;
    g_free(mySink->location);
    mySink->location = g_strdup(path);

    GST_OBJECT_UNLOCK (mySink);
  }
}

static void gst_subtecsink_reopen_socket(GstSubTeCSink * mySink)
{
  gint sock_fd = -1;
  gboolean result = FALSE;

  GST_OBJECT_LOCK (mySink);
  gst_subtecsink_close_socket(mySink);
  sock_fd = gst_subtecsink_create_socket(mySink->location);
  mySink->fd = sock_fd;
  GST_OBJECT_UNLOCK (mySink);
}

static void gst_subtecsink_close_socket(GstSubTeCSink * mySink)
{
  if (mySink->fd >= 0) {
    close(mySink->fd);
    mySink->fd = -1;
  }
}

static void gst_subtecsink_set_property (GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec)
{
  GstSubTeCSink *mySink;

  mySink = GST_SUBTECSINK (object);

  switch (prop_id) {
    case PROP_PATH:{
      const gchar* path;

      path = g_value_get_string (value);
      if (path) {
        gst_subtecsink_update_socket(mySink, path);
      }
      break;
    }
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

static void gst_subtecsink_get_property (GObject * object, guint prop_id, GValue * value, GParamSpec * pspec)
{
  GstSubTeCSink *mySink;

  mySink = GST_SUBTECSINK (object);

  switch (prop_id) {
    case PROP_PATH:
      g_value_set_string (value, mySink->location);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

static gboolean gst_subtecsink_event (GstBaseSink * sink, GstEvent * event)
{
  GstEventType type;
  GstSubTeCSink *mySink;

  mySink = GST_SUBTECSINK (sink);
  type   = GST_EVENT_TYPE (event);

  switch (type) {
    default:
      break;
  }

  return GST_BASE_SINK_CLASS (parent_class)->event (sink, event);
}

/* entry point to initialize the plug-in
 * initialize the plug-in itself
 * register the element factories and other features
 */
static gboolean subtecsink_init (GstPlugin * subtecsink)
{
  g_print("[%s] init the plugin itself\n", __FUNCTION__);
  /* debug category for fltering log messages */
  GST_DEBUG_CATEGORY_INIT (gst_subtecsink_debug, "subtecsink", 0, "subtecsink");

  return gst_element_register(subtecsink, "subtecsink", GST_RANK_NONE, GST_TYPE_SUBTECSINK);
}

//#ifndef PACKAGE
//#define PACKAGE "subtecsink"
//#endif

#ifndef VERSION
#define VERSION "1.0"
#endif

/* gstreamer looks for this structure to register subtecsink
 */
GST_PLUGIN_DEFINE (
    GST_VERSION_MAJOR,
    GST_VERSION_MINOR,
    subtecsink,
    "subtecsink",
    subtecsink_init,
    VERSION,
    "Proprietary",
    "TBD",
    "TBD"
)
