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

#ifndef TTMLXML_TTMLPACKETSENDER_HPP_
#define TTMLXML_TTMLPACKETSENDER_HPP_

#include <cassert>
#include <memory>
#include <queue>

#include <gst/gst.h>
#include <gst/gstinfo.h>
#include <glib-2.0/glib/gthread.h>

#include "Packet.hpp"

/**
 * Sender task main function wrapper.
 *
 * @param ctx
 *      TtmlPacketSender instance pointer.
 */
static void taskMain(gpointer ctx);

/**
 * Ttml packet sender.
 */
class TtmlPacketSender
{
public:

    /**
     * Constructor.
     */
    TtmlPacketSender(int epollFd) :
            m_senderTask(nullptr),
            m_senderTaskMutex(),
            m_epollFd(epollFd),
            m_targetSocketHandle(),
            m_outputPackets()
    {
        // noop
    }

    /**
     * Destructor.
     */
    ~TtmlPacketSender()
    {
        GST_TRACE("%s\n", __func__);
        if (m_senderTask)
        {
            auto result = gst_task_join(m_senderTask);
            assert(result);

            gst_task_set_lock(m_senderTask, nullptr);

            gst_object_unref(m_senderTask);

            m_senderTask = nullptr;

            g_rec_mutex_clear(&m_senderTaskMutex);

            GST_TRACE("%s m_senderTask destroyed\n", __func__);

        }
    }

    /**
     * Initializes instance.
     *
     * @return
     *      True if initialization was successful, false otherwise.
     */
    bool init()
    {
        return initSocket() && initTask();
    }

    /**
     * Start the task.
     *
     * @return
     *      True if starting was successfull, false otherwise.
     */
    bool start()
    {
        if (m_senderTask)
        {
            if (gst_task_start(m_senderTask) == FALSE)
            {
                GST_ERROR("%s not started !!\n", __func__);
                return false;
            }
            else
            {
                GST_TRACE("%s started\n", __func__);
                return true;
            }
        }
        return false;
    }

    /**
     * Pause sending thread.
     */
    void pause()
    {
        GST_TRACE("%s\n", __func__);
        if (m_senderTask)
        {
            (void) gst_task_pause(m_senderTask);
        }
        else
        {
            GST_ERROR("%s no sender thread created\n", __func__);
        }
    }

    /**
     * Stop sending thread.
     */
    void stop()
    {
        GST_TRACE("%s\n", __func__);
        if (m_senderTask)
        {
            (void) gst_task_stop(m_senderTask);
        }
        else
        {
            GST_ERROR("%s no sender thread created\n", __func__);
        }
    }

    /**
     * Sender thread main function.
     *
     * NOTE: this function would be called under GstTask lock.
     */
    void run()
    {
        while (!m_outputPackets.empty())
        {
            auto result = sendPacket(std::move(m_outputPackets.front()));
            // TODO retry/wait for socket? just drop the packet for now
            m_outputPackets.pop();
        }

        static const int MAX_EVENTS = 10;
        epoll_event events[MAX_EVENTS];

        // unlock mutex so packets can be added to queue while during wait
        g_rec_mutex_unlock(&m_senderTaskMutex);

        int count = epoll_wait(m_epollFd, &events[0], MAX_EVENTS, -1);

        clearWakeupData(events[0].data.fd);

        g_rec_mutex_lock(&m_senderTaskMutex);

    }

    /**
     * Schedules packet to be sent.
     *
     * @param packet
     *      Packet to be sent.
     */
    void addOutputPacket(PacketPtr packet)
    {
        g_rec_mutex_lock(&m_senderTaskMutex);
        m_outputPackets.push(std::move(packet));
        g_rec_mutex_unlock(&m_senderTaskMutex);
    }

    /**
     * Clear output queue.
     */
    void flushOutputQueue()
    {
        g_rec_mutex_lock(&m_senderTaskMutex);
        // common idiom for clearing standard containers - swap with empty
        decltype(m_outputPackets) empty;
        std::swap(m_outputPackets, empty);
        g_rec_mutex_unlock(&m_senderTaskMutex);
    }

private:

    /**
     * Initializes target socket.
     *
     * @return
     *      True if socket was successfully created, false otherwise.
     */
    bool initSocket()
    {
        m_targetSocketHandle = ::socket(AF_UNIX, SOCK_DGRAM, 0);
        if (m_targetSocketHandle == -1)
        {
            GST_ERROR("%s - cannot create socket\n", __func__);
            return false;
        }

        struct sockaddr_un addr;

        static const char* SOCKET_PATH = "/var/run/subttx/pes_data_main";

        if (strlen(SOCKET_PATH) >= sizeof(addr.sun_path))
        {
            ::close(m_targetSocketHandle);
            GST_ERROR("%s - given socket address is too long\n", __func__);
            return false;
        }

        (void) std::memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        (void) std::strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);
        addr.sun_path[sizeof(addr.sun_path) - 1] = 0;

        if (::connect(m_targetSocketHandle, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0)
        {
            ::close(m_targetSocketHandle);
            GST_ERROR("%s - cannot connect to address \'%s\'\n", __func__, SOCKET_PATH);
            return false;
        }

        return true;
    }

    /**
     * Initializes task related data.
     *
     * @return
     *      True if sender task was successfully created, false otherwise.
     */
    bool initTask()
    {
        assert(m_senderTask == nullptr);
        m_senderTask = gst_task_new(taskMain, this, nullptr);

        if (m_senderTask != nullptr)
        {
            g_rec_mutex_init(&m_senderTaskMutex);
            gst_task_set_lock(m_senderTask, &m_senderTaskMutex);
            return true;
        }
        else
        {
            GST_ERROR("%s task init failed", __func__);
            return false;
        }
    }

    /**
     * Sends packet using target socket.
     *
     * @param packet
     *      Packet to send.
     */
    bool sendPacket(const PacketPtr packet)
    {
        auto buffer = packet->getBytes();

        auto written = ::write(m_targetSocketHandle, &buffer[0], buffer.size());

        GST_TRACE("%s written %zd out of %zu\n", __func__, written,  buffer.size());

        return written == static_cast<ssize_t>(buffer.size());
    }

    /**
     * Reads event socket data. The content is irrelevant, it's just a wake up call.
     *
     * @param fd
     *      File descriptor to read from.
     */
    void clearWakeupData(int fd)
    {
        std::uint8_t recvBuf[16];
        int result = ::read(fd, recvBuf, sizeof(recvBuf));

        if (result < 0)
        {
            GST_WARNING("%s - read event socket error: %d result: %d\n", __func__, errno, result);
        }
    }

    /** Sender task.  */
    GstTask* m_senderTask;

    /** Sender task mutex. */
    GRecMutex m_senderTaskMutex;

    /** Epoll file descriptor. */
    int m_epollFd;

    /** Socket handle. */
    int m_targetSocketHandle;

    /** Output packets queue. */
    std::queue<PacketPtr> m_outputPackets;
};

static void taskMain(gpointer ctx)
{
    TtmlPacketSender * thiz = reinterpret_cast<TtmlPacketSender*>(ctx);
    thiz->run();
}

#endif /* TTMLXML_TTMLPACKETSENDER_HPP_ */
