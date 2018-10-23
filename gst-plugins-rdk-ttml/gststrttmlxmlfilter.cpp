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
#include "config.h"
#endif

#include <stdio.h>

#include <gst/gst.h>
#include <gobject/gtype.h>
#include "gststrttmlxmlfilter.h"

/*----------------------------------------------------------------------------*/

GST_DEBUG_CATEGORY_STATIC(gst_str_ttml_xml_filter_debug_category);
#define GST_CAT_DEFAULT gst_str_ttml_xml_filter_debug_category

/*----------------------------------------------------------------------------*/

/* prototypes */
static GstFlowReturn gst_str_ttml_xml_filter_handle_frame(GstBaseParse * parse,
                                                          GstBaseParseFrame * frame,
                                                          gint * skipsize);

/* pad templates */

static GstStaticPadTemplate gst_str_ttml_xml_filter_sink_template =
GST_STATIC_PAD_TEMPLATE ("sink",
        GST_PAD_SINK,
        GST_PAD_ALWAYS,
        GST_STATIC_CAPS ("application/ttml+xml")
);

static GstStaticPadTemplate gst_str_ttml_xml_filter_src_template =
GST_STATIC_PAD_TEMPLATE ("src",
        GST_PAD_SRC,
        GST_PAD_ALWAYS,
        GST_STATIC_CAPS ("text/ttml")
);

/* class initialization */
G_DEFINE_TYPE_WITH_CODE(GstStrTtmlXmlFilter,
                        gst_str_ttml_xml_filter,
                        GST_TYPE_BASE_PARSE,
                        GST_DEBUG_CATEGORY_INIT (gst_str_ttml_xml_filter_debug_category,
                                                 "strttmlxmlfilter",
                                                 0,
                                                 "debug category for strttmlxmlfilter element"));

static void gst_str_ttml_xml_filter_class_init(GstStrTtmlXmlFilterClass * klass)
{

    GObjectClass *gobject_class = G_OBJECT_CLASS(klass);
    GstBaseParseClass *base_parse_class = GST_BASE_PARSE_CLASS(klass);

    GST_LOG("gst_str_ttml_xml_filter_class_init");

    /* Setting up pads and setting metadata should be moved to
     base_class_init if you intend to subclass this class. */
    gst_element_class_add_pad_template(GST_ELEMENT_CLASS(klass),
                                       gst_static_pad_template_get(&gst_str_ttml_xml_filter_src_template));
    gst_element_class_add_pad_template(GST_ELEMENT_CLASS(klass),
                                       gst_static_pad_template_get(&gst_str_ttml_xml_filter_sink_template));

    gst_element_class_set_static_metadata(GST_ELEMENT_CLASS(klass),
                                          "SubTtxRend TTML-XML Filter",
                                          "Codec/Parser/Subtitle",
                                          "Converts TTML-XML from stream to text/ttml type",
                                          "Krzysztof Kapuscik");

    base_parse_class->handle_frame = GST_DEBUG_FUNCPTR(gst_str_ttml_xml_filter_handle_frame);

}

static void gst_str_ttml_xml_filter_init(GstStrTtmlXmlFilter * strttmlxmlfilter)
{
    // noop
}

static GstFlowReturn gst_str_ttml_xml_filter_handle_frame(GstBaseParse * parse,
                                                          GstBaseParseFrame * frame,
                                                          gint * skipsize)
{
    GstStrTtmlXmlFilter *strttmlxmlfilter = GST_STR_TTML_XML_FILTER(parse);

    GST_TRACE_OBJECT(strttmlxmlfilter, "%s", __func__);

    GstFlowReturn result = GST_FLOW_OK;

    GstBuffer *bufCopy = gst_buffer_copy(frame->buffer);
    auto bufCopySize = gst_buffer_get_size(bufCopy);
    bufCopy = gst_buffer_make_writable(bufCopy);

    const GstClockTime oldPts = GST_BUFFER_PTS(bufCopy);
    GstClockTime pts = oldPts;

    // subtrack four seconds to trick synchonizator and give ttml time to parse content
    const static GstClockTime GST_BUFFER_PTS_OFFSET = 4 * GST_SECOND;
    if (pts > GST_BUFFER_PTS_OFFSET)
    {
        pts -= GST_BUFFER_PTS_OFFSET;
    }
    else
    {
        pts = 0;
    }
    GST_BUFFER_PTS(bufCopy) = pts;
    GST_BUFFER_DTS(bufCopy) = pts;

    GstBaseParseFrame downFrame;

    /* init, set and give away frame */
    gst_base_parse_frame_init(&downFrame);

    downFrame.buffer = bufCopy;

    result = gst_base_parse_push_frame(parse, &downFrame);
    gst_base_parse_frame_free(&downFrame);

    *skipsize = bufCopySize;

    GST_TRACE_OBJECT(strttmlxmlfilter,
                     "%s pushed frame result: %d,  size: %d, pts changed %" GST_TIME_FORMAT " -> %" GST_TIME_FORMAT,
                     __func__,
                     result,
                     (int) bufCopySize,
                     GST_TIME_ARGS(oldPts),
                     GST_TIME_ARGS(pts)
                     );

    return result;
}

static gboolean plugin_init(GstPlugin * plugin)
{
    return gst_element_register(plugin, "strttmlxmlfilter", GST_RANK_PRIMARY + 1,
    GST_TYPE_STR_TTML_XML_FILTER);
}

#ifndef VERSION
#define VERSION "0.1.0"
#endif
#ifndef PACKAGE
#define PACKAGE "LGIGstreamerPlugins"
#endif
#ifndef PACKAGE_NAME
#define PACKAGE_NAME "LGIGstreamerPlugins"
#endif
#ifndef GST_PACKAGE_ORIGIN
#define GST_PACKAGE_ORIGIN "http://libertyglobal.com/"
#endif

GST_PLUGIN_DEFINE(GST_VERSION_MAJOR,
                  GST_VERSION_MINOR,
                  strttmlxmlfilter,
                  "SubTtxRend TTML-XML filter",
                  plugin_init,
                  VERSION,
                  "Proprietary",
                  PACKAGE_NAME,
                  GST_PACKAGE_ORIGIN)
