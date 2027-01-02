// Java, tools/android_check/stubs: ganti kelas Android untuk ujian di PC (run.sh).
package android.util;

public class Base64 {
    public static final int DEFAULT = 0, NO_WRAP = 2;

    public static byte[] decode(byte[] text, int flags) {
        return java.util.Base64.getMimeDecoder().decode(text);
    }

    public static String encodeToString(byte[] data, int flags) {
        return java.util.Base64.getEncoder().encodeToString(data);
    }
}
