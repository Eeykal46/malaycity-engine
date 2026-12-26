// Java, platform/android/app/src/main/java/com/eeykal46/malaycity/FilesProvider.java, Android 5.0+ (API 21).
// Folder data game dalam app Files telefon dan dalam pemilih fail setiap app ("MALAYCITY" di menu tepi): log.txt, crash.txt dan
// files.txt boleh dibuka, disalin atau dilampirkan terus. Android 11+ sorok Android/data daripada app lain, jadi tanpa ni log cuma
// boleh diambil lewat kabel. Padanan "On My iPhone > MALAYCITY" di iOS. Hanya app sistem Files boleh guna (MANAGE_DOCUMENTS).
package com.eeykal46.malaycity;

import android.content.res.AssetFileDescriptor;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.graphics.Point;
import android.os.CancellationSignal;
import android.os.ParcelFileDescriptor;
import android.provider.DocumentsContract;
import android.provider.DocumentsContract.Document;
import android.provider.DocumentsContract.Root;
import android.provider.DocumentsProvider;
import android.webkit.MimeTypeMap;

import java.io.File;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.util.Arrays;
import java.util.Locale;

public final class FilesProvider extends DocumentsProvider {
    private static final String ROOT = "malaycity";
    private static final String AUTHORITY = "com.eeykal46.malaycity.files";
    private static final String[] ROOT_COLUMNS = {Root.COLUMN_ROOT_ID, Root.COLUMN_DOCUMENT_ID, Root.COLUMN_TITLE, Root.COLUMN_SUMMARY,
            Root.COLUMN_FLAGS, Root.COLUMN_ICON, Root.COLUMN_AVAILABLE_BYTES, Root.COLUMN_MIME_TYPES};
    private static final String[] FILE_COLUMNS = {Document.COLUMN_DOCUMENT_ID, Document.COLUMN_DISPLAY_NAME, Document.COLUMN_MIME_TYPE,
            Document.COLUMN_SIZE, Document.COLUMN_LAST_MODIFIED, Document.COLUMN_FLAGS};

    @Override
    public boolean onCreate() {
        return true;
    }

    private File root() {
        return Engine.dataFolder(getContext());
    }

    /** ID dokumen = laluan dalam folder data, "" = folder data sendiri. Tak boleh keluar dari folder tu ("../"). */
    private File file(String id) throws FileNotFoundException {
        try {
            File top = root().getCanonicalFile();
            File f = (id.isEmpty() ? top : new File(top, id)).getCanonicalFile();
            if (!f.equals(top) && !f.getPath().startsWith(top.getPath() + File.separator)) throw new FileNotFoundException(id);
            if (!f.exists()) throw new FileNotFoundException(id);
            return f;
        } catch (FileNotFoundException e) {
            throw e;
        } catch (IOException e) {
            throw new FileNotFoundException(e.getMessage());
        }
    }

    private String id(File f) throws FileNotFoundException {
        try {
            String top = root().getCanonicalPath(), path = f.getCanonicalPath();
            return path.equals(top) ? "" : path.substring(top.length() + 1);
        } catch (IOException e) {
            throw new FileNotFoundException(e.getMessage());
        }
    }

    private static String mime(File f) {
        if (f.isDirectory()) return Document.MIME_TYPE_DIR;
        String name = f.getName().toLowerCase(Locale.ROOT), type = name.substring(name.lastIndexOf('.') + 1);
        if (Arrays.asList("txt", "log", "cfg", "ini", "dat", "ide", "ipl", "set").contains(type) && f.length() < 1 << 20) return "text/plain";
        String known = MimeTypeMap.getSingleton().getMimeTypeFromExtension(type);
        return known != null ? known : "application/octet-stream";
    }

    @Override
    public Cursor queryRoots(String[] projection) {
        MatrixCursor c = new MatrixCursor(projection != null ? projection : ROOT_COLUMNS);
        MatrixCursor.RowBuilder row = c.newRow();
        row.add(Root.COLUMN_ROOT_ID, ROOT);
        row.add(Root.COLUMN_DOCUMENT_ID, "");
        row.add(Root.COLUMN_TITLE, "MALAYCITY");
        row.add(Root.COLUMN_SUMMARY, "Game files and logs");
        row.add(Root.COLUMN_FLAGS, Root.FLAG_LOCAL_ONLY | Root.FLAG_SUPPORTS_CREATE | Root.FLAG_SUPPORTS_IS_CHILD);
        row.add(Root.COLUMN_ICON, R.mipmap.ic_launcher);
        row.add(Root.COLUMN_AVAILABLE_BYTES, root().getUsableSpace());
        row.add(Root.COLUMN_MIME_TYPES, "*/*");
        return c;
    }

