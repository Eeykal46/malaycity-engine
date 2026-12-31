// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/Microphone.java, Android 5.0+ (API 21).
// Mikrofon voice chat (platform/shared/include/mc_microphone.h): AudioRecord, 20 ms setiap bacaan, terus ke enjin. Juga senarai mikrofon dan
// pembesar suara untuk ujian mikrofon launcher (tab Voice). Padanan MCMicrophone.swift.
//
// Kenapa bukan SDL macam bunyi game: OpenSL ES tak boleh pilih mikrofon, dan SDL perlukan SDLActivity, yang launcher tiada.
// Mikrofon Bluetooth tak masuk senarai: telefon tukar semua bunyi game ke kualiti panggilan bila ia dibuka (sama dengan iPhone).
package com.eeykal46.malaycity;

import android.annotation.SuppressLint;
import android.annotation.TargetApi;
import android.content.Context;
import android.content.pm.PackageManager;
import android.media.AudioAttributes;
import android.media.AudioDeviceInfo;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioRecord;
import android.media.AudioTrack;
import android.media.MediaRecorder;
import android.os.Build;
import android.os.Process;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

public final class Microphone {
    static final int RATE = 48000;
    /** Android sebelum 10 hanya wajib ada 44100 dan 16000. */
    private static final int[] RATES = {RATE, 44100, 16000};
    private static final String OWN = "Built-in Microphone";
    private static final boolean LISTED = Build.VERSION.SDK_INT >= 23;

    private static AudioManager audio;
    private static boolean present;
    private static volatile String chosen = "";

    // thread mikrofon enjin sahaja (reading: juga thread pembaca)
    private static volatile AudioRecord reading;
    private static Thread reader;

    // thread ujian enjin sahaja (playing: juga thread penulis)
    private static volatile AudioTrack playing;
    private static Thread writer;
    private static int length;

    private Microphone() {}

    static void start(Context context) {
        audio = (AudioManager) context.getSystemService(Context.AUDIO_SERVICE);
        present = context.getPackageManager().hasSystemFeature(PackageManager.FEATURE_MICROPHONE);
    }

    static boolean present() {
        return present;
    }

    // ---- pilihan pemain

    /** Android 6+ (LISTED) sahaja. Kelas sendiri: Android 5 tak pernah memuatnya. */
    @TargetApi(23)
    private static final class Devices {
        static List<String> names() {
            List<String> names = new ArrayList<>();
            for (AudioDeviceInfo device : audio.getDevices(AudioManager.GET_DEVICES_INPUTS)) {
                String name = name(device);
                if (name != null && !names.contains(name)) names.add(name);
            }
            return names;
        }

        static AudioDeviceInfo find(String wanted) {
            for (AudioDeviceInfo device : audio.getDevices(AudioManager.GET_DEVICES_INPUTS))
                if (wanted.equals(name(device))) return device;
            return null;
        }

        static void use(AudioRecord record, String wanted) {
            record.setPreferredDevice(find(wanted));
        }

        static String used(AudioRecord record) {
            AudioDeviceInfo device = record.getRoutedDevice();
            String name = device == null ? null : name(device);
            return name == null ? "" : " (" + name + ")";
        }

        private static String name(AudioDeviceInfo device) {
            return Microphone.name(device.getType(), String.valueOf(device.getProductName()));
        }
    }

    /** Yang telefon ada sekarang. Kosong = tiada mikrofon. */
    public static List<String> names() {
        List<String> names = LISTED ? Devices.names() : new ArrayList<>();
        if (names.isEmpty() && present) names.add(OWN);
        return names;
    }

    /** Kosong, atau sudah dicabut = yang lalai dalam telefon. */
    public static void choose(String name) {
        chosen = name == null ? "" : name;
    }

    /** null = bukan untuk bercakap (radio, talian telefon, rakaman skrin), atau Bluetooth. */
    static String name(int type, String product) {
        switch (type) {
            case AudioDeviceInfo.TYPE_BUILTIN_MIC:
                return OWN;
            case AudioDeviceInfo.TYPE_WIRED_HEADSET:
                return "Headset Microphone";
            case AudioDeviceInfo.TYPE_USB_DEVICE:
            case AudioDeviceInfo.TYPE_USB_ACCESSORY:
            case AudioDeviceInfo.TYPE_USB_HEADSET:
                String own = product.replaceFirst("^USB-Audio - ", "").trim();
                return own.isEmpty() || own.equals("null") || own.equals(Build.MODEL) ? "USB Microphone" : own;
            default:
                return null;
        }
    }

    // ---- merakam

