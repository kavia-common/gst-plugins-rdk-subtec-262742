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
#include <config.h>
#endif

#include <string.h>
#include <pthread.h>
#include <stdio.h>
#include <gst/gst.h>

#include "gst_subtecfilter.h"
#include <sys/time.h>

GST_DEBUG_CATEGORY_STATIC (gst_subtecfilter_debug);
#define GST_CAT_DEFAULT gst_subtecfilter_debug

/* closed caption related definitions */
#define SEI_START_CODE             0x06
#define SEI_USER_DATA_START_CODE   0x04
#define MPEG2_USER_DATA_START_CODE 0xb2

#define ATSC_ID_SIZE 4
#define ATSC_ID1 0x47
#define ATSC_ID2 0x41
#define ATSC_ID3 0x39
#define ATSC_ID4 0x34

#define ATSC_CC_DATA                0x03
#define ATSC_CC_ADDITIONAL_608_DATA 0x04
#define ATSC_ITU35_PROVIDEER        0x0031

#define DVS157_SCTE20_MAGIC_ID      0x81
/* end - closed caption related definitions */

#define STC_NOTIFY_TREHOLD (45*500)

enum
{
  PROP_0,
};

/* the capabilities of the inputs and outputs.
 * describe the real formats here.
 */
static GstStaticPadTemplate sink_factory = GST_STATIC_PAD_TEMPLATE
(
  "sink",
  GST_PAD_SINK,
  GST_PAD_ALWAYS,
  GST_STATIC_CAPS ("ANY")
);

static GstStaticPadTemplate sink_cc_factory = GST_STATIC_PAD_TEMPLATE
(
  "sink",
  GST_PAD_SINK,
  GST_PAD_ALWAYS,
  GST_STATIC_CAPS ("application/x-video-user-data")
);

static GstStaticPadTemplate src_factory = GST_STATIC_PAD_TEMPLATE
(
  "src",
  GST_PAD_SRC,
  GST_PAD_ALWAYS,
  GST_STATIC_CAPS ("ANY")
);


#define gst_subtecfilter_parent_class parent_class
G_DEFINE_TYPE (GstSubTeCfilter, gst_subtecfilter, GST_TYPE_ELEMENT);

#ifdef SUBTECFILTER_RUNTIME_DEBUG
int subtecfilter_evt_debug_enabled = 0;
int subtecfilter_msg_debug_enabled = 0;
int subtecfilter_dmp_debug_enabled = 0;
#endif

// ******************************* //
// Static functions declarations:  //
// ******************************* //
static GstStateChangeReturn gst_subtecfilter_change_state (GstElement *element, GstStateChange transition);
static void gst_subtecfilter_set_property (GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);
static void gst_subtecfilter_get_property (GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);
static void gst_subtecfilter_finalize (GObject *object);

static gboolean         gst_subtecfilter_sink_event (GstPad * pad, GstObject * parent, GstEvent * event);
static GstFlowReturn    gst_subtecfilter_sink_chain (GstPad * pad, GstObject * parent, GstBuffer * buf);
static GstPadLinkReturn gst_subtecfilter_sink_link (GstPad *pad, GstObject *parent, GstPad *peer);
static void             gst_subtecfilter_sink_unlink (GstPad *pad, GstObject *parent);

static gboolean         gst_subtecfilter_sink_cc_event (GstPad * pad, GstObject * parent, GstEvent * event);
static GstFlowReturn    gst_subtecfilter_sink_cc_chain (GstPad * pad, GstObject * parent, GstBuffer * buf);
static GstPadLinkReturn gst_subtecfilter_sink_cc_link (GstPad *pad, GstObject *parent, GstPad *peer);
static void             gst_subtecfilter_sink_cc_unlink (GstPad *pad, GstObject *parent);

// ******************************* //
// Static functions definitions:   //
// ******************************* //

static gint64 get_current_time(void)
{
  struct timeval tv;
  gint64 t;

  gettimeofday(&tv, 0);
  t = (((gint64)tv.tv_sec) * 1000 + ((gint64)tv.tv_usec) / 1000);
  return t;
}


#ifdef SUBTECFILTER_RUNTIME_DEBUG
void subtecfilter_data_dump(GstSubTeCfilter *subtecfilter, gint chan_id, const gchar* data1, gint size1, const gchar* data2, gint size2)
{
  if (subtecfilter_dmp_debug_enabled) 
  {
    static int data_id = 0;
    char fname[100];
    FILE* f;

    sprintf(fname, "/var/run/rmfstreamer/%s-%02d-%06d.bin", 
                    subtecfilter->instance[chan_id].data_type == SUBTECFILTER_DATA_DVBSUB_TYPE ? "dvbsub_pes" : 
                    subtecfilter->instance[chan_id].data_type == SUBTECFILTER_DATA_DVBTXT_TYPE ? "dvbtxt_pes" : 
                    subtecfilter->instance[chan_id].data_type == SUBTECFILTER_DATA_SCTE27_TYPE ? "scte27_sec" : 
                    subtecfilter->instance[chan_id].data_type == SUBTECFILTER_DATA_CC_TYPE     ? "cc_usrdata" : "unknown",
                    chan_id,
                    data_id++);

    f = fopen(fname ,"wb+");
    if (f) {
      fwrite(data1, 1, size1, f);
      if (size2) {
        fwrite(data2, 1, size2, f);
      }
      fclose(f);
    }
  }
}
#endif

inline guint8 *SUBTEC_GST_BUFFER_DATA(GstBuffer * buf, gboolean writable)
{
    GstMapInfo map;
    guint8 *buf_ptr;

    gst_buffer_map (buf, &map, writable?GST_MAP_WRITE:GST_MAP_READ);
    buf_ptr = map.data;
    gst_buffer_unmap (buf, &map);

    return buf_ptr;
}



