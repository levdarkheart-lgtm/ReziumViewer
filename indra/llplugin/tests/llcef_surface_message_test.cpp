// SPDX-License-Identifier: LGPL-2.1-only

#include "../llcefsurfacemessage.h"

#include <cstdio>
#include <cstdlib>

namespace
{
void check(bool ok, const char* message)
{
    if (!ok)
    {
        std::fprintf(stderr, "%s\n", message);
        std::exit(EXIT_FAILURE);
    }
}

// Use real local ports so we can count references on both sides of the
// transfer without a browser, a graphics device or a bootstrap service.
mach_port_t makePort()
{
    mach_port_t port = MACH_PORT_NULL;
    check(mach_port_allocate(mach_task_self(), MACH_PORT_RIGHT_RECEIVE, &port) == KERN_SUCCESS,
          "Could not allocate receive right");
    check(mach_port_insert_right(mach_task_self(), port, port, MACH_MSG_TYPE_MAKE_SEND) == KERN_SUCCESS,
          "Could not create send right");
    return port;
}

mach_port_urefs_t refs(mach_port_t port, mach_port_right_t type = MACH_PORT_RIGHT_SEND)
{
    mach_port_urefs_t count = 0;
    check(mach_port_get_refs(mach_task_self(), port, type, &count) == KERN_SUCCESS,
          "Could not read Mach port reference count");
    return count;
}

void receiveFrame(mach_port_t viewer, mach_port_t surface, int id)
{
    struct
    {
        LLCEFSurfaceMessage msg;
        mach_msg_trailer_t  trailer;
    } frame{};
    auto& msg = frame.msg;
    check(mach_msg(&msg.header, MACH_RCV_MSG | MACH_RCV_TIMEOUT, 0, sizeof(frame),
                   viewer, 0, MACH_PORT_NULL) == MACH_MSG_SUCCESS, "Expected a queued frame");
    check(msg.header.msgh_size == sizeof(msg) && (msg.header.msgh_bits & MACH_MSGH_BITS_COMPLEX) &&
          msg.body.msgh_descriptor_count == 1 && msg.surface.type == MACH_MSG_PORT_DESCRIPTOR &&
          msg.surface.disposition == MACH_MSG_TYPE_PORT_SEND && msg.surface.name == surface,
          "The receiver did not get the frame right");
    check(msg.accel_id == id && msg.width == 512 && msg.height == 384 && msg.format == 7,
          "Frame metadata changed during delivery");
    check(refs(surface) == 2, "Receiver must own a separate frame right");
    mach_msg_destroy(&msg.header);
    check(refs(surface) == 1 && refs(viewer) == 1, "Successful delivery changed the borrowed rights");
}
}

int main()
{
    const mach_port_t viewer = makePort();
    const mach_port_t surface = makePort();
    const auto send = [=](int id) { return LLCEFSurfaceMessage::send(viewer, surface, id, 512, 384, 7); };

    // Exercise the real 100 ms timeout, then resume on the same connection.
    // The failed frame must neither displace a queued frame nor retain a right.
    constexpr int capacity = MACH_PORT_QLIMIT_DEFAULT;
    for (int i = 0; i < capacity; ++i)
    {
        check(send(i) == MACH_MSG_SUCCESS, "Could not fill viewer queue");
    }
    for (int i = 0; i < 8; ++i)
    {
        check(send(99) == MACH_SEND_TIMED_OUT, "Expected backpressure from the full viewer queue");
        check(refs(surface) == 1, "Timeout retained a frame send right");
        check(refs(viewer) == 1, "Timeout retained a viewer send right");
    }
    for (int i = 0; i < capacity; ++i)
    {
        receiveFrame(viewer, surface, i);
    }
    check(send(42) == MACH_MSG_SUCCESS, "Could not resume after timeouts");
    receiveFrame(viewer, surface, 42);

    // An early failure leaves the sender responsible for both originals.
    check(mach_port_mod_refs(mach_task_self(), viewer, MACH_PORT_RIGHT_RECEIVE, -1) == KERN_SUCCESS,
          "Could not close the receiver");
    check(send(43) == MACH_SEND_INVALID_DEST, "Expected a dead viewer destination");
    check(refs(viewer, MACH_PORT_RIGHT_DEAD_NAME) == 1 && refs(surface) == 1,
          "Invalid destination consumed a borrowed right");
    check(mach_port_deallocate(mach_task_self(), viewer) == KERN_SUCCESS, "Could not release dead name");
    check(mach_port_deallocate(mach_task_self(), surface) == KERN_SUCCESS, "Could not release frame right");
    check(mach_port_mod_refs(mach_task_self(), surface, MACH_PORT_RIGHT_RECEIVE, -1) == KERN_SUCCESS,
          "Could not close frame port");
    return EXIT_SUCCESS;
}
