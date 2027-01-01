#ifndef XD_LINK_H
#define XD_LINK_H
#include "transport_moip.h"
/* The two ways to the car. The diagnosis service of the CIC may refuse a second program, so readings go through
 * cfwdiagd, the connection that CFW shares among its apps. It lets no command through that changes the car: those
 * need a connection of our own, which waits its turn while the service is taken.
 *
 * open(ctx,1) is always our own; open(ctx,0) is the shared one, or our own after xd_link_own(1).
 * With xd_link_own(1) that connection also stays open between close and the next open, until xd_link_own(0).
 * While our own one is open or being opened, cfwdiagd is asked to keep none (CFW 0.12.7 Release 4).
 * keep_trying is asked after every failed attempt of our own: 0 ends the wait. */
void xd_link(BdTransport *t,void (*log)(const char *),int (*keep_trying)(void),const volatile int *closing);
void xd_link_own(int on);
#endif
