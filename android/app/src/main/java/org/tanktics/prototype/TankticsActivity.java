package org.tanktics.prototype;

import org.libsdl.app.SDLActivity;
import android.app.AlertDialog;
import android.util.Log;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;

/** App-private extracted data lets the existing C++ file readers remain unchanged. */
public final class TankticsActivity extends SDLActivity {
    // Developer regression entry only; never a player control or release cheat.
    @Override protected String[] getArguments() {
        return (getApplicationInfo().flags & android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE) != 0 && getIntent().getBooleanExtra("tankticsTrialOutcomeTest", false)
            ? new String[]{"--trial-outcome-test"} : super.getArguments();
    }
    public void tankticsHaptic() {
        runOnUiThread(() -> {
            if (!isFinishing() && hasWindowFocus())
                getWindow().getDecorView().performHapticFeedback(android.view.HapticFeedbackConstants.VIRTUAL_KEY);
        });
    }
    public void tankticsImpactHaptic(int strength) {
        runOnUiThread(() -> {
            if (isFinishing() || !hasWindowFocus()
                || android.provider.Settings.System.getInt(getContentResolver(),
                    android.provider.Settings.System.HAPTIC_FEEDBACK_ENABLED, 1) == 0) return;
            android.os.Vibrator vibrator = getSystemService(android.os.Vibrator.class);
            if (vibrator == null || !vibrator.hasVibrator()) return;
            int amplitude = Math.max(1, Math.min(255, strength));
            android.os.VibrationEffect effect = android.os.VibrationEffect.createOneShot(12 + amplitude / 16, amplitude);
            if (android.os.Build.VERSION.SDK_INT >= 33)
                vibrator.vibrate(effect, new android.os.VibrationAttributes.Builder()
                    .setUsage(android.os.VibrationAttributes.USAGE_MEDIA).build());
            else vibrator.vibrate(effect, new android.media.AudioAttributes.Builder()
                .setUsage(android.media.AudioAttributes.USAGE_GAME)
                .setContentType(android.media.AudioAttributes.CONTENT_TYPE_SONIFICATION).build());
        });
    }
    // Bounded timing summaries from real play; no input injection or frame scheduling changes.
    @Override protected org.libsdl.app.SDLSurface createSDLSurface(android.content.Context context) {
        return new org.libsdl.app.SDLSurface(context) {
            private int samples;
            private long totalAge, maxAge;
            @Override public boolean onTouch(android.view.View view, android.view.MotionEvent event) {
                if (event.getActionMasked() == android.view.MotionEvent.ACTION_MOVE) {
                    long age = Math.max(0, android.os.SystemClock.uptimeMillis() - event.getEventTime());
                    totalAge += age;
                    maxAge = Math.max(maxAge, age);
                    if (++samples == 120) {
                        Log.i("TankticsTouchTiming", "Android delivery: samples=" + samples
                            + " average=" + (totalAge / (double)samples) + "ms max=" + maxAge + "ms");
                        samples = 0;
                        totalAge = maxAge = 0;
                    }
                }
                return super.onTouch(view, event);
            }
        };
    }
    private TankticsCrashReporter crashReporter;
    @Override protected void onCreate(android.os.Bundle saved){
        try{crashReporter=new TankticsCrashReporter(this,true);}catch(Exception e){Log.e("TankticsCrashReports","Reporting setup unavailable; game still starts",e);}
        super.onCreate(saved);
    }
    private final TankticsMedia movieMedia=new TankticsMedia(this);
    public void tankticsCoopSession(boolean active) {
        runOnUiThread(() -> {
            android.content.Intent intent = new android.content.Intent(this, TankticsCoopService.class);
            if (!active) {
                stopService(intent);
            } else if (!isFinishing() && !isDestroyed()) {
                try { startService(intent); }
                catch (IllegalStateException | SecurityException error) {
                    Log.w("TankticsCoop", "Background co-op session unavailable", error);
                }
            }
        });
    }
    public int startTankticsMovie(String path,int volume,boolean fill){return movieMedia.start(path,volume,fill);}
    public int tankticsMovieStatus(int id){return movieMedia.status(id);}
    public String tankticsMovieError(int id){return movieMedia.error(id);}
    public void endTankticsMovie(int id){movieMedia.end(id);}
    public int[] tankticsMovieThumbnail(String path){return movieMedia.thumbnail(path);}
    @Override protected void onPause(){movieMedia.foreground(false);super.onPause();}
    @Override protected void onResume(){super.onResume();movieMedia.foreground(true);}
    @Override protected void onDestroy(){stopService(new android.content.Intent(this,TankticsCoopService.class));if(crashReporter!=null)crashReporter.close();movieMedia.destroy();super.onDestroy();}
    @Override protected void main() {
        try {
            File runtime = new File(getFilesDir(), "runtime");
            String version;
            try (InputStream in = getAssets().open("runtime/version.txt")) {
                version = new String(readAll(in), StandardCharsets.UTF_8);
            }
            File marker = new File(runtime, "version.txt");
            String installed = marker.isFile() ? new String(Files.readAllBytes(marker.toPath()), StandardCharsets.UTF_8) : "";
            boolean updateOnly = java.util.Arrays.asList(getAssets().list("runtime")).contains("update-only.marker");
            if (updateOnly && !version.equals(installed))
                throw new IOException("This update requires matching Tanktics game data already installed. Install the full Tanktics To Go package first.");
            if (!version.equals(installed)) {
                runOnUiThread(() -> android.widget.Toast.makeText(this,
                    "Preparing Tanktics game data…", android.widget.Toast.LENGTH_LONG).show());
                copyTree("runtime", runtime);
                // Commit version only after all files copied successfully.
                Files.write(marker.toPath(), version.getBytes(StandardCharsets.UTF_8));
            }
            // Preserve user scores; install the original read-only baseline only if missing.
            File scoreSeed = new File(runtime, "game/data/hstable");
            if (!scoreSeed.isFile()) {
                File parent = scoreSeed.getParentFile();
                if (!parent.isDirectory() && !parent.mkdirs()) throw new IOException("Cannot create score baseline folder");
                copyTree("original-hstable.bin", scoreSeed);
                if (scoreSeed.length() < 360000) throw new IOException("Original score baseline is truncated");
            }
            // Authored menu content updates independently of commercial game data.
            copyTree("menu-pasture-layout.txt", new File(runtime, "native-prototype/bin/world-assets/menu-pasture-layout.txt"));
            super.main();
        } catch (Exception e) {
            Log.e("Tanktics", "Preparing game data failed", e);
            runOnUiThread(() -> new AlertDialog.Builder(this).setTitle("Tanktics setup failed")
                .setMessage(e.toString()).setPositiveButton("Close", (d,w) -> finish()).show());
        }
    }
    private static byte[] readAll(InputStream in) throws IOException {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        byte[] block = new byte[8192]; int n;
        while ((n = in.read(block)) != -1) out.write(block, 0, n);
        return out.toByteArray();
    }
    private void copyTree(String asset, File output) throws IOException {
        String[] children = getAssets().list(asset);
        if (children != null && children.length > 0) {
            if (!output.isDirectory() && !output.mkdirs()) throw new IOException("Cannot create " + output);
            for (String child : children) if (!asset.equals("runtime") || !child.equals("version.txt"))
                copyTree(asset + "/" + child, new File(output, child));
        } else {
            File temporary = new File(output.getPath() + ".tmp");
            try (InputStream in = getAssets().open(asset); OutputStream out = new FileOutputStream(temporary)) {
                byte[] block = new byte[65536]; int n;
                while ((n = in.read(block)) != -1) out.write(block, 0, n);
            }
            Files.move(temporary.toPath(), output.toPath(), StandardCopyOption.REPLACE_EXISTING);
        }
    }
}
