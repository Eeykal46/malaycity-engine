// Java, tools/android_check/LauncherTest.java: ujian kelas launcher Android di PC (JVM), tanpa telefon.
// Server HTTP tempatan yang boleh "rosak" ikut arahan (putus tengah jalan, abaikan Range, hantar bait salah, 416, 404), dan server
// UDP SA-MP palsu. Jalankan: tools/android_check/run.sh
package com.eeykal46.malaycity.launcher;

import android.os.StatFs;

import com.eeykal46.malaycity.Engine;
import com.sun.net.httpserver.HttpExchange;
import com.sun.net.httpserver.HttpServer;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.File;
import java.io.IOException;
import java.io.OutputStream;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.List;
import java.util.Map;
import java.util.Random;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CopyOnWriteArrayList;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.stream.Stream;

public final class LauncherTest {
    static final Map<String, byte[]> files = new ConcurrentHashMap<>();
    static final Map<String, String> fault = new ConcurrentHashMap<>();  // path -> kerosakan sekali
    static final List<String> requests = new CopyOnWriteArrayList<>();
    static volatile String manifest;
    static volatile int slowMs;
    static int checks, failed;

    static void check(boolean ok, String what) {
        checks++;
        if (ok) return;
        failed++;
        System.out.println("FAILED: " + what);
    }

    static byte[] random(int seed, int size) {
        byte[] b = new byte[size];
        new Random(seed).nextBytes(b);
        return b;
    }

    static String md5(byte[] b) throws Exception {
        StringBuilder out = new StringBuilder();
        for (byte x : MessageDigest.getInstance("MD5").digest(b)) out.append(String.format("%02x", x));
        return out.toString();
    }

    static void serve(HttpExchange e) throws IOException {
        String path = e.getRequestURI().getPath().substring(1), range = e.getRequestHeaders().getFirst("Range");
        requests.add(path + (range == null ? "" : " " + range));
        if (path.equals("manifest.php") || path.equals("launcher.json")) {
            byte[] b = path.equals("launcher.json") ? "{\"title\":\"x\"}".getBytes() : manifest == null ? null : manifest.getBytes(StandardCharsets.UTF_8);
            if (b == null) e.sendResponseHeaders(503, -1);
            else {
                e.sendResponseHeaders(200, b.length);
                e.getResponseBody().write(b);
            }
            e.close();
            return;
        }
        String name = path.startsWith("files/") ? path.substring(6) : "";
        byte[] all = files.get(name);
        if (all == null) {
            e.sendResponseHeaders(404, -1);
            e.close();
            return;
        }
        String broken = fault.remove(name);
        int from = 0;
        if (range != null && !"norange".equals(broken)) from = Integer.parseInt(range.replaceAll("bytes=(\\d+)-", "$1"));
        if ("416".equals(broken)) {
            e.sendResponseHeaders(416, -1);
            e.close();
            return;
        }
        byte[] body = Arrays.copyOfRange(all, from, all.length);
        if ("corrupt".equals(broken)) body[body.length / 2] ^= 0x55;
        if (from > 0) e.getResponseHeaders().add("Content-Range", "bytes " + from + "-" + (all.length - 1) + "/" + all.length);
        e.sendResponseHeaders(from > 0 ? 206 : 200, body.length);
        OutputStream out = e.getResponseBody();
        int end = "cut".equals(broken) ? body.length * 2 / 3 : body.length;
        for (int at = 0; at < end; at += 65536) {
            out.write(body, at, Math.min(65536, end - at));
            if (slowMs > 0) {
                out.flush();
                try {
                    Thread.sleep(slowMs);
                } catch (InterruptedException ignored) {
                }
            }
        }
        if (end < body.length) {
            out.flush();
            throw new IOException("cut");  // sambungan putus tanpa habis badan
        }
        e.close();
    }

    static JSONObject entry(String path, byte[] body, boolean keep) throws Exception {
        JSONObject o = new JSONObject().put("path", path).put("size", body.length).put("md5", md5(body));
        return keep ? o.put("keep", true) : o;
    }

