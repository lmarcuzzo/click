#ifndef CLICK_TOOSVDEVICE_HH
#define CLICK_TOOSVDEVICE_HH
#include "osvport.hh"
CLICK_DECLS

/*
=c

ToOSvDevice(DEVNAME [, I<keyword> BURST])

=s netdevices

sends packets to an OSv network interface

=d

Sends the Ethernet frames it receives out of the OSv network interface DEVNAME (for example C<eth1>), straight to the NIC driver, bypassing the OSv network stack. The input is agnostic: pushed packets are sent immediately; a pull input is emptied by a task, BURST packets at a time.

Keyword arguments:

=over 8

=item BURST

With a pull input, maximum number of packets sent per task run. Default is 32.

=back

=h count read-only
Packets sent.
=h bytes read-only
Bytes sent.
=h errors read-only
Packets that could not be sent.
=h reset_counts write-only
Resets C<count>, C<bytes> and C<errors>.

=n

Only available when Click runs on the OSv unikernel (C<--enable-osv>).

=a FromOSvDevice, ToOSvDevice, ToOSvHost, FromOSvHost */

class ToOSvDevice : public OSvSendElement { public:
    ToOSvDevice() : OSvSendElement(DEVICE) {}
    const char *class_name() const override { return "ToOSvDevice"; }
};

CLICK_ENDDECLS
#endif
