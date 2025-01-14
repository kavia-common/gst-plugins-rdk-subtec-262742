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
#ifndef __GST_SUBTEC_SINK_H__
#define __GST_SUBTEC_SINK_H__

#include <gst/gst.h>
#include <gst/base/gstbasesink.h>

G_BEGIN_DECLS

#define GST_TYPE_SUBTECSINK \
  (gst_subtecsink_get_type())

#define GST_SUBTECSINK(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST((obj),GST_TYPE_SUBTECSINK,GstSubTeCSink))

#define GST_SUBTECSINK_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST((klass),GST_TYPE_SUBTECSINK,GstSubTeCSinkClass))

#define GST_IS_SUBTECSINK(obj) \
  (G_TYPE_CHECK_INSTANCE_TYPE((obj),GST_TYPE_SUBTECSINK))

#define GST_IS_SUBTECSINK_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_TYPE((klass),GST_TYPE_SUBTECSINK))

#define GST_SUBTECSINK_CAST(obj) ((GstSubTeCSink *)(obj))

typedef struct _GstSubTeCSink      GstSubTeCSink;
typedef struct _GstSubTeCSinkClass GstSubTeCSinkClass;

/**
 * GstSubTeCSink:
 *
 */
struct _GstSubTeCSink {
  GstBaseSink parent;
  gchar      *location;
  int         fd;
};

struct _GstSubTeCSinkClass {
  GstBaseSinkClass parent_class;
};

G_GNUC_INTERNAL GType gst_subtecsink_get_type (void);

G_END_DECLS

#endif /* __GST_SUBTEC_SINK_H__ */
