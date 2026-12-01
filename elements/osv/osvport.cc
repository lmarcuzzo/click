/*
 * osvport.{cc,hh} -- shared code for the OSv network elements
 *
 * Copyright (c) 2026 Leonardo Marcuzzo
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, subject to the conditions
 * listed in the Click LICENSE file. These conditions include: you must
 * preserve this copyright notice, and you cannot mention the copyright
 * holders in advertising related to the Software without their permission.
 * The Software is provided WITHOUT ANY WARRANTY, EXPRESS OR IMPLIED. This
 * notice is a summary of the Click LICENSE file; the license in that file is
 * legally binding.
 */

#include <click/config.h>
#include "osvport.hh"
#include <click/args.hh>
#include <click/error.hh>
#include <click/etheraddress.hh>
#include <click/packet_anno.hh>
#include <click/straccum.hh>
#include <clicknet/ether.h>
#include <click/standard/scheduleinfo.hh>
#include <errno.h>
#include <sys/eventfd.h>
#include <unistd.h>
#include <string.h>
CLICK_DECLS

OSvPortElement::OSvPortElement()
    : _port(0), _count(0), _bytes(0), _errors(0)
{
}

int
OSvPortElement::open_port(ErrorHandler *errh)
{
    char err[128];
    _port = osvnet_open(_devname.c_str(), err, sizeof(err));
    if (!_port)
        return errh->error("%s", err);
    return 0;
}

void
OSvPortElement::close_port()
{
    if (_port) {
        osvnet_close(_port);
        _port = 0;
    }
}

String
OSvPortElement::read_handler(Element *e, void *thunk)
{
    OSvPortElement *o = static_cast<OSvPortElement *>(e);
    switch ((intptr_t) thunk) {
    case h_count:
        return String(o->_count);
    case h_bytes:
        return String(o->_bytes);
    case h_errors:
        return String(o->_errors);
    case h_mac: {
        unsigned char mac[6];
        if (!o->_port || osvnet_mac(o->_port, mac) < 0)
            return String();
        return EtherAddress(mac).unparse_colon();
    }
    case h_ifindex:
        return o->_port ? String(osvnet_ifindex(o->_port)) : String(-1);
    case h_mtu:
        return o->_port ? String(osvnet_mtu(o->_port)) : String(-1);
    case h_dropped: {
        if (!o->_port)
            return String(0);
        osvnet_stats st;
        osvnet_get_stats(o->_port, &st);
        return String(st.dropped[OSVNET_DEVICE_RX] + st.dropped[OSVNET_HOST_TX]);
    }
    default:
        return String();
    }
}

int
OSvPortElement::write_handler(const String &, Element *e, void *thunk, ErrorHandler *)
{
    OSvPortElement *o = static_cast<OSvPortElement *>(e);
    if ((intptr_t) thunk == h_reset)
        o->_count = o->_bytes = o->_errors = 0;
    return 0;
}

void
OSvPortElement::add_port_handlers()
{
    add_read_handler("count", read_handler, h_count);
    add_read_handler("bytes", read_handler, h_bytes);
    add_read_handler("errors", read_handler, h_errors);
    add_read_handler("mac", read_handler, h_mac);
    add_read_handler("ifindex", read_handler, h_ifindex);
    add_read_handler("mtu", read_handler, h_mtu);
    add_read_handler("dropped", read_handler, h_dropped);
    add_write_handler("reset_counts", write_handler, h_reset, Handler::BUTTON);
}


OSvCaptureElement::OSvCaptureElement(enum osvnet_queue q)
    : _queue(q), _task(this), _efd(-1), _armed(false), _burst(32), _qsize(1024),
      _poll_us(0), _promisc(false), _active(true), _timestamp(false), _capturing(false), _poll_set(false), _promisc_set(false)
{
}

