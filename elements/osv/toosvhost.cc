/*
 * toosvhost.{cc,hh} -- element hands packets to the OSv network stack
 *
 * Copyright (c) 2026 Leonardo Marcuzzo
 * Distributed under the terms of the Click LICENSE file.
 */
#include <click/config.h>
#include "toosvhost.hh"
CLICK_DECLS
CLICK_ENDDECLS
ELEMENT_REQUIRES(userlevel osv OSvPort)
EXPORT_ELEMENT(ToOSvHost)
