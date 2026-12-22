package com.mi64.leveleditor;

import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.webkit.JavascriptInterface;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Toast;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.Map;

/**
 * The editor is a web page shipped in assets/www, shown in a WebView. It reads the
 * player's own ROM (copied into app storage when they pick it) and decodes all level
 * data in JavaScript. Pages are served from a fixed https origin so fetch(), WebGL,
 * localStorage and crypto.subtle (ROM check) all work as on the web.
 */
public class EditorActivity extends Activity {
    private static final String HOST = "appassets.androidplatform.net";
    private static final String START = "https://" + HOST + "/www/index.html";
    private static final String GAME = "com.mi64.recomp";
    private static final int PICK_ROM = 1, SAVE_EDITS = 2, SAVE_FILE = 3, PICK_AUDIO = 4;

    private WebView web;
    private String pendingSave;
    private byte[] pendingBytes;

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        web = new WebView(this);
        web.setBackgroundColor(0xff070b22);
        setContentView(web);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setAllowFileAccess(false);
        s.setAllowContentAccess(false);
        s.setMediaPlaybackRequiresUserGesture(true);
        web.setWebChromeClient(new WebChromeClient());
        web.setWebViewClient(new WebViewClient() {
            @Override
            public WebResourceResponse shouldInterceptRequest(WebView v, WebResourceRequest r) {
                return serve(r.getUrl());
            }
            @Override
            public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) {
                Uri u = r.getUrl();
                if (HOST.equals(u.getHost())) return false;
                try { startActivity(new Intent(Intent.ACTION_VIEW, u)); } catch (Exception ignored) { }
                return true;
            }
        });
        web.addJavascriptInterface(new Bridge(), "MI64App");
        if (state != null) web.restoreState(state);
        else web.loadUrl(START);
    }

    @Override
    protected void onSaveInstanceState(Bundle out) {
        super.onSaveInstanceState(out);
        web.saveState(out);
    }

    @Override
    public void onBackPressed() {
        if (web.canGoBack()) web.goBack(); else super.onBackPressed();
    }

    @Override
    protected void onDestroy() {
        if (web != null) { web.removeJavascriptInterface("MI64App"); web.destroy(); }
        super.onDestroy();
    }

    private File romFile() { return new File(getFilesDir(), "rom.z64"); }
    private File audioFile() { return new File(getCacheDir(), "picked.audio"); }

    private static final Map<String, String> MIME = new HashMap<>();
    static {
        MIME.put("html", "text/html"); MIME.put("js", "text/javascript"); MIME.put("css", "text/css");
        MIME.put("json", "application/json"); MIME.put("png", "image/png"); MIME.put("woff2", "font/woff2");
        MIME.put("txt", "text/plain"); MIME.put("z64", "application/octet-stream");
    }

    private WebResourceResponse serve(Uri u) {
        if (!HOST.equals(u.getHost())) return null;
        String path = u.getPath();
        if (path == null || !path.startsWith("/www/") || path.contains("..")) return notFound();
        String name = path.substring(5);
        String ext = name.substring(name.lastIndexOf('.') + 1);
        String mime = MIME.containsKey(ext) ? MIME.get(ext) : "application/octet-stream";
        try {
            InputStream in;
            if (name.equals("rom.z64") || name.equals("picked.audio")) {
                File f = name.equals("rom.z64") ? romFile() : audioFile();
                if (!f.exists()) return notFound();
                in = new FileInputStream(f);
            } else {
                in = getAssets().open("www/" + name);
            }
            WebResourceResponse r = new WebResourceResponse(mime, mime.startsWith("text") ? "utf-8" : null, in);
            Map<String, String> h = new HashMap<>();
            h.put("Cache-Control", "no-store");
            r.setResponseHeaders(h);
            return r;
        } catch (Exception e) {
            return notFound();
        }
    }

    private static WebResourceResponse notFound() {
        WebResourceResponse r = new WebResourceResponse("text/plain", "utf-8", new java.io.ByteArrayInputStream(new byte[0]));
        r.setStatusCodeAndReasonPhrase(404, "Not Found");
        return r;
    }

    private void js(String code) { runOnUiThread(() -> web.evaluateJavascript(code, null)); }
    private void toast(String m) { runOnUiThread(() -> Toast.makeText(this, m, Toast.LENGTH_LONG).show()); }

    @Override
    protected void onActivityResult(int req, int res, Intent data) {
        super.onActivityResult(req, res, data);
        Uri u = res == RESULT_OK && data != null ? data.getData() : null;
        if (req == PICK_ROM) {
            if (u == null) { js("window.onRomCancelled&&onRomCancelled()"); return; }
            js("document.getElementById('gmsg').textContent='Copying the ROM…'");
            new Thread(() -> {
                File tmp = new File(getFilesDir(), "rom.tmp");
                try (InputStream in = getContentResolver().openInputStream(u); OutputStream out = new FileOutputStream(tmp)) {
                    if (in == null) throw new java.io.IOException("can't open it");
                    byte[] buf = new byte[1 << 16]; long total = 0; int n;
                    while ((n = in.read(buf)) > 0) {
                        out.write(buf, 0, n); total += n;
                        if (total > (64L << 20)) throw new java.io.IOException("that file is far too big for an N64 ROM");
                    }
                    out.close();
                    if (!tmp.renameTo(romFile())) throw new java.io.IOException("couldn't store it");
                    js("onRomReady()");
                } catch (Exception e) {
                    tmp.delete();
                    String msg = ("Couldn't read that file: " + e.getMessage()).replace("\\", "\\\\").replace("'", "\\'");
                    js("document.getElementById('gmsg').textContent='" + msg + "';document.getElementById('gpick').disabled=false");
                }
            }).start();
        } else if (req == PICK_AUDIO) {
            if (u == null) return;
            String name = "sound";
            try (android.database.Cursor c = getContentResolver().query(u, new String[]{android.provider.OpenableColumns.DISPLAY_NAME}, null, null, null)) {
                if (c != null && c.moveToFirst() && c.getString(0) != null) name = c.getString(0);
            } catch (Exception ignored) { }
            final String nm = name;
            new Thread(() -> {
                File out = audioFile();
                try (InputStream in = getContentResolver().openInputStream(u); OutputStream o = new FileOutputStream(out)) {
                    if (in == null) throw new java.io.IOException("can't open it");
                    byte[] buf = new byte[1 << 16]; long total = 0; int n;
                    while ((n = in.read(buf)) > 0) {
                        o.write(buf, 0, n); total += n;
                        if (total > (64L << 20)) throw new java.io.IOException("that file is too big (over 64 MB)");
                    }
                    js("window.onAudioPicked&&onAudioPicked(" + org.json.JSONObject.quote(nm) + ")");
                } catch (Exception e) {
                    out.delete();
                    js("window.onAudioPicked&&onAudioPicked(null," + org.json.JSONObject.quote("Couldn't read that file: " + e.getMessage()) + ")");
                }
            }).start();
        } else if (req == SAVE_FILE) {
            byte[] b = pendingBytes; pendingBytes = null;
            if (u == null || b == null) return;
            try (OutputStream out = getContentResolver().openOutputStream(u, "wt")) {
                out.write(b);
                toast("Saved.");
            } catch (Exception e) {
                toast("Couldn't save the file: " + e.getMessage());
            }
        } else if (req == SAVE_EDITS) {
            String text = pendingSave; pendingSave = null;
            if (u == null || text == null) return;
            try (OutputStream out = getContentResolver().openOutputStream(u, "wt")) {
                out.write(text.getBytes(StandardCharsets.UTF_8));
                toast("Edits file saved.");
            } catch (Exception e) {
                toast("Couldn't save the edits file: " + e.getMessage());
            }
        }
    }

    /** Called from the page's JavaScript (on a WebView background thread). */
    private class Bridge {
        @JavascriptInterface public boolean hasRom() { return romFile().exists(); }

        @JavascriptInterface public void forgetRom() { romFile().delete(); }

        @JavascriptInterface public void pickRom() {
            runOnUiThread(() -> {
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("*/*");
                try { startActivityForResult(i, PICK_ROM); }
                catch (ActivityNotFoundException e) { toast("No file picker is available on this phone."); }
            });
        }

        @JavascriptInterface public String sendEdits(String text) {
            Intent i = new Intent(Intent.ACTION_SEND);
            i.setType("text/plain");
            // The edits go as a file (sounds can make them megabytes); small ones also as text for older game builds.
            try {
                File f = new File(EditsProvider.dir(EditorActivity.this), "level_edits.txt");
                try (OutputStream o = new FileOutputStream(f)) { o.write(text.getBytes(StandardCharsets.UTF_8)); }
                Uri u = Uri.parse("content://" + EditsProvider.AUTHORITY + "/level_edits.txt");
                i.putExtra(Intent.EXTRA_STREAM, u);
                i.setClipData(ClipData.newRawUri("level_edits.txt", u));
                i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            } catch (Exception e) {
                if (text.length() > 200000) return "Couldn't prepare the edits: " + e.getMessage();
            }
            if (text.length() <= 200000) i.putExtra(Intent.EXTRA_TEXT, text);
            i.setPackage(GAME);
            i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            if (getPackageManager().resolveActivity(i, 0) == null)
                return "MI64 Recomp isn't installed on this phone (or is too old to take edits). Use Save edits file to keep them for later.";
            runOnUiThread(() -> {
                try { startActivity(i); }
                catch (ActivityNotFoundException e) { toast("Couldn't open MI64 Recomp."); }
            });
            return text.contains("\nsound ") || text.contains("\nrom ")
                ? "Sent to MI64 Recomp. Level edits apply when a level loads; sound edits when the game next starts."
                : "Sent to MI64 Recomp. Edits apply the next time a level loads.";
        }

        @JavascriptInterface public String saveEdits(String text) {
            pendingSave = text;
            runOnUiThread(() -> {
                Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("text/plain");
                i.putExtra(Intent.EXTRA_TITLE, "level_edits.txt");
                try { startActivityForResult(i, SAVE_EDITS); }
                catch (ActivityNotFoundException e) { toast("No file picker is available on this phone."); }
            });
            return "Choose where to save level_edits.txt.";
        }

        @JavascriptInterface public String saveFile(String name, String mime, String base64) {
            try { pendingBytes = android.util.Base64.decode(base64, android.util.Base64.DEFAULT); }
            catch (Exception e) { return "Couldn't prepare the file."; }
            runOnUiThread(() -> {
                Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType(mime);
                i.putExtra(Intent.EXTRA_TITLE, name);
                try { startActivityForResult(i, SAVE_FILE); }
                catch (ActivityNotFoundException e) { toast("No file picker is available on this phone."); }
            });
            return "Choose where to save " + name + ".";
        }

        @JavascriptInterface public void pickAudio() {
            runOnUiThread(() -> {
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                i.addCategory(Intent.CATEGORY_OPENABLE);
                i.setType("*/*");
                i.putExtra(Intent.EXTRA_MIME_TYPES, new String[]{"audio/*", "application/ogg", "video/mp4"});
                try { startActivityForResult(i, PICK_AUDIO); }
                catch (ActivityNotFoundException e) { toast("No file picker is available on this phone."); }
            });
        }

        @JavascriptInterface public void copy(String text) {
            runOnUiThread(() -> {
                ClipboardManager cm = (ClipboardManager) getSystemService(CLIPBOARD_SERVICE);
                if (cm != null) cm.setPrimaryClip(ClipData.newPlainText("MI64 level edits", text));
            });
        }
    }
}
