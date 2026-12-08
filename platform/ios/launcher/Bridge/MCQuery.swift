//
//  MCQuery.swift
//  MalayCity
//
//  Pertanyaan server SA-MP (paket 'i'): pemain, had, nama, ping.
//  Padanan McQuery.java - protokol yang SAMA, bait demi bait.
//
//  Paket dihantar: "SAMP" + 4 bait IP + port (little endian) + 'i'.
//  Jawapan: 10 bait pengepala (SAMP + IP + port) + 'i' + data.
//

import Darwin
import Foundation

enum MCQuery {

    /// +1 bait di hadapan: 11 = pengepala 10 + jenis 'i'.
    private static let headerLen = 11

    static func query(host: String, port: Int, timeout: TimeInterval) -> [String: Any] {
        var out: [String: Any] = ["online": false]
        if host.isEmpty { return out }

        // Java cuba 2 kali (McQuery.java:19). UDP hilang paket; satu
        // percubaan memberi "luar talian" palsu pada rangkaian mudah alih.
        for _ in 0..<2 {
            guard let addr = resolveIPv4(host) else { return out }
            let sock = socket(AF_INET, SOCK_DGRAM, 0)
            if sock < 0 { continue }
            defer { close(sock) }

            var tv = timeval(tv_sec: Int(timeout), tv_usec: 0)
            setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, socklen_t(MemoryLayout<timeval>.size))

            var ip = addr
            var pkt = [UInt8](repeating: 0, count: headerLen)
            pkt[0] = UInt8(ascii: "S"); pkt[1] = UInt8(ascii: "A")
            pkt[2] = UInt8(ascii: "M"); pkt[3] = UInt8(ascii: "P")
            withUnsafeBytes(of: &ip) { raw in
                for i in 0..<4 { pkt[4 + i] = raw[i] }
            }
            pkt[8] = UInt8(port & 0xFF)
            pkt[9] = UInt8((port >> 8) & 0xFF)
            pkt[10] = UInt8(ascii: "i")

            var dst = sockaddr_in()
            dst.sin_len = UInt8(MemoryLayout<sockaddr_in>.size)
            dst.sin_family = sa_family_t(AF_INET)
            dst.sin_port = in_port_t(UInt16(port).bigEndian)
            dst.sin_addr = ip

            let t0 = DispatchTime.now().uptimeNanoseconds

            let sent: Int = withUnsafePointer(to: &dst) { dptr in
                dptr.withMemoryRebound(to: sockaddr.self, capacity: 1) { sa in
                    pkt.withUnsafeBufferPointer { b in
                        sendto(sock, b.baseAddress, b.count, 0, sa,
                               socklen_t(MemoryLayout<sockaddr_in>.size))
                    }
                }
            }
            if sent < 0 { continue }

            var buf = [UInt8](repeating: 0, count: 2048)
            var from = sockaddr_in()
            var fromLen = socklen_t(MemoryLayout<sockaddr_in>.size)
            let n: Int = withUnsafeMutablePointer(to: &from) { fptr in
                fptr.withMemoryRebound(to: sockaddr.self, capacity: 1) { sa in
                    buf.withUnsafeMutableBufferPointer { b in
                        recvfrom(sock, b.baseAddress, b.count, 0, sa, &fromLen)
                    }
                }
            }
            if n < 0 { continue }

            let ping = Int((DispatchTime.now().uptimeNanoseconds - t0) / 1_000_000)

            // Saiz minimum: pengepala + pass(1) + players(2) + max(2) + len(4)
            if n < headerLen + 1 + 2 + 2 + 4 { continue }
            if buf[10] != UInt8(ascii: "i") { continue }

            var o = headerLen
            let pass = buf[o]; o += 1
            let players = Int(buf[o]) | (Int(buf[o + 1]) << 8); o += 2
            let maxPlayers = Int(buf[o]) | (Int(buf[o + 1]) << 8); o += 2
            let hl = Int(buf[o]) | (Int(buf[o + 1]) << 8)
                    | (Int(buf[o + 2]) << 16) | (Int(buf[o + 3]) << 24); o += 4

            var hostname = ""
            if hl > 0 && o + hl <= n {
                // windows-1252 (McQuery.java:45), bukan UTF-8: nama server
                // SA-MP ialah bait CP1252 dan UTF-8 akan jadi "" atau rosak.
                let bytes = Array(buf[o..<(o + hl)])
                hostname = String(data: Data(bytes), encoding: .windowsCP1252)
                    ?? String(decoding: bytes, as: UTF8.self)
            }

            out["online"] = true
            out["players"] = players
            out["max"] = maxPlayers
            out["ping"] = ping
            out["hostname"] = hostname
            out["password"] = pass != 0
            return out
        }
        return out
    }

    /// Java: InetAddress.getAllByName() lalu ambil yang IPv4 sahaja
    /// (McQuery.java:22). IPv6 dibuang kerana paket SA-MP hanya ada 4 bait
    /// ruang alamat.
    private static func resolveIPv4(_ host: String) -> in_addr? {
        var hints = addrinfo()
        hints.ai_family = AF_INET
        hints.ai_socktype = SOCK_DGRAM
        var res: UnsafeMutablePointer<addrinfo>?
        guard getaddrinfo(host, nil, &hints, &res) == 0, let first = res else { return nil }
        defer { freeaddrinfo(first) }
        var cur: UnsafeMutablePointer<addrinfo>? = first
        while let p = cur {
            if let sa = p.pointee.ai_addr, sa.pointee.sa_family == sa_family_t(AF_INET) {
                return sa.withMemoryRebound(to: sockaddr_in.self, capacity: 1) {
                    $0.pointee.sin_addr
                }
            }
            cur = p.pointee.ai_next
        }
        return nil
    }
}
