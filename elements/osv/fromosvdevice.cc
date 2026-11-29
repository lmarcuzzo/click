/*
 * fromosvdevice.{cc,hh} -- element reads packets from an OSv interface
 *
 * Copyright (c) 2026 Leonardo Marcuzzo
 * Distributed under the terms of the Click LICENSE file.
 */
#include <click/config.h>
#include "fromosvdevice.hh"
CLICK_DECLS
CLICK_ENDDECLS
ELEMENT_REQUIRES(userlevel osv OSvPort)
EXPORT_ELEMENT(FromOSvDevice)
