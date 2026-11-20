package org.tanktics.prototype;

import android.app.*;
import android.app.job.*;
import android.content.*;
import android.os.Build;
import android.util.Log;
import android.util.Base64;
import org.json.*;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.security.MessageDigest;
import java.util.*;
import java.util.concurrent.*;
import java.util.zip.*;

/** Reporting is independent of gameplay and never blocks on a network connection. */
public final class TankticsCrashReporter {
    private final Context context;
    private final File root,journalFile;
    private final MobileCrashOutbox outbox;
    private final ScheduledExecutorService worker=Executors.newSingleThreadScheduledExecutor();
    private JSONObject ownSession;
    private android.net.Network reportingNetwork;
    private static boolean handlerInstalled;
    private static Thread.UncaughtExceptionHandler originalHandler;
    private static final String TAG="TankticsCrashReports";
    public TankticsCrashReporter(Context c,boolean gameProcess) throws Exception {
        context=c.getApplicationContext();root=new File(context.getFilesDir(),"mobile-reporting");root.mkdirs();journalFile=new File(root,"sessions.json");outbox=new MobileCrashOutbox(root);
        File since=new File(root,"tracking-since.txt");if(!since.exists())MobileCrashOutbox.atomicWrite(since,Long.toString(System.currentTimeMillis()).getBytes(StandardCharsets.UTF_8));
        if(gameProcess){
            ownSession=new JSONObject().put("startedMs",System.currentTimeMillis()).put("pid",android.os.Process.myPid()).put("sourceRevision",sourceRevision());writeSession();
            synchronized(TankticsCrashReporter.class){if(!handlerInstalled){originalHandler=Thread.getDefaultUncaughtExceptionHandler();handlerInstalled=true;}}
            Thread.UncaughtExceptionHandler previous=originalHandler;
            Thread.setDefaultUncaughtExceptionHandler((thread,error)->{try{captureJava(thread,error);schedule(context,false);}catch(Throwable reportingFailure){Log.e(TAG,"Could not preserve Java crash",reportingFailure);}finally{if(previous!=null)previous.uncaughtException(thread,error);else{android.os.Process.killProcess(android.os.Process.myPid());System.exit(10);}}});
            schedule(context,true);
            worker.execute(()->{try{ownSession.put("sha256",hash(new File(context.getApplicationInfo().sourceDir)));try(ZipFile apk=new ZipFile(context.getApplicationInfo().sourceDir)){ZipEntry entry=apk.getEntry("lib/arm64-v8a/libmain.so");if(entry!=null)try(InputStream in=apk.getInputStream(entry)){ownSession.put("nativeLibrarySha256",hash(in));}}writeSession();}catch(Exception e){Log.w(TAG,"Build hash unavailable; source identity retained",e);}});
            worker.scheduleWithFixedDelay(()->{try{collectAndSend();}catch(Exception e){Log.w(TAG,"Reports retained for later delivery: "+e.getMessage());}},2,30,TimeUnit.SECONDS);
        }
    }
    private String sourceRevision(){try{return new JSONObject(new String(read(context.getAssets().open("android-build.json"),4096),StandardCharsets.UTF_8)).optString("sourceRevision","unidentified");}catch(Exception missing){return "unidentified";}}
    private synchronized void writeSession() throws Exception {
        JSONArray previous=journalFile.isFile()?new JSONArray(new String(Files.readAllBytes(journalFile.toPath()),StandardCharsets.UTF_8)):new JSONArray(),next=new JSONArray();
        for(int i=Math.max(0,previous.length()-15);i<previous.length();i++)if(previous.getJSONObject(i).optLong("startedMs")!=ownSession.optLong("startedMs"))next.put(previous.getJSONObject(i));
        next.put(new JSONObject(ownSession.toString()));MobileCrashOutbox.atomicWrite(journalFile,next.toString().getBytes(StandardCharsets.UTF_8));
    }
    private JSONObject sessionAt(long when){try{JSONArray rows=new JSONArray(new String(Files.readAllBytes(journalFile.toPath()),StandardCharsets.UTF_8));JSONObject best=new JSONObject();for(int i=0;i<rows.length();i++){JSONObject row=rows.getJSONObject(i);if(row.optLong("startedMs")<=when&&row.optLong("startedMs")>=best.optLong("startedMs"))best=row;}return new JSONObject(best.toString());}catch(Exception missing){return new JSONObject();}}
    private static String hex(byte[] bytes){StringBuilder text=new StringBuilder();for(byte b:bytes)text.append(String.format(Locale.ROOT,"%02x",b&255));return text.toString();}
    private static String hash(File file) throws Exception {try(InputStream in=new FileInputStream(file)){return hash(in);}}
    private static String hash(InputStream in) throws Exception {MessageDigest digest=MessageDigest.getInstance("SHA-256");byte[] block=new byte[65536];int n;while((n=in.read(block))!=-1)digest.update(block,0,n);return hex(digest.digest());}
    private static byte[] read(InputStream in,int limit) throws IOException {try(InputStream input=in;ByteArrayOutputStream out=new ByteArrayOutputStream()){byte[] block=new byte[8192];int n;while((n=input.read(block))!=-1){if(out.size()+n>limit)throw new IOException("Diagnostic exceeds size bound");out.write(block,0,n);}return out.toByteArray();}}
    private static String trim(String text,int max){return text.length()>max?text.substring(0,max):text;}
    private JSONObject base(String id,long time,String error,String level) throws Exception {return new JSONObject().put("schema",1).put("id",id).put("timestampMs",time).put("platform","android").put("level",trim(level,120)).put("error",trim(error,8000)).put("build",trim("Android source "+sessionAt(time).optString("sourceRevision","unidentified"),200)).put("appBuild",sessionAt(time)).put("device",Build.MANUFACTURER+" "+Build.MODEL+" / Android "+Build.VERSION.RELEASE);}
    private void save(JSONObject report) throws Exception {byte[] bytes=report.toString().getBytes(StandardCharsets.UTF_8);if(bytes.length>MobileCrashOutbox.MAX_BYTES){report.remove("androidExitTrace");report.put("traceNote","Trace omitted to keep report within transport bound");bytes=report.toString().getBytes(StandardCharsets.UTF_8);}if(bytes.length>MobileCrashOutbox.MAX_BYTES){report.put("diagnostics",trim(report.optString("diagnostics"),250000));report.put("diagnosticNote","Original native report, when present, remains on this phone");bytes=report.toString().getBytes(StandardCharsets.UTF_8);}outbox.enqueue(report.getString("id"),bytes);}
    private void captureJava(Thread thread,Throwable error) throws Exception {
        long now=System.currentTimeMillis();String id=now+"-"+(UUID.randomUUID().getLeastSignificantBits()&Long.MAX_VALUE);StringWriter trace=new StringWriter();error.printStackTrace(new PrintWriter(trace));
        save(base(id,now,"Uncaught Java exception: "+error,"android/runtime").put("diagnostics",trim("Thread: "+thread.getName()+"\n"+trace,180000)));
        MobileCrashOutbox.atomicWrite(new File(root,"java-exit-"+android.os.Process.myPid()+".txt"),Long.toString(now).getBytes(StandardCharsets.UTF_8));
    }
    private void collectNativeReports() throws Exception {
        File directory=new File(context.getFilesDir(),"runtime/crash-reports");File[] files=directory.listFiles(f->f.isFile()&&f.getName().matches("[0-9]{10,}-[0-9]+\\.json"));if(files==null)return;Arrays.sort(files,Comparator.comparing(File::getName));int added=0;
        for(File file:files){if(added>=10)break;String id=file.getName().replace(".json","");if(outbox.contains(id))continue;try{JSONObject report=new JSONObject(new String(read(new FileInputStream(file),MobileCrashOutbox.MAX_BYTES-4096),StandardCharsets.UTF_8));report.put("platform","android").put("appBuild",sessionAt(report.getLong("timestampMs")));save(report);added++;}catch(Exception malformed){Log.w(TAG,"Original native report retained: "+file.getName()+": "+malformed.getMessage());}}
    }
    private JSONObject recentPlay(long when){File folder=new File(context.getFilesDir(),"runtime/play-logs");File[] files=folder.listFiles(f->f.isFile()&&f.getName().matches("session-[0-7]\\.json"));JSONObject best=new JSONObject();if(files!=null)for(File file:files)try{JSONObject candidate=new JSONObject(new String(read(new FileInputStream(file),200000),StandardCharsets.UTF_8));long start=candidate.optLong("startedMs");if(start<=when&&start>=sessionAt(when).optLong("startedMs")&&start>=best.optLong("startedMs"))best=candidate;}catch(Exception ignored){}return best;}
    private void collectProcessExits() throws Exception {
        if(Build.VERSION.SDK_INT<30)return;long since=Long.parseLong(new String(Files.readAllBytes(new File(root,"tracking-since.txt").toPath()),StandardCharsets.UTF_8));
        ActivityManager manager=(ActivityManager)context.getSystemService(Context.ACTIVITY_SERVICE);
        for(ApplicationExitInfo exit:manager.getHistoricalProcessExitReasons(context.getPackageName(),0,16)){
            int reason=exit.getReason();long at=exit.getTimestamp();if(at<since||!context.getPackageName().equals(exit.getProcessName()))continue;
            boolean foreground=exit.getImportance()<=ActivityManager.RunningAppProcessInfo.IMPORTANCE_VISIBLE;boolean crash=(reason==ApplicationExitInfo.REASON_LOW_MEMORY&&foreground)||reason==ApplicationExitInfo.REASON_CRASH||reason==ApplicationExitInfo.REASON_CRASH_NATIVE||reason==ApplicationExitInfo.REASON_ANR||(reason==ApplicationExitInfo.REASON_SIGNALED&&(exit.getStatus()==6||exit.getStatus()==11||(exit.getStatus()==9&&foreground)));if(!crash)continue;
            String id=at+"-"+exit.getPid();if(outbox.contains(id))continue;
            File javaMarker=new File(root,"java-exit-"+exit.getPid()+".txt");if(javaMarker.isFile()){long javaTime=Long.parseLong(new String(Files.readAllBytes(javaMarker.toPath()),StandardCharsets.UTF_8));if(Math.abs(javaTime-at)<60000)continue;}
            JSONObject play=recentPlay(at);String error=reason==ApplicationExitInfo.REASON_ANR?"Android application not responding":"Android process crash (reason "+reason+", status "+exit.getStatus()+")";
            JSONObject report=base(id,at,error,play.optString("level","android/runtime")).put("diagnostics",trim("Android description: "+exit.getDescription()+"\nProcess: "+exit.getProcessName()+" / importance="+exit.getImportance()+" / PSS="+exit.getPss()+"KB / RSS="+exit.getRss()+"KB\n"+play.optString("diagnostics","No matching recent play history available."),250000));
            try{InputStream trace=exit.getTraceInputStream();if(trace!=null){byte[] bytes=read(trace,1000000);report.put("androidExitTrace",new JSONObject().put("encoding",reason==ApplicationExitInfo.REASON_CRASH_NATIVE?"base64-protobuf-tombstone":"base64").put("data",Base64.encodeToString(bytes,Base64.NO_WRAP)));if(reason==ApplicationExitInfo.REASON_CRASH_NATIVE)try{String frames=AndroidTombstoneSummary.summarize(bytes);if(!frames.isEmpty()){report.put("nativeBacktrace",frames);report.put("error",trim(error+": "+frames,8000));}}catch(IOException unknownSchema){report.put("traceNote","Raw trace retained; stack summary unavailable");}}}catch(IOException unavailable){report.put("traceNote","Android trace unavailable or above diagnostic size limit");}save(report);
        }
    }
    private JSONObject configuration() throws Exception {JSONObject config=new JSONObject(new String(Files.readAllBytes(new File(root,"config.json").toPath()),StandardCharsets.UTF_8));URI url=new URI(config.getString("baseUrl"));String host=url.getHost();if(!"http".equals(url.getScheme())||host==null||!host.matches("(?:10\\.[0-9.]+|192\\.168\\.[0-9.]+|172\\.(?:1[6-9]|2[0-9]|3[01])\\.[0-9.]+)")||!config.getString("token").matches("[a-f0-9]{64}"))throw new IOException("Mobile pairing configuration is invalid");return config;}
    private JSONObject request(JSONObject config,String endpoint,File report) throws Exception {
        URL destination=new URL(config.getString("baseUrl")+endpoint);HttpURLConnection connection=(HttpURLConnection)(reportingNetwork==null?destination.openConnection():reportingNetwork.openConnection(destination));connection.setInstanceFollowRedirects(false);connection.setConnectTimeout(5000);connection.setReadTimeout(5000);connection.setRequestProperty("x-tanktics-mobile-key",config.getString("token"));
        try{if(report!=null){connection.setRequestMethod("POST");connection.setDoOutput(true);connection.setRequestProperty("Content-Type","application/json");connection.setFixedLengthStreamingMode(report.length());try(OutputStream out=connection.getOutputStream();InputStream input=new FileInputStream(report)){byte[] bytes=new byte[8192];int n;while((n=input.read(bytes))!=-1)out.write(bytes,0,n);}}
            int status=connection.getResponseCode();if(status<200||status>=300)throw new IOException("Tracker returned "+status);return new JSONObject(new String(read(connection.getInputStream(),16384),StandardCharsets.UTF_8));
        }finally{connection.disconnect();}
    }
    public void collectAndSend() throws Exception {
        try{collectProcessExits();}catch(Exception unavailable){Log.w(TAG,"Android exit history unavailable; native outbox still works",unavailable);}collectNativeReports();File configFile=new File(root,"config.json");if(!configFile.isFile())return;android.net.ConnectivityManager networks=(android.net.ConnectivityManager)context.getSystemService(Context.CONNECTIVITY_SERVICE);reportingNetwork=null;for(android.net.Network candidate:networks.getAllNetworks()){android.net.NetworkCapabilities network=networks.getNetworkCapabilities(candidate);if(network!=null&&(network.hasTransport(android.net.NetworkCapabilities.TRANSPORT_WIFI)||network.hasTransport(android.net.NetworkCapabilities.TRANSPORT_ETHERNET))){reportingNetwork=candidate;break;}}if(reportingNetwork==null){Log.i(TAG,"No home-network transport; pending="+outbox.pendingCount());return;}JSONObject config=configuration();
        // Health confirms pairing without manufacturing a crash ticket.
        if(!request(config,"/api/mobile/health",null).optBoolean("mobileCrashUpload"))throw new IOException("Tracker mobile endpoint unavailable");
        int sent=outbox.sendPending(file->{try{JSONObject receipt=request(config,"/api/mobile/crashes",file);String id=file.getName().replace(".json","");return receipt.optBoolean("received")&&id.equals(receipt.optString("id"))?receipt.optString("ticketId"):null;}catch(Exception e){Log.w(TAG,"Report retained for retry: "+e.getMessage());throw new IOException(e);}});
        Log.i(TAG,"Tracker reachable; uploaded="+sent+" pending="+outbox.pendingCount());if(outbox.pendingCount()>0)throw new IOException("Reports still waiting for acknowledgment");
    }
    public static void schedule(Context context,boolean periodic){try{JobScheduler jobs=(JobScheduler)context.getSystemService(Context.JOB_SCHEDULER_SERVICE);JobInfo.Builder job=new JobInfo.Builder(periodic?27128:27129,new ComponentName(context,TankticsCrashJobService.class)).setRequiredNetworkType(JobInfo.NETWORK_TYPE_ANY).setPersisted(true).setBackoffCriteria(30000,JobInfo.BACKOFF_POLICY_EXPONENTIAL);if(periodic)job.setPeriodic(15*60*1000);else job.setMinimumLatency(1000);jobs.schedule(job.build());}catch(Exception e){Log.w(TAG,"Background scheduling unavailable; foreground retry remains",e);}}
    public void close(){worker.shutdownNow();}
}
