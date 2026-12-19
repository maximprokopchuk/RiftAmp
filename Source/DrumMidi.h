#pragma once
#include "Drums.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace rift {
// Standard MIDI File 0, one quantized pass. The original source meter is 4/4.
struct DrumMidi {
    static constexpr int ticks=960,channel=10;
    static constexpr int keys[]={36,38,48,41,42,46,51,53,49,52,37};
    static constexpr int strengths[]={0,48,94,120};
    static_assert(sizeof(keys)/sizeof(*keys)==DrumPhrase::lanes);
    static bool write(juce::OutputStream& out,const Drums& drums,int selected,double bpm){
        using Message=juce::MidiMessage;
        if(unsigned(selected)>=numGrooves||!(bpm>=10&&bpm<=999))return false;
        auto song=drums.song();
        std::array<DrumPhrase,numGrooves> phrases;
        for(int i=0;i<numGrooves;++i)phrases[i]=drums.phrase(i);
        if(!song.enabled){song.parts[0]={DrumSong::Verse,selected,2,1,0};song.count=1;}
        const int steps=song.steps();
        juce::MidiMessageSequence track;
        track.addEvent(Message::textMetaEvent(3,"RIFT Drums"));
        track.addEvent(Message::tempoMetaEvent(int(std::round(60000000./bpm))));
        track.addEvent(Message::timeSignatureMetaEvent(4,4));
        int section=-1;
        for(int i=0;i<steps;++i){
            const auto part=song.locate(i);
            const int time=i*(ticks/4);
            if(part.section!=section){
                section=part.section;
                track.addEvent(Message::textMetaEvent(6,song.enabled?DrumSong::names[song.parts[section].role]
                                                                   :grooves[selected].name),time);
            }
            const auto phrase=part.shape(phrases[part.pattern]);
            for(bool on:{true,false})for(int lane=0;lane<DrumPhrase::lanes;++lane){
                const int strength=phrase.get(lane,part.step);
                if(!strength||(phrase.muted&(1u<<lane)))continue;
                if(on)track.addEvent(Message::noteOn(channel,keys[lane],juce::uint8(strengths[strength])),time);
                else track.addEvent(Message::noteOff(channel,keys[lane]),time+ticks/8);
            }
        }
        track.addEvent(Message::endOfTrack(),steps*ticks/4);
        juce::MidiFile file;
        file.setTicksPerQuarterNote(ticks);
        file.addTrack(track);
        return file.writeTo(out,0);
    }
    static bool save(const juce::File& destination,const Drums& drums,int selected,double bpm){
        juce::TemporaryFile temp(destination);
        {
            juce::FileOutputStream stream(temp.getFile());
            if(!stream.openedOk()||!write(stream,drums,selected,bpm))return false;
            stream.flush();
            if(stream.getStatus().failed())return false;
        }
        return temp.overwriteTargetFileWithTemporary();
    }
};
}
