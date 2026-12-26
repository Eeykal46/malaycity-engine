// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/launcher/ServerQuery.java, Android 5.0+ (API 21).
// Pertanyaan server SA-MP (paket 'i'): pemain, had, nama, ping. Padanan MCQuery.swift, dari launcher Android MALAYCITY lama.
// Paket: "SAMP" + 4 bait IP + port (little endian) + 'i'. Jawapan: 11 bait kepala yang sama + data.
package com.eeykal46.malaycity.launcher;

import org.json.JSONException;
import org.json.JSONObject;

import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.Inet4Address;
import java.net.InetAddress;
import java.nio.charset.Charset;

final class ServerQuery {
    private ServerQuery() {}

    private static final int HEADER = 11;

    /** Dua cubaan: UDP hilang paket, satu cubaan beri "offline" palsu pada data mudah alih. */
    static JSONObject query(String host, int port, int timeoutMs) {
        for (int attempt = 0; attempt < 2; attempt++) {
            try (DatagramSocket socket = new DatagramSocket()) {
                InetAddress address = ipv4(host);
                if (address == null) break;
                byte[] packet = new byte[HEADER];
                System.arraycopy(new byte[] {'S', 'A', 'M', 'P'}, 0, packet, 0, 4);
                System.arraycopy(address.getAddress(), 0, packet, 4, 4);
                packet[8] = (byte) port;
                packet[9] = (byte) (port >> 8);
                packet[10] = 'i';
                socket.setSoTimeout(timeoutMs);
                long sent = System.nanoTime();
                socket.send(new DatagramPacket(packet, packet.length, address, port));
                DatagramPacket answer = new DatagramPacket(new byte[2048], 2048);
                socket.receive(answer);
                long ping = (System.nanoTime() - sent) / 1_000_000L;
                JSONObject result = read(answer.getData(), answer.getLength(), ping);
                if (result != null) return result;
            } catch (Exception ignored) {
                // cuba sekali lagi
            }
        }
        JSONObject offline = new JSONObject();
        try {
            offline.put("online", false);
        } catch (JSONException ignored) {
        }
        return offline;
    }

    static JSONObject read(byte[] b, int n, long ping) throws JSONException {
        if (n < HEADER + 1 + 2 + 2 + 4 || b[10] != 'i') return null;
        int o = HEADER;
        boolean password = b[o] != 0;
        int players = u16(b, o + 1), max = u16(b, o + 3);
        long length = u16(b, o + 5) | (long) u16(b, o + 7) << 16;
        o += 9;
        // nama server SA-MP ialah bait CP1252, bukan UTF-8
        String name = length > 0 && o + length <= n ? new String(b, o, (int) length, Charset.forName("windows-1252")) : "";
        JSONObject out = new JSONObject();
        out.put("online", true);
        out.put("players", players);
        out.put("max", max);
        out.put("ping", ping);
        out.put("hostname", name);
        out.put("password", password);
        return out;
    }

    private static int u16(byte[] b, int at) {
        return (b[at] & 0xFF) | (b[at + 1] & 0xFF) << 8;
    }

    private static InetAddress ipv4(String host) throws Exception {
        for (InetAddress a : InetAddress.getAllByName(host)) if (a instanceof Inet4Address) return a;
        return null;  // paket SA-MP cuma ada 4 bait alamat
    }
}
