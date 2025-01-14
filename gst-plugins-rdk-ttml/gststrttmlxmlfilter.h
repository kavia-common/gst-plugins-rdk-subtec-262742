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

#ifndef _GST_STR_TTML_XML_FILTER_H_
#define _GST_STR_TTML_XML_FILTER_H_

#include <gst/base/gstbaseparse.h>

G_BEGIN_DECLS

#define GST_TYPE_STR_TTML_XML_FILTER            (gst_str_ttml_xml_filter_get_type())
#define GST_STR_TTML_XML_FILTER(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj),GST_TYPE_STR_TTML_XML_FILTER,GstStrTtmlXmlFilter))
#define GST_STR_TTML_XML_FILTER_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass),GST_TYPE_STR_TTML_XML_FILTER,GstStrTtmlXmlFilterClass))
#define GST_IS_STR_TTML_XML_FILTER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj),GST_TYPE_STR_TTML_XML_FILTER))
#define GST_IS_STR_TTML_XML_FILTER_CLASS(obj)   (G_TYPE_CHECK_CLASS_TYPE((klass),GST_TYPE_STR_TTML_XML_FILTER))

typedef struct _GstStrTtmlXmlFilter GstStrTtmlXmlFilter;
typedef struct _GstStrTtmlXmlFilterClass GstStrTtmlXmlFilterClass;

struct _GstStrTtmlXmlFilter
{
  GstBaseParse base_strttmlxmlfilter;

};

struct _GstStrTtmlXmlFilterClass
{
  GstBaseParseClass base_strttmlxmlfilter_class;
};

GType gst_str_ttml_xml_filter_get_type (void);

G_END_DECLS

#endif
