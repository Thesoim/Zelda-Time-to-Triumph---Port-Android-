package thesoim.zelda.timetotriumph;

import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageInfo;
import android.content.res.AssetManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.view.DisplayCutout;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowManager;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

/** Zelda: Time to Triumph - Android port by The Soim (https://t.me/thesoim). */
public class MainActivity extends SDLActivity {

    private static final String TELEGRAM_APP_URI = "tg://resolve?domain=thesoim";
    private static final String TELEGRAM_WEB_URI = "https://t.me/thesoim";

    private int insetL, insetT, insetR, insetB;

    /** Libraries are loaded in this order (SDL2_image / SDL2_mixer depend on SDL2). */
    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "SDL2_image", "SDL2_mixer", "main" };
    }

    /** Called by the native code (platform layer) with the display-cutout safe insets in pixels. */
    public static native void nativeSetInsets(int l, int t, int r, int b);

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        // 1) game data (read-only APK assets) -> internal storage, where the game expects a normal "data/" folder
        try {
            installGameData();
        } catch (Exception e) {
            android.util.Log.e("Z3T", "Data install failed", e);
        }
        // 2) draw under the notch (short edges), the native side keeps controls inside the safe area
        if (Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        final View decor = getWindow().getDecorView();
        decor.setOnApplyWindowInsetsListener(new View.OnApplyWindowInsetsListener() {
            @Override
            public WindowInsets onApplyWindowInsets(View v, WindowInsets insets) {
                if (Build.VERSION.SDK_INT >= 28) {
                    DisplayCutout dc = insets.getDisplayCutout();
                    if (dc != null) {
                        insetL = dc.getSafeInsetLeft(); insetT = dc.getSafeInsetTop();
                        insetR = dc.getSafeInsetRight(); insetB = dc.getSafeInsetBottom();
                    } else {
                        insetL = insetT = insetR = insetB = 0;
                    }
                    pushInsets();
                }
                return v.onApplyWindowInsets(insets);
            }
        });
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            getWindow().getDecorView().requestApplyInsets();
            pushInsets();
        }
    }

    private void pushInsets() {
        try {
            nativeSetInsets(insetL, insetT, insetR, insetB);
        } catch (UnsatisfiedLinkError ignored) {
            // native library not loaded yet; will be pushed again on the next focus/insets change
        }
    }

    /** Opens https://t.me/thesoim straight in the native Telegram app (web link only if no Telegram app exists). */
    public void openTelegram() {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                final String[] packages = { "org.telegram.messenger", "org.telegram.messenger.web", "org.thunderdog.challegram",
                        "org.telegram.plus", "nekox.messenger" };
                for (String pkg : packages) {
                    try {
                        Intent i = new Intent(Intent.ACTION_VIEW, Uri.parse(TELEGRAM_WEB_URI));
                        i.setPackage(pkg);
                        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                        startActivity(i);
                        return;
                    } catch (Exception ignored) { /* not installed, try the next one */ }
                }
                try {
                    Intent i = new Intent(Intent.ACTION_VIEW, Uri.parse(TELEGRAM_APP_URI));   // tg:// handled by any Telegram client
                    i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                    startActivity(i);
                } catch (Exception e) {
                    try {
                        Intent i = new Intent(Intent.ACTION_VIEW, Uri.parse(TELEGRAM_WEB_URI));
                        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                        startActivity(i);
                    } catch (Exception ignored) { }
                }
            }
        });
    }

    /** Short haptic tick for touch buttons. */
    public void vibrateMs(int ms) {
        try {
            Vibrator v = (Vibrator) getSystemService(Context.VIBRATOR_SERVICE);
            if (v == null || !v.hasVibrator()) return;
            if (Build.VERSION.SDK_INT >= 26) v.vibrate(VibrationEffect.createOneShot(ms, VibrationEffect.DEFAULT_AMPLITUDE));
            else v.vibrate(ms);
        } catch (Exception ignored) { }
    }

    // ------------------------------------------------------------------ data installation
    private void installGameData() throws Exception {
        File root = getFilesDir();
        File dataDir = new File(root, "data");
        File marker = new File(dataDir, ".installed");
        PackageInfo pi = getPackageManager().getPackageInfo(getPackageName(), 0);
        String stamp = String.valueOf(pi.lastUpdateTime);
        if (marker.exists()) {
            String old = new String(readAll(new java.io.FileInputStream(marker)), "UTF-8");
            if (old.equals(stamp)) return;               // already installed for this APK
        }
        copyAssetDir(getAssets(), "data", dataDir);
        new File(dataDir, "save").mkdirs();
        OutputStream os = new FileOutputStream(marker);
        os.write(stamp.getBytes("UTF-8"));
        os.close();
    }

    private static void copyAssetDir(AssetManager am, String assetPath, File dest) throws Exception {
        String[] names = am.list(assetPath);
        if (names == null || names.length == 0) {
            // regular file
            File parent = dest.getParentFile();
            if (parent != null) parent.mkdirs();
            // never overwrite player saves / settings
            if (dest.getPath().contains(File.separator + "save" + File.separator) && dest.exists()) return;
            InputStream in = am.open(assetPath);
            OutputStream out = new FileOutputStream(dest);
            byte[] buf = new byte[65536]; int n;
            while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
            out.close(); in.close();
            return;
        }
        dest.mkdirs();
        for (String n : names) copyAssetDir(am, assetPath + "/" + n, new File(dest, n));
    }

    private static byte[] readAll(InputStream in) throws Exception {
        java.io.ByteArrayOutputStream bo = new java.io.ByteArrayOutputStream();
        byte[] buf = new byte[1024]; int n;
        while ((n = in.read(buf)) > 0) bo.write(buf, 0, n);
        in.close();
        return bo.toByteArray();
    }
}
