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

#ifndef TTMLXML_PACKET_HPP_
#define TTMLXML_PACKET_HPP_

#include <cstdint>
#include <memory>
#include <vector>

#include <gst/gst.h>
#include <gst/gstbuffer.h>
#include <gst/gstinfo.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>

template<typename T, typename ...Args>
std::unique_ptr<T> make_unique(Args&& ...args)
{
    return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}

class TtmlSelectionPacket;
class TtmlDataPacket;

/**
 *  Base class for every packet. Used by derived classes to fill packet data.
 *  Provides generic interface to access packet data buffer for users.
 */
class Packet
{
public:

    /**
     * Cosntructor.
     */
    Packet() = default;

    /**
     * Destructor.
     */
    virtual ~Packet() = 0;

    /**
     * Returns buffer reference.
     *
     * @return
     *      Constant reference to packet buffer.
     */
    const std::vector<std::uint8_t>& getBytes() const
    {
        return m_buffer;
    }

protected:

    /**
     * Packet type - see subttxrend-protocol module.
     */
    enum class Type : std::uint32_t
    {
        PES_DATA = 1,
        TIMESTAMP = 2,
        RESET_ALL = 3,
        RESET_CHANNEL = 4,
        SUBTITLE_SELECTION = 5,
        TELETEXT_SELECTION = 6,
        TTML_SELECTION = 7,
        TTML_DATA = 8,
        TTML_TIMESTAMP = 9,
        CC_DATA = 10,
        PAUSE = 11,
        RESUME = 12,

        INVALID = 0xFFFFFFFF,
    };

    /**
     * Returns buffer reference.
     *
     * @return
     *      Reference to packet buffer.
     */
    std::vector<std::uint8_t>& getBuffer()
    {
        return m_buffer;
    }

    /**
     * Appends uint32 buffer in little endian manner.
     *
     * @param value
     *      Value to append.
     */
    void appendUint32(std::uint32_t value)
    {
        m_buffer.push_back((static_cast<std::uint8_t>((value >> 0)) & 0xFF));
        m_buffer.push_back((static_cast<std::uint8_t>((value >> 8)) & 0xFF));
        m_buffer.push_back((static_cast<std::uint8_t>((value >> 16)) & 0xFF));
        m_buffer.push_back((static_cast<std::uint8_t>((value >> 24)) & 0xFF));
    }

    /**
     * Appends packet type.
     *
     * @param type
     */
    void appendType(Type type)
    {
        appendUint32(static_cast<std::underlying_type<Type>::type>(type));
    }

    /**
     * Appends uint64 buffer in little endian manner.
     *
     * @param value
     *      Value to append.
     */
    void appendUint64(std::uint64_t value)
    {
        appendUint32((static_cast<std::uint32_t>((value >> 0)) & 0xFFFFFFFF));
        appendUint32((static_cast<std::uint32_t>((value >> 32)) & 0xFFFFFFFF));
    }

private:

    /** Vector containing packet data. */
    std::vector<std::uint8_t> m_buffer;
};

/**
 * Ttml selection packet.
 */
class TtmlSelectionPacket : public Packet
{
public:

    /**
     * Constructor.
     *
     * @param channelId
     *      Packet channelId.
     * @param counter
     *      Packet counter.
     */
    TtmlSelectionPacket(std::uint32_t channelId,
                        std::uint32_t counter)
    {
        appendType(Type::TTML_SELECTION);
        appendUint32(counter);
        appendUint32(4);
        appendUint32(channelId);
    }
};

/**
 * Ttml data packet.
 */

class TtmlDataPacket : public Packet
{
public:

    /**
     * Constructor.
     *
     * @param channelId
     *      Packet channelId.
     * @param counter
     *      Packet counter.
     * @param dataBuffer
     *      Packet data.
     */
    TtmlDataPacket(std::uint32_t channelId,
                   std::uint32_t counter,
                   GstBuffer* dataBuffer)
    {
        auto& buffer = getBuffer();

        GstMapInfo map;

        if (gst_buffer_map(dataBuffer, &map, GST_MAP_READ))
        {
            auto inputData = static_cast<uint8_t*>(map.data);
            auto inputSize = static_cast<uint32_t>(map.size);

            GST_TRACE("%s unpacking GstBuffer size: %d\n", __func__, inputSize);

            appendType(Type::TTML_DATA);
            appendUint32(counter);
            appendUint32(4 + inputSize);
            appendUint32(channelId);

            for (std::uint32_t i = 0; i < inputSize; i++)
            {
                buffer.push_back(inputData[i]);
            }

            gst_buffer_unmap(dataBuffer, &map);
        }
        else
        {
            GST_WARNING("%s error unpacking GstBuffer!", __func__);
        }
    }
};

