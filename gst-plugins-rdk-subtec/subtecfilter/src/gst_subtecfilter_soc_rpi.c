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

GST_DEBUG_CATEGORY_STATIC (gst_subtecfilter_soc_debug);
#define GST_CAT_DEFAULT gst_subtecfilter_soc_debug

typedef struct {
  msg_header_t msg;
  guint32 channel_id;
  guint32 channel_type;
} msg_pesdata_header_t;

inline guint8 *GST_BUFFER_DATA(GstBuffer * buf, gboolean writable)
{
    GstMapInfo map;
    guint8 *buf_ptr;

    gst_buffer_map (buf, &map, writable?GST_MAP_WRITE:GST_MAP_READ);
    buf_ptr = map.data;
    gst_buffer_unmap (buf, &map);

    return buf_ptr;
}

inline guint32 GST_BUFFER_SIZE(GstBuffer * buf, gboolean writable)
{
    GstMapInfo map;
    guint32 buf_length;

    gst_buffer_map (buf, &map, writable?GST_MAP_WRITE:GST_MAP_READ);
    buf_length = map.size;
    gst_buffer_unmap (buf, &map);

    return buf_length;
}

inline gboolean GST_BUFFER_GET(GstBuffer * buf, gboolean writable, guint8 **buf_ptr, guint32 *buf_length)
{
    GstMapInfo map;
    gboolean ret;

    ret = gst_buffer_map (buf, &map, writable?GST_MAP_WRITE:GST_MAP_READ);
    if (!ret) {
        return FALSE;
    }
    *buf_ptr = map.data;
    *buf_length = map.size;
    gst_buffer_unmap (buf, &map);

    return TRUE;
}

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
  msg_pesdata_header_t header;
  // demo code
  // we setup the first intance to be DVB filter
  subtecfilter->instance[0].data_type = SUBTECFILTER_DATA_DVBSUB_TYPE;
  subtecfilter->instance[0].aux_id1 = 2;
  subtecfilter->instance[0].aux_id2 = 2;
  subtecfilter->instance[0].push_data = true;

  g_mutex_lock(&subtecfilter->subtecfilter_mutex);
  if (subtecfilter->playing) {
    for (guint id = 0 ; id < SUBTECFLTR_MAX_HANDLERS; id++) {
      if (subtecfilter->instance[id].push_data) {
        gchar *msg_buffer1;
        const gchar *msg_buffer2;
        guint  overflow_cnt;
        size_t size  = 0;
        size_t size1 = 0;
        size_t size2 = 0;
        size_t pes_size = 0;

        if (subtecfilter->reset_all) {
          subtecfilter->reset_all = FALSE;
          subtecfilter_reset_msg(subtecfilter);
        }

        if (subtecfilter->instance[id].send_channel_info) {
          subtecfilter_info_msg(subtecfilter, id);
        }

        /*
        if (stc != -1) {
          subtecfilter_stc_info_msg(subtecfilter, stc, timestamp);
        }
        */

        if (subtecfilter->instance[id].data_type != SUBTECFILTER_DATA_CC_TYPE) {
          // the real data
          msg_buffer2 = GST_BUFFER_DATA(buf, 1);
          size2 = GST_BUFFER_SIZE(buf,1);

          // the fake PES header
          char fake_header[20];
          msg_buffer1 = fake_header;

          // Demo code: we fake a PES header here because tsdemux has already eaten our pes header
          int pessize = size2 + 3 + 5; // pessize = data + optional pes header + pts value
          // Packet start code prefix : 3 bytes	0x000001
          msg_buffer1[0] = 0x00;
          msg_buffer1[1] = 0x00;
          msg_buffer1[2] = 0x01;
          // Stream ID : 1 byte
          msg_buffer1[3] = 0xbd;
          // PES Packet length : 2 bytes
          msg_buffer1[4] = pessize >> 8;
          msg_buffer1[5] = pessize & 0xFF;
          // Optional PES header
          msg_buffer1[6] = ( 0x10b << 6 | // Marker bits
                             0x00b << 4 | // Scrambling control
                             0x1b  << 3 | // Priority
                             0x0b  << 2 | // Data alignment indicator
                             0x0b  << 1 | // Copyright
                             0x0b  << 0);  // Original or Copy
          msg_buffer1[7] = ( 0x10b << 6 | // only PTS
                             0x0b  << 5 | // ESCR flag
                             0x0b  << 4 | // ES rate flag
                             0x0b  << 3 | // DSM trick mode flag
                             0x0b  << 2 | // Additional copy info flag
                             0x0b  << 1 | // CRC flag
                             0x0b  << 0 ); // extension flag
          // PES header length : 1 byte (length of remaining header = PTS field)
          msg_buffer1[8] = 0x05;
          // PES header PTS field
          msg_buffer1[9]  = 0x0;
          msg_buffer1[10] = 0x0;
          msg_buffer1[11] = 0x0;
          msg_buffer1[12] = 0x0;
          msg_buffer1[13] = 0x1;
          size1=14;

          // debug packet
          /*
          printf("size %d\n",size2);
          for (int t=0;t<14;t++)
              printf(" predata %d %x\n", t, msg_buffer1[t]);
          for (int t=0;t<20;t++)
              printf(" data %d %x\n", t, msg_buffer2[t]);
          for (int t=size2-20;t<size1;t++)
              printf(" data %d %x\n", t, msg_buffer2[t]);
          */

          size = size1 + size2;
          if (!size) {
            continue;
          }

          GstBuffer *output_buffer = gst_buffer_new_allocate(NULL, size + sizeof(header), NULL);
          if (output_buffer == NULL)
          {
            GST_ERROR(DBG_PREFIX"[%s][ERROR] Could not allocate new buffer of size %d for subtecfilter\n", __FUNCTION__, size);
            continue;
          }

          header.msg.msg_type = MSG_DATA;
          header.msg.msg_counter = subtecfilter->msg_cnt++;
          header.msg.msg_size = sizeof(header) - sizeof(msg_header_t) + size;
          header.channel_id   = id;
          header.channel_type = subtecfilter->instance[id].data_type;

          memcpy(GST_BUFFER_DATA(output_buffer, 1), &header, sizeof(header));
          memcpy(((char*) GST_BUFFER_DATA(output_buffer, 1)) + sizeof(header), msg_buffer1, size1);
          if (size2) {
            memcpy(((char*) GST_BUFFER_DATA(output_buffer, 1)) + sizeof(header) + size1, msg_buffer2, size2);
          }
        #ifdef SUBTECFILTER_RUNTIME_DEBUG
          subtecfilter_data_dump(subtecfilter, id, msg_buffer1, size1, msg_buffer2, size2);
        #endif
          DBG_MSG(g_print(DBG_PREFIX"MSG DATA cnt:%d size:%d channelId:%d channelType:%d\n", header.msg.msg_counter, header.msg.msg_size, header.channel_id, header.channel_type);)
          subtecfilter->push_list = g_list_append(subtecfilter->push_list, output_buffer);
          sem_post(&subtecfilter->push_sem);
          overflow_cnt = subtecfilter->instance[id].overflow_cnt;
          if (overflow_cnt != subtecfilter->instance[id].overflow_out_cnt) {
            GST_ERROR(DBG_PREFIX"[%s][ERROR] overflow detected %d%d\n", __FUNCTION__, overflow_cnt, subtecfilter->instance[id].overflow_out_cnt);
          }
          subtecfilter->instance[id].overflow_out_cnt = overflow_cnt;
        }
      }
    }
  }
  g_mutex_unlock(&subtecfilter->subtecfilter_mutex);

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