GstFlowReturn subtecfilter_stc_info_msg(GstSubTeCfilter *subtecfilter, gint64 gstbuff_stc, gint64 gstbuff_timestamp)
{
  msg_stcinfo_header_t header;
  guint64  time = gstbuff_timestamp;
  guint32  stc  = gstbuff_stc;
  int msg_size = sizeof(time) + sizeof(stc);

  if ((subtecfilter->prev_stc == -1) || (gstbuff_stc < subtecfilter->prev_stc) || (gstbuff_stc - subtecfilter->prev_stc > STC_NOTIFY_TREHOLD)) {
    if (time == -1) {
      time = get_current_time();
    }
    subtecfilter->prev_stc = gstbuff_stc;

    GstBuffer *output_buffer = gst_buffer_new_allocate(NULL, sizeof(header) + msg_size, NULL);
    if (output_buffer) {
      char *d = SUBTEC_GST_BUFFER_DATA(output_buffer, 1);

      header.msg.msg_type = MSG_STC_INFO;
      header.msg.msg_counter = subtecfilter->msg_cnt++;
      header.msg.msg_size = msg_size;
      memcpy(d, &header, sizeof(header));
      d += sizeof(header);

      memcpy(d, &time, sizeof(time));
      d += sizeof(time);

      memcpy(d, &stc, sizeof(stc));
      d += sizeof(stc);
      
      DBG_MSG(g_print(DBG_PREFIX"MSG STC_INFO cnt:%d size:%d STC:%08x time:%llx\n", header.msg.msg_counter, header.msg.msg_size, stc, time);)
      subtecfilter->push_list = g_list_append(subtecfilter->push_list, output_buffer);
      sem_post(&subtecfilter->push_sem);
      subtecfilter->stc_notify_time = time;
    } else {
      GST_ERROR(DBG_PREFIX"[%s][ERROR] Could not allocate new buffer\n", __FUNCTION__);
    }
  }

  return GST_FLOW_OK;
}


/*******************************************************************
 *
 * *****************************************************************/
void subtecfilter_info_msg(GstSubTeCfilter *subtecfilter, guint id)
{
  if (subtecfilter->instance[id].type == SUBTECFILTER_SUB_TYPE) {
    msg_sub_info_header_t data;
    guint msg_size = sizeof(data) - sizeof(msg_header_t);

    GstBuffer *output_buffer = gst_buffer_new_allocate(NULL, msg_size + sizeof(msg_header_t), NULL);
    if (output_buffer) {
      char *d = SUBTEC_GST_BUFFER_DATA(output_buffer, 1);

      data.msg.msg_type = MSG_SUB_INFO;
      data.msg.msg_counter  = subtecfilter->msg_cnt++;
      data.msg.msg_size = msg_size;
      data.chan_id = id;
      data.type    = subtecfilter->instance[id].data_type;
      data.aux_id1 = subtecfilter->instance[id].aux_id1;
      data.aux_id2 = subtecfilter->instance[id].aux_id2;
      
      DBG_MSG(g_print(DBG_PREFIX"MSG SUB_INFO cnt:%d size:%d channelId:%d subtitlesType:%d aux1:%d aux2:%d\n", data.msg.msg_counter, data.msg.msg_size, data.chan_id, data.type, data.aux_id1, data.aux_id2);)

      memcpy(d, &data, sizeof(data));
      subtecfilter->push_list = g_list_append(subtecfilter->push_list, output_buffer);
      sem_post(&subtecfilter->push_sem);
      subtecfilter->instance[id].send_channel_info = false;
    }
  } else if (subtecfilter->instance[id].type == SUBTECFILTER_TXT_TYPE) {
    msg_ttxt_info_header_t data;
    guint msg_size = sizeof(data) - sizeof(msg_header_t);

    GstBuffer *output_buffer = gst_buffer_new_allocate(NULL, msg_size + sizeof(msg_header_t), NULL);
    if (output_buffer) {
      char *d = SUBTEC_GST_BUFFER_DATA(output_buffer, 1);

      data.msg.msg_type = MSG_TXT_INFO;
      data.msg.msg_counter  = subtecfilter->msg_cnt++;
      data.msg.msg_size = msg_size;
      data.chan_id = id;
      data.aux_id1 = subtecfilter->instance[id].aux_id1;
      data.aux_id2 = subtecfilter->instance[id].aux_id2;

      DBG_MSG(g_print(DBG_PREFIX"MSG TXT_INFO cnt:%d size:%d channelId:%d\n", data.msg.msg_counter, data.msg.msg_size, data.chan_id);)

      memcpy(d, &data, sizeof(data));
      subtecfilter->push_list = g_list_append(subtecfilter->push_list, output_buffer);
      sem_post(&subtecfilter->push_sem);
      subtecfilter->instance[id].send_channel_info = false;
    } else {
      GST_ERROR(DBG_PREFIX"[%s][ERROR] Could not allocate new buffer\n", __FUNCTION__);
    }
  }
}

/**
 * @brief Handles user data received from video decoder.
 */