    /** Manifest dari files sekarang + catatan tambahan. */
    static void publish(JSONObject app, JSONObject... extra) throws Exception {
        JSONArray list = new JSONArray();
        for (Map.Entry<String, byte[]> f : files.entrySet()) list.put(entry(f.getKey(), f.getValue(), f.getKey().endsWith(".keep")));
        for (JSONObject x : extra) list.put(x);
        JSONObject m = new JSONObject().put("files", list).put("server", new JSONObject().put("host", "10.1.2.3").put("port", 7777)
                .put("password", "secret").put("name", "MALAYCITY")).put("devDevices", new JSONArray().put("AB:CD:12:34:56:78"));
        if (app != null) m.put("app", app);
        manifest = m.toString();
    }

    static final class Recorder implements Downloader.Listener {
        final List<String> events = new CopyOnWriteArrayList<>();
        volatile JSONObject last;
        volatile CountDownLatch end = new CountDownLatch(1);
        volatile long maxDone;

        @Override public void onEvent(String event, JSONObject data) {
            if (event.equals("progress")) {
                maxDone = Math.max(maxDone, data.optLong("done"));
                check(data.optLong("done") >= 0 && data.optLong("done") <= data.optLong("total"), "progress within the total");
                return;
            }
            events.add(event);
            last = data;
        }

        @Override public void onBusy(boolean busy) {
            if (!busy) end.countDown();
        }

        String run(Downloader d, boolean all) throws Exception {
            end = new CountDownLatch(1);
            events.clear();
            d.download(all);
            if (!end.await(60, TimeUnit.SECONDS)) throw new IllegalStateException("the download did not end");
            return String.join(",", events);
        }
    }

    static boolean complete(File data) throws IOException {
        for (Map.Entry<String, byte[]> f : files.entrySet()) {
            Path p = data.toPath().resolve(f.getKey());
            if (!Files.isRegularFile(p) || (!f.getKey().endsWith(".keep") && !Arrays.equals(Files.readAllBytes(p), f.getValue()))) return false;
        }
        try (Stream<Path> all = Files.walk(data.toPath())) {
            return all.noneMatch(p -> p.toString().endsWith(LauncherConfig.PART_EXT));
        }
    }

    static long count(String start) {
        return requests.stream().filter(r -> r.startsWith(start)).count();
    }

    static void wipe(File folder) throws IOException {
        if (!folder.exists()) return;
        try (Stream<Path> all = Files.walk(folder.toPath())) {
            for (Path p : all.sorted(Comparator.reverseOrder()).toArray(Path[]::new)) Files.delete(p);
        }
    }

