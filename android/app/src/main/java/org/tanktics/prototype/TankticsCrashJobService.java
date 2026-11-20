package org.tanktics.prototype;
import android.app.job.*;
import android.util.Log;
/** Separate process survives a gameplay-process crash; Android controls retry timing. */
public final class TankticsCrashJobService extends JobService {
    private Thread worker;
    @Override public boolean onStartJob(JobParameters params){worker=new Thread(()->{boolean retry=false;TankticsCrashReporter reporter=null;try{reporter=new TankticsCrashReporter(this,false);reporter.collectAndSend();}catch(Exception e){retry=true;Log.w("TankticsCrashReports","Queued reports retained for retry: "+e.getMessage());}finally{if(reporter!=null)reporter.close();jobFinished(params,retry);}},"TankticsReportUpload");worker.start();return true;}
    @Override public boolean onStopJob(JobParameters params){if(worker!=null)worker.interrupt();return true;}
}