static GstFlowReturn subtecfilter_usrdata_data_handle(GstSubTeCfilter *subtecfilter, guint8 *data, gsize size, gint64 pts)
{
  gint32 i;
  gint32 idx = -1;
  guint8 *usrdata = NULL;
  gboolean found_cc_data = FALSE;
  
  g_mutex_lock(&subtecfilter->subtecfilter_mutex);
  if (subtecfilter->playing) {
    for (guint id = 0 ; id < SUBTECFLTR_MAX_HANDLERS; id++) {
      if ((subtecfilter->instance[id].push_data) && (subtecfilter->instance[id].data_type == SUBTECFILTER_DATA_CC_TYPE)) {
        // find start code
        for (i=0; i<size; i++) {
          if ((data[i] == 0x01) && (i > 2)) {
            idx = i + 1;
            break;
          }
          if (data[i] != 0x00) {
            break;
          }
        }
        if (idx >= 3) {
          usrdata = &data[idx-3];
        }
        
        if ((usrdata) && (idx != -1) && (idx < size)) {
          if (data[idx] == SEI_START_CODE) {
            idx++;
            if (idx < size) {
              gint32 payloadType = 0;
              gint32 payloadSize = 0;
              gint32 itu35_countryCode  = 0;
              gint32 itu35_providerCode = 0;
              
              while ((idx < size) && (data[idx] == 0xff)) {
                payloadType += 255;
                idx++;
              }
              if (idx < size) {
                payloadType += data[idx];
                idx++;
              }
              
              if (payloadType == SEI_USER_DATA_START_CODE) {
                while ((idx < size) && (data[idx] == 0xff)) {
                  payloadSize += 255;
                  idx++;
                }
                if (idx < size) {
                  payloadSize += data[idx];
                  idx++;
                }
                
                if (idx < size) {
                  itu35_countryCode = data[idx];
                  idx++;
                  if (itu35_countryCode == 0xff) {
                    if (idx < size) {
                      itu35_countryCode = (itu35_countryCode << 8) | (data[idx] & 0xff);
                      idx++;
                    }
                  }
                  
                  if ((idx  + 1) < size) {
                    itu35_providerCode = data[idx];
                    idx++;
                    itu35_providerCode = (itu35_providerCode << 8) | (data[idx] & 0xff);
                    idx++;
                    
                    if (itu35_providerCode == ATSC_ITU35_PROVIDEER) {
                      if (((idx + ATSC_ID_SIZE) < size) &&
                          (data[idx]   == ATSC_ID1) && 
                          (data[idx+1] == ATSC_ID2) && 
                          (data[idx+2] == ATSC_ID3  && 
                          (data[idx+3] == ATSC_ID4)))
                      {
                        idx += ATSC_ID_SIZE;
                        
                        if (idx < size) {
                          if (data[idx] == ATSC_CC_DATA) {
                            found_cc_data = TRUE;
                          }
                        }
                      }
                    }
                  }
                }
              }
            }
          } else if (data[idx] == MPEG2_USER_DATA_START_CODE) {
            idx++;
            if (((idx + ATSC_ID_SIZE) < size) &&
                (data[idx]   == ATSC_ID1) && 
                (data[idx+1] == ATSC_ID2) && 
                (data[idx+2] == ATSC_ID3) && 
                (data[idx+3] == ATSC_ID4)) 
            {
              idx += ATSC_ID_SIZE;
              if (idx < size) {
                if (data[idx] == ATSC_CC_DATA || data[idx] == ATSC_CC_ADDITIONAL_608_DATA) {
                  found_cc_data = TRUE;
                }
              }
            } else if (((idx + 1) < size) && (data[idx] == ATSC_CC_DATA && data[idx+1] == DVS157_SCTE20_MAGIC_ID)) {
              found_cc_data = TRUE;
            }
          }
        }

        if (found_cc_data) {
          msg_ccdata_header_t header;
          
          if (usrdata > data) {
            size = size - (usrdata - data);
          }
          
          GstBuffer *output_buffer = gst_buffer_new_allocate(NULL, sizeof(header) + size, NULL);
          if (output_buffer == NULL)
          {
            DBG_MSG(g_print(DBG_PREFIX"[%s][ERROR] Could not allocate new buffer of size %d for subtecfilter\n", __FUNCTION__, size);)
            break;
          }
          
          if (subtecfilter->reset_all) {
            subtecfilter->reset_all = FALSE;
            subtecfilter_reset_msg(subtecfilter);
          }

          if (subtecfilter->instance[id].send_channel_info) {
            subtecfilter_info_msg(subtecfilter, id);
          }

          if (pts != -1) {
            subtecfilter_stc_info_msg(subtecfilter, pts, -1);  
          }

          header.msg.msg_type = MSG_CC_DATA;
          header.msg.msg_counter = subtecfilter->msg_cnt++;
          header.msg.msg_size = sizeof(header) - sizeof(msg_header_t) + size;
          header.channel_id   = id;
          header.channel_type = subtecfilter->instance[id].data_type;
          header.pts_presence = pts != -1 ?   1 : 0;
          header.pts_value    = pts != -1 ? pts : 0;

          memcpy(SUBTEC_GST_BUFFER_DATA(output_buffer, 1), &header, sizeof(header));
          memcpy(((char*) SUBTEC_GST_BUFFER_DATA(output_buffer, 1)) + sizeof(header), usrdata, size);

        #ifdef SUBTECFILTER_RUNTIME_DEBUG
          subtecfilter_data_dump(subtecfilter, id, usrdata, size, NULL, 0);
        #endif
          DBG_MSG(g_print(DBG_PREFIX"MSG CC_DATA cnt:%d size:%d channelId:%d channelType:%d pts:%08x\n", header.msg.msg_counter, header.msg.msg_size, header.channel_id, header.channel_type, header.pts_value);)
          subtecfilter->push_list = g_list_append(subtecfilter->push_list, output_buffer);
          sem_post(&subtecfilter->push_sem);
        }

        break;
      }
    }
  }
  g_mutex_unlock(&subtecfilter->subtecfilter_mutex);

  return GST_FLOW_OK;
}

GstFlowReturn subtecfilter_reset_msg(GstSubTeCfilter *subtecfilter)
{
  msg_reset_header_t header;

  GstBuffer *output_buffer = gst_buffer_new_allocate(NULL, sizeof(header), NULL);
  if (output_buffer) {
    subtecfilter->msg_cnt = 0;
    header.msg.msg_type = MSG_RESET;
    header.msg.msg_counter  = subtecfilter->msg_cnt++;
    header.msg.msg_size = sizeof(header) - sizeof(msg_header_t);

    memcpy(SUBTEC_GST_BUFFER_DATA(output_buffer, 1), &header, sizeof(header));
    
    DBG_MSG(g_print(DBG_PREFIX"MSG RESET cnt:%d size:%d\n", header.msg.msg_counter, header.msg.msg_size);)
    subtecfilter->push_list = g_list_append(subtecfilter->push_list, output_buffer);
    sem_post(&subtecfilter->push_sem);
    for (guint i = 0; i < SUBTECFLTR_MAX_HANDLERS; i++) {
      subtecfilter->instance[i].send_channel_info = true;
    }
  } else {
    GST_ERROR(DBG_PREFIX"[%s][ERROR] Could not allocate new buffer\n", __FUNCTION__);
  }

  return GST_FLOW_OK;
}

