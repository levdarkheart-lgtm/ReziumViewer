/*
 * @file alpanelstreaminfo.cpp
 * @brief Toast tip panel for stream info
 *
 * $LicenseInfo:firstyear=2015&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2010, Linden Research, Inc.
 * Copyright (c) 2015, Cinder Roxley <cinder@sdf.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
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
 * Linden Research, Inc., 945 Battery Street, San Francisco, CA  94111  USA
 * $/LicenseInfo$
 *
 */

#include "llviewerprecompiledheaders.h"
#include "alpanelstreaminfo.h"

#include "llnotifications.h"
#include "lltextbox.h"
#include "lltrans.h"
#include "llviewercontrol.h" // for gSavedSettings

ALPanelStreamInfo::ALPanelStreamInfo(const LLNotificationPtr& notification)
:   LLPanelTipToast(notification)
{
    buildFromFile("panel_stream_info_toast.xml");

    auto* label = getChild<LLTextBox>("message");
    if (auto* detail = findChild<LLTextBox>("stream_details"))
    {
        const auto& fields = notification->getSubstitutions();
        std::string station = fields["STATION"].asString();
        std::string info = fields["INFO"].asString();
        LLStringUtil::trim(station);
        LLStringUtil::trim(info);
        if (station.empty()) station = LLTrans::getString("NowPlaying");
        const auto tooltip = info.empty() ? station : station + "\n" + info;
        LLStringUtil::replaceString(info, "\n", " · ");
        label->setValue(station);
        setToolTip(tooltip);
        detail->setVisible(!info.empty());
        if (info.empty())
        {
            label->setOrigin(label->getRect().mLeft, (getRect().getHeight() - label->getRect().getHeight()) / 2);
        }
        else
        {
            detail->setValue(info);
        }
    }
    else
    {
        label->setValue(notification->getMessage());
        snapToMessageHeight(label, gSavedSettings.getS32("TipToastMessageLineCount"));
    }

    if (notification->getPayload().has("respond_on_mousedown")
        && notification->getPayload()["respond_on_mousedown"])
    {
        setMouseDownCallback(boost::bind(&LLNotification::respond,
                                         notification, notification->getResponseTemplate()));
    }
}
