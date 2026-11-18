package org.tanktics.prototype;

/** Shared between UI callbacks and the SDL thread; terminal callbacks cannot restart playback. */
final class MoviePlaybackState {
    static final int PREPARING=0, PLAYING=1, FINISHED=2, SKIPPED=3, PAUSED=4, QUIT=5, FAILED=-1;
    private int terminal=0;
    private boolean ready=false, paused=false;
    synchronized int get() { return terminal!=0 ? terminal : paused ? PAUSED : ready ? PLAYING : PREPARING; }
    synchronized boolean terminal() { return terminal!=0; }
    synchronized void ready() { if(terminal==0)ready=true; }
    synchronized void loading() { if(terminal==0)ready=false; }
    synchronized void pause(boolean value) { if(terminal==0)paused=value; }
    synchronized boolean finish(int result) {
        if(result!=FINISHED&&result!=SKIPPED&&result!=QUIT&&result!=FAILED)throw new IllegalArgumentException("Invalid movie result");
        if(terminal!=0)return false;
        terminal=result;return true;
    }
}