    static boolean open() {
        String wanted = LISTED ? chosen : "";
        if (!wanted.isEmpty() && Devices.find(wanted) == null) {
            Engine.log("microphone: \"" + wanted + "\" is not connected, using the default one");
            wanted = "";
        }
        for (int rate : RATES) {
            AudioRecord record = record(rate, wanted);
            if (record == null) continue;
            reading = record;
            reader = new Thread(() -> read(record, rate), "Microphone");
            reader.start();
            Engine.log("microphone: open, " + (wanted.isEmpty() ? "default device" : wanted) + ", " + rate + " Hz"
                    + (LISTED ? Devices.used(record) : ""));
            return true;
        }
        return false;
    }

    @SuppressLint("MissingPermission")  // enjin dan launcher tanya pemain dulu
    private static AudioRecord record(int rate, String wanted) {
        AudioRecord record = null;
        try {
            int least = AudioRecord.getMinBufferSize(rate, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT);
            if (least <= 0) return null;
            record = new AudioRecord(MediaRecorder.AudioSource.MIC, rate, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT,
                    Math.max(least, rate * 2 / 5));  // 200 ms: telefon perlahan
            if (record.getState() == AudioRecord.STATE_INITIALIZED) {
                if (!wanted.isEmpty()) Devices.use(record, wanted);
                record.startRecording();
                if (record.getRecordingState() == AudioRecord.RECORDSTATE_RECORDING) return record;
            }
            Engine.log("microphone: this phone does not record at " + rate + " Hz");
        } catch (IllegalArgumentException | IllegalStateException | UnsupportedOperationException | SecurityException e) {
            Engine.log("microphone: could not be opened at " + rate + " Hz: " + e);
        }
        if (record != null) record.release();
        return null;
    }

    private static void read(AudioRecord record, int rate) {
        Process.setThreadPriority(Process.THREAD_PRIORITY_URGENT_AUDIO);
        short[] part = new short[rate / 50], full = new short[RATE / 50 + 8];
        Converter converter = rate == RATE ? null : new Converter(rate);
        while (reading == record) {
            int count = record.read(part, 0, part.length);
            if (count < 0) {
                if (reading == record) Engine.log("microphone: stopped by the phone (" + count + ")");
                return;  // enjin perasan sendiri: tiada sampel baru
            }
            if (converter == null) Engine.microphoneSamples(part, count);
            else Engine.microphoneSamples(full, converter.convert(part, count, full));
        }
    }

    static void close() {
        AudioRecord record = reading;
        if (record == null) return;
        reading = null;
        try {
            record.stop();  // bacaan yang sedang menunggu pulang
        } catch (IllegalStateException ignored) {
        }
        finish(reader);
        record.release();
    }

    private static void finish(Thread thread) {
        try {
            thread.join(2000);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
    }

    /** Kadar yang lebih rendah -> 48000 Hz: garis lurus antara dua sampel. */
    static final class Converter {
        private final int from;
        private int at;
        private short last;

        Converter(int from) {
            this.from = from;
        }

        /** Berapa sampel ditulis ke out (paling banyak count * 48000 / from + 1). */
        int convert(short[] in, int count, short[] out) {
            int made = 0;
            for (int i = 0; i < count; i++) {
                for (; at < RATE; at += from) out[made++] = (short) (last + (long) (in[i] - last) * at / RATE);
                at -= RATE;
                last = in[i];
            }
            return made;
        }
    }

    // ---- memainkan rakaman ujian

    static boolean play(short[] samples) {
        AudioTrack track = null;
        try {
            int least = AudioTrack.getMinBufferSize(RATE, AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT);
            track = new AudioTrack(
                    new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_SPEECH).build(),
                    new AudioFormat.Builder().setSampleRate(RATE).setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                            .setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build(),
                    Math.max(least, RATE / 5 * 2), AudioTrack.MODE_STREAM, AudioManager.AUDIO_SESSION_ID_GENERATE);
            track.play();
        } catch (IllegalArgumentException | IllegalStateException | UnsupportedOperationException e) {
            Engine.log("launcher: the recording cannot be played: " + e);
            if (track != null) track.release();
            return false;
        }
        final AudioTrack mine = track;
        playing = mine;
        length = samples.length;
        writer = new Thread(() -> write(mine, samples), "Microphone test");
        writer.start();
        return true;
    }

    private static void write(AudioTrack track, short[] samples) {
        short[] all = Arrays.copyOf(samples, samples.length + RATE / 5);  // senyap di hujung menolak bunyi terakhir keluar
        for (int at = 0; at < all.length && playing == track; ) {
            int written = track.write(all, at, Math.min(RATE / 50, all.length - at));
            if (written <= 0) return;
            at += written;
        }
    }

    /** Sampel yang sudah kedengaran. */
    static int played() {
        return playing == null ? length : playing.getPlaybackHeadPosition();
    }

    static void stopPlaying() {
        AudioTrack track = playing;
        if (track == null) return;
        playing = null;
        try {
            track.pause();  // tulisan yang sedang menunggu pulang
            track.flush();
        } catch (IllegalStateException ignored) {
        }
        finish(writer);
        track.release();
    }
}
