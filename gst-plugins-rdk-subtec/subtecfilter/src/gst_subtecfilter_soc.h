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
#ifndef __GST_SUBTECFILTER_METHODS_H__
#define __GST_SUBTECFILTER_METHODS_H__

#include "gst_subtecfilter_common.h"
#include <glib.h>
#include <stdbool.h>

#define PESPidHandlerType  void* 

typedef struct {
  void *pes_pid_handler;
  void *msg_handler;
  gboolean               push_data;
  gboolean               send_channel_info;
  guint                  id;
  GstSubTeCFilterTypeId      type;
  GstSubTeCFilterDataTypeId  data_type;
  guint                  aux_id1;
  guint                  aux_id2;
  guint                  push_error;
  guint                  packet_cnt;
  guint                  overflow_cnt;
  guint                  overflow_out_cnt;
  bool                   send_reset_msg;
} filter_instance_t;

#endif /* __GST_SUBTECFILTER_METHODS_H__ */
