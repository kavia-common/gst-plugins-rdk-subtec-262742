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
#ifndef __GST_SUBTECFILTER_COMMON_H__
#define __GST_SUBTECFILTER_COMMON_H__

typedef enum {
    SUBTECFILTER_SUB_TYPE,
    SUBTECFILTER_TXT_TYPE,
    SUBTECFILTER_MAX_TYPE
} GstSubTeCFilterTypeId;

typedef enum {
    SUBTECFILTER_DATA_DVBSUB_TYPE,
    SUBTECFILTER_DATA_DVBTXT_TYPE,
    SUBTECFILTER_DATA_SCTE27_TYPE,
    SUBTECFILTER_DATA_CC_TYPE,
    SUBTECFILTER_DATA_MAX_TYPE
} GstSubTeCFilterDataTypeId;

#endif /* __GST_SUBTECFILTER_COMMON_H__ */
