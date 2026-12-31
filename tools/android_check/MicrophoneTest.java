// Java, tools/android_check/MicrophoneTest.java: bahagian Microphone.java yang tak perlukan telefon, di PC (JVM): nama mikrofon dalam tab
// Voice, dan penukaran kadar untuk telefon lama yang tak merakam pada 48000 Hz. Jalankan: tools/android_check/run.sh
package com.eeykal46.malaycity;

public final class MicrophoneTest {
    static int checks, failed;

    static void check(boolean ok, String what) {
        checks++;
        if (ok) return;
        failed++;
        System.out.println("FAILED: " + what);
    }

    static short tone(double hz, double at, double rate) {
        return (short) Math.round(20000 * Math.sin(2 * Math.PI * hz * at / rate));
    }

    /** Dua saat nada 440 Hz dalam bacaan 20 ms: panjang betul, dan setiap sampel hampir dengan nada sebenar. */
    static void rate(int from) {
        Microphone.Converter converter = new Microphone.Converter(from);
        short[] part = new short[from / 50], full = new short[Microphone.RATE / 50 + 8];
        int made = 0, worst = 0, most = 0;
        for (int read = 0; read < from * 2; read += part.length) {
            for (int i = 0; i < part.length; i++) part[i] = tone(440, read + i, from);
            int count = converter.convert(part, part.length, full);
            most = Math.max(most, count);
            for (int i = 0; i < count; i++, made++) {
                double at = (double) made * from / Microphone.RATE - 1;  // satu sampel lewat: garis lurus perlu dua hujung
                if (at >= 0) worst = Math.max(worst, Math.abs(full[i] - tone(440, at, from)));
            }
        }
        check(Math.abs(made - Microphone.RATE * 2) <= 1, from + " Hz: two seconds stay two seconds (" + made + ")");
        check(most <= full.length, from + " Hz: every read fits (" + most + ")");
        check(worst < 90 * (48000.0 / from), from + " Hz: the tone stays the same tone (off by at most " + worst + " of 20000)");
    }

    public static void main(String[] args) {
        rate(44100);
        rate(16000);
        short[] out = new short[32], loud = {32767, -32768, 32767, -32768, 32767, -32768};
        int count = new Microphone.Converter(16000).convert(loud, loud.length, out);
        boolean between = count == 18;
        for (int i = 4; i < count; i += 3) between &= Math.abs(out[i]) < 12000 && Math.abs(out[i + 1]) < 12000;
        check(between, "the loudest sound does not wrap around");

        check("Built-in Microphone".equals(Microphone.name(15, "Pixel 8")), "the phone's own microphone");
        check("Headset Microphone".equals(Microphone.name(3, "Pixel 8")), "a wired headset");
        check("HyperX SoloCast".equals(Microphone.name(11, "USB-Audio - HyperX SoloCast")), "a USB microphone has its own name");
        check("USB Microphone".equals(Microphone.name(22, "Pixel 8")), "or a plain one when the phone does not know it");
        for (int type : new int[] {7, 26, 16, 17, 18, 25})  // Bluetooth SCO, Bluetooth LE, radio, TV, talian telefon, rakaman skrin
            check(Microphone.name(type, "x") == null, "device type " + type + " is not in the list");
        System.out.println((failed == 0 ? "PASS microphone: " : "FAIL microphone: ") + checks + " checks, " + failed + " failed");
        System.exit(failed == 0 ? 0 : 1);
    }
}