int
OSvCaptureElement::configure(Vector<String> &conf, ErrorHandler *errh)
{
    if (Args(conf, this, errh)
        .read_mp("DEVNAME", _devname)
        .read("BURST", _burst)
        .read("QUEUE_SIZE", _qsize)
        .read("PROMISC", _promisc)
        .read("ACTIVE", _active)
        .read("TIMESTAMP", _timestamp)
        .read("POLL", _poll_us)
        .complete() < 0)
        return -1;
    if (_poll_us && _queue != OSVNET_DEVICE_RX)
        return errh->error("POLL is only for FromOSvDevice");
    if (_burst == 0)
        return errh->error("BURST must be positive");
    return 0;
}

int
OSvCaptureElement::initialize(ErrorHandler *errh)
{
    if (open_port(errh) < 0)
        return -1;
    if (_promisc && _queue == OSVNET_DEVICE_RX && osvnet_set_promisc(_port, 1) == 0)
        _promisc_set = true;
    ScheduleInfo::initialize_task(this, &_task, false, errh);
    if (_active) {
        _efd = eventfd(0, EFD_NONBLOCK);
        if (_efd < 0)
            return errh->error("eventfd: %s", strerror(errno));
        add_select(_efd, SELECT_READ);
        int r = osvnet_capture_start(_port, _queue, _qsize, notify, this);
        if (r == -EBUSY)
            return errh->error("%s: already captured by another element", _devname.c_str());
        else if (r < 0)
            return errh->error("%s: cannot capture: %s", _devname.c_str(), strerror(-r));
        _capturing = true;
        if (_poll_us) {
            if (osvnet_set_rx_poll(_port, _poll_us) < 0)
                return errh->error("%s: driver does not support POLL", _devname.c_str());
            _poll_set = true;
        }
        _task.reschedule();   // router thread, safe
    }
    return 0;
}

void
OSvCaptureElement::cleanup(CleanupStage)
{
    if (_port) {
        // Undo only what this element did: a router that failed to start
        // (e.g. a hot reconfiguration whose capture got EBUSY) must not
        // switch off the running router's polling or promiscuous mode.
        if (_poll_set)
            osvnet_set_rx_poll(_port, 0);
        if (_capturing)
            osvnet_capture_stop(_port, _queue);
        if (_promisc_set)
            osvnet_set_promisc(_port, 0);
        close_port();
    }
    _capturing = _poll_set = _promisc_set = false;
    if (_efd >= 0) {
        remove_select(_efd, SELECT_READ);
        close(_efd);
        _efd = -1;
    }
}

void
OSvCaptureElement::notify(void *arg)
{
    // Runs on the producer thread (NIC driver or sending thread).
    OSvCaptureElement *e = static_cast<OSvCaptureElement *>(arg);
    if (e->_armed.load(std::memory_order_relaxed)
        && e->_armed.exchange(false, std::memory_order_acq_rel)) {
        uint64_t one = 1;
        ssize_t r = write(e->_efd, &one, sizeof(one));
        (void) r;
    }
}

void
OSvCaptureElement::selected(int fd, int)
{
    uint64_t v;
    ssize_t r = read(fd, &v, sizeof(v));
    (void) r;
    _task.reschedule();
}

void
OSvCaptureElement::arm_or_reschedule()
{
    // Arm first, then re-check: a frame queued in between is not lost
    // (either we see it here, or notify() sees _armed and writes the fd).
    _armed.store(true, std::memory_order_release);
    if (osvnet_pending(_port, _queue) > 0
        && _armed.exchange(false, std::memory_order_acq_rel))
        _task.fast_reschedule();
}

void
OSvCaptureElement::free_frame(unsigned char *, size_t, void *cookie)
{
    osvnet_frame_free(cookie);
}

