#ifndef NAVY_SYS_UTSNAME_H
#define NAVY_SYS_UTSNAME_H

/* Declarations needed by BusyBox libbb; unused Linux helpers are discarded. */
struct utsname {
  char sysname[65], nodename[65], release[65], version[65], machine[65];
  char domainname[65];
};
int uname(struct utsname *buf);

#endif
