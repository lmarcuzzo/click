/*
 * toosvdevice.{cc,hh} -- element sends packets to an OSv network interface
 *
 * Copyright (c) 2026 Leonardo Marcuzzo
 * Distributed under the terms of the Click LICENSE file.
 */
#include <click/config.h>
#include "toosvdevice.hh"
CLICK_DECLS
CLICK_ENDDECLS
ELEMENT_REQUIRES(userlevel osv OSvPort)
EXPORT_ELEMENT(ToOSvDevice)
