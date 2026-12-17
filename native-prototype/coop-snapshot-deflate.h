#pragma once
#include "coop-world-frame.h"
#include <span>
#include <zlib.h>

namespace CoopSnapshotDeflate {
    // The v36 header's graphics count and liquid texture count stay readable.
    static_assert(CoopWorldFrame::Magic[3]==36);
    constexpr size_t GraphicCountOffset=22, LiquidCountOffset=178;
    struct Layout {size_t start=0,end=0;};
    inline uint16_t read16(std::span<const uint8_t> bytes,size_t at){
        return uint16_t(bytes[at]|uint16_t(bytes[at+1])<<8);
    }
    inline std::optional<Layout> layout(std::span<const uint8_t> bytes){
        if(bytes.size()<CoopWorldFrame::HeaderSize)return {};
        const size_t count=read16(bytes,GraphicCountOffset);
        const size_t start=CoopWorldFrame::HeaderSize+bytes[LiquidCountOffset];
        const size_t end=start+count*CoopWorldFrame::GraphicSize;
        if(count>CoopWorldFrame::MaxGraphics||end>bytes.size())return {};
        return Layout{start,end};
    }
    // Applying the same transform twice restores the original bytes.
    inline bool apply(std::span<uint8_t> bytes,std::span<const uint8_t> reference){
        const auto current=layout(bytes),old=layout(reference);
        if(!current||!old)return false;
        constexpr auto stride=CoopWorldFrame::GraphicSize;
        std::array<uint32_t,CoopWorldFrame::MaxGraphics> offsets{};
        for(size_t at=old->start;at<old->end;at+=stride){
            const auto slot=read16(reference,at);
            if(slot>=offsets.size()||offsets[slot])return false;
            offsets[slot]=uint32_t(at);
        }
        for(size_t at=0;at<std::min(current->start,old->start);++at)
            if(at!=GraphicCountOffset&&at!=GraphicCountOffset+1&&at!=LiquidCountOffset)
                bytes[at]^=reference[at];
        for(size_t at=current->start;at<current->end;at+=stride){
            const auto slot=read16(bytes,at);
            if(slot>=offsets.size())return false;
            const auto prior=offsets[slot];
            if(!prior)continue;
            for(size_t offset=2;offset<stride;++offset)
                bytes[at+offset]^=reference[prior+offset];
        }
        const auto tailLength=std::min(bytes.size()-current->end,reference.size()-old->end);
        for(size_t offset=0;offset<tailLength;++offset)
            bytes[current->end+offset]^=reference[old->end+offset];
        return true;
    }
    // Group the same byte from each graphic record for Deflate. The
    // uncompressed header stays readable so the receiver can invert this
    // before applying the existing slot-based reference transform.
    inline void reorderGraphics(std::span<const uint8_t> source,std::span<uint8_t> target,bool reverse){
        constexpr size_t stride=CoopWorldFrame::GraphicSize;
        const auto count=source.size()/stride;
        for(size_t field=0;field<stride;++field){
            for(size_t row=0;row<count;++row){
                const auto column=field*count+row;
                const auto record=row*stride+field;
                if(reverse)target[record]=source[column];
                else target[column]=source[record];
            }
        }
    }
    inline size_t compress(std::span<const uint8_t> bytes,std::span<uint8_t> output,
                           std::vector<uint8_t>* columnScratch=nullptr){
        if(columnScratch){
            const auto area=layout(bytes);
            if(!area)return 0;
            columnScratch->assign(bytes.begin(),bytes.end());
            const auto count=area->end-area->start;
            reorderGraphics(bytes.subspan(area->start,count),
                            std::span<uint8_t>(*columnScratch).subspan(area->start,count),false);
            bytes=*columnScratch;
        }
        uLongf length=static_cast<uLongf>(output.size());
        return compress2(output.data(),&length,bytes.data(),static_cast<uLong>(bytes.size()),Z_BEST_SPEED)==Z_OK?length:0;
    }
    inline size_t decompress(std::span<const uint8_t> bytes,std::span<uint8_t> output,
                             std::vector<uint8_t>* columnScratch=nullptr){
        z_stream stream{};
        stream.next_in=const_cast<Bytef*>(bytes.data());
        stream.avail_in=static_cast<uInt>(bytes.size());
        stream.next_out=output.data();
        stream.avail_out=static_cast<uInt>(output.size());
        if(inflateInit(&stream)!=Z_OK)return 0;
        const auto status=inflate(&stream,Z_FINISH);
        const auto length=status==Z_STREAM_END&&!stream.avail_in?stream.total_out:0;
        inflateEnd(&stream);
        if(columnScratch&&length){
            const auto area=layout(output.first(length));
            if(!area)return 0;
            auto graphics=output.subspan(area->start,area->end-area->start);
            columnScratch->assign(graphics.begin(),graphics.end());
            reorderGraphics(*columnScratch,graphics,true);
        }
        return length;
    }
}
