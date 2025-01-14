/*
 *
 * Copyright (C) 2023 Liberty Global Service B.V.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 */

#ifndef _GST_STR_SOCKET_SINK_H_
#define _GST_STR_SOCKET_SINK_H_

#include <memory>

#include "TtmlPacketSender.hpp"

#include <gobject/gtype.h>
#include <gst/base/gstbasesink.h>

G_BEGIN_DECLS

#define GST_TYPE_STR_SOCKET_SINK   (gst_str_socket_sink_get_type())
#define GST_STR_SOCKET_SINK(obj)   (G_TYPE_CHECK_INSTANCE_CAST((obj),GST_TYPE_STR_SOCKET_SINK,GstStrSocketSink))
#define GST_STR_SOCKET_SINK_CLASS(klass)   (G_TYPE_CHECK_CLASS_CAST((klass),GST_TYPE_STR_SOCKET_SINK,GstStrSocketSinkClass))
#define GST_IS_STR_SOCKET_SINK(obj)   (G_TYPE_CHECK_INSTANCE_TYPE((obj),GST_TYPE_STR_SOCKET_SINK))
#define GST_IS_STR_SOCKET_SINK_CLASS(obj)   (G_TYPE_CHECK_CLASS_TYPE((klass),GST_TYPE_STR_SOCKET_SINK))

typedef struct _GstStrSocketSink GstStrSocketSink;
typedef struct _GstStrSocketSinkClass GstStrSocketSinkClass;

struct _GstStrSocketSink
{
  GstBaseSink base_strsocketsink;

  /** Epoll file descriptor. */
  int m_epollFd;

  /** Event file descriptor. */
  int m_eventFd;

  /** Packet sender. */
  std::unique_ptr<TtmlPacketSender> m_packetSender;

  /** Current connection. */
  std::unique_ptr<TtmlOutputConnection> m_currentConnection;

  /** Flag indicating output should be suppressed. */
  gboolean m_silent;
};

struct _GstStrSocketSinkClass
{
  GstBaseSinkClass base_strsocketsink_class;
};

GType gst_str_socket_sink_get_type (void);

G_END_DECLS

#endif
