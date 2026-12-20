#pragma once
#include <stdexcept>

struct netif {
  bool registered = false;
  bool dhcp = false;
};
inline netif station;
struct CYW43 { static inline netif *_netif = nullptr; };
inline int netif_get_index(netif *) { return 1; }
inline netif *netif_get_by_index(int) { return station.registered ? &station : nullptr; }
inline void netif_remove(netif *iface) {
  if (!iface->registered) throw std::runtime_error("duplicate interface removal");
  iface->registered = false;
}
inline void dhcp_release_and_stop(netif *iface) { iface->dhcp = false; }
inline void dhcp_cleanup(netif *) {}
