// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/launcher/TextFiles.java, Android 5.0+ (API 21).
// Fail teks kecil UTF-8. Tulis = fail sementara, kemudian tukar nama, supaya proses yang ditutup di tengah tak tinggalkan fail separuh.
package com.eeykal46.malaycity.launcher;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;

final class TextFiles {
    private TextFiles() {}

    static String readAll(InputStream in) throws IOException {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        byte[] block = new byte[16384];
        for (int n; (n = in.read(block)) > 0; ) out.write(block, 0, n);
        return out.toString("UTF-8");
    }

    /** null = tiada atau tak dapat dibaca. */
    static String read(File file) {
        if (!file.isFile()) return null;
        try (InputStream in = new FileInputStream(file)) {
            return readAll(in);
        } catch (IOException e) {
            return null;
        }
    }

    static void write(File file, String text) throws IOException {
        File folder = file.getParentFile();
        if (folder != null) folder.mkdirs();
        File part = new File(file.getPath() + ".tmp");
        try (FileOutputStream out = new FileOutputStream(part)) {
            out.write(text.getBytes(StandardCharsets.UTF_8));
            out.getFD().sync();
        }
        if (part.renameTo(file)) return;
        if ((file.exists() && !file.delete()) || !part.renameTo(file)) throw new IOException("cannot write " + file.getName());
    }
}
