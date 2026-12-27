// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/launcher/Downloader.java, Android 5.0+ (API 21).
// Fail game dari hosting. Tingkah laku sama dengan MCDownloader.swift (iOS), dari launcher Android MALAYCITY lama:
//  - manifest = senarai fail {path, size, md5, gpu?, keep?} + server + versi app
//  - fail yang dah disahkan dicatat dalam indeks peribadi (path -> md5:saiz), jadi semakan seterusnya tak perlu hash semula
//  - muat turun bersambung (HTTP Range) ke <fail>.mcpart, saiz + MD5 disahkan, baru ditukar nama
//  - mod pembangun (suis + ID peranti dalam manifest "devDevices"): hanya fail yang TIADA dimuat turun, fail diubah dikekalkan
//  - tekstur yang telefon ni tak perlukan (GPU lain, tak pernah dibuka game) tak dimuat turun, dan yang dah ada dibuang (tidy)
// Belum (sama dengan iOS): fail dikunci ("lock").
package com.eeykal46.malaycity.launcher;

import android.os.StatFs;

import com.eeykal46.malaycity.Engine;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicLong;

final class Downloader {
    interface Listener {
        void onEvent(String event, JSONObject data);

        /** Muat turun mula / berhenti: skrin kekal hidup, app diberi masa bila ditinggalkan. */
        void onBusy(boolean busy);
    }

    private final File root;
    private final File priv;
    private final String gpu;
    private final Listener listener;

    private final Map<String, String> index = new HashMap<>();
    private final Object saveLock = new Object();
    private volatile JSONObject manifest;
    private volatile List<GameFile> files = new ArrayList<>();
    private final AtomicBoolean running = new AtomicBoolean();
    private volatile boolean cancelled;

    private volatile String deviceId = "";
    private volatile boolean devWanted, devActive;

    Downloader(File dataRoot, File privateFolder, String gpuType, Listener listener) {
        root = dataRoot;
        priv = privateFolder;
        gpu = gpuType;
        this.listener = listener;
        loadIndex();
    }

    void cancel() {
        cancelled = true;
    }

    JSONObject server() {
        JSONObject m = manifest;
        return m == null ? null : m.optJSONObject("server");
    }

    // ---- indeks fail yang dah disahkan

    private void loadIndex() {
        String text = TextFiles.read(new File(priv, LauncherConfig.INDEX_FILE));
        if (text == null) return;
        try {
            JSONObject o = new JSONObject(text);
            JSONArray names = o.names();
            for (int i = 0; names != null && i < names.length(); i++) index.put(names.getString(i), o.getString(names.getString(i)));
        } catch (JSONException e) {
            Engine.log("index damaged, built again: " + e.getMessage());
            index.clear();
        }
    }

    private void saveIndex() {
        String text;
        synchronized (index) {
            text = new JSONObject(index).toString();
        }
        synchronized (saveLock) {
            try {
                TextFiles.write(new File(priv, LauncherConfig.INDEX_FILE), text);
            } catch (IOException e) {
                Engine.log("saving index failed: " + e.getMessage());
            }
        }
    }

    private boolean ok(GameFile f) {
        File file = new File(root, f.path);
        if (!file.isFile()) return false;
        if (f.keep) return true;
        if (file.length() != f.size) return false;
        synchronized (index) {
            return f.key().equals(index.get(f.path));
        }
    }

    private List<GameFile> missing(List<GameFile> list) {
        List<GameFile> out = new ArrayList<>();
        for (GameFile f : list) if (devActive ? !new File(root, f.path).isFile() : !ok(f)) out.add(f);
        return out;
    }

    private static long sum(List<GameFile> list) {
        long total = 0;
        for (GameFile f : list) total += f.size;
        return total;
    }

