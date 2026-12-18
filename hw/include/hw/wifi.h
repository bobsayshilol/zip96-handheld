#pragma once

#include <cstddef>
#include <cstdint>

namespace hw::wifi {

enum class AuthType {
    OPEN,
    WPA_TKIP_PSK,
    WPA2_AES_PSK,
    WPA2_MIXED_PSK,
    WPA3_SAE_AES_PSK,
    WPA3_WPA2_AES_PSK,
};

enum class WifiStatus {
    Idle,
    // Client states.
    ClientConnecting,
    ClientConnected,
    ClientBadAuth,
    // Server states.
    ServerHosting,
};
WifiStatus get_status();

namespace client {

using SearchHandler = void(*)(void * ud, const char * ssid);

struct RequestState {
    // What to request.
    const char * host;
    const char * path;
    uint16_t port;

    // How to handle it.
    void * ud;
    void (*on_data)(void * ud, uint16_t data_size, const void * data);

    // Current state.
    bool finished;
};

void search(void * ud, SearchHandler handler);
bool connect(const char * ssid, const char * pw, AuthType auth);
bool url_request(RequestState * request);
void disconnect();

} // namespace client

#if 0
namespace server {

using RequestHandler = void(*)(void * ud, const char *path); // TODO: more args

bool host(const char *ssid, const char *pw, AuthType auth, void * ud, RequestHandler handler);
void shutdown();

} // namespace server
#endif

} // namespace hw::wifi

