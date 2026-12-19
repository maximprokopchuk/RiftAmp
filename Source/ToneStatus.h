#pragma once
#include "UiLanguage.h"

extern "C" const unsigned char riftToneBegin[],riftToneEnd[],riftMarkBegin[],riftMarkEnd[];
namespace rift {
inline Image toneLogo(bool small=false){
    auto* a=small?riftMarkBegin:riftToneBegin;
    auto* b=small?riftMarkEnd:riftToneEnd;
    return ImageFileFormat::loadFrom(a,size_t(b-a));
}
// A model can be loaded correctly even when its signal is bypassed.
inline String toneBypass(const Processor& proc){
    if(proc.read(power)<.5f)return uiText("Turn on RIFT","Включи RIFT");
    if(!proc.enabledBlock(Route::Amplifier))return uiText("Enable the Amp block","Включи блок Amp");
    if(proc.route().advanced){
        const auto side=proc.parallel.settings();
        if(side.on&&(side.solo==2||(!side.solo&&side.blend>=100)))
            return uiText("Bring lane A into the mix","Добавь ветку A в микс");
    }
    return {};
}
inline String toneCabHint(bool included,bool enabled){
    if(included&&enabled)
        return uiText("Two cabinets in series. Try switching off RIFT Cab.","Два кабинета подряд. Попробуй отключить кабинет RIFT.");
    if(included)return uiText("This model includes a cabinet.","Кабинет уже записан в модели.");
    return {};
}
}
