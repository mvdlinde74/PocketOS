package org.pocketos.nativeapp;

import android.app.Activity;
import android.os.Bundle;
import android.view.Choreographer;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowManager;

public final class MainActivity extends Activity implements SurfaceHolder.Callback, Choreographer.FrameCallback {
    static { System.loadLibrary("pocketos"); }
    private static native long create(Surface surface,int width,int height,String files);
    private static native void destroy(long handle);
    private static native void frame(long handle);
    private static native void touch(long handle,float x,float y,int width,int height,boolean down);
    private static native void redraw(long handle);
    private SurfaceView view;
    private long handle;
    private boolean resumed, scheduled;
    private int pointer=-1, frameWidth, frameHeight;
    private void immersive() {
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN |
            View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE |
            View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if(android.os.Build.VERSION.SDK_INT>=28){
            WindowManager.LayoutParams attrs=getWindow().getAttributes();
            attrs.layoutInDisplayCutoutMode=WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(attrs);
        }
        immersive();
        view=new SurfaceView(this);
        view.getHolder().addCallback(this);
        view.addOnLayoutChangeListener((v,l,t,r,b,ol,ot,oright,ob)->{
            if(view.getHolder().getSurface().isValid())ensureCore(view.getHolder());
        });
        view.setOnTouchListener((v,e)->{
            if(handle==0)return true;
            int action=e.getActionMasked(), index=e.getActionIndex();
            if(action==MotionEvent.ACTION_DOWN)pointer=e.getPointerId(index);
            if(action==MotionEvent.ACTION_CANCEL ||
                ((action==MotionEvent.ACTION_UP || action==MotionEvent.ACTION_POINTER_UP) &&
                    e.getPointerId(index)==pointer)){
                releaseTouch();return true;
            }
            int i=e.findPointerIndex(pointer);
            if(i>=0)touch(handle,e.getX(i),e.getY(i),v.getWidth(),v.getHeight(),true);
            return true;
        });
        setContentView(view);
    }
    private void releaseTouch() {
        pointer=-1;
        if(handle!=0)touch(handle,0,0,1,1,false);
    }
    private void schedule() {
        if(resumed && handle!=0 && !scheduled){
            scheduled=true;Choreographer.getInstance().postFrameCallback(this);
        }
    }
    private void unschedule() {
        Choreographer.getInstance().removeFrameCallback(this);scheduled=false;
    }
    @Override public void doFrame(long time) {
        scheduled=false;
        if(resumed&&handle!=0){frame(handle);schedule();}
    }
    private void ensureCore(SurfaceHolder holder) {
        final int width=view.getWidth(),height=view.getHeight();
        if(width<=0||height<=0||!holder.getSurface().isValid())return;
        if(handle!=0 && (width!=frameWidth || height!=frameHeight)){
            unschedule();releaseTouch();destroy(handle);handle=0;
        }
        if(handle==0){
            handle=create(holder.getSurface(),width,height,getFilesDir().getAbsolutePath());
            if(handle==0){android.util.Log.e("PocketOSNative","Native Core creation failed");finish();return;}
            frameWidth=width;frameHeight=height;
        }
        redraw(handle);schedule();
    }
    @Override public void surfaceCreated(SurfaceHolder holder) {ensureCore(holder);}
    @Override public void surfaceChanged(SurfaceHolder holder,int format,int width,int height) {ensureCore(holder);}
    @Override public void surfaceDestroyed(SurfaceHolder holder) {
        unschedule();releaseTouch();
        if(handle!=0){destroy(handle);handle=0;}
    }
    @Override protected void onResume(){super.onResume();resumed=true;immersive();if(handle!=0)redraw(handle);schedule();}
    @Override protected void onPause(){resumed=false;unschedule();releaseTouch();super.onPause();}
    @Override public void onWindowFocusChanged(boolean focus){super.onWindowFocusChanged(focus);if(focus)immersive();else releaseTouch();}
}