    /**
     * Buang tekstur yang telefon ni tak perlukan dan launcher dah muat turun dulu (semua jenis GPU, set yang game tak buka): ikut nama fail
     * sahaja, dari senarai hosting dan indeks. Fail lain tak pernah disentuh, walaupun dah tiada di hosting.
     */
    private void tidy(JSONObject m) {
        Set<String> spare = new HashSet<>();
        JSONArray list = m.optJSONArray("files");
        for (int i = 0; list != null && i < list.length(); i++) {
            JSONObject f = list.optJSONObject(i);
            if (f != null && !GameFile.wanted(f.optString("path", ""), f.optString("gpu", ""), gpu)) spare.add(f.optString("path", ""));
        }
        synchronized (index) {
            for (String path : index.keySet()) if (!GameFile.wanted(path, "", gpu)) spare.add(path);
        }
        int count = 0;
        long bytes = 0;
        for (String path : spare) {
            if (!GameFile.safePath(path) || !path.toLowerCase(Locale.ROOT).startsWith("texdb/")) continue;
            for (File file : new File[] {new File(root, path), new File(root, path + LauncherConfig.PART_EXT)}) {
                long size = file.length();
                if (!file.isFile() || !file.delete()) continue;
                count++;
                bytes += size;
            }
        }
        boolean changed;
        synchronized (index) {
            changed = index.keySet().removeAll(spare);
        }
        if (changed) saveIndex();
        if (count > 0) Engine.log(String.format(Locale.ROOT, "removed %d texture files this phone does not use, %.1f MB", count, bytes / 1048576.0));
    }

    // ---- mod pembangun

    void setDev(String id, boolean wanted) {
        deviceId = id;
        devWanted = wanted;
    }

    boolean devActive() {
        return devActive;
    }

    private static String cleanId(String id) {
        return String.valueOf(id).toLowerCase(Locale.ROOT).replaceAll("[^0-9a-f]", "");
    }

    boolean devAllowed() {
        JSONObject m = manifest;
        JSONArray list = m == null ? null : m.optJSONArray("devDevices");
        String id = cleanId(deviceId);
        if (list == null || id.length() < 8) return false;
        for (int i = 0; i < list.length(); i++) if (id.equals(cleanId(list.optString(i, "")))) return true;
        return false;
    }

    // ---- kandungan launcher (launcher.json)

    static JSONObject cachedContent(File priv) {
        String text = TextFiles.read(new File(priv, LauncherConfig.CONTENT_CACHE));
        try {
            return text == null ? null : new JSONObject(text);
        } catch (JSONException e) {
            return null;
        }
    }

    /** null = gagal (tiada internet, atau bukan JSON): salinan lama yang elok tak ditimpa. */
    static JSONObject fetchContent(File priv) {
        try {
            String text = Https.text(LauncherConfig.CONTENT_URL, 8000, 10000);  // fail kecil: jangan buat pemain tunggu lama
            JSONObject content = new JSONObject(text);
            TextFiles.write(new File(priv, LauncherConfig.CONTENT_CACHE), text);
            return content;
        } catch (IOException | JSONException e) {
            Engine.log("launcher.json failed: " + e.getMessage());
            return null;
        }
    }

    // ---- semakan (thread latar)

    JSONObject check(int versionCode) {
        JSONObject r = new JSONObject();
        try {
            check(versionCode, r);
        } catch (JSONException | IOException e) {
            Engine.log("check failed: " + e);
            try {
                r.put("status", "error");
                r.put("message", "Manifest corrupt: " + e.getMessage());
                r.put("canPlay", false);
            } catch (JSONException ignored) {
            }
        }
        return r;
    }

