// Java, tools/android_check/stubs: ganti kelas Android untuk ujian di PC (run.sh). Syarat kod dan sebab sama dengan Android.
package android.webkit;

import java.io.InputStream;
import java.util.Map;

public class WebResourceResponse {
    public final String type, charset, reason;
    public final int code;
    public final InputStream body;

    public WebResourceResponse(String type, String charset, int code, String reason, Map<String, String> headers, InputStream body) {
        if (code < 100 || code > 599 || code > 299 && code < 400) throw new IllegalArgumentException("status " + code);
        if (reason == null || reason.trim().isEmpty()) throw new IllegalArgumentException("no reason phrase");
        this.type = type;
        this.charset = charset;
        this.code = code;
        this.reason = reason;
        this.body = body;
    }
}
