package org.pocketos.nativeapp;

import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioTrack;
import android.os.Process;
import android.util.Log;

// The JNI caller transfers an owned PCM array. Loop and replacement buffers
// are immutable. Only the worker touches its streaming AudioTrack.
final class PcmTransport {
    private static final String TAG="PocketOSNative";
    private volatile int volume=70;
    private volatile boolean paused;
    private Loop loop;
    private AudioTrack preview;

    private static AudioTrack.Builder builder(int rate,int channels){
        return new AudioTrack.Builder()
            .setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA)
                .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
            .setAudioFormat(new AudioFormat.Builder().setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                .setSampleRate(rate).setChannelMask(channels==1?AudioFormat.CHANNEL_OUT_MONO:AudioFormat.CHANNEL_OUT_STEREO).build());
    }
    private static void release(AudioTrack track){
        if(track!=null)try{track.release();}catch(RuntimeException ignored){}
    }
    private synchronized void stopPreview(){release(preview);preview=null;}
    synchronized void stopLoop(){if(loop!=null){loop.stop=true;loop=null;}}
    synchronized void close(){stopLoop();stopPreview();}
    synchronized void setVolume(int v){
        volume=Math.max(0,Math.min(100,v));
        if(preview!=null)try{preview.setVolume(volume/100f);}catch(RuntimeException ignored){}
    }
    synchronized void setPaused(boolean value){paused=value;if(value)stopPreview();}
    synchronized boolean submit(short[] samples,int rate,int channels,int mode){
        if(samples==null||samples.length==0||(channels!=1&&channels!=2)||
            samples.length%channels!=0||rate<8000||rate>192000)return false;
        if(mode==2){
            if(loop==null||loop.stop||loop.rate!=rate||loop.channels!=channels)return false;
            loop.pending=samples;return true;
        }
        if(mode==1){
            AudioTrack track=null;
            try{
                int mask=channels==1?AudioFormat.CHANNEL_OUT_MONO:AudioFormat.CHANNEL_OUT_STEREO;
                int minimum=AudioTrack.getMinBufferSize(rate,mask,AudioFormat.ENCODING_PCM_16BIT);
                if(minimum<=0)return false;
                track=builder(rate,channels).setTransferMode(AudioTrack.MODE_STREAM)
                    .setBufferSizeInBytes(Math.max(minimum,rate*channels*2/20)).build();
                if(track.getState()!=AudioTrack.STATE_INITIALIZED){release(track);return false;}
                stopLoop();stopPreview();
                Loop next=new Loop(track,samples,rate,channels);
                loop=next;
                new Thread(next,"PocketOS PCM").start();
                return true;
            }catch(RuntimeException e){release(track);Log.e(TAG,"PCM loop start failed",e);return false;}
        }
        if(mode!=0)return false;
        stopPreview();
        AudioTrack track=null;
        try{
            track=builder(rate,channels).setTransferMode(AudioTrack.MODE_STATIC)
                .setBufferSizeInBytes(samples.length*2).build();
            if(track.getState()==AudioTrack.STATE_UNINITIALIZED||
                track.write(samples,0,samples.length)!=samples.length||
                track.getState()!=AudioTrack.STATE_INITIALIZED){release(track);return false;}
            track.setVolume(volume/100f);track.play();preview=track;return true;
        }catch(RuntimeException e){release(track);Log.e(TAG,"PCM preview failed",e);return false;}
    }
    private final class Loop implements Runnable {
        final AudioTrack track;
        final int rate,channels;
        volatile boolean stop;
        volatile short[] pending;
        short[] clip;
        Loop(AudioTrack t,short[] initial,int r,int c){track=t;clip=initial;rate=r;channels=c;}
        @Override public void run(){
            int offset=0,applied=-1;
            boolean playing=false;
            try{
                Process.setThreadPriority(Process.THREAD_PRIORITY_AUDIO);
                while(!stop){
                    if(paused){
                        if(playing){track.pause();playing=false;}
                        Thread.sleep(10);continue;
                    }
                    int v=volume;
                    if(v!=applied){track.setVolume(v/100f);applied=v;}
                    if(!playing){track.play();playing=true;}
                    int count=Math.min(clip.length-offset,512*channels);
                    int n=track.write(clip,offset,count,AudioTrack.WRITE_NON_BLOCKING);
                    if(n<0){Log.e(TAG,"PCM write failed "+n);break;}
                    if(n==0){Thread.sleep(3);continue;}
                    offset+=n;
                    if(offset==clip.length){
                        // Under the same lock as submit: no lost concurrent edit.
                        synchronized(PcmTransport.this){
                            if(pending!=null){clip=pending;pending=null;}
                        }
                        offset=0;
                    }
                }
            }catch(InterruptedException e){Thread.currentThread().interrupt();}
            catch(RuntimeException e){Log.e(TAG,"PCM loop failed",e);}
            finally{
                try{track.pause();track.flush();}catch(RuntimeException ignored){}
                release(track);
                synchronized(PcmTransport.this){stop=true;if(loop==this)loop=null;}
            }
        }
    }
}