    static void downloads(File work) throws Exception {
        final File data = new File(work, "data"), priv = new File(work, "private");
        data.mkdirs();
        priv.mkdirs();
        files.put("texdb/gta3/gta3.pvr.dat", random(1, 3_000_000));
        files.put("texdb/gta3/gta3.etc.dat", random(2, 700_000));
        files.put("SAMP/main.scm", random(3, 12_345));
        files.put("audio/a b+c#1.osw", random(4, 200_001));
        files.put("anim/anim.img", random(5, 1_000_000));
        files.put("empty.txt", new byte[0]);
        files.put("Adjustable.cfg.keep", random(6, 999));
        long total = files.values().stream().mapToLong(b -> b.length).sum();

        // tiada internet, tiada salinan
        Https.server = null;
        Recorder rec = new Recorder();
        Downloader d = new Downloader(data, priv, "", rec);
        JSONObject r = d.check(1);
        check(r.getString("status").equals("offline") && !r.getBoolean("canPlay"), "offline without a saved manifest: " + r);
        check(rec.run(d, false).equals("dlerror"), "download without a file list gives dlerror");

        HttpServer http = HttpServer.create(new InetSocketAddress("127.0.0.1", 0), 0);
        http.createContext("/", LauncherTest::serve);
        http.setExecutor(Executors.newCachedThreadPool());
        http.start();
        Https.server = "http://127.0.0.1:" + http.getAddress().getPort() + "/";

        // manifest 503: "error", bukan "offline"
        r = d.check(1);
        check(r.getString("status").equals("error") && r.getString("message").contains("503"), "HTTP 503: " + r);

        // pemasangan baru; laluan jahat ditolak; alamat server tak didedahkan kepada halaman
        publish(null, new JSONObject().put("path", "../evil.txt").put("size", 1).put("md5", ""),
                new JSONObject().put("path", "/etc/evil").put("size", 1).put("md5", ""),
                new JSONObject().put("path", "a/../../evil").put("size", 1).put("md5", ""),
                new JSONObject().put("path", ".mc_index.json").put("size", 1).put("md5", ""));
        r = d.check(1);
        check(r.getString("status").equals("need") && r.getInt("count") == files.size() && r.getLong("bytes") == total && !r.getBoolean("update"),
                "new install: " + r);
        check(!r.toString().contains("10.1.2.3") && !r.toString().contains("secret"), "the page never gets the server address or password");
        check(d.server().getString("host").equals("10.1.2.3"), "PLAY gets the server address");
        fault.put("texdb/gta3/gta3.pvr.dat", "cut");      // putus: sambung dari situ
        fault.put("anim/anim.img", "corrupt");            // MD5 salah: buang dan ambil semula
        requests.clear();
        check(rec.run(d, false).equals("done"), "new install downloads: " + rec.events + " " + rec.last);
        check(complete(data), "all files right after the first download");
        check(rec.last.getLong("total") == total && rec.maxDone <= total, "progress never above the total");
        check(requests.contains("files/texdb/gta3/gta3.pvr.dat bytes=2000000-"), "the cut file continues where it stopped: " + requests);
        check(count("files/anim/anim.img") == 2 && !requests.contains("files/anim/anim.img bytes=1000000-"), "the damaged file is fetched again in full");
        check(!new File(work, "evil.txt").exists(), "nothing written outside the data folder");
        r = d.check(1);
        check(r.getString("status").equals("ok"), "complete: " + r);

        // app dibuka semula: indeks dari fail, tiada muat turun
        d = new Downloader(data, priv, "", rec);
        requests.clear();
        check(d.check(1).getString("status").equals("ok") && count("files/") == 0, "the next start only reads the manifest");

        // fail baru di hosting = kemas kini satu fail; fail pemain (keep) tak disentuh
        Files.write(data.toPath().resolve("Adjustable.cfg.keep"), "mine".getBytes());
        files.put("SAMP/main.scm", random(33, 12_345));
        files.put("Adjustable.cfg.keep", random(66, 1000));
        publish(null);
        r = d.check(1);
        check(r.getString("status").equals("need") && r.getInt("count") == 1 && r.getBoolean("update"), "one updated file: " + r);
        fault.put("SAMP/main.scm", "corrupt");
        check(rec.run(d, false).equals("done") && complete(data), "the update is installed");
        check(new String(Files.readAllBytes(data.toPath().resolve("Adjustable.cfg.keep"))).equals("mine"), "the player's own file stays");

        // fail rosak dengan saiz sama: Check & Repair
        byte[] bad = files.get("texdb/gta3/gta3.etc.dat").clone();
        bad[100] ^= 1;
        Files.write(data.toPath().resolve("texdb/gta3/gta3.etc.dat"), bad);
        requests.clear();
        check(rec.run(d, true).equals("done") && complete(data), "repair replaces the damaged file");
        check(count("files/") == 1, "repair downloads only the damaged file: " + requests);

        // server yang abaikan Range, dan 416
        Files.delete(data.toPath().resolve("anim/anim.img"));
        Files.write(data.toPath().resolve("anim/anim.img" + LauncherConfig.PART_EXT), Arrays.copyOf(files.get("anim/anim.img"), 400_000));
        fault.put("anim/anim.img", "norange");
        check(d.check(1).getInt("count") == 1 && rec.run(d, false).equals("done") && complete(data), "a host without Range works");
        Files.delete(data.toPath().resolve("anim/anim.img"));
        Files.write(data.toPath().resolve("anim/anim.img" + LauncherConfig.PART_EXT), Arrays.copyOf(files.get("anim/anim.img"), 400_000));
        fault.put("anim/anim.img", "416");
        check(rec.run(d, false).equals("done") && complete(data), "HTTP 416 starts the file again");
        // fail separuh yang dah penuh tapi belum ditukar nama (app ditutup tepat masa tu)
        Files.move(data.toPath().resolve("anim/anim.img"), data.toPath().resolve("anim/anim.img" + LauncherConfig.PART_EXT));
        requests.clear();
        check(rec.run(d, false).equals("done") && complete(data) && count("files/") == 0, "a finished part file is only checked");

        // berhenti di tengah, kemudian sambung
        files.put("big.img", random(7, 6_000_000));
        publish(null);
        check(d.check(1).getInt("count") == 1, "one new file");
        slowMs = 20;
        final Downloader running = d;
        new Thread(() -> {
            try {
                while (new File(data, "big.img" + LauncherConfig.PART_EXT).length() < 1_000_000) Thread.sleep(10);
            } catch (InterruptedException ignored) {
            }
            running.cancel();
        }).start();
        check(rec.run(d, false).equals("dlerror") && rec.last.getString("message").equals("Download stopped"), "stopped: " + rec.last);
        long kept = new File(data, "big.img" + LauncherConfig.PART_EXT).length();
        check(kept >= 1_000_000 && kept < 6_000_000, "the downloaded part is kept: " + kept);
        slowMs = 0;
        requests.clear();
        check(rec.run(d, false).equals("done") && complete(data) && requests.contains("files/big.img bytes=" + kept + "-"),
                "continues after a stop: " + requests);

        // muat turun kedua semasa yang pertama jalan = diabaikan
        files.put("two.img", random(8, 3_000_000));
        publish(null);
        d.check(1);
        slowMs = 10;
        rec.end = new CountDownLatch(1);
        rec.events.clear();
        d.download(false);
        d.download(false);
        rec.end.await(60, TimeUnit.SECONDS);
        Thread.sleep(200);
        slowMs = 0;
        check(String.join(",", rec.events).equals("done"), "a second download at the same time is ignored: " + rec.events);

        // fail hilang dari hosting: 4 cubaan kemudian ralat yang sebut nama fail
        files.put("gone.img", random(9, 1000));
        publish(null);
        files.remove("gone.img");
        d.check(1);
        long start = System.nanoTime();
        check(rec.run(d, false).equals("dlerror") && rec.last.getString("detail").contains("gone.img: HTTP 404"), "404: " + rec.last);
        System.out.printf("a missing file fails after %.0f s%n", (System.nanoTime() - start) / 1e9);

        // ruang tak cukup
        StatFs.free = 1000;
        check(rec.run(d, false).equals("nospace") && rec.last.getLong("free") == 1000, "no space: " + rec.last);
        StatFs.free = 1L << 40;

        // tiada internet, data lengkap = boleh main; tiada internet, fail kurang = tak boleh
        publish(null);
        check(d.check(1).getString("status").equals("ok"), "complete again");
        String address = Https.server;
        Https.server = null;
        r = new Downloader(data, priv, "", rec).check(1);
        check(r.getString("status").equals("offline") && r.getBoolean("canPlay"), "offline with all files: " + r);
        Files.delete(data.toPath().resolve("two.img"));
        r = new Downloader(data, priv, "", rec).check(1);
        check(r.getString("status").equals("offline") && !r.getBoolean("canPlay"), "offline with a missing file: " + r);
        Https.server = address;

        // mod pembangun: hanya fail yang tiada
        Files.write(data.toPath().resolve("SAMP/main.scm"), "my own script".getBytes());
        d = new Downloader(data, priv, "", rec);
        d.setDev("abcd12345678", true);
        r = d.check(1);
        check(r.getBoolean("dev") && r.getInt("count") == 1, "developer mode restores only missing files: " + r);
        check(rec.run(d, false).equals("done") && new String(Files.readAllBytes(data.toPath().resolve("SAMP/main.scm"))).equals("my own script"),
                "developer mode keeps changed files");
        d.setDev("0011223344ff", true);
        check(!d.check(1).getBoolean("dev") && !d.devAllowed(), "an unknown phone gets no developer mode");

        // versi app
        d.setDev("", false);
        d.download(false);
        Thread.sleep(700);
        publish(new JSONObject().put("minVersionCode", 1200).put("apkUrl", "https://malaycity.com/a.apk"));
        check(d.check(1100).getString("status").equals("app_required"), "an old app must update");
        publish(new JSONObject().put("minVersionCode", 24).put("latestVersionCode", 31));
        check(d.check(1100).getString("status").equals("ok"), "numbers of the old Android app ask for nothing");

        // indeks rosak: bina semula, tiada crash
        Files.write(new File(priv, LauncherConfig.INDEX_FILE).toPath(), "{\"half".getBytes());
        d = new Downloader(data, priv, "", rec);
        requests.clear();
        check(d.check(1100).getInt("count") > 0 && rec.run(d, false).equals("done") && count("files/") == 0, "a damaged index only verifies again");

        // hanya tekstur telefon ni
        wipe(data);
        data.mkdirs();
        d = new Downloader(data, new File(work, "private2"), "etc", rec);
        files.put("texdb/menu/menu.pvr.dat", random(10, 100));
        publish(null);
        d.check(1);
        check(rec.run(d, false).equals("done") && !new File(data, "texdb/gta3/gta3.pvr.dat").exists()
                && new File(data, "texdb/gta3/gta3.etc.dat").exists() && new File(data, "texdb/menu/menu.pvr.dat").exists(), "textures of one GPU type");

        // set yang game tak pernah buka: tak dimuat turun di mana-mana telefon
        String[] never = {"texdb/samp/samp.unc.dat", "texdb/txd/txd.360.toc", "texdb/menu/menu.etc.dat", "texdb/playerhi/playerhi.pvr.dat"};
        for (int i = 0; i < never.length; i++) files.put(never[i], random(20 + i, 5000 + i));
        publish(null);
        r = d.check(1);
        check(r.getString("status").equals("ok"), "files the game never opens are not asked for: " + r);
        // telefon yang dah ada semua jenis dari versi lama: yang tak diperlukan dibuang, yang lain kekal
        final File old = new File(work, "old"), oldPriv = new File(work, "private3");
        old.mkdirs();
        oldPriv.mkdirs();
        d = new Downloader(old, oldPriv, "", rec);
        d.check(1);
        check(rec.run(d, false).equals("done") && new File(old, "texdb/gta3/gta3.pvr.dat").exists() && new File(old, "texdb/gta3/gta3.etc.dat").exists(),
                "every GPU type when the type is not known");
        JSONObject verified = new JSONObject(TextFiles.read(new File(oldPriv, LauncherConfig.INDEX_FILE)));
        for (String path : never) {  // versi lama ambil ni juga
            new File(old, path).getParentFile().mkdirs();
            Files.write(old.toPath().resolve(path), files.get(path));
            verified.put(path, "x:1");
        }
        verified.put("texdb/old/old.dxt.dat", "x:1").put("audio/old.osw", "x:1").put("../outside.pvr.dat", "x:1");
        TextFiles.write(new File(oldPriv, LauncherConfig.INDEX_FILE), verified.toString());
        for (String path : new String[] {"texdb/old/old.dxt.dat", "audio/old.osw", "texdb/mine.dxt.png", "texdb/gta3/gta3.pvr.dat.mcpart", "../outside.pvr.dat"}) {
            new File(old, path).getParentFile().mkdirs();
            Files.write(old.toPath().resolve(path), new byte[7]);
        }
        d = new Downloader(old, oldPriv, "etc", rec);
        d.setDev("AB:CD:12:34:56:78", true);
        check(d.check(1).getBoolean("dev") && new File(old, "texdb/gta3/gta3.pvr.dat").exists(), "developer mode removes nothing");
        d.setDev("", false);
        requests.clear();
        r = d.check(1);
        check(r.getString("status").equals("ok") && count("files/") == 0, "nothing to download after the spare types are gone: " + r);
        boolean gone = !new File(old, "texdb/gta3/gta3.pvr.dat").exists() && !new File(old, "texdb/gta3/gta3.pvr.dat.mcpart").exists()
                && !new File(old, "texdb/old/old.dxt.dat").exists();
        for (String path : never) gone &= !new File(old, path).exists();
        check(gone, "textures this phone does not use are removed");
        check(new File(old, "texdb/gta3/gta3.etc.dat").exists() && new File(old, "texdb/menu/menu.pvr.dat").exists() && new File(old, "SAMP/main.scm").exists()
                && new File(old, "audio/old.osw").exists() && new File(old, "texdb/mine.dxt.png").exists() && new File(work, "outside.pvr.dat").exists(),
                "everything else stays, also files the hosting no longer has");
        d = new Downloader(old, oldPriv, "", rec);
        check(d.check(1).getInt("count") == 1, "another GPU type (new phone, new driver) downloads only that type");
        for (String path : never) files.remove(path);
        publish(null);
        check(Downloader.fetchContent(priv).getString("title").equals("x") && Downloader.cachedContent(priv) != null, "launcher.json and its copy");
        for (String line : Engine.LOG) check(!line.contains("10.1.2.3") && !line.contains("secret"), "address or password in the log: " + line);
        http.stop(0);
    }

