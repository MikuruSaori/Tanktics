package org.tanktics.prototype;

import java.io.*;
import java.nio.file.*;
import java.util.*;

/** Durable transport queue. A report is removed only after a tracker receipt is saved. */
public final class MobileCrashOutbox {
    public interface Transport { String send(File report) throws IOException; }
    public static final int MAX_BYTES=2*1024*1024;
    private final File pending,receipts;
    public MobileCrashOutbox(File root) throws IOException {
        pending=new File(root,"pending");receipts=new File(root,"receipts");
        if((!pending.isDirectory()&&!pending.mkdirs())||(!receipts.isDirectory()&&!receipts.mkdirs()))throw new IOException("Cannot prepare mobile crash outbox");
    }
    private static void checkId(String id) { if(id==null||!id.matches("[0-9]{10,}-[0-9]+"))throw new IllegalArgumentException("Invalid report identifier"); }
    public boolean contains(String id) { checkId(id);return new File(pending,id+".json").isFile()||new File(receipts,id+".sent").isFile(); }
    public static void atomicWrite(File target,byte[] bytes) throws IOException {
        File temp=new File(target.getParentFile(),target.getName()+"."+UUID.randomUUID()+".tmp");
        try {
            try(FileOutputStream output=new FileOutputStream(temp)){output.write(bytes);output.getFD().sync();}
            try {Files.move(temp.toPath(),target.toPath(),StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);}
            catch(AtomicMoveNotSupportedException unsupported){Files.move(temp.toPath(),target.toPath(),StandardCopyOption.REPLACE_EXISTING);}
        } finally {Files.deleteIfExists(temp.toPath());}
    }
    public synchronized boolean enqueue(String id,byte[] bytes) throws IOException {
        checkId(id);if(bytes.length>MAX_BYTES)throw new IOException("Crash report is too large");
        if(contains(id))return false;atomicWrite(new File(pending,id+".json"),bytes);return true;
    }
    public int sendPending(Transport transport) throws IOException {
        File[] files=pending.listFiles(f->f.isFile()&&!Files.isSymbolicLink(f.toPath())&&f.getName().matches("[0-9]{10,}-[0-9]+\\.json"));
        if(files==null)return 0;Arrays.sort(files,Comparator.comparing(File::getName));int sent=0;
        for(File file:files){if(sent>=10)break;String name=file.getName(),id=name.substring(0,name.length()-5);
            try {
                String ticket=transport.send(file);if(ticket==null||!ticket.matches("TKT-[0-9]+"))continue;
                atomicWrite(new File(receipts,id+".sent"),(ticket+"\n").getBytes(java.nio.charset.StandardCharsets.UTF_8));
                Files.deleteIfExists(file.toPath());sent++;
            }catch(IOException unavailable){break;}
        }
        return sent;
    }
    public int pendingCount(){File[] files=pending.listFiles(f->f.getName().endsWith(".json"));return files==null?0:files.length;}
}
