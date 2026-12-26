// Java, tools/android_check: ganti android.os.StatFs untuk ujian di PC.
package android.os;

public class StatFs {
    public static volatile long free = 1L << 40;

    public StatFs(String path) {}

    public long getAvailableBytes() {
        return free;
    }
}
