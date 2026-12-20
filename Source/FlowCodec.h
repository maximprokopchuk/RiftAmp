#pragma once
#include "Flow.h"
#include <juce_core/juce_core.h>
namespace rift::flowCodec {
// Independent, versioned and bounded. Model binaries are session attachments
// and never part of this portable graph representation.
constexpr int tag=0x46574c31;
inline void write(juce::OutputStream& out,const Flow& f){
    out.writeInt(tag);out.writeInt(f.count);
    for(auto& b:f.banks){out.writeInt(b.head);for(float v:b.values)out.writeFloat(v);}
    for(int v:f.voices)out.writeByte(char(v));
    for(auto& m:f.mixers){
        out.writeFloat(m.blend);out.writeInt(m.solo);
        out.writeFloat(m.levelA);out.writeFloat(m.levelB);out.writeFloat(m.panA);out.writeFloat(m.panB);
        out.writeBool(m.invertA);out.writeBool(m.invertB);
    }
    for(int i=0;i<f.count;++i){
        auto& n=f.nodes[i];
        out.writeByte(char(n.kind));out.writeByte(char(n.slot));out.writeByte(char(n.block));
        out.writeByte(char(int(n.enabled)+2*int(n.external)));
        out.writeByte(char(n.pedal.type));for(float value:n.pedal.value)out.writeFloat(value);
    }
}
inline bool read(juce::InputStream& in,Flow& result){
    Flow f;f.active=true;
    if(in.getNumBytesRemaining()<8||in.readInt()!=tag)return false;
    f.count=in.readInt();
    if(f.count<0||f.count>Flow::maxNodes||
       in.getNumBytesRemaining()<Flow::maxBanks*(4*(rift::count+1)+1)+26*Flow::maxSplits+21*f.count)return false;
    for(auto& b:f.banks){b.head=in.readInt();for(float& v:b.values)v=in.readFloat();}
    for(auto& voice:f.voices)voice=in.readByte();
    for(auto& m:f.mixers){
        m.blend=in.readFloat();m.solo=in.readInt();
        m.levelA=in.readFloat();m.levelB=in.readFloat();m.panA=in.readFloat();m.panB=in.readFloat();
        m.invertA=in.readBool();m.invertB=in.readBool();
        if(!m.valid())return false;
    }
    for(int i=0;i<f.count;i++){
        auto& n=f.nodes[i];
        const int kind=in.readByte();n.slot=in.readByte();n.block=in.readByte();
        const int flags=in.readByte(),type=in.readByte();
        if(kind<0||kind>FlowNode::Mix||flags<0||flags>3||type<0||type>=Pedal::types)return false;
        n.kind=FlowNode::Kind(kind);n.enabled=bool(flags&1);n.external=bool(flags&2);
        n.pedal.type=Pedal::Type(type);n.pedal.id=n.slot;n.pedal.enabled=n.enabled;
        for(float& value:n.pedal.value)value=in.readFloat();
    }
    if(!f.valid())return false;
    result=f;return true;
}
inline bool decode(const juce::var& data,Flow& result){
    if(!data.hasProperty("chain")){result={};return true;}
    auto code=data["chain"].toString();
    if(code.length()>5000||code.getIntValue()<8||code.getIntValue()>4096||
       !code.startsWith(juce::String(code.getIntValue())+"."))return false;
    juce::MemoryBlock bytes;
    if(!bytes.fromBase64Encoding(code))return false;
    juce::MemoryInputStream input(bytes,false);
    return read(input,result)&&input.isExhausted();
}
}