    static void settings(File work) throws Exception {
        File data = new File(work, "settings");
        new File(data, "SAMP").mkdirs();
        Path ini = data.toPath().resolve("SAMP/settings.ini");
        Files.write(ini, "[client]\r\nname = Old_Name\r\nhost=1.2.3.4\r\nport=7777\r\npassword=pw=1\r\n[gui]\r\nFPSLimit=90\r\nfps=1\r\n; note\r\nmine=a=b\r\n".getBytes());
        SettingsFile s = new SettingsFile(data);
        JSONObject all = s.readAll();
        check(all.getInt("fpsLimit") == 90 && all.getBoolean("fpsCounter") && all.getInt("chatLines") == 6 && s.nick().equals("Old_Name"), "settings.ini read: " + all);
        check(s.set("chatLines", "12") && s.set("radarRect", "true") && !s.set("unknown", "1") && !s.set("chatLines", "x"), "settings written");
        s.writeClient("New_Name");
        String text = new String(Files.readAllBytes(ini));
        check(text.contains("name=New_Name") && !text.contains("host") && !text.contains("password") && text.contains("mine=a=b")
                && text.contains("ChatMaxMessages=12") && text.contains("radarrect=true"), "settings.ini:\n" + text);
        check(new SettingsFile(new File(work, "none")).readAll().getInt("fpsLimit") == 60, "defaults without a file");
        for (String good : new String[] {"Abc", "Eeykal_46", "[MC]Ali.b$@=()"}) check(LauncherConfig.validNick(good), good);
        for (String bad : new String[] {"", "ab", "a b c", "abcdefghijklmnopqrstu", "nama!", null}) check(!LauncherConfig.validNick(bad), "" + bad);
    }