    private void check(int versionCode, JSONObject r) throws JSONException, IOException {
        final File cache = new File(priv, LauncherConfig.MANIFEST_CACHE);
        String text = null, source = LauncherConfig.MANIFEST_URL;
        IOException failure = null;
        for (String url : new String[] {LauncherConfig.MANIFEST_URL, LauncherConfig.MANIFEST_FALLBACK}) {
            try {
                String t = Https.text(url, LauncherConfig.CONNECT_TIMEOUT_MS, LauncherConfig.READ_TIMEOUT_MS);
                new JSONObject(t);  // JSON sah sebelum masuk cache
                text = t;
                source = url;
                break;
            } catch (IOException | JSONException e) {
                Engine.log("manifest " + url.substring(url.lastIndexOf('/') + 1) + " failed: " + e.getMessage());
                if (failure == null) failure = e instanceof IOException ? (IOException) e : new IOException("not JSON");
            }
        }
        final boolean online = text != null;
        if (online) {
            TextFiles.write(cache, text);
        } else {
            boolean http = String.valueOf(failure.getMessage()).startsWith("HTTP");
            r.put("message", http ? "Update server: " + failure.getMessage() : "No internet connection");
            text = TextFiles.read(cache);
            if (text == null) {
                r.put("status", http ? "error" : "offline");
                r.put("canPlay", false);
                return;
            }
        }

        JSONObject m = new JSONObject(text);
        List<GameFile> list = parse(m, source);
        manifest = m;
        files = list;
        devActive = devWanted && devAllowed();
        if (devActive) Engine.log("DEVELOPER MODE ACTIVE - local files are not restored");
        r.put("dev", devActive);
        if (online && !devActive && !running.get()) tidy(m);
        JSONObject server = m.optJSONObject("server");
        if (server != null) r.put("server", new JSONObject().put("name", server.optString("name", "MALAYCITY")));  // alamat tak didedahkan
        if (m.optJSONArray("news") != null) r.put("news", m.getJSONArray("news"));
        if (m.optJSONObject("links") != null) r.put("links", m.getJSONObject("links"));

        List<GameFile> need = missing(list);
        if (!online) {
            r.put("status", "offline");
            r.put("canPlay", need.isEmpty());
            return;
        }
        JSONObject app = m.optJSONObject("app");
        if (app != null) {
            r.put("apkUrl", app.optString("apkUrl", ""));
            if (app.optInt("minVersionCode", 0) > versionCode) {
                r.put("status", "app_required");
                return;
            }
        }
        if (!need.isEmpty()) {
            r.put("status", "need");
            r.put("count", need.size());
            r.put("bytes", sum(need));
            synchronized (index) {
                r.put("update", !index.isEmpty());  // kemas kini, bukan pemasangan baru (tajuk skrin muat turun)
            }
            return;
        }
        r.put("status", app != null && app.optInt("latestVersionCode", 0) > versionCode ? "app_update" : "ok");
    }

    private List<GameFile> parse(JSONObject m, String source) throws JSONException, IOException {
        URL base = new URL(new URL(source), m.optString("baseUrl", "files/"));
        JSONArray list = m.getJSONArray("files");
        List<GameFile> out = new ArrayList<>(list.length());
        for (int i = 0; i < list.length(); i++) {
            JSONObject f = list.getJSONObject(i);
            String path = f.optString("path", "");
            if (!GameFile.safePath(path)) {
                Engine.log("manifest path refused: " + path);
                continue;
            }
            if (!GameFile.wanted(path, f.optString("gpu", ""), gpu)) continue;
            out.add(new GameFile(path, f.getLong("size"), f.optString("md5", "").toLowerCase(Locale.ROOT),
                    f.optBoolean("keep", false), base));
        }
        return out;
    }

    // ---- muat turun

    /** Kemajuan yang dikongsi thread muat turun dan thread pelapor. */
    private static final class Progress {
        final AtomicLong done = new AtomicLong();
        volatile String file = "", phase = "download";
        private String failure;

        synchronized void fail(String message) {
            if (failure == null) failure = message;
        }

        synchronized String failure() {
            return failure;
        }
    }

    /** Pulang serta-merta. verifyAll = hash semula SEMUA fail ("Check & Repair Files"). */
    void download(boolean verifyAll) {
        if (!running.compareAndSet(false, true)) return;
        cancelled = false;
        new Thread(() -> {
            listener.onBusy(true);
            try {
                run(verifyAll);
            } finally {
                listener.onBusy(false);
                running.set(false);
            }
        }, "mc-download").start();
    }

    private void run(boolean verifyAll) {
        List<GameFile> list = files;
        if (list.isEmpty()) {
            JSONObject c = check(Integer.MAX_VALUE);  // belum semak
            list = files;
            if (list.isEmpty()) {
                error("No file list", c.optString("message", "Check your internet connection."));
                return;
            }
        }
        List<GameFile> need;
        if (verifyAll) {
            synchronized (index) {
                index.clear();
            }
            saveIndex();
            need = new ArrayList<>();
            for (GameFile f : list) if (!f.keep || !new File(root, f.path).isFile()) need.add(f);
        } else {
            need = missing(list);
        }

        // ruang storan: hanya bait yang belum ada dalam telefon (fail yang saiznya betul mungkin cuma perlu disahkan)
        long fetch = 0;
        for (GameFile f : need) {
            if (new File(root, f.path).length() == f.size) continue;
            long have = part(f).length();
            fetch += f.size - (have < f.size ? have : 0);
        }
        root.mkdirs();
        long free = new StatFs(root.getPath()).getAvailableBytes();
        if (fetch + LauncherConfig.SPACE_MARGIN > free) {
            JSONObject d = new JSONObject();
            try {
                d.put("need", fetch + LauncherConfig.SPACE_MARGIN);
                d.put("free", free);
            } catch (JSONException ignored) {
            }
            listener.onEvent("nospace", d);
            return;
        }
        runParallel(need, sum(need));
    }

