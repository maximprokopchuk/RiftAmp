#pragma once
#include "UiLanguage.h"
namespace rift {
// Local editor preferences only. Sessions embed the selected sound separately.
// Never derive paths from a project or a TONE3000 response.
struct AssetList {
    static juce::File directory(){return Library::directory().getParentDirectory();}
    static juce::File impulses(){return directory().getChildFile("impulses.json");}
    static juce::StringArray read(){
        juce::StringArray paths;
        auto file=impulses();
        if(file.getSize()>2*1024*1024)return paths;
        auto data=juce::JSON::parse(file.loadFileAsString());
        if(auto* rows=data.getArray())for(auto& row:*rows){
            auto path=row.toString();
            if(path.length()<=2048&&juce::File::isAbsolutePath(path)&&juce::File(path).hasFileExtension("wav;wave"))
                paths.addIfNotAlreadyThere(path);
            if(paths.size()>=512)break;
        }
        return paths;
    }
    static bool update(const juce::File& wav,bool remove=false){
        auto paths=read();
        auto path=wav.getFullPathName();
        paths.removeString(path);
        if(!remove){
            if(path.length()>2048||paths.size()>=512)return false;
            paths.insert(0,path);
        }
        juce::Array<juce::var> values;
        for(auto& s:paths)values.add(s);
        return directory().createDirectory().wasOk()&&impulses().replaceWithText(juce::JSON::toString(values,true));
    }
    static bool readFile(const juce::File& file,RigFile& result,bool nam=false){
        const int maxSize=nam?ExternalRig::limitNam:ExternalRig::limitIR;
        juce::FileInputStream stream(file);
        if(!stream.openedOk()||stream.getTotalLength()<=0||stream.getTotalLength()>maxSize||
           stream.readIntoMemoryBlock(result.bytes,maxSize+1)!=size_t(stream.getTotalLength())||
           result.bytes.getSize()>size_t(maxSize))return false;
        result.name=file.getFileName();result.source=file;return true;
    }
    static juce::String unreadable(){
        return uiText("Cannot read IR. Choose a WAV up to 4 MiB.","Не удалось прочитать импульс. Выбери WAV до 4 МиБ.");
    }
    static juce::String unsaved(){
        return uiText("IR loaded. Could not save the shortcut.","Импульс загружен. Сохранить ссылку не удалось.");
    }
};
}