/**
 * Reset all data packet.
 */

class ResetAllPacket : public Packet
{
public:

    /**
     * Constructor.
     *
     * @param counter
     *      Packet counter.
     */
    ResetAllPacket()
    {
        appendType(Type::RESET_ALL);
        appendUint32(0);
        appendUint32(0);
    }
};

/**
 * Reset all data packet.
 */

class TimestampPacket : public Packet
{
public:

    /**
     * Constructor.
     *
     * @param counter
     *      Packet counter.
     */
    TimestampPacket(std::uint32_t channelId,
                    std::uint32_t counter,
                    std::uint64_t timestamp)
    {
        GST_TRACE("%s timestamp=%u\n", __func__, static_cast<std::uint32_t>(timestamp));

        appendType(Type::TTML_TIMESTAMP);
        appendUint32(counter);
        appendUint32(TTML_TIMESTAMP_PACKET_SIZE);
        appendUint32(channelId);
        appendUint64(timestamp);
    }

private:

    static constexpr std::uint8_t TTML_TIMESTAMP_PACKET_SIZE = 12;
};

/**
 * Pause packet.
 */
class PausePacket : public Packet
{
public:

    /**
     * Constructor.
     *
     * @param counter
     *      Packet counter.
     */
    PausePacket(std::uint32_t channelId,
                std::uint32_t counter)
    {
        appendType(Type::PAUSE);
        appendUint32(counter);
        appendUint32(4);
        appendUint32(channelId);
    }
};

/**
 * Resume packet.
 */
class ResumePacket : public Packet
{
public:

    /**
     * Constructor.
     *
     * @param counter
     *      Packet counter.
     */
    ResumePacket(std::uint32_t channelId,
                 std::uint32_t counter)
    {
        appendType(Type::RESUME);
        appendUint32(counter);
        appendUint32(4);
        appendUint32(channelId);
    }
};

/** "Typedef" for convenience. */
using PacketPtr = std::unique_ptr<Packet>;

/**
 * Class representing output connection. Mostly handles channelId and counter changes.
 */
class TtmlOutputConnection
{
public:

    /**
     * Factory method.
     *
     * @return
     *      std::unique_ptr to class instance.
     */
    static std::unique_ptr<TtmlOutputConnection> create()
    {
        // to workaround "make_unique" problem with private constructors
        struct EnableMaker : public TtmlOutputConnection
        {
            using TtmlOutputConnection::TtmlOutputConnection;
        };

        return make_unique<EnableMaker>();
    }

    /**
     * Generates selection packet for given connection.
     *
     * @return
     *      std::unique_ptr to selection packet.
     */
    PacketPtr generateSelectionPacket()
    {
        return make_unique<TtmlSelectionPacket>(m_channelId, m_counter++);
    }

    /**
     * Generates data packet for given connection.
     *
     * @return
     *      std::unique_ptr to data packet.
     */
    PacketPtr generateDataPacket(GstBuffer *buffer)
    {
        return make_unique<TtmlDataPacket>(m_channelId, m_counter++, buffer);
    }

    /**
     * Generates timestamp packet for given connection.
     *
     * @param timestamp
     *      Timestamp to be passed in the packet.
     *
     * @return
     *      std::unique_ptr to data packet.
     */
    PacketPtr generateTimestampPacket(std::uint64_t timestamp)
    {
        return make_unique<TimestampPacket>(m_channelId, m_counter++, timestamp);
    }

    /**
     * Generates reset all packet for given connection.
     *
     * @return
     *      std::unique_ptr to the packet.
     */
    PacketPtr generateResetAllPacket()
    {
        m_counter = 1;
        return make_unique<ResetAllPacket>();
    }

    /**
     * Generates pause packet for given connection.
     *
     * @return
     *      std::unique_ptr to data packet.
     */
    PacketPtr generatePausePacket()
    {
        return make_unique<PausePacket>(m_channelId, m_counter++);
    }

    /**
     * Generates resume packet for given connection.
     *
     * @return
     *      std::unique_ptr to data packet.
     */
    PacketPtr generateResumePacket()
    {
        return make_unique<ResumePacket>(m_channelId, m_counter++);
    }

private:

    /**
     * Private constructor. TtmlOutputConnection::create should be used for instantiation.
     */
    TtmlOutputConnection() :
            m_channelId(m_nextChannelId++),
            m_counter(0)
    {
        // noop
    }

    static std::uint8_t m_nextChannelId;

    /** ChannelId of this connection. */
    std::uint8_t m_channelId;

    /** Packet counter. */
    std::uint32_t m_counter;
};

#endif /* TTMLXML_PACKET_HPP_ */