bool
OSvCaptureElement::run_task(Task *)
{
    if (!_capturing)
        return false;
    osvnet_frame frames[64];
    unsigned want = _burst < 64 ? _burst : 64;
    unsigned n = osvnet_burst(_port, _queue, frames, want);
    for (unsigned i = 0; i < n; i++) {
        WritablePacket *p = Packet::make(frames[i].data, frames[i].len,
                                         free_frame, frames[i].cookie);
        if (!p) {
            osvnet_frame_free(frames[i].cookie);
            _errors++;
            continue;
        }
        p->set_mac_header(p->data());
        if (p->length() >= sizeof(click_ether)) {
            const unsigned char *dst = p->data();
            unsigned char mac[6];
            if (dst[0] & 1) {
                bool bcast = (dst[0] & dst[1] & dst[2] & dst[3] & dst[4] & dst[5]) == 0xFF;
                p->set_packet_type_anno(bcast ? Packet::BROADCAST : Packet::MULTICAST);
            } else if (osvnet_mac(_port, mac) == 0 && memcmp(dst, mac, 6) != 0)
                p->set_packet_type_anno(Packet::OTHERHOST);
        }
        if (_timestamp)
            p->timestamp_anno().assign_now();
        _count++;
        _bytes += p->length();
        output(0).push(p);
    }
    // Keep running while frames are waiting; otherwise sleep until the
    // producer signals the eventfd.
    if (n == want || osvnet_pending(_port, _queue) > 0)
        _task.fast_reschedule();
    else
        arm_or_reschedule();
    return n > 0;
}

void
OSvCaptureElement::add_handlers()
{
    add_port_handlers();
    add_task_handlers(&_task);
}



OSvSendElement::OSvSendElement(Target t)
    : _target(t), _task(this), _burst(32)
{
}

int
OSvSendElement::configure(Vector<String> &conf, ErrorHandler *errh)
{
    return Args(conf, this, errh)
        .read_mp("DEVNAME", _devname)
        .read("BURST", _burst)
        .complete();
}

int
OSvSendElement::initialize(ErrorHandler *errh)
{
    if (open_port(errh) < 0)
        return -1;
    if (input_is_pull(0)) {
        ScheduleInfo::initialize_task(this, &_task, true, errh);
        _signal = Notifier::upstream_empty_signal(this, 0, &_task);
    }
    return 0;
}

void
OSvSendElement::cleanup(CleanupStage)
{
    close_port();
}

bool
OSvSendElement::send(Packet *p)
{
    int r;
    uint32_t len = p->length();   // p is emptied (reset_buffer) on zero-copy
    if (_target == DEVICE) {
        r = -EOPNOTSUPP;
        // Zero-copy: a frame from FromOSvDevice/FromOSvHost whose buffer
        // Click did not replace or share goes back to the driver as the same
        // mbuf.  Its buffer then belongs to the driver: detach it from p.
        if (OSvCaptureElement::is_capture_frame(p) && !p->shared()) {
            r = osvnet_device_tx_frame(_port, p->destructor_argument(),
                                       p->data(), p->length());
            if (r != -EOPNOTSUPP)
                p->reset_buffer();
        }
        if (r == -EOPNOTSUPP)
            r = osvnet_device_tx(_port, p->data(), p->length());
    } else
        r = osvnet_host_rx(_port, p->data(), p->length());
    if (r == 0) {
        _count++;
        _bytes += len;
    } else
        _errors++;
    p->kill();
    return r == 0;
}

void
OSvSendElement::push(int, Packet *p)
{
    send(p);
}

bool
OSvSendElement::run_task(Task *)
{
    unsigned sent = 0;
    while (sent < _burst) {
        Packet *p = input(0).pull();
        if (!p)
            break;
        send(p);
        sent++;
    }
    if (sent > 0 || _signal)
        _task.fast_reschedule();
    return sent > 0;
}

void
OSvSendElement::add_handlers()
{
    add_port_handlers();
    if (input_is_pull(0))
        add_task_handlers(&_task);
}

CLICK_ENDDECLS
ELEMENT_REQUIRES(userlevel osv)
ELEMENT_PROVIDES(OSvPort)
ELEMENT_LIBS(-losvnet)
