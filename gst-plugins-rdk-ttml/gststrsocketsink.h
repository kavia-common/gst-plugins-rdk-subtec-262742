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
