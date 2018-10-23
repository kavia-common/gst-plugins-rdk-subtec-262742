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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <cstring>

#include <sys/eventfd.h>

#include <sys/epoll.h>

#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>

#include <glib-object.h>

#include <gst/gst.h>
#include <gst/gstcaps.h>
#include <gst/gstelementfactory.h>
#include <gst/gstinfo.h>
#include <gst/gstpad.h>
#include <gst/gstpadtemplate.h>
#include <gst/base/gstbasesink.h>
#include "gststrsocketsink.h"

GST_DEBUG_CATEGORY_STATIC(gst_str_socket_sink_debug_category);
#define GST_CAT_DEFAULT gst_str_socket_sink_debug_category

static GstBaseSinkClass* parentClass = nullptr;

/* prototypes */
static void gst_str_socket_sink_dispose(GObject * object);
static void gst_str_socket_sink_finalize(GObject * object);

static gboolean gst_str_socket_sink_start(GstBaseSink * sink);
static gboolean gst_str_socket_sink_stop(GstBaseSink * sink);
static gboolean gst_str_socket_sink_event(GstBaseSink * sink,
                                          GstEvent * event);
static GstFlowReturn gst_str_socket_sink_render(GstBaseSink * sink,
                                                GstBuffer * buffer);

static GstStateChangeReturn gst_str_socket_sink_change_state(GstElement *element,
                                                             GstStateChange transition);

/**
 * Initializes epoll related variables - epollFd and eventFd.
 *
 * @param strsocketsink
 *      Pointer to sink element.
 */
static void initEpoll(GstStrSocketSink * strsocketsink);

/**
 * Closes epoll related file descriptors.
 *
 * @param strsocketsink
 *      Pointer to sink element.
 */
static void deinitEpoll(GstStrSocketSink * strsocketsink);

/**
 * Creates and initializes packet sender.
 *
 * @param strsocketsink
 *      Pointer to sink element.
 */
static void initPacketSender(GstStrSocketSink * strsocketsink);

/**
 * Opens new connection.
 *
 * @param strsocketsink
 *      Pointer to sink element.
 */
static void openConnection(GstStrSocketSink * strsocketsink);

/**
 * Closes active connection.
 *
 * @param strsocketsink
 *      Pointer to sink element.
 */
static void closeConnection(GstStrSocketSink * strsocketsink);

/**
 * Closes packet sender.
 *
 * @param strsocketsink
 *      Pointer to sink element.
 */
static void deinitPacketSender(GstStrSocketSink * strsocketsink);

/**
 * Wake up sender thread for immediate send
 *
 * @param strsocketsink
 *      Pointer to sink element.
 */
static void wakeupSenderThread(GstStrSocketSink * strsocketsink);

/* pad templates */

static GstStaticPadTemplate gst_str_socket_sink_sink_template =
GST_STATIC_PAD_TEMPLATE ("sink",
        GST_PAD_SINK,
        GST_PAD_ALWAYS,
        GST_STATIC_CAPS ("text/ttml")
);

/* properties */
enum
{
    PROP_0,
    PROP_SILENT,
    // TODO add socket path property
};

/**
 * Sink property setter.
 *
 * @param object
 *      GObject pointer.
 * @param prop_id
 *      Property id.
 * @param value
 *      Value to set.
 * @param pspec
 */
static void gst_str_socket_sink_set_property(GObject *object,
                                             guint prop_id,
                                             const GValue *value,
                                             GParamSpec *pspec);

/**
 * Sink property getter.
 *
 * @param object
 *      GObject pointer.
 * @param prop_id
 *      Property id.
 * @param value
 *      Value to set.
 * @param pspec
 */
static void gst_str_socket_sink_get_property(GObject *object,
                                             guint prop_id,
                                             GValue *value,
                                             GParamSpec *pspec);

/* class initialization */

G_DEFINE_TYPE_WITH_CODE(GstStrSocketSink,
                        gst_str_socket_sink,
                        GST_TYPE_BASE_SINK,
                        GST_DEBUG_CATEGORY_INIT (gst_str_socket_sink_debug_category,
                                                 "strsocketsink",
                                                 0,
                                                 "debug category for strsocketsink element"));

