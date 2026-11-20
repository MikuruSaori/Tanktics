package org.tanktics.prototype;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

/** Small bounded reader for the public AOSP debuggerd tombstone schema.
 * Extracts the crashing thread's relative frames; ignores registers and memory dumps.
 */
public final class AndroidTombstoneSummary {
    private static final class Fields {
        final Map<Integer,List<Object>> values=new HashMap<>();
        Object get(int field){List<Object> v=values.get(field);return v==null||v.isEmpty()?null:v.get(0);}
        long number(int field){Object v=get(field);return v instanceof Long?(Long)v:0;}
        byte[] bytes(int field){Object v=get(field);return v instanceof byte[]?(byte[])v:new byte[0];}
        String text(int field){return new String(bytes(field),StandardCharsets.UTF_8);}
        List<Object> all(int field){return values.getOrDefault(field,Collections.emptyList());}
    }
    private static long varint(byte[] bytes,int[] at) throws IOException {long n=0;for(int shift=0;shift<64;shift+=7){if(at[0]>=bytes.length)throw new IOException("Truncated protobuf");int b=bytes[at[0]++]&255;if(shift==63&&(b&254)!=0)throw new IOException("Invalid varint");n|=(long)(b&127)<<shift;if((b&128)==0)return n;}throw new IOException("Invalid protobuf varint");}
    private static Fields parse(byte[] bytes) throws IOException {
        if(bytes.length>1000000)throw new IOException("Trace too large");Fields out=new Fields();int[] at={0};int count=0;
        while(at[0]<bytes.length){if(++count>30000)throw new IOException("Too many fields");long tag=varint(bytes,at);int field=(int)(tag>>>3),wire=(int)(tag&7);Object value;
            if(field<=0)throw new IOException("Invalid field");
            if(wire==0)value=varint(bytes,at);
            else if(wire==2){long size=varint(bytes,at);if(size<0||size>bytes.length-at[0])throw new IOException("Truncated field");value=Arrays.copyOfRange(bytes,at[0],at[0]+(int)size);at[0]+=(int)size;}
            else if(wire==1||wire==5){int size=wire==1?8:4;if(bytes.length-at[0]<size)throw new IOException("Truncated fixed field");at[0]+=size;continue;}
            else throw new IOException("Unsupported protobuf field");
            out.values.computeIfAbsent(field,k->new ArrayList<>()).add(value);
        }return out;
    }
    public static String summarize(byte[] bytes) throws IOException {
        Fields tombstone=parse(bytes);long crashingTid=tombstone.number(6);
        for(Object raw:tombstone.all(16)){if(!(raw instanceof byte[]))throw new IOException("Invalid thread entry");Fields entry=parse((byte[])raw);if(entry.number(1)!=crashingTid)continue;Fields thread=parse(entry.bytes(2));StringBuilder summary=new StringBuilder();int count=0;
            for(Object frameBytes:thread.all(4)){if(!(frameBytes instanceof byte[]))throw new IOException("Invalid frame entry");Fields frame=parse((byte[])frameBytes);String module=frame.text(6);module=module.substring(module.lastIndexOf('/')+1);String function=frame.text(4);
                String label=module+":"+(function.isEmpty()?"pc="+Long.toUnsignedString(frame.number(1),16)+"/"+frame.text(8):function);
                if(label.length()>240)label=label.substring(0,240);if(summary.length()>0)summary.append(" <- ");summary.append(label);if(++count==6)break;
            }return summary.toString();
        }return "";
    }
}
