// Java, tools/android_check/stubs: ganti kelas Android untuk ujian di PC (run.sh).
package android.webkit;

public class CookieManager {
    private static final CookieManager ONE = new CookieManager();
    public String cookie;

    public static CookieManager getInstance() {
        return ONE;
    }

    public String getCookie(String url) {
        return cookie;
    }

    public void setCookie(String url, String value) {
        cookie = value.split(";")[0];
    }
}
