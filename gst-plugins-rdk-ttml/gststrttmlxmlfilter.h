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
