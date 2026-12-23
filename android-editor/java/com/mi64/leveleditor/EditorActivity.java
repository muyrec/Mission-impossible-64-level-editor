package com.mi64.leveleditor;

import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Bundle;
import android.provider.OpenableColumns;
import android.view.WindowManager;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

/**
 * The native editor (C++, SDL2, Dear ImGui) in an SDL activity. The native code runs on its own thread and calls the
 * static methods here for things only Android can do: choosing files, saving them, and handing edits to the game.
 * Those calls wait until the person has finished with the file picker.
 */
public class EditorActivity extends SDLActivity {
    static final String GAME = "com.mi64.recomp";
    private static final int PICK = 1, CREATE = 2;
    private static EditorActivity self;
    private static final Object lock = new Object();
    private static boolean waiting;
    private static String answer;

    @Override protected String[] getLibraries() { return new String[]{"SDL2", "main"}; }

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        self = this;
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }

    private static String ask(Intent i, int req) {
        final EditorActivity a = self; if (a == null) return "";
        synchronized (lock) {
            waiting = true; answer = "";
            a.runOnUiThread(() -> {
                try { a.startActivityForResult(i, req); }
                catch (Exception e) { synchronized (lock) { waiting = false; lock.notifyAll(); } }
            });
            while (waiting) { try { lock.wait(); } catch (InterruptedException e) { break; } }
            return answer;
        }
    }

    @Override protected void onActivityResult(int req, int res, Intent data) {
        if (req != PICK && req != CREATE) { super.onActivityResult(req, res, data); return; }
        String out = "";
        if (res == RESULT_OK && data != null && data.getData() != null) {
            Uri u = data.getData();
            if (req == CREATE) out = u.toString();
            else {
                // keep a copy in the app's own storage, so the editor can open it again next time
                try {
                    File dir = new File(getFilesDir(), "picked"); dir.mkdirs();
                    String name = displayName(u); File f = new File(dir, name);
                    try (InputStream in = getContentResolver().openInputStream(u); OutputStream os = new FileOutputStream(f)) {
                        byte[] buf = new byte[1 << 16]; int n; while ((n = in.read(buf)) > 0) os.write(buf, 0, n);
                    }
                    out = f.getAbsolutePath();
                } catch (Exception e) { out = ""; }
            }
        }
        synchronized (lock) { answer = out; waiting = false; lock.notifyAll(); }
    }

    private String displayName(Uri u) {
        String name = null;
        try (Cursor c = getContentResolver().query(u, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (c != null && c.moveToFirst()) name = c.getString(0);
        } catch (Exception ignored) { }
        if (name == null || name.isEmpty()) name = "file";
        return name.replaceAll("[/\\\\]", "_");
    }

    /** Lets the person choose a file; returns a copy of it in the app's storage, or "" if they cancel. */
    public static String pickFile(String mimes) {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        String[] m = mimes.isEmpty() ? new String[]{"*/*"} : mimes.split(",");
        i.setType(m.length == 1 ? m[0] : "*/*");
        if (m.length > 1) i.putExtra(Intent.EXTRA_MIME_TYPES, m);
        return ask(i, PICK);
    }

    /** Lets the person choose where to save a new file; returns its content:// address, or "". */
    public static String createFile(String name, String mime) {
        Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType(mime);
        i.putExtra(Intent.EXTRA_TITLE, name);
        return ask(i, CREATE);
    }

    /** Copies a file the editor wrote to the place chosen with createFile. */
    public static boolean writeToUri(String uri, String path) {
        EditorActivity a = self; if (a == null) return false;
        try (InputStream in = new FileInputStream(path); OutputStream os = a.getContentResolver().openOutputStream(Uri.parse(uri), "wt")) {
            byte[] buf = new byte[1 << 16]; int n; while ((n = in.read(buf)) > 0) os.write(buf, 0, n);
            return true;
        } catch (Exception e) { return false; }
    }

    /** Hands an edits file to MI64 Recomp. Returns a message for the status line. */
    public static String sendEdits(String path) {
        final EditorActivity a = self; if (a == null) return "Couldn't send the edits.";
        try { a.getPackageManager().getPackageInfo(GAME, 0); }
        catch (Exception e) { return "MI64 Recomp isn't installed on this phone. Use Save edits file instead."; }
        try {
            File f = new File(EditsProvider.dir(a), "level_edits.txt");
            try (InputStream in = new FileInputStream(path); OutputStream os = new FileOutputStream(f)) {
                byte[] buf = new byte[1 << 16]; int n; while ((n = in.read(buf)) > 0) os.write(buf, 0, n);
            }
            final Intent i = new Intent(Intent.ACTION_SEND);
            i.setType("text/plain");
            Uri u = Uri.parse("content://" + EditsProvider.AUTHORITY + "/level_edits.txt");
            i.putExtra(Intent.EXTRA_STREAM, u);
            i.setClipData(android.content.ClipData.newRawUri("edits", u));
            i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_ACTIVITY_NEW_TASK);
            i.setPackage(GAME);
            a.runOnUiThread(() -> { try { a.startActivity(i); } catch (Exception ignored) { } });
            return "Edits sent to MI64 Recomp.";
        } catch (Exception e) { return "Couldn't send the edits: " + e.getMessage(); }
    }
}