    private void addRow(MatrixCursor c, File f) throws FileNotFoundException {
        String id = id(f);
        int flags = f.isDirectory() ? Document.FLAG_DIR_SUPPORTS_CREATE : Document.FLAG_SUPPORTS_WRITE;
        if (!id.isEmpty()) flags |= Document.FLAG_SUPPORTS_DELETE | Document.FLAG_SUPPORTS_RENAME;
        MatrixCursor.RowBuilder row = c.newRow();
        row.add(Document.COLUMN_DOCUMENT_ID, id);
        row.add(Document.COLUMN_DISPLAY_NAME, id.isEmpty() ? "MALAYCITY" : f.getName());
        row.add(Document.COLUMN_MIME_TYPE, mime(f));
        row.add(Document.COLUMN_SIZE, f.isDirectory() ? null : f.length());
        row.add(Document.COLUMN_LAST_MODIFIED, f.lastModified());
        row.add(Document.COLUMN_FLAGS, flags);
    }

    @Override
    public Cursor queryDocument(String id, String[] projection) throws FileNotFoundException {
        MatrixCursor c = new MatrixCursor(projection != null ? projection : FILE_COLUMNS);
        addRow(c, file(id));
        return c;
    }

    @Override
    public Cursor queryChildDocuments(String parent, String[] projection, String order) throws FileNotFoundException {
        MatrixCursor c = new MatrixCursor(projection != null ? projection : FILE_COLUMNS);
        File[] list = file(parent).listFiles();
        if (list != null) for (File f : list) addRow(c, f);
        c.setNotificationUri(getContext().getContentResolver(), DocumentsContract.buildChildDocumentsUri(AUTHORITY, parent));
        return c;
    }

    @Override
    public boolean isChildDocument(String parent, String id) {
        try {
            return file(id).getPath().startsWith(file(parent).getPath() + File.separator);
        } catch (FileNotFoundException e) {
            return false;
        }
    }

    @Override
    public String getDocumentType(String id) throws FileNotFoundException {
        return mime(file(id));
    }

    @Override
    public ParcelFileDescriptor openDocument(String id, String mode, CancellationSignal signal) throws FileNotFoundException {
        return ParcelFileDescriptor.open(file(id), ParcelFileDescriptor.parseMode(mode));
    }

    @Override
    public AssetFileDescriptor openDocumentThumbnail(String id, Point size, CancellationSignal signal) throws FileNotFoundException {
        throw new FileNotFoundException(id);
    }

    /** Nama yang dihantar app lain: satu komponen sahaja, dan jangan tindih fail yang ada. */
    private static File newFile(File folder, String name) throws FileNotFoundException {
        String clean = name.replace('/', '_').replace('\\', '_').trim();
        if (clean.isEmpty() || clean.equals(".") || clean.equals("..")) throw new FileNotFoundException(name);
        return new File(folder, clean);
    }

    @Override
    public String createDocument(String parent, String mime, String name) throws FileNotFoundException {
        File f = newFile(file(parent), name);
        try {
            boolean made = Document.MIME_TYPE_DIR.equals(mime) ? f.mkdir() : f.createNewFile();
            if (!made) throw new FileNotFoundException(name + " exists already");
        } catch (IOException e) {
            throw new FileNotFoundException(e.getMessage());
        }
        changed(parent);
        return id(f);
    }

    @Override
    public String renameDocument(String id, String name) throws FileNotFoundException {
        File from = file(id), to = newFile(from.getParentFile(), name);
        if (to.exists() || !from.renameTo(to)) throw new FileNotFoundException(name);
        changed(id(to.getParentFile()));
        return id(to);
    }

    @Override
    public void deleteDocument(String id) throws FileNotFoundException {
        if (id.isEmpty()) throw new FileNotFoundException("the data folder stays");
        File f = file(id);
        String parent = id(f.getParentFile());
        delete(f);
        changed(parent);
    }

    private static void delete(File f) throws FileNotFoundException {
        File[] inside = f.listFiles();
        if (inside != null) for (File child : inside) delete(child);
        if (!f.delete()) throw new FileNotFoundException(f.getName());
    }

    private void changed(String folder) {
        getContext().getContentResolver().notifyChange(DocumentsContract.buildChildDocumentsUri(AUTHORITY, folder), null);
    }
}