static GstFlowReturn subtecfilter_reset_channel_msg(GstSubTeCfilter *subtecfilter, guint id)
{
  msg_reset_channel_header_t header;

  if (subtecfilter->playing) {
    GstBuffer *output_buffer = gst_buffer_new_allocate(NULL, sizeof(header), NULL);
    if (output_buffer) {
      header.msg.msg_type = MSG_RESET_CHANNEL;
      header.msg.msg_counter  = subtecfilter->msg_cnt++;
      header.msg.msg_size = sizeof(header) - sizeof(msg_header_t);
      header.channel_id   = id;

      memcpy(SUBTEC_GST_BUFFER_DATA(output_buffer, 1), &header, sizeof(header));
      
      DBG_MSG(g_print(DBG_PREFIX"MSG RESET_CHANNEL cnt:%d size:%d channelId:%d\n", header.msg.msg_counter, header.msg.msg_size, header.channel_id);)
      subtecfilter->push_list = g_list_append(subtecfilter->push_list, output_buffer);
      sem_post(&subtecfilter->push_sem);
      subtecfilter->instance[id].send_channel_info = true;
      subtecfilter->instance[id].send_reset_msg = false;
    } else {
      GST_ERROR(DBG_PREFIX"[%s][ERROR] Could not allocate new buffer\n", __FUNCTION__);
    }
  } else {
     subtecfilter->instance[id].send_reset_msg = true;
  }

  return GST_FLOW_OK;
}

/*******************************************************************
 *
 * *****************************************************************/
static void subtecfilter_clrBufferToPush(GstSubTeCfilter *subtecfilter)
{
  GstBuffer *buffer;

  g_mutex_lock(&subtecfilter->subtecfilter_mutex);
  while (subtecfilter->push_list) {
    buffer = (GstBuffer *) g_list_nth_data(subtecfilter->push_list, 0);
    subtecfilter->push_list = g_list_remove(subtecfilter->push_list, buffer);
    if (buffer) {
      gst_buffer_unref(buffer);
    }
  }
  subtecfilter->reset_all = TRUE;
  g_mutex_unlock(&subtecfilter->subtecfilter_mutex);
}

/*******************************************************************
 *
 * *****************************************************************/
static GstBuffer *subtecfilter_getBufferToPush(GstSubTeCfilter *subtecfilter)
{
  GstBuffer *buffer = NULL;

  g_mutex_lock(&subtecfilter->subtecfilter_mutex);
  if (subtecfilter->push_list) {
    //DBG_MSG(g_print(DBG_PREFIX"list %p contains :%d\n", subtecfilter->push_list, g_list_length(subtecfilter->push_list));)
    buffer = g_list_nth_data(subtecfilter->push_list, 0);
    subtecfilter->push_list = g_list_remove(subtecfilter->push_list, buffer);
  }
  g_mutex_unlock(&subtecfilter->subtecfilter_mutex);
  return buffer;
}



/*******************************************************************
 *
 * *****************************************************************/
static gboolean subtecfilter_push_data(GstSubTeCfilter *subtecfilter)
{
  gboolean finished = FALSE;
  
  GstBuffer *output_buffer = subtecfilter_getBufferToPush(subtecfilter);
  while (output_buffer) {
    GstFlowReturn flow_ret;
    flow_ret = gst_pad_push(subtecfilter->srcpad, output_buffer);
    if (flow_ret != GST_FLOW_OK) {
      GST_ERROR(DBG_PREFIX"[%s] gst_pad_push returned %s\n", __FUNCTION__, gst_flow_get_name(flow_ret));
      subtecfilter_clrBufferToPush(subtecfilter);
      break;
    }
    output_buffer = subtecfilter_getBufferToPush(subtecfilter);
    if (!output_buffer) {
      //DBG_MSG(g_print(DBG_PREFIX"push done\n");)
    }
  }
  
  g_mutex_lock(&subtecfilter->subtecfilter_mutex);
  if (subtecfilter->push_thread_exit) {
    finished = TRUE;
  }
  if (subtecfilter->push_wait_for_empty && (subtecfilter->push_list == NULL)) {
    DBG_MSG(g_print(DBG_PREFIX"signal empty queue\n");)
    subtecfilter->push_wait_for_empty = FALSE;
    sem_post(&subtecfilter->push_empty_sem);
  }
  g_mutex_unlock(&subtecfilter->subtecfilter_mutex);
  
  return finished;
}






static void subtecfilter_dbgInit(void)
{
#ifdef  SUBTECFILTER_RUNTIME_DEBUG
  FILE* f;
  
  f = fopen("/var/run/rmfstreamer/.subtecfilterdbg-evt" ,"rb");
  if (f) {
    subtecfilter_evt_debug_enabled = 1;
    fclose(f);
  } else {
    subtecfilter_evt_debug_enabled = 0;
  }

  f = fopen("/var/run/rmfstreamer/.subtecfilterdbg-msg" ,"rb");
  if (f) {
    subtecfilter_msg_debug_enabled = 1;
    fclose(f);
  } else {
    subtecfilter_msg_debug_enabled = 0;
  }

  f = fopen("/var/run/rmfstreamer/.subtecfilterdbg-dmp" ,"rb");
  if (f) {
    subtecfilter_dmp_debug_enabled   = 1;
    fclose(f);
  } else {
    subtecfilter_dmp_debug_enabled   = 0;
  }
#endif
}

/* initialize the subtecfilter's class */
static void gst_subtecfilter_class_init (GstSubTeCfilterClass * klass)
{
  GObjectClass *gobject_class;
  GstElementClass *gstelement_class;

  gobject_class = (GObjectClass *) klass;
  gstelement_class = (GstElementClass *) klass;
  gstelement_class->change_state = gst_subtecfilter_change_state; // callback for state changing routine

  gobject_class->set_property = gst_subtecfilter_set_property;    // callback for set_property routine
  gobject_class->get_property = gst_subtecfilter_get_property;    // callback for get_property routine
  gobject_class->finalize     = gst_subtecfilter_finalize;		 // callback used when plugin is being closed

  gst_element_class_set_details_simple(gstelement_class,
  "SubTeCfilter",
  "Filter",
  "SUBTEC filter",
  "TBD");

  // SubTeC Filter PADs:
  gst_element_class_add_pad_template (gstelement_class, gst_static_pad_template_get (&src_factory));
  gst_element_class_add_pad_template (gstelement_class, gst_static_pad_template_get (&sink_factory));
  gst_element_class_add_pad_template (gstelement_class, gst_static_pad_template_get (&sink_cc_factory));
}