    private void runParallel(List<GameFile> need, long total) {
        final Progress progress = new Progress();
        Engine.log(String.format(Locale.ROOT, "download started: %d files, %.1f MB, %d in parallel", need.size(), total / 1048576.0,
                LauncherConfig.PARALLEL));
        Thread reporter = new Thread(() -> report(progress, total), "mc-progress");
        reporter.start();

        ExecutorService pool = Executors.newFixedThreadPool(LauncherConfig.PARALLEL);
        final AtomicLong saved = new AtomicLong();
        for (GameFile f : need) {
            pool.execute(() -> {
                if (cancelled || progress.failure() != null) return;
                try {
                    fetch(f, progress);
                    synchronized (index) {
                        index.put(f.path, f.key());
                    }
                    if (saved.incrementAndGet() % 25 == 0) saveIndex();
                } catch (IOException e) {
                    Engine.log("failed " + f.path + ": " + e.getMessage());
                    if (!cancelled) progress.fail(f.path + ": " + e.getMessage());
                }
            });
        }
        pool.shutdown();
        try {
            // satu fail gagal = batalkan yang lain, jangan muat turun berjam-jam sia-sia
            while (!pool.awaitTermination(1, TimeUnit.SECONDS)) if (progress.failure() != null) cancelled = true;
        } catch (InterruptedException e) {
            cancelled = true;
        }
        reporter.interrupt();
        saveIndex();

        String failure = progress.failure();
        Engine.log(String.format(Locale.ROOT, "download finished: %.1f / %.1f MB%s", progress.done.get() / 1048576.0,
                total / 1048576.0, failure == null ? "" : ", failed: " + failure));
        if (failure != null) {
            error("Download failed", "File: " + failure + ".");
        } else if (cancelled) {
            error("Download stopped", "");
        } else if (!missing(files).isEmpty()) {
            error("Files incomplete", "Some files failed verification.");
        } else {
            JSONObject d = new JSONObject();
            try {
                d.put("total", total);
            } catch (JSONException ignored) {
            }
            listener.onEvent("done", d);
        }
    }

    private void report(Progress progress, long total) {
        long lastTime = System.nanoTime(), lastDone = 0, lastLog = lastTime;
        double speed = 0;
        while (true) {
            try {
                Thread.sleep(300);
            } catch (InterruptedException e) {
                return;
            }
            long now = System.nanoTime(), done = progress.done.get();
            double current = (done - lastDone) / ((now - lastTime) / 1e9);
            speed = speed == 0 ? current : speed * 0.8 + current * 0.2;
            lastTime = now;
            lastDone = done;
            String phase = progress.phase, file = progress.file;
            if (now - lastLog > 10_000_000_000L) {
                lastLog = now;
                Engine.log(String.format(Locale.ROOT, "download: %.1f / %.1f MB, %.0f KB/s, %s (%s)", done / 1048576.0,
                        total / 1048576.0, Math.max(0, speed) / 1024, file, phase));
            }
            JSONObject d = new JSONObject();
            try {
                d.put("done", Math.min(done, total));
                d.put("total", total);
                d.put("speed", phase.equals("verify") ? 0 : (long) Math.max(0, speed));
                d.put("file", file);
                d.put("phase", phase);
            } catch (JSONException ignored) {
            }
            listener.onEvent("progress", d);
        }
    }

    private void error(String message, String detail) {
        JSONObject d = new JSONObject();
        try {
            d.put("message", message);
            d.put("detail", detail);
        } catch (JSONException ignored) {
        }
        listener.onEvent("dlerror", d);
    }

    // ---- satu fail

    private File part(GameFile f) {
        return new File(root, f.path + LauncherConfig.PART_EXT);
    }

    private static MessageDigest md5() {
        try {
            return MessageDigest.getInstance("MD5");
        } catch (NoSuchAlgorithmException e) {
            throw new IllegalStateException(e);
        }
    }

    private static String hex(MessageDigest md) {
        StringBuilder out = new StringBuilder(32);
        for (byte b : md.digest()) out.append(Character.forDigit(b >> 4 & 15, 16)).append(Character.forDigit(b & 15, 16));
        return out.toString();
    }

