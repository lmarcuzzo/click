#ifndef CLICK_OSVPORT_HH
#define CLICK_OSVPORT_HH
#include <click/element.hh>
#include <click/task.hh>
#include <click/string.hh>
#include <click/notifier.hh>
#include <osvnet.h>
#include <atomic>
CLICK_DECLS

/*
 * Shared code for the OSv network elements (FromOSvDevice, ToOSvDevice,
 * ToOSvHost, FromOSvHost).  Each element opens an OSv interface through
 * libosvnet (see osvnet.h in the OSv "click" module).
 */
class OSvPortElement : public Element { public:

    OSvPortElement();

    const String &devname() const { return _devname; }
    osvnet_port *port() const { return _port; }

  protected:

    int open_port(ErrorHandler *errh);
    void close_port();
    void add_port_handlers();

    static String read_handler(Element *e, void *thunk);
    static int write_handler(const String &, Element *e, void *thunk, ErrorHandler *);

    String _devname;
    osvnet_port *_port;
    uint64_t _count;
    uint64_t _bytes;
    uint64_t _errors;

    enum { h_count, h_bytes, h_errors, h_reset, h_mac, h_ifindex, h_mtu, h_dropped };

};

/*
 * Common part of FromOSvDevice and FromOSvHost: drain one capture queue of an
 * interface from a Click task.
 */
class OSvCaptureElement : public OSvPortElement { public:

    OSvCaptureElement(enum osvnet_queue q);

    const char *port_count() const      { return PORTS_0_1; }
    const char *processing() const      { return PUSH; }

    int configure(Vector<String> &, ErrorHandler *) CLICK_COLD;
    int initialize(ErrorHandler *) CLICK_COLD;
    void cleanup(CleanupStage) CLICK_COLD;
    void add_handlers() CLICK_COLD;

    bool run_task(Task *);
    void selected(int fd, int mask);

    // True if p's buffer is still the frame this element received (an
    // osvnet cookie as destructor argument), so it can be sent zero-copy.
    static bool is_capture_frame(const Packet *p) {
        return p->buffer_destructor() == free_frame;
    }

  private:

    static void notify(void *arg);
    static void free_frame(unsigned char *, size_t, void *cookie);
    void arm_or_reschedule();

    enum osvnet_queue _queue;
    Task _task;
    // Wake-up path from the producer thread (NIC driver / sending thread):
    // the producer never touches the Task.  When the queue runs empty the
    // task "arms" the eventfd; the next notify() writes to it once, and
    // Click's select loop calls selected() on the router thread.
    int _efd;
    std::atomic<bool> _armed;
    unsigned _burst;
    unsigned _qsize;
    uint32_t _poll_us;      // receive polling window (FromOSvDevice POLL), 0 = off
    bool _promisc;
    bool _active;
    bool _timestamp;
    bool _capturing;
    bool _poll_set;         // this element set the polling window (undo in cleanup)
    bool _promisc_set;      // this element switched promiscuous mode on

};

/*
 * Common part of ToOSvDevice and ToOSvHost.  Agnostic input: packets pushed
 * are sent at once; a pull input is drained by a task.
 */
class OSvSendElement : public OSvPortElement { public:

    enum Target { DEVICE, HOST };
    OSvSendElement(Target t);

    const char *port_count() const      { return PORTS_1_0; }
    const char *processing() const      { return AGNOSTIC; }

    int configure(Vector<String> &, ErrorHandler *) CLICK_COLD;
    int initialize(ErrorHandler *) CLICK_COLD;
    void cleanup(CleanupStage) CLICK_COLD;
    void add_handlers() CLICK_COLD;

    void push(int, Packet *);
    bool run_task(Task *);

  private:

    bool send(Packet *);

    Target _target;
    Task _task;
    NotifierSignal _signal;
    unsigned _burst;

};

CLICK_ENDDECLS
#endif