static void *subtecfilter_push_thread(void *data)
{
  gboolean finished = FALSE;
  GstSubTeCfilter *subtecfilter = (GstSubTeCfilter *) data;
  
  while (!finished) {
    sem_wait(&subtecfilter->push_sem);
    finished = subtecfilter_push_data(subtecfilter);
  }
  DBG_MSG(g_print(DBG_PREFIX" push thread exit\n");)
  
  return NULL;
}

/* initialize the new element
 * instantiate pads and add them to element
 * set pad callback functions
 * initialize instance structure
 */
static void gst_subtecfilter_init (GstSubTeCfilter * filter)
{
  gint i;

  if (!subtecfilter_soc_init(filter))
	return;

  subtecfilter_dbgInit();
  
  // Then, init the plugin:
  // Add input sink pad:
  filter->sinkpad = gst_pad_new_from_static_template (&sink_factory, "sink");
  gst_pad_set_event_function (filter->sinkpad, GST_DEBUG_FUNCPTR(gst_subtecfilter_sink_event));
  gst_pad_set_chain_function (filter->sinkpad, GST_DEBUG_FUNCPTR(gst_subtecfilter_sink_chain));
  gst_pad_set_link_function  (filter->sinkpad, GST_DEBUG_FUNCPTR(gst_subtecfilter_sink_link));
  gst_pad_set_unlink_function(filter->sinkpad, GST_DEBUG_FUNCPTR(gst_subtecfilter_sink_unlink));

  GST_PAD_SET_PROXY_CAPS (filter->sinkpad);
  gst_element_add_pad (GST_ELEMENT (filter), filter->sinkpad);

  filter->sink_cc_pad = gst_pad_new_from_static_template (&sink_cc_factory, "sink-user-data");
  gst_pad_set_event_function (filter->sink_cc_pad, GST_DEBUG_FUNCPTR(gst_subtecfilter_sink_cc_event));
  gst_pad_set_chain_function (filter->sink_cc_pad, GST_DEBUG_FUNCPTR(gst_subtecfilter_sink_cc_chain));
  gst_pad_set_link_function  (filter->sink_cc_pad, GST_DEBUG_FUNCPTR(gst_subtecfilter_sink_cc_link));
  gst_pad_set_unlink_function(filter->sink_cc_pad, GST_DEBUG_FUNCPTR(gst_subtecfilter_sink_cc_unlink));

  GST_PAD_SET_PROXY_CAPS (filter->sink_cc_pad);
  gst_element_add_pad (GST_ELEMENT (filter), filter->sink_cc_pad);

  // Add output src pad:
  filter->srcpad = gst_pad_new_from_static_template (&src_factory, "src");
  GST_PAD_SET_PROXY_CAPS (filter->srcpad);
  gst_element_add_pad (GST_ELEMENT (filter), filter->srcpad);

  filter->upstream_peer_pad   = NULL;
  filter->reset_all           = TRUE;
  filter->stc_notify_time     = 0;
  filter->playing             = FALSE;

  for (i=0;i<SUBTECFLTR_MAX_HANDLERS; i++) {
    filter->instance[i].pes_pid_handler  = NULL;
    filter->instance[i].msg_handler      = NULL;
    filter->instance[i].push_data        = FALSE;
    filter->instance[i].push_error       = 0;
    filter->instance[i].packet_cnt       = 0;
    filter->instance[i].overflow_cnt     = 0;
    filter->instance[i].overflow_out_cnt = 0;
    filter->instance[i].send_reset_msg   = FALSE;
  }

  g_mutex_init(&filter->subtecfilter_mutex);
  filter->push_list = NULL;
  filter->push_thread_exit = FALSE;
  filter->push_wait_for_empty = FALSE;
  
  sem_init(&filter->push_sem, 0, 0);
  sem_init(&filter->push_empty_sem, 0, 0);
  filter->push_thread = g_thread_new ("subtecpush", subtecfilter_push_thread, filter);
}

/**
 * @brief Handles the state changes.
 */
static GstStateChangeReturn gst_subtecfilter_change_state (GstElement *element, GstStateChange transition)
{
  GstStateChangeReturn ret = GST_STATE_CHANGE_SUCCESS;
  GstSubTeCfilter *subtecfilter = GST_SUBTECFILTER(element);

  DBG_EVENT(g_print(DBG_PREFIX"[%s] State transition (from %s to %s) Start\n", __FUNCTION__,
        gst_element_state_get_name(GST_STATE_TRANSITION_CURRENT (transition)),
        gst_element_state_get_name(GST_STATE_TRANSITION_NEXT(transition)));)

  switch (transition)
  {
    case GST_STATE_CHANGE_NULL_TO_READY:
      break;

    case GST_STATE_CHANGE_READY_TO_PAUSED:
      // Pad activation is done during this transition
      break;

    case GST_STATE_CHANGE_PAUSED_TO_PLAYING:
    {
      int i;

      g_mutex_lock(&subtecfilter->subtecfilter_mutex);
      subtecfilter->playing = true;
      for (i=0;i<SUBTECFLTR_MAX_HANDLERS; i++) {
        if (subtecfilter->instance[i].send_reset_msg) {
          subtecfilter_reset_channel_msg(subtecfilter, i);
        }
      }
      g_mutex_unlock(&subtecfilter->subtecfilter_mutex);
      break;
    }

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
      g_mutex_lock(&subtecfilter->subtecfilter_mutex);
      subtecfilter->playing = false;
      if (subtecfilter->push_wait_for_empty) {
        DBG_MSG(g_print(DBG_PREFIX" break wating for STOP event\n");)
        subtecfilter->push_wait_for_empty = FALSE;
        sem_post(&subtecfilter->push_empty_sem);
      }
      g_mutex_unlock(&subtecfilter->subtecfilter_mutex);
      break;

    case GST_STATE_CHANGE_PAUSED_TO_READY:
      break;
    case GST_STATE_CHANGE_READY_TO_NULL:
      break;

    default:
      break;
  }

  DBG_EVENT(g_print(DBG_PREFIX"[%s] State transition (from %s to %s) Result = %d\n", __FUNCTION__,
      gst_element_state_get_name(GST_STATE_TRANSITION_CURRENT (transition)),
      gst_element_state_get_name(GST_STATE_TRANSITION_NEXT(transition)),
      ret);)

  return ret;
}

