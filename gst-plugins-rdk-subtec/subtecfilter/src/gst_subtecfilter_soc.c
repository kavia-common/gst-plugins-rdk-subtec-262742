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
#include <gst/gst.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>

#include "gst_subtecfilter.h"

bool subtecfilter_soc_init(GstSubTeCfilter *subtecfilter)
{
  return true;
}

/**
 * @brief Configures NEXUS Message to receive data (PES) related to PID channel handle
 *        saved in subtecfilter class.
 */
void subtecfilter_soc_pes_data_configure(GstSubTeCfilter *subtecfilter, guint id)
{
}

void subtecfilter_soc_pes_data_stop(GstSubTeCfilter *subtecfilter, guint id)
{
}

/**
 * @brief Handles data received via NEXUS Message buffer.
 * 		  Firstly, the NEXUS PID channel handler must be received (done in query function),
 * 		  this sets the subtecfilter->push_data flag to TRUE.
 *        Then if data is valid (buffer size > 0), the data is customized and
 *        then pushed to the subtecfilter's source pad.
 *        NOTICE: GST_FLOW_OK is always returned in order to not distract the whole pipeline.
 */
GstFlowReturn subtecfilter_soc_pes_data_handle(GstSubTeCfilter *subtecfilter, gint64 stc, gint64 timestamp, GstBuffer * buf)
{
  return GST_FLOW_OK;
}

bool subtecfilter_soc_finalize(GstSubTeCfilter *subtecfilter)
{
  return true;
}

/**
 * @brief This routine is called during SUBTECFILTER unlinking action.
 *        It closes all currently opened NEXUS_* handlers and sets
 *        their values to NULL.
 *        PLEASE NOTICE: it must close only those handlers which were opened by SUBTECFILTER.
 *        The other handlers are handled by plugins responsible for them.
 *        Currently handlers opened by SUBTECFILTER are NEXUS_Message type.
 */
void subtecfilter_soc_close_handlers(GstSubTeCfilter *filter)
{
}
