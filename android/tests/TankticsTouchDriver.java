import android.os.SystemClock;
import android.view.InputDevice;
import android.view.InputEvent;
import android.view.MotionEvent;
import java.lang.reflect.Method;

/** Bounded shell-UID device test input; run only with Tanktics To Go foreground. */
public final class TankticsTouchDriver {
    static Object manager; static Method inject; static long down;
    static void event(int action, float[] x, float[] y) throws Exception {
        MotionEvent.PointerProperties[] props = new MotionEvent.PointerProperties[x.length];
        MotionEvent.PointerCoords[] coords = new MotionEvent.PointerCoords[x.length];
        for (int i=0;i<x.length;i++) {
            props[i]=new MotionEvent.PointerProperties(); props[i].id=i; props[i].toolType=MotionEvent.TOOL_TYPE_FINGER;
            coords[i]=new MotionEvent.PointerCoords(); coords[i].x=x[i]; coords[i].y=y[i]; coords[i].pressure=1; coords[i].size=.05f;
        }
        MotionEvent e=MotionEvent.obtain(down,SystemClock.uptimeMillis(),action,x.length,props,coords,0,0,1,1,0,0,InputDevice.SOURCE_TOUCHSCREEN,0);
        try { if (!Boolean.TRUE.equals(inject.invoke(manager,e,2))) throw new IllegalStateException("Input injection refused"); }
        finally { e.recycle(); }
    }
    public static void main(String[] args) throws Exception {
        if(args.length!=5)throw new IllegalArgumentException("chord|modifier x1 y1 x2 y2");
        Class<?> type=Class.forName("android.hardware.input.InputManagerGlobal");
        manager=type.getMethod("getInstance").invoke(null);inject=type.getMethod("injectInputEvent",InputEvent.class,int.class);
        float x1=Float.parseFloat(args[1]),y1=Float.parseFloat(args[2]),x2=Float.parseFloat(args[3]),y2=Float.parseFloat(args[4]);
        down=SystemClock.uptimeMillis();event(MotionEvent.ACTION_DOWN,new float[]{x1},new float[]{y1});SystemClock.sleep(120);
        event(MotionEvent.ACTION_POINTER_DOWN|(1<<MotionEvent.ACTION_POINTER_INDEX_SHIFT),new float[]{x1,x2},new float[]{y1,y2});SystemClock.sleep(80);
        event(MotionEvent.ACTION_POINTER_UP|(1<<MotionEvent.ACTION_POINTER_INDEX_SHIFT),new float[]{x1,x2},new float[]{y1,y2});SystemClock.sleep(60);
        event(MotionEvent.ACTION_UP,new float[]{x1},new float[]{y1});
        System.out.println("Injected one bounded two-finger "+args[0]+" gesture");
    }
}