static void gst_str_socket_sink_class_init(GstStrSocketSinkClass * klass)
{
    GObjectClass *gobject_class = G_OBJECT_CLASS(klass);
    GstBaseSinkClass *base_sink_class = GST_BASE_SINK_CLASS(klass);

    parentClass = GST_BASE_SINK_CLASS(g_type_class_peek_parent(klass));

    GST_LOG("gst_str_socket_sink_class_init");

    /* Setting up pads and setting metadata should be moved to
     base_class_init if you intend to subclass this class. */
    gst_element_class_add_pad_template(GST_ELEMENT_CLASS(klass),
                                       gst_static_pad_template_get(&gst_str_socket_sink_sink_template));

    gst_element_class_set_static_metadata(GST_ELEMENT_CLASS(klass),
                                          "Ttml data sink",
                                          "Subtitle/Sink",
                                          "Packs TTML data it into SubTtxRend APP suitable packets",
                                          "Szymon Polke");

    gobject_class->dispose = gst_str_socket_sink_dispose;
    gobject_class->finalize = gst_str_socket_sink_finalize;

    gobject_class->set_property = gst_str_socket_sink_set_property;
    gobject_class->get_property = gst_str_socket_sink_get_property;

    /* define properties */
    g_object_class_install_property(gobject_class,
                                    PROP_SILENT,
                                    g_param_spec_boolean("silent", "Silent", "Turns off sink output.",
                                    FALSE,
                                    (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    base_sink_class->start = GST_DEBUG_FUNCPTR(gst_str_socket_sink_start);
    base_sink_class->stop = GST_DEBUG_FUNCPTR(gst_str_socket_sink_stop);

    base_sink_class->render = GST_DEBUG_FUNCPTR(gst_str_socket_sink_render);
    base_sink_class->event = GST_DEBUG_FUNCPTR(gst_str_socket_sink_event);

    base_sink_class->parent_class.change_state = GST_DEBUG_FUNCPTR(gst_str_socket_sink_change_state);
}

static void gst_str_socket_sink_set_property(GObject *object,
                                             guint prop_id,
                                             const GValue *value,
                                             GParamSpec *pspec)
{
    GstStrSocketSink *strsocketsink = GST_STR_SOCKET_SINK(object);

    GST_TRACE_OBJECT(strsocketsink, "%s", __func__);

    switch (prop_id)
    {
        case PROP_SILENT:
        {
            auto silentValue = g_value_get_boolean (value);
            GST_TRACE_OBJECT(strsocketsink, "%s setting silent to %s", __func__, silentValue ? "true" : "false");
            strsocketsink->m_silent = silentValue;

            if (silentValue == TRUE) {
              strsocketsink->m_packetSender->flushOutputQueue();
              closeConnection(strsocketsink);
            } else {
              openConnection(strsocketsink);
            }
            break;
        }
        default:
        {
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
        }
    }
}

static void gst_str_socket_sink_get_property(GObject *object,
                                             guint prop_id,
                                             GValue *value,
                                             GParamSpec *pspec)
{
    GstStrSocketSink *strsocketsink = GST_STR_SOCKET_SINK(object);

    GST_TRACE_OBJECT(strsocketsink, "%s", __func__);

    switch (prop_id)
    {
        case PROP_SILENT:
            g_value_set_boolean (value, strsocketsink->m_silent);
            break;
        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

static void gst_str_socket_sink_init(GstStrSocketSink * strsocketsink)
{
    GST_DEBUG_OBJECT(strsocketsink, "gst_str_socket_sink_init");

    initEpoll(strsocketsink);
    initPacketSender(strsocketsink);
    strsocketsink->m_currentConnection = nullptr;
    strsocketsink->m_silent = true;
}

void gst_str_socket_sink_dispose(GObject * object)
{
    GstStrSocketSink *strsocketsink = GST_STR_SOCKET_SINK(object);

    GST_DEBUG_OBJECT(strsocketsink, "dispose start");

    /* clean up as possible.  may be called multiple times */

    closeConnection(strsocketsink);

    deinitPacketSender(strsocketsink);
    deinitEpoll(strsocketsink);

    GST_DEBUG_OBJECT(strsocketsink, "dispose done");
    G_OBJECT_CLASS(gst_str_socket_sink_parent_class)->dispose(object);
}

void gst_str_socket_sink_finalize(GObject * object)
{
    GstStrSocketSink *strsocketsink = GST_STR_SOCKET_SINK(object);

    GST_DEBUG_OBJECT(strsocketsink, "finalize");

    /* clean up object here */

    G_OBJECT_CLASS(gst_str_socket_sink_parent_class)->finalize(object);
}

/* start and stop processing, ideal for opening/closing the resource */
static gboolean gst_str_socket_sink_start(GstBaseSink * sink)
{
    GstStrSocketSink *strsocketsink = GST_STR_SOCKET_SINK(sink);

    GST_TRACE_OBJECT(strsocketsink, "%s", __func__);

    // retry initialization in case it failed previously
    if (!strsocketsink->m_packetSender)
    {
        initPacketSender(strsocketsink);
    }

    // even in case of error return TRUE
    return TRUE;
}

static gboolean gst_str_socket_sink_stop(GstBaseSink * sink)
{
    GstStrSocketSink *strsocketsink = GST_STR_SOCKET_SINK(sink);

    GST_TRACE_OBJECT(strsocketsink, "%s", __func__);

    return TRUE;
}

/* notify subclass of event */
static gboolean gst_str_socket_sink_event(GstBaseSink * sink,
                                          GstEvent * event)
{
    GstStrSocketSink *strsocketsink = GST_STR_SOCKET_SINK(sink);

    GST_TRACE_OBJECT(strsocketsink, "%s eventType %s", __func__, gst_event_type_get_name(GST_EVENT_TYPE(event)));

    g_return_val_if_fail(strsocketsink->m_packetSender, FALSE);

    switch (GST_EVENT_TYPE(event))
    {
        case GST_EVENT_FLUSH_START:
        {
            GST_TRACE_OBJECT(strsocketsink, "pausing packet sender");
            strsocketsink->m_packetSender->pause();
            break;
        }
        case GST_EVENT_FLUSH_STOP:
        {
            GST_TRACE_OBJECT(strsocketsink, "flushing output queue");
            closeConnection(strsocketsink);
            strsocketsink->m_packetSender->flushOutputQueue();
            break;
        }
        case GST_EVENT_SEGMENT:
        {
            const GstSegment *segment;
            gst_event_parse_segment(event, &segment);
            if (segment->rate == 1.0)
            {
                GST_DEBUG_OBJECT(strsocketsink, "starting packet sender");
                openConnection(strsocketsink);
                strsocketsink->m_packetSender->start();
            }
            else
            {
                GST_DEBUG_OBJECT(strsocketsink, "rate == %f, skipping start", (double) segment->rate);
            }
            break;
        }
        default:
        {

            break;
        }
    }
    return GST_BASE_SINK_CLASS(G_OBJECT_CLASS (gst_str_socket_sink_parent_class))->event(sink, event);
}

void dumpGstBuffer(GstStrSocketSink *strsocketsink,
                   GstBuffer* buffer)
{
    const guint8* input_data;
    gsize input_size;
    GstMapInfo map;

    if (gst_buffer_map(buffer, &map, GST_MAP_READ))
    {
        input_data = map.data;
        input_size = map.size;

        GST_DEBUG_OBJECT(strsocketsink,
                "buffer=%p size=%" G_GSIZE_FORMAT,
                input_data, input_size);

        GST_DEBUG_OBJECT(strsocketsink, "data=%s", reinterpret_cast<const char*>(input_data));

        printf("XXXX +++++++++++\n");
        for (gsize i = 0; i < input_size;)
        {
            printf("  ");
            for (int j = 0; j < 120 && i < input_size; ++i, ++j)
            {
                if (input_data[i] <= 0xF)
                {
                    putchar(' ');
                }
                else if (input_data[i] == '<')
                {
                    printf("\n    <");
                    j = 0;
                }
                else
                {
                    putchar(input_data[i]);
                }
            }
            putchar('\n');
        }
        printf("XXXX ----------\n");
    }

    GST_DEBUG_OBJECT(strsocketsink, "buffer flags: %d", GST_BUFFER_FLAGS(buffer));

    GST_DEBUG_OBJECT(strsocketsink,
                     "buffer pts or dts: %" GST_TIME_FORMAT,
                     GST_TIME_ARGS(GST_BUFFER_DTS_OR_PTS(buffer))
                     );

    GST_DEBUG_OBJECT(strsocketsink, "buffer pts: %" GST_TIME_FORMAT, GST_TIME_ARGS(GST_BUFFER_PTS(buffer)));
    GST_DEBUG_OBJECT(strsocketsink, "buffer dts: %" GST_TIME_FORMAT, GST_TIME_ARGS(GST_BUFFER_DTS(buffer)));

}

static GstFlowReturn gst_str_socket_sink_render(GstBaseSink * sink,
                                                GstBuffer * buffer)
{
    GstStrSocketSink *strsocketsink = GST_STR_SOCKET_SINK(sink);

    GST_TRACE_OBJECT(strsocketsink, "%s", __func__);

#define VERBOSE_LOGGING 0
#if VERBOSE_LOGGING
    dumpGstBuffer(strsocketsink, buffer);
#endif

    if (! strsocketsink->m_silent)
    {
        g_return_val_if_fail(strsocketsink->m_packetSender, GST_FLOW_ERROR);
        g_return_val_if_fail(strsocketsink->m_currentConnection, GST_FLOW_ERROR);

        auto timestampMs = static_cast<std::uint64_t>(GST_TIME_AS_MSECONDS(GST_BUFFER_PTS(buffer)));

        GST_DEBUG_OBJECT(strsocketsink,
                         "%s generating timestamp %u",
                         __func__,
                         static_cast<std::uint32_t>(timestampMs));

        auto timestampPacket = strsocketsink->m_currentConnection->generateTimestampPacket((timestampMs));
        strsocketsink->m_packetSender->addOutputPacket(std::move(timestampPacket));

        auto dataPacket = strsocketsink->m_currentConnection->generateDataPacket(buffer);
        strsocketsink->m_packetSender->addOutputPacket(std::move(dataPacket));

        wakeupSenderThread(strsocketsink);
    }
    else
    {
        GST_DEBUG_OBJECT(strsocketsink, "skipping rendering - sink set to silent");
    }

    GST_TRACE_OBJECT(strsocketsink, "%s done", __func__);

    return GST_FLOW_OK;
}

static void sendPause(GstStrSocketSink *strsocketsink)
{
    g_return_if_fail(strsocketsink->m_packetSender);
    g_return_if_fail(strsocketsink->m_currentConnection);

    GST_DEBUG_OBJECT(strsocketsink, "sending pause");

    strsocketsink->m_packetSender->addOutputPacket(strsocketsink->m_currentConnection->generatePausePacket());
    wakeupSenderThread(strsocketsink);
}

static void sendResume(GstStrSocketSink *strsocketsink)
{
    g_return_if_fail(strsocketsink->m_packetSender);
    g_return_if_fail(strsocketsink->m_currentConnection);

    GST_DEBUG_OBJECT(strsocketsink, "sending resume");

    strsocketsink->m_packetSender->addOutputPacket(strsocketsink->m_currentConnection->generateResumePacket());
    wakeupSenderThread(strsocketsink);
}

GstStateChangeReturn gst_str_socket_sink_change_state(GstElement *element, GstStateChange transition)
{
    GstStateChangeReturn ret = GST_STATE_CHANGE_SUCCESS;
    GstStrSocketSink *strsocketsink = GST_STR_SOCKET_SINK(element);

    switch (transition)
    {
        case GST_STATE_CHANGE_PAUSED_TO_PLAYING:
        {
            GST_DEBUG_OBJECT(strsocketsink, "changing state to playing");
            sendResume(strsocketsink);
            break;
        }
        default:
            break;
    }
    ret = GST_ELEMENT_CLASS (parentClass)->change_state(element, transition);
    if (ret == GST_STATE_CHANGE_FAILURE)
    {
        return ret;
    }

    switch (transition)
    {
        case GST_STATE_CHANGE_PLAYING_TO_PAUSED:
        {
            GST_DEBUG_OBJECT(strsocketsink, "changing state to paused");
            sendPause(strsocketsink);
            break;
        }
        default:
            break;
    }

    return ret;
}

static gboolean plugin_init(GstPlugin * plugin)
{
    return gst_element_register(plugin, "strsocketsink", GST_RANK_PRIMARY + 1, GST_TYPE_STR_SOCKET_SINK);
}

static void initPacketSender(GstStrSocketSink * strsocketsink)
{
    strsocketsink->m_packetSender = make_unique<TtmlPacketSender>(strsocketsink->m_epollFd);

    g_return_if_fail(strsocketsink->m_packetSender);

    if (strsocketsink->m_packetSender->init() == false)
    {
        strsocketsink->m_packetSender.reset();
        GST_ERROR_OBJECT(strsocketsink, "Error initializing packet sender\n");
    }
}

static void openConnection(GstStrSocketSink * strsocketsink)
{
    if (strsocketsink->m_currentConnection)
    {
        GST_ERROR_OBJECT(strsocketsink, "%s connection already created, reopening...", __func__);
        closeConnection(strsocketsink);
    }

    if (strsocketsink->m_packetSender)
    {
        strsocketsink->m_currentConnection = TtmlOutputConnection::create();
        strsocketsink->m_packetSender->addOutputPacket(strsocketsink->m_currentConnection->generateResetAllPacket());
        strsocketsink->m_packetSender->addOutputPacket(strsocketsink->m_currentConnection->generateSelectionPacket());
    }
    else
    {
        GST_ERROR_OBJECT(strsocketsink, "%s packer sender not created", __func__);
    }
}

static void closeConnection(GstStrSocketSink * strsocketsink)
{
    GST_DEBUG_OBJECT(strsocketsink, "Closing connection...");
    if (strsocketsink->m_currentConnection)
    {
        g_return_if_fail(strsocketsink->m_packetSender);

        auto resetAllPacket = strsocketsink->m_currentConnection->generateResetAllPacket();
        strsocketsink->m_packetSender->addOutputPacket(std::move(resetAllPacket));
        wakeupSenderThread(strsocketsink);

        strsocketsink->m_currentConnection.reset();
        GST_DEBUG_OBJECT(strsocketsink, "Connection closed...");
    }
}

static void deinitPacketSender(GstStrSocketSink * strsocketsink)
{
    if (strsocketsink->m_packetSender)
    {
        strsocketsink->m_packetSender->stop();
    }
    wakeupSenderThread(strsocketsink);
    GST_DEBUG_OBJECT(strsocketsink, "packet sender killing...");
    strsocketsink->m_packetSender.reset();
    GST_DEBUG_OBJECT(strsocketsink, "packet sender killed");
}

static void initEpoll(GstStrSocketSink * strsocketsink)
{
    auto& epollFd = strsocketsink->m_epollFd;

    epollFd = ::epoll_create1(EPOLL_CLOEXEC);

    if (epollFd == -1)
    {
        GST_ERROR_OBJECT(strsocketsink, "%s - cannot create epoll", __func__);
        return;
    }

    auto& eventFd = strsocketsink->m_eventFd;
    eventFd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    if (eventFd == -1)
    {
        GST_ERROR_OBJECT(strsocketsink, "%s - cannot create eventfd", __func__);
        deinitEpoll(strsocketsink);
        return;
    }

    epoll_event event;

    event.events = EPOLLIN;
    event.data.fd = eventFd;

    if (epoll_ctl(epollFd, EPOLL_CTL_ADD, eventFd, &event) != 0)
    {
        GST_ERROR_OBJECT(strsocketsink, "%s - epoll error: %d", __func__, errno);
        deinitEpoll(strsocketsink);
        return;
    }

    GST_DEBUG_OBJECT(strsocketsink, "%s - epoll (%d) and event (%d) created", __func__, epollFd, eventFd);

}

static void deinitEpoll(GstStrSocketSink * strsocketsink)
{
    auto& eventFd = strsocketsink->m_eventFd;
    if (eventFd == -1)
    {
        GST_DEBUG_OBJECT(strsocketsink, "%s - closing eventFd=%d", __func__, eventFd);
        (void) ::close(eventFd);
        eventFd = -1;
    }

    auto& epollFd = strsocketsink->m_epollFd;

    if (epollFd != -1)
    {
        GST_DEBUG_OBJECT(strsocketsink, "%s - closing epollFd=%d", __func__, epollFd);
        (void) ::close(epollFd);
        epollFd = -1;
    }
}

static void wakeupSenderThread(GstStrSocketSink * strsocketsink)
{
  uint64_t value = 1;

  int result = ::write(strsocketsink->m_eventFd, &value, sizeof(value));
  GST_DEBUG_OBJECT(strsocketsink,
                   "%s waking up sender thread m_eventFd: %d result: %d",
                   __func__,
                   strsocketsink->m_eventFd,
                   result);
  if (result == -1)
  {
      if (errno != EAGAIN)
      {
          GST_DEBUG_OBJECT(strsocketsink, "%s - error received %d", __func__, errno);
      }
      // already some wakeups in progress, ignore
  }
}

#ifndef VERSION
#define VERSION "0.1.0"
#endif
#ifndef PACKAGE
#define PACKAGE "LGIGstreamerPlugins"
#endif
#ifndef PACKAGE_NAME
#define PACKAGE_NAME "LGIGstreamerPlugins"
#endif
#ifndef GST_PACKAGE_ORIGIN
#define GST_PACKAGE_ORIGIN "http://libertyglobal.com/"
#endif

GST_PLUGIN_DEFINE(GST_VERSION_MAJOR,
                  GST_VERSION_MINOR,
                  strsocketsink,
                  "SubTtxRend text/ttml sink",
                  plugin_init,
                  VERSION,
                  "Proprietary",
                  PACKAGE_NAME,
                  GST_PACKAGE_ORIGIN)
