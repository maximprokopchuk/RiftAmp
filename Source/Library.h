#pragma once
namespace rift {
// A portable patch contains only bounded, normalised sound parameters.
// Hardware, calibration, transport and third-party audio stay with the session.
struct Library {
    juce::var other;
    bool sideB=false;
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
           ||!juce::isPositiveAndBelow(int(data["program"]),numPresets))return false;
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
    static juce::var parse(const juce::File& file){
        if(!file.existsAsFile()||file.getSize()<=0||file.getSize()>65536)return {};
        auto v=juce::JSON::parse(file.loadFileAsString());
        return valid(v)?v:juce::var{};
    }
    static bool save(const juce::File& file,const juce::var& data){
        if(!valid(data)||file.getParentDirectory().createDirectory().failed())return false;
        return file.replaceWithText(juce::JSON::toString(data));
    }
};
}