    private long hash(File file, MessageDigest md, AtomicLong done) throws IOException {
        long n = 0;
        byte[] block = new byte[1 << 16];
        try (InputStream in = new FileInputStream(file)) {
            for (int r; (r = in.read(block)) > 0; ) {
                if (cancelled) throw new IOException("stopped");
                md.update(block, 0, r);
                n += r;
                done.addAndGet(r);
            }
        }
        return n;
    }

    private void fetch(GameFile f, Progress progress) throws IOException {
        final File target = new File(root, f.path), part = part(f), folder = target.getParentFile();
        if (folder != null && !folder.isDirectory() && !folder.mkdirs() && !folder.isDirectory())
            throw new IOException("cannot create the folder");

        // fail penuh yang saiznya betul tapi tiada dalam indeks: sahkan sahaja, jangan muat turun semula
        if (target.isFile() && target.length() == f.size && !f.md5.isEmpty()) {
            progress.file = f.path;
            progress.phase = "verify";
            MessageDigest md = md5();
            long n = hash(target, md, progress.done);
            if (hex(md).equals(f.md5)) return;
            progress.done.addAndGet(-n);
            Engine.log("corrupt, downloading again: " + f.path);
        }

        IOException last = new IOException("stopped");
        for (int attempt = 1; attempt <= LauncherConfig.RETRIES && !cancelled; attempt++) {
            final long[] counted = {0};
            try {
                fetchOnce(f, target, part, progress, counted);
                return;
            } catch (IOException e) {
                last = e;
                progress.done.addAndGet(-counted[0]);  // bait kekal dalam .mcpart: cubaan seterusnya sambung dan kira semula
                if (cancelled) break;
                Engine.log(f.path + " attempt " + attempt + ": " + e.getMessage());
                try {
                    Thread.sleep(1000L * attempt);
                } catch (InterruptedException ie) {
                    break;
                }
            }
        }
        throw last;
    }

    private void fetchOnce(GameFile f, File target, File part, Progress progress, long[] counted) throws IOException {
        MessageDigest md = md5();
        long have = part.isFile() ? part.length() : 0;
        if (have > f.size) {  // sisa manifest lama
            part.delete();
            have = 0;
        }
        progress.file = f.path;
        if (have > 0) {
            progress.phase = "verify";
            counted[0] += hash(part, md, progress.done);
        }
        progress.phase = "download";

        if (have < f.size || !part.exists()) {
            HttpURLConnection c = Https.open(f.url, LauncherConfig.CONNECT_TIMEOUT_MS, LauncherConfig.READ_TIMEOUT_MS);
            c.setRequestProperty("Accept-Encoding", "identity");  // saiz + Range mesti tepat: jangan gzip
            if (have > 0) c.setRequestProperty("Range", "bytes=" + have + "-");
            try {
                int code = c.getResponseCode();
                String range = c.getHeaderField("Content-Range");
                boolean append = have > 0 && code == 206 && (range == null || range.startsWith("bytes " + have + "-"));
                if (code == 416 || (code == 206 && have > 0 && !append)) {
                    part.delete();  // fail separuh tak sepadan dengan fail hosting: mula semula
                    throw new IOException("HTTP " + code + ", starting the file again");
                }
                if (code != 200 && code != 206) throw new IOException("HTTP " + code);
                if (!append && have > 0) {  // server abaikan Range: badan ialah fail penuh
                    progress.done.addAndGet(-counted[0]);
                    counted[0] = 0;
                    md.reset();
                    have = 0;
                }
                try (InputStream in = c.getInputStream(); OutputStream out = new FileOutputStream(part, append)) {
                    byte[] block = new byte[1 << 16];
                    for (int r; (r = in.read(block)) > 0; ) {
                        if (cancelled) throw new IOException("stopped");
                        if ((have += r) > f.size) throw new IOException("larger than the manifest says");
                        out.write(block, 0, r);
                        md.update(block, 0, r);
                        counted[0] += r;
                        progress.done.addAndGet(r);
                    }
                }
            } finally {
                c.disconnect();
            }
        }
        if (part.length() != f.size) throw new IOException("size " + part.length() + " != " + f.size);
        if (!f.md5.isEmpty() && !hex(md).equals(f.md5)) {
            part.delete();
            throw new IOException("MD5 mismatch");
        }
        if (target.exists() && !target.delete()) throw new IOException("cannot replace the old file");
        if (!part.renameTo(target)) throw new IOException("cannot rename the finished file");
    }
}
