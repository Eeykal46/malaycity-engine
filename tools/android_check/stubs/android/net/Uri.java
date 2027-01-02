// Java, tools/android_check/stubs: ganti kelas Android untuk ujian di PC (run.sh).
package android.net;

public class Uri {
    private final String text;

    public Uri(String text) {
        this.text = text;
    }

    public String getScheme() {
        return text.substring(0, text.indexOf(':'));
    }

    @Override
    public String toString() {
        return text;
    }
}
