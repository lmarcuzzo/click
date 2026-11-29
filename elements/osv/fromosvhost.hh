#ifndef CLICK_FROMOSVHOST_HH
#define CLICK_FROMOSVHOST_HH
#include "osvport.hh"
CLICK_DECLS

/*
=c

FromOSvHost(DEVNAME [, I<keywords> BURST, QUEUE_SIZE, ACTIVE, TIMESTAMP])

=s netdevices

captures packets the OSv network stack sends to an interface

=d

Intercepts the Ethernet frames that the OSv network stack (ARP, IP, TCP, the
REST API, ...) sends out of the interface DEVNAME and pushes them to its
single output instead of the NIC.  Use ToOSvDevice to put them on the wire,
possibly after filtering.  Keywords are as for FromOSvDevice.

=h count read-only
Packets captured.
=h bytes read-only
Bytes captured.
=h dropped read-only
Frames dropped because the queue was full.

=n

Only available when Click runs on the OSv unikernel (C<--enable-osv>).

=a FromOSvDevice, ToOSvDevice, ToOSvHost */

class FromOSvHost : public OSvCaptureElement { public:
    FromOSvHost() : OSvCaptureElement(OSVNET_HOST_TX) {}
    const char *class_name() const override { return "FromOSvHost"; }
};

CLICK_ENDDECLS
#endif
