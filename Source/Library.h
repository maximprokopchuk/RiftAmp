#pragma once
#include "Factory.h"
namespace rift {
// A portable patch contains only bounded, normalised sound parameters.
// Hardware, calibration, transport and third-party audio stay with the session.
struct Library {
    // Program changes can come from the host. Only the editor accesses file
    // names and undo records, and discards them when this generation changes.
    std::atomic<unsigned> generation{0};
    struct SourceFile {
        juce::File file;
        juce::String original;
        unsigned generation=0;
    };
    SourceFile source; // Local editor state only. Never accept a destination from a patch.
    juce::String userName;
    std::atomic<bool> custom{false};
    static juce::File directory(){
        auto base=juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
       #if JUCE_MAC
        base=base.getChildFile("Application Support");
       #endif
        return base.getChildFile("Rift Audio/RIFT/Presets");
    }
    static bool sound(const juce::String& key){
        return key!="power"&&key!="inputCalibration"&&!key.startsWith("drum")&&key!="liveQuality"&&key!="offlineQuality";
    }
    // A normalized 1.0 in a patch without a count means Summit C (index 4).
    // Host sessions and parallel paths already store absolute model indices.
    static int modelIndex(const juce::var& data){
        const int size=data.hasProperty("ampChoices")?int(data["ampChoices"]):5;
        return juce::roundToInt(float(data["values"]["ampModel"])*(size-1));
    }
    static bool valid(const juce::var& data){
        if(data.hasProperty("ampChoices")&&(!data["ampChoices"].isInt()||
           int(data["ampChoices"])<2||int(data["ampChoices"])>headCount))return false;
        if(!data.isObject()||data["format"].toString()!="RIFT-1"||!data["program"].isInt()
           ||!juce::isPositiveAndBelow(int(data["program"]),factory::end))return false;
        const auto name=data["name"].toString();
        if(!data["name"].isString()||name.trim().isEmpty()||name.length()>48||name.containsAnyOf("\r\n\t"))return false;
        auto* values=data["values"].getDynamicObject();
        if(!values||values->getProperties().size()>256)return false;
        for(auto& e:values->getProperties()){
            double v=double(e.value);
            if(!(e.value.isInt()||e.value.isDouble())||!std::isfinite(v)||v<0||v>1)return false;
        }
        for(const auto& item:spec)if(sound(item.key)&&!values->hasProperty(item.key))return false;
        return values->hasProperty("ampModel");
    }
    static juce::String readText(const juce::File& file){
        if(!file.existsAsFile()||file.getSize()<=0||file.getSize()>65536)return {};
        return file.loadFileAsString();
    }
    static juce::var parse(const juce::File& file){
        auto v=juce::JSON::parse(readText(file));
        return valid(v)?v:juce::var{};
    }
    static bool save(const juce::File& file,const juce::var& data){
        if(!valid(data)||file.getParentDirectory().createDirectory().failed())return false;
        const auto text=juce::JSON::toString(data);
        return text.getNumBytesAsUTF8()<=65536&&file.replaceWithText(text);
    }
};
}
