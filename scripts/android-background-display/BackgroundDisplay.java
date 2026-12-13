package tanktics.diagnostics;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.PixelFormat;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import android.hardware.display.DisplayManager;
import android.hardware.display.VirtualDisplay;
import android.media.Image;
import android.media.ImageReader;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.Looper;
import android.view.Display;
import java.lang.reflect.Constructor;

public final class BackgroundDisplay {
    private static int flag(Class<?> owner, String name) throws Exception {
        return owner.getField(name).getInt(null);
    }

    public static void main(String[] args) throws Exception {
        if (args.length != 4 || !args[0].matches("/data/local/tmp/tanktics-display-[0-9]+")) throw new IllegalArgumentException("Expected controlled diagnostic prefix and dimensions");
        final int targetWidth = Integer.parseInt(args[1]), targetHeight = Integer.parseInt(args[2]), density = Integer.parseInt(args[3]);
        if (targetWidth < 640 || targetWidth > 4096 || targetHeight < 480 || targetHeight > 4096 || density < 120 || density > 1000) throw new IllegalArgumentException("Invalid diagnostic display geometry");
        Looper.prepareMainLooper();
        Class.forName("com.genymobile.scrcpy.Workarounds").getMethod("apply").invoke(null);
        Context context = (Context) Class.forName("com.genymobile.scrcpy.FakeContext")
                .getMethod("get").invoke(null);
        Constructor<DisplayManager> constructor = DisplayManager.class
                .getDeclaredConstructor(Context.class);
        constructor.setAccessible(true);
        DisplayManager manager = constructor.newInstance(context);

        int flags = DisplayManager.VIRTUAL_DISPLAY_FLAG_PUBLIC
                | DisplayManager.VIRTUAL_DISPLAY_FLAG_OWN_CONTENT_ONLY
                | flag(DisplayManager.class, "VIRTUAL_DISPLAY_FLAG_TRUSTED")
                | flag(DisplayManager.class, "VIRTUAL_DISPLAY_FLAG_OWN_DISPLAY_GROUP")
                | flag(DisplayManager.class, "VIRTUAL_DISPLAY_FLAG_ALWAYS_UNLOCKED")
                | flag(DisplayManager.class, "VIRTUAL_DISPLAY_FLAG_OWN_FOCUS")
                | flag(DisplayManager.class, "VIRTUAL_DISPLAY_FLAG_STEAL_TOP_FOCUS_DISABLED")
                | flag(DisplayManager.class, "VIRTUAL_DISPLAY_FLAG_DESTROY_CONTENT_ON_REMOVAL");
        int required = flag(Display.class, "FLAG_STEAL_TOP_FOCUS_DISABLED")
                | flag(Display.class, "FLAG_ALWAYS_UNLOCKED");

        File request = new File(args[0] + ".request");
        File imagePath = new File(args[0] + ".png");
        HandlerThread consumer = new HandlerThread("BenchmarkSurface");
        consumer.start();
        try (ImageReader images = ImageReader.newInstance(targetWidth, targetHeight, PixelFormat.RGBA_8888, 3)) {
            images.setOnImageAvailableListener(reader -> {
                try (Image image = reader.acquireLatestImage()) {
                    if (image != null && request.delete()) {
                        Image.Plane plane = image.getPlanes()[0];
                        ByteBuffer pixels = plane.getBuffer();
                        int width = image.getWidth(), height = image.getHeight();
                        int[] rgba = new int[width * height];
                        for (int y = 0; y < height; ++y) {
                            for (int x = 0; x < width; ++x) {
                                int i = y * plane.getRowStride() + x * plane.getPixelStride();
                                rgba[y * width + x] = 0xff000000 | (pixels.get(i) & 255) << 16
                                        | (pixels.get(i + 1) & 255) << 8 | pixels.get(i + 2) & 255;
                            }
                        }
                        Bitmap bitmap = Bitmap.createBitmap(rgba, width, height, Bitmap.Config.ARGB_8888);
                        File temporary = new File(imagePath.getPath() + ".partial");
                        try (FileOutputStream stream = new FileOutputStream(temporary)) {
                            if (!bitmap.compress(Bitmap.CompressFormat.PNG, 100, stream)) {
                                throw new IOException("Unable to encode the virtual-display frame");
                            }
                        }
                        if (!temporary.renameTo(imagePath)) {
                            throw new IOException("Unable to publish the virtual-display frame");
                        }
                    }
                } catch (IOException | IllegalStateException failure) {
                    System.err.println("TANKTICS visual capture failed: " + failure.getMessage());
                }
            }, new Handler(consumer.getLooper()));
            VirtualDisplay virtual = manager.createVirtualDisplay(
                    "Tanktics diagnostic", targetWidth, targetHeight, density, images.getSurface(), flags);
            if (virtual == null) {
                throw new IllegalStateException("Android did not create the benchmark display");
            }
            try {
                Display display = virtual.getDisplay();
                if (display.getDisplayId() <= 0 || (display.getFlags() & required) != required) {
                    throw new IllegalStateException("Android did not confirm focus isolation");
                }
                System.out.println("TANKTICS_BACKGROUND_DISPLAY " + display.getDisplayId());
                System.out.flush();
                // The controlling adb process closes stdin to release the display.
                while (System.in.read() >= 0) {
                }
            } finally {
                virtual.release();
            }
        } finally {
            consumer.quitSafely();
        }
    }
}

