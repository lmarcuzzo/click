#ifndef CLICK_FROMOSVDEVICE_HH
#define CLICK_FROMOSVDEVICE_HH
#include "osvport.hh"
CLICK_DECLS

/*
=c

FromOSvDevice(DEVNAME [, I<keywords> BURST, QUEUE_SIZE, PROMISC, ACTIVE, TIMESTAMP, POLL])

=s netdevices

reads packets from an OSv network interface

=d

Takes over packet reception on the OSv network interface DEVNAME (for
example C<eth1>) and pushes every received Ethernet frame to its single
output.  While FromOSvDevice is running the OSv network stack does not see
those frames; use ToOSvHost to hand them back.  Frames are not copied: the
packet data points into the driver's receive buffer.

Keyword arguments:

=over 8

=item BURST

Maximum number of packets emitted per task run.  Default is 32.

=item POLL

Integer, microseconds.  Receive polling window of the interface: after its
receive ring empties, the driver keeps checking it for this long before it
sleeps on interrupts.  Fewer interrupts and VM exits under load; the CPU is
given back when traffic stops.  Default is 0 (off).

=item QUEUE_SIZE

Size of the queue between the NIC driver and Click.  Default is 1024.  Frames
arriving while the queue is full are dropped and counted in C<dropped>.

=item PROMISC

Boolean.  Put the interface in promiscuous mode.  Default is false.

=item ACTIVE

Boolean.  If false, do not capture.  Default is true.

=item TIMESTAMP

Boolean.  Set the timestamp annotation of each packet.  Default is false.

=back

Sets the packet type annotation (BROADCAST, MULTICAST or OTHERHOST) and the
MAC header annotation.

=h count read-only
Packets received.
=h bytes read-only
Bytes received.
=h dropped read-only
Frames dropped because the queue was full.
=h mac read-only
The interface's Ethernet address.
=h mtu read-only
The interface's MTU.
=h reset_counts write-only
Resets C<count>, C<bytes> and C<errors>.

=n

Only available when Click runs on the OSv unikernel (C<--enable-osv>).

=a ToOSvDevice, ToOSvHost, FromOSvHost */

class FromOSvDevice : public OSvCaptureElement { public:
    FromOSvDevice() : OSvCaptureElement(OSVNET_DEVICE_RX) {}
    const char *class_name() const override { return "FromOSvDevice"; }
};

CLICK_ENDDECLS
#endif
