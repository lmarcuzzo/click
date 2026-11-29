#ifndef CLICK_TOOSVHOST_HH
#define CLICK_TOOSVHOST_HH
#include "osvport.hh"
CLICK_DECLS

/*
=c

ToOSvHost(DEVNAME [, I<keyword> BURST])

=s netdevices

hands packets to the OSv network stack

=d

Hands the Ethernet frames it receives to the OSv network stack as if they had arrived on the interface DEVNAME. Use it after FromOSvDevice to let the OSv stack (ARP, IP, the REST API) see traffic that Click inspected or filtered.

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

class ToOSvHost : public OSvSendElement { public:
    ToOSvHost() : OSvSendElement(HOST) {}
    const char *class_name() const override { return "ToOSvHost"; }
};

CLICK_ENDDECLS
#endif
