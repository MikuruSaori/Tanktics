package org.tanktics.prototype;

import android.app.Activity;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.SurfaceTexture;
import android.media.AudioAttributes;
import android.media.MediaMetadataRetriever;
import android.media.MediaPlayer;
import android.util.Log;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.TextureView;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import java.io.File;
import java.util.concurrent.atomic.AtomicInteger;

/** Android owns MP4 decoding and its A/V clock; SDL retains the ordinary menu and input loop. */
final class TankticsMedia {
    private final Activity activity;
    private final AtomicInteger ids=new AtomicInteger();
    private volatile Session current;
    private volatile boolean foreground=true;
    private static final class Session {
        final int id,volume;final String path;final boolean fill;
        final MoviePlaybackState state=new MoviePlaybackState();
        volatile String error="";
        FrameLayout overlay;TextureView texture;MediaPlayer player;Surface surface;
        boolean prepared=false,ready=false,started=false;int position=0;
        Session(int id,String path,int volume,boolean fill){this.id=id;this.path=path;this.volume=volume;this.fill=fill;}
    }
    TankticsMedia(Activity activity){this.activity=activity;}
    int start(String path,int volume,boolean fill){
        Session s=new Session(ids.incrementAndGet(),path,Math.max(0,Math.min(100,volume)),fill);
        s.state.pause(!foreground);Session old=current;current=s;
        activity.runOnUiThread(()->{if(old!=null)dispose(old);if(current==s&&!s.state.terminal())show(s);});
        return s.id;
    }
    int status(int id){Session s=current;return s!=null&&s.id==id?s.state.get():MoviePlaybackState.SKIPPED;}
    String error(int id){Session s=current;return s!=null&&s.id==id?s.error:"Movie request ended";}
    void end(int id){Session s=current;if(s==null||s.id!=id)return;s.state.finish(MoviePlaybackState.SKIPPED);activity.runOnUiThread(()->{dispose(s);if(current==s)current=null;});}
    private boolean active(Session s){return current==s&&!s.state.terminal();}
    private void finish(Session s,int result,String error){
        if(current!=s||s.state.terminal())return;s.error=error;if(!s.state.finish(result))return;
        if(result==MoviePlaybackState.FAILED)Log.e("TankticsMedia",error);
        releasePlayer(s);
    }
    private void show(Session s){
        try {
            if(!new File(s.path).isFile())throw new IllegalArgumentException("Movie file is missing: "+s.path);
            s.overlay=new FrameLayout(activity);s.overlay.setBackgroundColor(Color.BLACK);s.overlay.setFocusable(false);
            s.texture=new TextureView(activity);s.texture.setFocusable(false);
            s.texture.setSurfaceTextureListener(new TextureView.SurfaceTextureListener(){
                public void onSurfaceTextureAvailable(SurfaceTexture texture,int w,int h){if(active(s))open(s,texture);}
                public void onSurfaceTextureSizeChanged(SurfaceTexture texture,int w,int h){layout(s);}
                public void onSurfaceTextureUpdated(SurfaceTexture texture){}
                public boolean onSurfaceTextureDestroyed(SurfaceTexture texture){
                    if(active(s)){if(s.prepared)try{s.position=s.player.getCurrentPosition();}catch(IllegalStateException ignored){}releasePlayer(s);s.state.loading();}
                    return true;
                }
            });
            s.overlay.setOnTouchListener((v,event)->{if(event.getActionMasked()==MotionEvent.ACTION_DOWN)finish(s,MoviePlaybackState.SKIPPED,"");return true;});
            s.texture.setOnTouchListener((v,event)->{if(event.getActionMasked()==MotionEvent.ACTION_DOWN)finish(s,MoviePlaybackState.SKIPPED,"");return true;});
            s.overlay.addView(s.texture,new FrameLayout.LayoutParams(-1,-1));
            activity.addContentView(s.overlay,new ViewGroup.LayoutParams(-1,-1));
        }catch(Exception e){finish(s,MoviePlaybackState.FAILED,e.toString());}
    }
    private void open(Session s,SurfaceTexture texture){
        if(!active(s)||s.player!=null)return;
        try {
            s.surface=new Surface(texture);s.player=new MediaPlayer();
            s.player.setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_MOVIE).build());
            s.player.setSurface(s.surface);float gain=.5f*(s.volume*127/100)/127f;s.player.setVolume(gain,gain);
            s.player.setOnErrorListener((p,what,extra)->{if(s.player==p)finish(s,MoviePlaybackState.FAILED,"Movie decoder error "+what+"/"+extra);return true;});
            s.player.setOnCompletionListener(p->{if(s.player==p)finish(s,MoviePlaybackState.FINISHED,"");});
            s.player.setOnVideoSizeChangedListener((p,w,h)->{if(s.player==p)layout(s);});
            s.player.setOnPreparedListener(p->{
                if(!active(s)||s.player!=p)return;s.prepared=true;layout(s);
                if(s.position>0){p.setOnSeekCompleteListener(done->{if(active(s)&&s.player==done)ready(s);});p.seekTo(s.position,MediaPlayer.SEEK_CLOSEST_SYNC);}else ready(s);
            });
            s.player.setDataSource(s.path);s.player.prepareAsync();
        }catch(Exception e){finish(s,MoviePlaybackState.FAILED,e.toString());}
    }
    private void ready(Session s){
        if(!active(s))return;s.ready=true;s.state.ready();s.state.pause(!foreground);
        if(foreground)try{s.player.start();s.started=true;}catch(IllegalStateException e){finish(s,MoviePlaybackState.FAILED,e.toString());}
    }
    private void layout(Session s){
        if(!active(s)||s.texture==null||!s.prepared||s.player==null)return;
        int w=s.texture.getWidth(),h=s.texture.getHeight(),vw=s.player.getVideoWidth(),vh=s.player.getVideoHeight();
        if(w<=0||h<=0||vw<=0||vh<=0)return;
        float contentHeight=s.fill?vh*(1-34f/240f):vh;
        float scale=s.fill?Math.max(w/(float)vw,h/contentHeight):Math.min(w/(float)vw,h/(float)vh);
        Matrix matrix=new Matrix();matrix.setScale(vw*scale/w,vh*scale/h,w/2f,h/2f);s.texture.setTransform(matrix);
    }
    void foreground(boolean value){
        foreground=value;Session s=current;if(s==null||s.state.terminal())return;s.state.pause(!value);
        activity.runOnUiThread(()->{
            if(!active(s))return;
            try {
                if(!value){if(s.started&&s.player!=null){s.player.pause();s.started=false;}}
                else if(s.ready&&s.player!=null&&!s.started){s.player.start();s.started=true;}
                else if(s.player==null&&s.texture!=null&&s.texture.isAvailable())open(s,s.texture.getSurfaceTexture());
            }catch(IllegalStateException e){finish(s,MoviePlaybackState.FAILED,e.toString());}
        });
    }
    void destroy(){Session s=current;if(s!=null){s.state.finish(MoviePlaybackState.QUIT);dispose(s);}}
    private void releasePlayer(Session s){
        if(s.player!=null){s.player.release();s.player=null;}
        if(s.surface!=null){s.surface.release();s.surface=null;}
        s.prepared=s.ready=s.started=false;
    }
    private void dispose(Session s){releasePlayer(s);if(s.overlay!=null){ViewGroup parent=(ViewGroup)s.overlay.getParent();if(parent!=null)parent.removeView(s.overlay);s.overlay=null;s.texture=null;}}
    int[] thumbnail(String path){
        MediaMetadataRetriever reader=new MediaMetadataRetriever();Bitmap frame=null,software=null,canvas=null;
        try {
            reader.setDataSource(path);frame=reader.getFrameAtTime(1000000,MediaMetadataRetriever.OPTION_CLOSEST_SYNC);if(frame==null)throw new IllegalArgumentException("Movie thumbnail unavailable");
            software=frame.getConfig()==Bitmap.Config.HARDWARE?frame.copy(Bitmap.Config.ARGB_8888,false):frame;
            canvas=Bitmap.createBitmap(128,44,Bitmap.Config.ARGB_8888);Canvas draw=new Canvas(canvas);
            float scale=Math.min(128f/software.getWidth(),44f/software.getHeight());Matrix transform=new Matrix();transform.setScale(scale,scale);transform.postTranslate((128-software.getWidth()*scale)/2,(44-software.getHeight()*scale)/2);
            draw.drawBitmap(software,transform,new Paint(Paint.FILTER_BITMAP_FLAG));int[] pixels=new int[128*44];canvas.getPixels(pixels,0,128,0,0,128,44);return pixels;
        }finally{try{reader.release();}catch(Exception ignored){}if(canvas!=null)canvas.recycle();if(software!=null&&software!=frame)software.recycle();if(frame!=null)frame.recycle();}
    }
}
