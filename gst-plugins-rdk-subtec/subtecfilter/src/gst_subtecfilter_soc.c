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
  NxClient_Uninit();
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
