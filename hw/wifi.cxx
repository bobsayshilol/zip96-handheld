#include "hw/wifi.h"

#include <cyw43_ll.h>
#include <pico/cyw43_arch.h>
#include <pico/assert.h>
#include <lwip/apps/http_client.h>

// TODO: moar logging messages for debugging

namespace hw::wifi {

namespace {

enum class Mode {
    Inactive,
    Searching,
    Client,
    Server,
} s_mode = Mode::Inactive;

uint32_t to_cyw43(AuthType auth) {
    switch (auth) {
        case AuthType::OPEN:              return CYW43_AUTH_OPEN;
        case AuthType::WPA_TKIP_PSK:      return CYW43_AUTH_WPA_TKIP_PSK;
        case AuthType::WPA2_AES_PSK:      return CYW43_AUTH_WPA2_AES_PSK;
        case AuthType::WPA2_MIXED_PSK:    return CYW43_AUTH_WPA2_MIXED_PSK;
        case AuthType::WPA3_SAE_AES_PSK:  return CYW43_AUTH_WPA3_SAE_AES_PSK;
        case AuthType::WPA3_WPA2_AES_PSK: return CYW43_AUTH_WPA3_WPA2_AES_PSK;
    }
    hard_assert(!"Unknown type");
    return CYW43_AUTH_OPEN;
}

} // namespace

WifiStatus get_status() {
    int status = CYW43_LINK_DOWN;
    switch (s_mode) {
        case Mode::Searching:
        case Mode::Client:
            status = cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA);
            break;

        case Mode::Server:
            status = cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_AP);
            break;

        case Mode::Inactive:
            break;
    }

    switch (status) {
        case CYW43_LINK_DOWN:
            return WifiStatus::Idle;
        case CYW43_LINK_JOIN:
        case CYW43_LINK_NOIP:
            return WifiStatus::ClientConnecting;
        case CYW43_LINK_UP:
            return s_mode == Mode::Server ? WifiStatus::ServerHosting : WifiStatus::ClientConnected;
        case CYW43_LINK_FAIL:
        case CYW43_LINK_NONET:
        case CYW43_LINK_BADAUTH:
            return WifiStatus::ClientBadAuth;
    }
    hard_assert(!"");
    return WifiStatus::Idle;
}

//

namespace client {

namespace {

void result_fn(void *arg, httpc_result_t httpc_result, u32_t rx_content_len, u32_t srv_res, err_t err) {
    hard_assert(arg != nullptr);
    RequestState * state = static_cast<RequestState*>(arg);
    state->finished = true;
}

err_t recv_fn(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err) {
    hard_assert(arg != nullptr);
    RequestState * state = static_cast<RequestState*>(arg);

    // Pass the data to the callback.
    for (pbuf * iter = p; iter; iter = iter->next) {
        state->on_data(state->ud, iter->len, iter->payload);
    }

    // We're done with the buffer.
    altcp_recved(tpcb, p->tot_len);
    pbuf_free(p);
    return ERR_OK;
}

const httpc_connection_t s_settings {
    .proxy_addr = {},
    .proxy_port = 0,
    .use_proxy = 0,
    .result_fn = result_fn,
    .headers_done_fn = nullptr, // TODO: get content length from this
};

} // namespace

void search(void * ud, SearchHandler handler) {
    // TODO
}

bool connect(const char * ssid, const char * pw, AuthType auth) {
    if (s_mode != Mode::Inactive) return false;

    cyw43_arch_enable_sta_mode();
    const int connect_error = cyw43_arch_wifi_connect_async(ssid, pw, to_cyw43(auth));
    hard_assert(connect_error == 0);

    s_mode = Mode::Client;
    return true;
}

bool url_request(RequestState * request) {
    if (s_mode != Mode::Client) return false;
    if (get_status() != WifiStatus::ClientConnected) return false;

    // Kick off the request
    request->finished = false;
    const err_t err = httpc_get_file_dns(request->host, request->port, request->path, &s_settings, recv_fn, request, nullptr);
    return err == ERR_OK;
}

void disconnect() {
    if (s_mode != Mode::Client) return;

    cyw43_arch_disable_sta_mode();
    s_mode = Mode::Inactive;
}

} // namespace client

} // namespace hw::wifi
