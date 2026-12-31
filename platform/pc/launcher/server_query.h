// C++17, platform/pc/launcher/server_query.h, Windows (PC). Pertanyaan server SA-MP (paket 'i'): pemain, had, nama, ping. Padanan
// ServerQuery.java (Android) dan MCQuery.swift (iOS).
#pragma once

#include <string>

namespace mcpc
{
// JSON untuk event "query" halaman launcher: {"online":false} atau {"online":true,"players":..,"max":..,"ping":..,"hostname":..,"password":..}.
// Menyekat thread sampai dua kali wait_ms. Host dan port tak pernah masuk log.
std::string query_server(const std::string &host, int port, int wait_ms);
// "host:port" yang dikemaskan halaman launcher. false = bukan alamat
bool split_address(const std::string &address, std::string &host, int &port);
}  // namespace mcpc
