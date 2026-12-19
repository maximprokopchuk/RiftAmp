#pragma once
#include <juce_core/juce_core.h>
#include <atomic>
namespace rift {
// Per-process preference shared by open editors. Never automated or part of a tone.
inline juce::File languageFile(){
   #if defined(RIFT_TEMP_PREFERENCES)
    return juce::File::getCurrentWorkingDirectory().getChildFile("build-out/test-language.txt");
   #else
    auto base=juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base=base.getChildFile("Application Support");
   #endif
    return base.getChildFile("Rift Audio/RIFT/language.txt");
   #endif
}
inline std::atomic<bool>& uiChoice(){
    static std::atomic<bool> value{languageFile().loadFileAsString().trim()=="ru"};
    return value;
}
inline bool uiRussian(){return uiChoice().load(std::memory_order_relaxed);}
inline juce::String uiText(const char* en,const char* ru){return juce::String::fromUTF8(uiRussian()?ru:en);}
inline void setUiRussian(bool ru){
    uiChoice().store(ru);
    auto file=languageFile();
    if(file.getParentDirectory().createDirectory().wasOk())file.replaceWithText(ru?"ru":"en");
}
}
