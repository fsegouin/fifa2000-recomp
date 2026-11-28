#ifndef FIFA2000_NETPLAY_HOST_H
#define FIFA2000_NETPLAY_HOST_H

#include "fifa2000_netplay_contract.h"
#include "mod_netplay.h"

/* The host simulation catalog of the title's netplay profile: one rule,
 * offered only in the context its contract in netplay/ was qualified in. */
int fifa2000_netplay_host_profiles(const PSXModNetplayHostStartup *context,
                                   PSXHostProfileCatalog *out);

#endif
