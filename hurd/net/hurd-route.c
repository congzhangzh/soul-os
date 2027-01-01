/* hurd-route.c -- add or delete an IPv4 route in pfinet, the GNU/Hurd's TCP/IP server.

   Debian GNU/Hurd has no "route" or "ip" command; pfinet knows the two requests, SIOCADDRT and SIOCDELRT.
   Build: gcc -O2 -Wall -o hurd-route hurd-route.c
   This program is free software; GNU General Public License, version 2 or later.  */

#include <arpa/inet.h>
#include <net/if.h>
#include <net/route.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

static void
usage (void)
{
  fprintf (stderr, "Usage: hurd-route add|del NETWORK/BITS INTERFACE [GATEWAY]\n"
	   "  hurd-route add 192.0.2.0/24 tun0\n"
	   "  hurd-route add 198.51.100.0/24 /dev/eth0 192.0.2.1\n"
	   "The routes are in /proc/route.\n");
  exit (2);
}

int
main (int argc, char **argv)
{
  struct ifrtreq r;
  struct in_addr dest, gateway;
  char *slash, *end;
  long bits = 32;
  int add, s;

  if (argc < 4 || argc > 5 || strlen (argv[3]) >= IF_NAMESIZE)
    usage ();
  add = ! strcmp (argv[1], "add");
  if (! add && strcmp (argv[1], "del"))
    usage ();

  slash = strchr (argv[2], '/');
  if (slash)
    {
      *slash++ = '\0';
      bits = strtol (slash, &end, 10);
      if (end == slash || *end || bits < 0 || bits > 32)
	usage ();
    }
  if (! inet_aton (argv[2], &dest) || (argc == 5 && ! inet_aton (argv[4], &gateway)))
    usage ();

  memset (&r, 0, sizeof r);
  strcpy (r.ifname, argv[3]);
  r.rt_dest = dest.s_addr;
  r.rt_mask = bits ? htonl (0xffffffffU << (32 - bits)) : 0;
  if (argc == 5)
    {
      r.rt_gateway = gateway.s_addr;
      r.rt_flags = RTF_GATEWAY;
    }

  s = socket (AF_INET, SOCK_DGRAM, 0);
  if (s < 0 || ioctl (s, add ? SIOCADDRT : SIOCDELRT, &r) < 0)
    {
      perror ("hurd-route");
      return 1;
    }
  close (s);
  return 0;
}
