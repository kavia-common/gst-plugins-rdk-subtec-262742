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
#ifndef __GST_SUBTECFILTER_H__
#define __GST_SUBTECFILTER_H__

#include <semaphore.h>

#include <gst/gst.h>

#include "gst_subtecfilter_common.h"
#include "gst_subtecfilter_soc.h"

G_BEGIN_DECLS

/* #defines don't like whitespacey bits */
#define GST_TYPE_SUBTECFILTER \
  (gst_subtecfilter_get_type())
#define GST_SUBTECFILTER(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST((obj),GST_TYPE_SUBTECFILTER,GstSubTeCfilter))
#define GST_SUBTECFILTER_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST((klass),GST_TYPE_SUBTECFILTER,GstSubTeCfilterClass))
#define GST_IS_SUBTECFILTER(obj) \
  (G_TYPE_CHECK_INSTANCE_TYPE((obj),GST_TYPE_SUBTECFILTER))
#define GST_IS_SUBTECFILTER_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_TYPE((klass),GST_TYPE_SUBTECFILTER))

typedef struct _GstSubTeCfilter      GstSubTeCfilter;
typedef struct _GstSubTeCfilterClass GstSubTeCfilterClass;

// Properties nicknames:
#define PROP_SUBTECFILTER_OP_MODE_NAME  		"subtec_op_mode"

typedef enum {
  MSG_DATA = 1,
  MSG_STC_INFO,
  MSG_RESET,
  MSG_RESET_CHANNEL,
  MSG_SUB_INFO,
  MSG_TXT_INFO,
  MSG_TTML_SELECTION,
  MSG_TTML_DATA,
  MSG_TTML_TIMESTAMP,
  MSG_CC_DATA
} msg_type_t;

typedef struct {
  guint32 msg_type;
  guint32 msg_counter;
  guint32 msg_size;
} msg_header_t;

typedef struct {
  msg_header_t msg;
} msg_stcinfo_header_t;

typedef struct {
  msg_header_t msg;
} msg_reset_header_t;

typedef struct {
  msg_header_t msg;
  guint32 channel_id;
} msg_reset_channel_header_t;

typedef struct {
  msg_header_t msg;
  guint32 chan_id;
  GstSubTeCFilterDataTypeId type;
  guint32 aux_id1;  // composition_page_id, magazine_number
  guint32 aux_id2;  // ancillary_page_id,   page_number
} msg_sub_info_header_t;

typedef struct {
  msg_header_t msg;
  guint32 chan_id;
  guint32 aux_id1;  // magazine_number
  guint32 aux_id2;  // page_number
} msg_ttxt_info_header_t;

typedef struct {
  msg_header_t msg;
  guint32 channel_id;
  guint32 channel_type;
  guint32 pts_presence;
  guint32 pts_value;
} msg_ccdata_header_t;

#define SUBTECFLTR_MAX_HANDLERS 4

/**
 * @brief SubTeCfilter class responsible for receiving PES data for PID specified by pes_pid_handle.
 *        The data is received using Message module and then pushed as custom data to SubTeCfilter source pad.
 *        Sink pad is used to trigger chain function loop by upstream plugin.
 */
struct _GstSubTeCfilter
{
  GstElement element;

  GMutex subtecfilter_mutex;
  GList *push_list;

  GstPad *sinkpad;
  GstPad *sink_cc_pad;
  GstPad *srcpad;
  GstPad *upstream_peer_pad;

  bool reset_all;
  gint64 stc_notify_time;
  gint64 prev_stc;

  guint msg_cnt;
  filter_instance_t instance[SUBTECFLTR_MAX_HANDLERS];
  bool playing;
  
  GThread *push_thread;
  bool     push_thread_exit;
  sem_t    push_sem;
  bool     push_wait_for_empty;
  sem_t    push_empty_sem;
};

/**
 * Class definition. Do not modify.
 */
struct _GstSubTeCfilterClass
{
  GstElementClass parent_class;
};

// ******************************* //
// SOC    functions declarations:  //
// ******************************* //

/**
 * @brief Init internal SOC related data structures.
 *
 * @return true on success.
 */
bool subtecfilter_soc_init(GstSubTeCfilter *subtecfilter);

/**
 * @brief Finalize internal SOC related data structures.
 *
 * @return true on success.
 */
bool subtecfilter_soc_finalize(GstSubTeCfilter *subtecfilter);

/**
 * @brief Configures to receive data (PES) related to PID channel handle
 *        saved in subtecfilter class.
 */
void subtecfilter_soc_pes_data_configure(GstSubTeCfilter *subtecfilter, guint  id);

/**
 * @brief Deconfigures to receive data (PES) related to PID channel handle
 *        saved in subtecfilter class.
 */
void subtecfilter_soc_pes_data_stop(GstSubTeCfilter *subtecfilter, guint  id);

/**
 * @brief Handles data received via upstream plugin.
 * @return GST_FLOW_OK is always returned in order to not distract the whole pipeline.
 */
GstFlowReturn subtecfilter_soc_pes_data_handle(GstSubTeCfilter *subtecfilter, gint64 stc, gint64 timestamp, GstBuffer * buf);

/**
 * @brief This routine is called during SUBTECFILTER unlinking action.
 *        It closes all currently opened handlers and sets
 *        their values to NULL.
 *        PLEASE NOTICE: it must close only those handlers which were opened by SUBTECFILTER.
 *        The other handlers are handled by plugins responsible for them.
 */
void subtecfilter_soc_close_handlers(GstSubTeCfilter *filter);

// ******************************** //
// END SOC functions declarations:  //
// ******************************** //

// Generic shared functions
#ifdef SUBTECFILTER_RUNTIME_DEBUG
void subtecfilter_data_dump(GstSubTeCfilter *subtecfilter, gint chan_id, const gchar* data1, gint size1, const gchar* data2, gint size2);
#endif
void subtecfilter_info_msg(GstSubTeCfilter *subtecfilter, guint id);
GstFlowReturn subtecfilter_stc_info_msg(GstSubTeCfilter *subtecfilter, gint64 gstbuff_stc, gint64 gstbuff_timestamp);
GstFlowReturn subtecfilter_reset_msg(GstSubTeCfilter *subtecfilter);

G_END_DECLS

#define DBG_PREFIX "SUBTECFILTER "

#ifdef SUBTECFILTER_RUNTIME_DEBUG
  extern int subtecfilter_evt_debug_enabled;
  extern int subtecfilter_msg_debug_enabled;
  extern int subtecfilter_dmp_debug_enabled;

  #define DBG_EVENT(x) if (subtecfilter_evt_debug_enabled) {x}
  #define DBG_MSG(x)   if (subtecfilter_msg_debug_enabled) {x}
#else
  #define DBG_EVENT(x)
  #define DBG_MSG(x)
#endif

#endif /* __GST_SUBTECFILTER_H__ */