/**
 * @brief Currently no property is supported.
 * 		  See @SubTeCfilter_OperationalMode.
 */
static void gst_subtecfilter_set_property (GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec)
{
  switch (prop_id)
  {
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

/**
 * @brief Currently no property is supported.
 */
static void gst_subtecfilter_get_property (GObject * object, guint prop_id, GValue * value, GParamSpec * pspec)
{
  switch (prop_id)
  {
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

/**
 * Plugin deinit.
 */
static void gst_subtecfilter_finalize (GObject *object)
{
  GstSubTeCfilter *filter = GST_SUBTECFILTER (object);
  
  subtecfilter_clrBufferToPush(filter);
  
  g_mutex_lock(&filter->subtecfilter_mutex);
  filter->push_thread_exit = true;
  sem_post(&filter->push_sem);
  g_mutex_unlock(&filter->subtecfilter_mutex);
  
  g_thread_join(filter->push_thread);
  sem_destroy(&filter->push_sem);
  sem_destroy(&filter->push_empty_sem);
  
  g_mutex_clear(&filter->subtecfilter_mutex);

  subtecfilter_soc_finalize(filter);
  GST_CALL_PARENT (G_OBJECT_CLASS, finalize, (object));
}


/* GstElement vmethod implementations */

/**
 * @brief handles the sink pad events.
 *        The plugin starts when GST_EVENT_CAPS event is received.
 */
static gboolean gst_subtecfilter_sink_event (GstPad * pad, GstObject * parent, GstEvent * event)
{
  GstSubTeCfilter *subtecfilter;
  gboolean ret = TRUE;
  gboolean forward_event = TRUE;

  subtecfilter = GST_SUBTECFILTER (parent);

  DBG_EVENT(g_print(DBG_PREFIX"[%s] Received event: %s\n", __FUNCTION__, GST_EVENT_TYPE_NAME(event));)
  switch (GST_EVENT_TYPE (event))
  {
    case GST_EVENT_CAPS:
    {
      DBG_EVENT(g_print(DBG_PREFIX"[%s] Received event: %s\n", __FUNCTION__, GST_EVENT_TYPE_NAME (event));)
      if (subtecfilter == NULL)
      {
        GST_ERROR(DBG_PREFIX"[%s] subtecfilter ptr is null!\n", __FUNCTION__);
        break;
      }
      break;
    }

    case GST_EVENT_STREAM_START:
      break;

    case GST_EVENT_EOS:
      g_mutex_lock(&subtecfilter->subtecfilter_mutex);
      for (guint id = 0 ; id < SUBTECFLTR_MAX_HANDLERS; id++) {
        subtecfilter->instance[id].push_data = FALSE;
        subtecfilter_reset_channel_msg(subtecfilter, id);
        subtecfilter_soc_pes_data_stop(subtecfilter, id);
      }
      g_mutex_unlock(&subtecfilter->subtecfilter_mutex);
      break;

    case GST_EVENT_CUSTOM_DOWNSTREAM_OOB:
    {
      const GstStructure *structure;
      const GValue *val;
      gpointer     *ptr;
      const gchar  *struct_name;

      structure   = gst_event_get_structure(event);
      if (structure) {
        struct_name = gst_structure_get_name(structure);
        if (struct_name) {
          if ((strcmp(struct_name, "start") == 0) || (strcmp(struct_name, "restart") == 0)) {
            const GValue *value;
            guint id = -1;
            guint type = -1;
            guint data_type = -1;
            guint aux_id1 = -1;
            guint aux_id2 = -1;
            gpointer new_pid_channel = NULL;

            if (!(value = gst_structure_get_value(structure, "id"))) {
              GST_ERROR(DBG_PREFIX"[%s] Received event: no id\n", __FUNCTION__);
              break;
            }
            id = g_value_get_uint(value);
            if (id >= SUBTECFLTR_MAX_HANDLERS) {
              GST_ERROR(DBG_PREFIX"[%s] incorrect channel id %d (should be 0 ... %d)\n", __FUNCTION__, id, (SUBTECFLTR_MAX_HANDLERS-1));
              break;
            }

            if (!(value = gst_structure_get_value(structure, "new_pid_channel"))) {
              GST_ERROR(DBG_PREFIX"[%s] Received event: no new pid channel\n", __FUNCTION__);
              break;
            }
            new_pid_channel = g_value_get_pointer(value);

            if (!(value = gst_structure_get_value(structure, "type"))) {
              GST_ERROR(DBG_PREFIX"[%s] Received event: no type\n", __FUNCTION__);
              break;
            }
            type = g_value_get_uint(value);

            if (!(value = gst_structure_get_value(structure, "data_type"))) {
              GST_ERROR(DBG_PREFIX"[%s] Received event: no data_type\n", __FUNCTION__);
              break;
            }
            data_type = g_value_get_uint(value);

            if (!(value = gst_structure_get_value(structure, "aux_id1"))) {
              GST_ERROR(DBG_PREFIX"[%s] Received event: aux_id1\n", __FUNCTION__);
            } else {
              aux_id1 = g_value_get_uint(value);
            }
            if (!(value = gst_structure_get_value(structure, "aux_id2"))) {
              GST_ERROR(DBG_PREFIX"[%s] Received event: aux_id2\n", __FUNCTION__);
            } else {
              aux_id2 = g_value_get_uint(value);
            }


            DBG_EVENT(g_print(DBG_PREFIX"[%s] Received event: new_pid_channel=%p id=%d type=%d data_type:%d aux1:%d aux2:%d\n", __FUNCTION__, new_pid_channel, id, type, data_type, aux_id1, aux_id2);)

            g_mutex_lock(&subtecfilter->subtecfilter_mutex);

            subtecfilter->instance[id].push_data = FALSE;
            subtecfilter->instance[id].id = id;
            subtecfilter->instance[id].pes_pid_handler = (PESPidHandlerType) new_pid_channel;
            if (type != -1) {
              subtecfilter->instance[id].type = type;
            }
            if (data_type != -1) {
              subtecfilter->instance[id].data_type = data_type;
            }
            if (aux_id1 != -1) {
              subtecfilter->instance[id].aux_id1 = aux_id1;
            }
            if (aux_id2 != -1) {
              subtecfilter->instance[id].aux_id2 = aux_id2;
            }

            if (subtecfilter->reset_all) {
              subtecfilter->reset_all = FALSE;
              subtecfilter_reset_msg(subtecfilter);
            } else {
              subtecfilter_reset_channel_msg(subtecfilter, id);
            }

            subtecfilter_soc_pes_data_configure(subtecfilter, id);

            subtecfilter->instance[id].push_data = TRUE;
            g_mutex_unlock(&subtecfilter->subtecfilter_mutex);
            forward_event = FALSE;
          } else if (strcmp(struct_name, "new_component_selection") == 0) {
            const GValue *value;
            guint id = -1;
            guint type = -1;
            guint data_type = -1;
            guint aux_id1 = -1;
            guint aux_id2 = -1;

            if (!(value = gst_structure_get_value(structure, "id"))) {
              GST_ERROR(DBG_PREFIX"[%s] Received event: no id\n", __FUNCTION__);
              break;
            }
            id = g_value_get_uint(value);
            if (id >= SUBTECFLTR_MAX_HANDLERS) {
              GST_ERROR(DBG_PREFIX"[%s] incorrect channel id %d (should be 0 ... %d)\n", __FUNCTION__, id, (SUBTECFLTR_MAX_HANDLERS-1));
              break;
            }

            if (!(value = gst_structure_get_value(structure, "type"))) {
              GST_ERROR(DBG_PREFIX"[%s] Received event: no type\n", __FUNCTION__);
              break;
            }
            type = g_value_get_uint(value);

            if (!(value = gst_structure_get_value(structure, "data_type"))) {
              GST_ERROR(DBG_PREFIX"[%s] Received event: no data_type\n", __FUNCTION__);
              break;
            }
            data_type = g_value_get_uint(value);

            if (!(value = gst_structure_get_value(structure, "aux_id1"))) {
              GST_ERROR(DBG_PREFIX"[%s] Received event: aux_id1\n", __FUNCTION__);
            } else {
              aux_id1 = g_value_get_uint(value);
            }
            if (!(value = gst_structure_get_value(structure, "aux_id2"))) {
              GST_ERROR(DBG_PREFIX"[%s] Received event: aux_id2\n", __FUNCTION__);
            } else {
              aux_id2 = g_value_get_uint(value);
            }

            DBG_EVENT(g_print(DBG_PREFIX"[%s] Received event: id=%d type=%d data_type:%d aux1:%d aux2:%d\n", __FUNCTION__, id, type, data_type, aux_id1, aux_id2);)

            g_mutex_lock(&subtecfilter->subtecfilter_mutex);
            subtecfilter->instance[id].push_data = FALSE;
            if (data_type != -1) {
              subtecfilter->instance[id].data_type = data_type;
            }
            if (aux_id1 != -1) {
              subtecfilter->instance[id].aux_id1 = aux_id1;
            }
            if (aux_id2 != -1) {
              subtecfilter->instance[id].aux_id2 = aux_id2;
            }

            subtecfilter_reset_channel_msg(subtecfilter, id);

            subtecfilter->instance[id].push_data = TRUE;
            g_mutex_unlock(&subtecfilter->subtecfilter_mutex);
            forward_event = FALSE;
          } else if (strcmp(struct_name, "stop") == 0) {
            const GValue *value;
            guint id = -1;
            guint type = -1;
            gboolean skip_stop_message = FALSE;
            
            DBG_EVENT(g_print(DBG_PREFIX"[%s] Received STOP event\n", __FUNCTION__);)

            if (!(value = gst_structure_get_value(structure, "id"))) {
              GST_ERROR(DBG_PREFIX"[%s] Received event: no id\n", __FUNCTION__);
              break;
            }
            id = g_value_get_uint(value);
            if (id >= SUBTECFLTR_MAX_HANDLERS) {
              GST_ERROR(DBG_PREFIX"[%s] incorrect channel id %d (should be 0 ... %d)\n", __FUNCTION__,  id, (SUBTECFLTR_MAX_HANDLERS-1));
              break;
            }

            g_mutex_lock(&subtecfilter->subtecfilter_mutex);
            subtecfilter->instance[id].push_data = FALSE;
            subtecfilter_soc_pes_data_stop(subtecfilter, id);
            if (subtecfilter->playing) {
              subtecfilter_reset_channel_msg(subtecfilter, id);
              subtecfilter->push_wait_for_empty = TRUE;
            } else {
              skip_stop_message = TRUE;
            }
            g_mutex_unlock(&subtecfilter->subtecfilter_mutex);

            if (!skip_stop_message) {
              sem_wait(&subtecfilter->push_empty_sem);
              DBG_EVENT(g_print(DBG_PREFIX"[%s] Received STOP event - done\n", __FUNCTION__);)
            } else {
              DBG_EVENT(g_print(DBG_PREFIX"[%s] Skipped STOP event\n", __FUNCTION__);)
            }

            forward_event = FALSE;
          } else if (strcmp(struct_name, "reset") == 0) {
            const GValue *value;

            if ((value = gst_structure_get_value(structure, "resetAll"))) {
              if (g_value_get_uint(value)) {
                g_mutex_lock(&subtecfilter->subtecfilter_mutex);
                subtecfilter->reset_all = true;
                g_mutex_unlock(&subtecfilter->subtecfilter_mutex);
              }
            }
            forward_event = FALSE;
          } else {
            GST_ERROR(DBG_PREFIX"[%s] cannot unknown structure name %s\n", __FUNCTION__, struct_name);
          }
        } else {
          GST_ERROR(DBG_PREFIX"[%s] cannot get event structure name\n", __FUNCTION__);
        }
      } else {
        GST_ERROR(DBG_PREFIX"[%s] cannot get event structure\n", __FUNCTION__);
      }

      break;
    }

    case GST_EVENT_SEGMENT:
    {
      break;
    }
    // In case of flush events, in filter, this should be enough if we don't have any cache -> gst_pad_event_default (pad, parent, event);
    case GST_EVENT_FLUSH_START:
      break;

    case GST_EVENT_FLUSH_STOP:
      break;

    case GST_EVENT_UNKNOWN:
      break;

    default:
      break;
  }
  if (forward_event) {
    ret = gst_pad_event_default (pad, parent, event);
  } else {
    gst_event_unref(event);
  }
  return ret;
}

/**
 * @brief chain function triggered by upstream plugin.
 *        This function does the actual processing
 */
static GstFlowReturn gst_subtecfilter_sink_chain (GstPad * pad, GstObject * parent, GstBuffer * buf)
{
  GstSubTeCfilter *filter = GST_SUBTECFILTER (parent);
  GstFlowReturn result = GST_FLOW_OK;
  gint64 stc;
  gint64 timestamp;

  if (GST_BUFFER_PTS_IS_VALID(buf)) {
    stc       = GST_BUFFER_PTS(buf);
    timestamp = GST_BUFFER_DTS(buf);
  } else {
    stc = -1;
    timestamp = -1;
  }
  result = subtecfilter_soc_pes_data_handle(filter, stc, timestamp, buf);
  gst_buffer_unref(buf);
  return result;
}

/**
 * @brief handles linking with upstream pad.
 */
static GstPadLinkReturn gst_subtecfilter_sink_link (GstPad *pad, GstObject *parent, GstPad *peer)
{
  GstSubTeCfilter *filter = GST_SUBTECFILTER(parent);

  gchar *peerName = gst_pad_get_name(peer);
  gchar *padName  = gst_pad_get_name(pad);
  GstElement *ptrElement = NULL;

  ptrElement = (GstElement*) gst_pad_get_parent_element(pad);
  if (ptrElement) {
    gst_object_unref(ptrElement);
    ptrElement = NULL;
  }
  g_free(peerName);
  g_free(padName);

  ptrElement = (GstElement*) gst_pad_get_parent_element(peer);

  if (ptrElement) {
    gst_object_unref(ptrElement);
    ptrElement = NULL;
  }

  filter->upstream_peer_pad = peer;

  return GST_PAD_LINK_OK;
}

/**
 * @brief handles unlinking of sink pad with upstream plugin.
 */
static void gst_subtecfilter_sink_unlink (GstPad *pad, GstObject *parent)
{
  GstSubTeCfilter *filter = GST_SUBTECFILTER(parent);
  subtecfilter_soc_close_handlers(filter);

  return;
}


/**
 * @brief handles the sink pad events.
 *        The plugin starts when GST_EVENT_CAPS event is received.
 */
static gboolean gst_subtecfilter_sink_cc_event (GstPad * pad, GstObject * parent, GstEvent * event)
{
  GstSubTeCfilter *subtecfilter;
  gboolean ret = TRUE;
  gboolean forward_event = TRUE;

  subtecfilter = GST_SUBTECFILTER (parent);

  DBG_EVENT(g_print(DBG_PREFIX"[%s] Received event: %s\n", __FUNCTION__, GST_EVENT_TYPE_NAME(event));)
  gst_event_unref(event);
  return ret;
}

/**
 * @brief chain function triggered by upstream plugin.
 *        This function does the actual processing
 */
static GstFlowReturn gst_subtecfilter_sink_cc_chain (GstPad * pad, GstObject * parent, GstBuffer * buf)
{
  GstFlowReturn result = GST_FLOW_OK;
  GstSubTeCfilter *filter = GST_SUBTECFILTER (parent);
  GstMapInfo    map;
  gint64        pts;

  if (gst_buffer_map(buf, &map, GST_MAP_READ)) {
    if (GST_BUFFER_PTS_IS_VALID(buf)) {
      pts = GST_BUFFER_PTS(buf);
    } else {
      pts = 0;
    }
    result = subtecfilter_usrdata_data_handle(filter, map.data, map.size, pts);
  }
  
  gst_buffer_unmap(buf, &map);
  gst_buffer_unref(buf);

  return result;
}

/**
 * @brief handles linking with upstream pad.
 */
static GstPadLinkReturn gst_subtecfilter_sink_cc_link (GstPad *pad, GstObject *parent, GstPad *peer)
{
  GstSubTeCfilter *filter = GST_SUBTECFILTER(parent);

  return GST_PAD_LINK_OK;
}

/**
 * @brief handles unlinking of sink pad with upstream plugin.
 */
static void gst_subtecfilter_sink_cc_unlink (GstPad *pad, GstObject *parent)
{
  guint i;
  GstSubTeCfilter *filter = GST_SUBTECFILTER(parent);
  return;
}


/* entry point to initialize the plug-in
 * initialize the plug-in itself
 * register the element factories and other features
 */
static gboolean subtecfilter_init (GstPlugin * subtecfilter)
{
  GST_DEBUG_CATEGORY_INIT (gst_subtecfilter_debug, "subtecfilter", 0, "subtecfilter");
  return gst_element_register (subtecfilter, "subtecfilter", GST_RANK_NONE, GST_TYPE_SUBTECFILTER);
}

#ifndef VERSION
#define VERSION "1.0"
#endif /*VERSION */

/* gstreamer looks for this structure to register subtecfilter
 */
GST_PLUGIN_DEFINE (
    GST_VERSION_MAJOR,
    GST_VERSION_MINOR,
    subtecfilter,
    "subtecfilter",
    subtecfilter_init,
    VERSION,
    "Proprietary",
    "TBD",
    "TBD"
)