    static void query() throws Exception {
        final AtomicBoolean first = new AtomicBoolean(true);
        try (DatagramSocket server = new DatagramSocket(0, InetAddress.getByName("127.0.0.1"))) {
            Thread t = new Thread(() -> {
                try {
                    while (true) {
                        DatagramPacket p = new DatagramPacket(new byte[64], 64);
                        server.receive(p);
                        if (first.getAndSet(false)) continue;  // paket pertama hilang
                        byte[] name = "Bandar Caf\u00e9".getBytes("windows-1252"), out = Arrays.copyOf(p.getData(), 11 + 9 + name.length);
                        byte[] info = {1, (byte) 0x2C, 1, (byte) 0xE8, 3, (byte) name.length, 0, 0, 0};
                        System.arraycopy(info, 0, out, 11, 9);
                        System.arraycopy(name, 0, out, 20, name.length);
                        server.send(new DatagramPacket(out, out.length, p.getSocketAddress()));
                    }
                } catch (IOException closed) {
                    // ujian tamat
                }
            });
            t.setDaemon(true);
            t.start();
            JSONObject r = ServerQuery.query("127.0.0.1", server.getLocalPort(), 400);
            check(r.getBoolean("online") && r.getInt("players") == 300 && r.getInt("max") == 1000 && r.getBoolean("password")
                    && r.getString("hostname").equals("Bandar Caf\u00e9"), "server query: " + r);
        }
        check(!ServerQuery.query("127.0.0.1", 9, 100).getBoolean("online"), "no answer = offline");
        check(ServerQuery.read(new byte[12], 12, 1) == null, "short answer ignored");
    }

    public static void main(String[] args) throws Exception {
        File work = Files.createTempDirectory("mc-launcher-test").toFile();
        try {
            downloads(work);
            settings(work);
            query();
        } catch (Throwable e) {
            e.printStackTrace();
            failed++;
        } finally {
            wipe(work);
        }
        System.out.println(checks + " checks, " + failed + " failed");
        List<String> tail = new ArrayList<>(Engine.LOG);
        if (failed > 0) for (String line : tail.subList(Math.max(0, tail.size() - 60), tail.size())) System.out.println("  log: " + line);
        System.exit(failed == 0 ? 0 : 1);
    }
}
