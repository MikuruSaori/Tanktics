import org.tanktics.prototype.MobileCrashOutbox;
import java.io.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
public final class CrashOutboxTest {
    private static int checks;
    private static void check(boolean ok,String message){checks++;if(!ok)throw new AssertionError(message);}
    private static byte[] join(byte[]... parts) throws Exception {ByteArrayOutputStream out=new ByteArrayOutputStream();for(byte[] part:parts)out.write(part);return out.toByteArray();}
    private static byte[] number(long v){ByteArrayOutputStream out=new ByteArrayOutputStream();do{int next=(int)(v&127);v>>>=7;out.write(next|(v!=0?128:0));}while(v!=0);return out.toByteArray();}
    private static byte[] field(int id,long v) throws Exception{return join(number((long)id<<3),number(v));}
    private static byte[] field(int id,byte[] v) throws Exception{return join(number(((long)id<<3)|2),number(v.length),v);}
    private static byte[] trace(long pid,long pc) throws Exception{byte[] frame=join(field(1,1234),field(2,pc),field(4,"nativeStep".getBytes(StandardCharsets.UTF_8)),field(6,"/app/libmain.so".getBytes(StandardCharsets.UTF_8)));return join(field(5,pid),field(6,77),field(16,join(field(1,77),field(2,field(4,frame)))));}
    public static void main(String[] args) throws Exception {
        File root=Files.createTempDirectory("tanktics-phone-outbox-").toFile();
        try{
            MobileCrashOutbox outbox=new MobileCrashOutbox(root);String id="1795200000000-42";byte[] bytes="{\"fixture\":true}".getBytes(StandardCharsets.UTF_8);
            check(outbox.enqueue(id,bytes),"New report saved");check(!outbox.enqueue(id,bytes),"Repeated capture does not duplicate");check(outbox.pendingCount()==1,"Exactly one pending report");
            check(outbox.sendPending(file->{throw new IOException("PC offline");})==0,"Offline delivery safely deferred");check(outbox.pendingCount()==1,"Offline failure retains report");
            outbox=new MobileCrashOutbox(root);check(outbox.contains(id),"Queue survives process restart");check(outbox.sendPending(file->null)==0&&outbox.pendingCount()==1,"No receipt cannot delete evidence");
            check(outbox.sendPending(file->{check(java.util.Arrays.equals(Files.readAllBytes(file.toPath()),bytes),"Full unchanged payload sent");return "TKT-231";})==1,"Valid receipt completes delivery");
            check(outbox.pendingCount()==0&&outbox.contains(id),"Receipt saved before pending report removed");outbox=new MobileCrashOutbox(root);check(!outbox.enqueue(id,bytes),"Successful delivery remains deduplicated after restart");
            boolean invalid=false;try{outbox.enqueue("../escape",bytes);}catch(IllegalArgumentException expected){invalid=true;}check(invalid,"Unsafe identifiers rejected");
            boolean large=false;try{outbox.enqueue("1795200000000-43",new byte[MobileCrashOutbox.MAX_BYTES+1]);}catch(IOException expected){large=true;}check(large,"Oversize reports refused without corrupting existing queue");
            String frames=org.tanktics.prototype.AndroidTombstoneSummary.summarize(trace(42,100000));check(frames.equals("libmain.so:nativeStep"),"Public Android tombstone crashing-thread frames decoded");check(frames.equals(org.tanktics.prototype.AndroidTombstoneSummary.summarize(trace(99,200000))),"ASLR and process IDs do not change crash frame signature");boolean truncated=false;try{org.tanktics.prototype.AndroidTombstoneSummary.summarize(new byte[]{(byte)130,1,42});}catch(IOException expected){truncated=true;}check(truncated,"Truncated native trace fails safely");
            System.out.println(checks+" durable Android outbox checks passed");
        }finally{try(java.util.stream.Stream<Path> paths=Files.walk(root.toPath())){paths.sorted(java.util.Comparator.reverseOrder()).forEach(p->{try{Files.delete(p);}catch(IOException e){throw new RuntimeException(e);}});}}
    }
}
