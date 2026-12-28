// SPDX-License-Identifier: LGPL-2.1-only

#ifndef LL_LLCEFSURFACEMESSAGE_H
#define LL_LLCEFSURFACEMESSAGE_H

#include <mach/mach.h>
#include <cstdint>

// One completed accelerated browser frame. Keep the helper and viewer on
// the same wire layout. Only the receiver appends space for a Mach trailer.
struct LLCEFSurfaceMessage
{
    mach_msg_header_t          header;
    mach_msg_body_t            body;
    mach_msg_port_descriptor_t surface;
    std::int32_t               accel_id;
    std::int32_t               width;
    std::int32_t               height;
    std::int32_t               format;

    // Both send rights are borrowed. A successful send queues its own copies.
    static mach_msg_return_t send(mach_port_t viewer_port, mach_port_t surface_port,
                                  int accel_id, int width, int height, int format)
    {
        LLCEFSurfaceMessage msg{};
        msg.header.msgh_bits = MACH_MSGH_BITS(MACH_MSG_TYPE_COPY_SEND, 0) | MACH_MSGH_BITS_COMPLEX;
        msg.header.msgh_size = sizeof(msg);
        msg.header.msgh_remote_port = viewer_port;
        msg.body.msgh_descriptor_count = 1;
        msg.surface.name = surface_port;
        msg.surface.disposition = MACH_MSG_TYPE_COPY_SEND;
        msg.surface.type = MACH_MSG_PORT_DESCRIPTOR;
        msg.accel_id = accel_id;
        msg.width = width;
        msg.height = height;
        msg.format = format;

        const mach_msg_return_t result = mach_msg(&msg.header, MACH_SEND_MSG | MACH_SEND_TIMEOUT,
                                                  sizeof(msg), 0, MACH_PORT_NULL, 100 /* ms */, MACH_PORT_NULL);
        if (result != MACH_MSG_SUCCESS)
        {
            // A full queue returns both copied rights in the message as
            // MOVE_SEND. Destroy those copies even when the caller drops the
            // frame. Early failures leave COPY_SEND fields, which are borrowed.
            mach_msg_destroy(&msg.header);
        }
        return result;
    }
};

#endif
