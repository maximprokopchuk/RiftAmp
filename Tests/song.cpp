#include "../Source/Rift.cpp"
#include "../Source/PracticeView.h"
#include <iostream>
using namespace rift;
#define CHECK(q) do{if(!(q))throw std::runtime_error(std::string("Song check ")+std::to_string(__LINE__)+" " #q);}while(false)

struct Host final:AudioPlayHead{
    PositionInfo info;
    Optional<PositionInfo> getPosition()const override{return info;}
};
static double block(Drums& d,int n,int pattern=0,int bpm=120){
    std::vector<float> samples(n);
    d.mixInto(samples.data(),nullptr,n,true,pattern,bpm,80);
    double sum=0;
    for(float x:samples){CHECK(std::isfinite(x));sum+=x*x;}
    return sum;
}
static void clockTests(){
    Drums d;
    auto song=d.song();song.follow=true;d.changeSong(song);
    Host h;
    h.info.setBpm(120.);h.info.setPpqPosition(0.);
    d.prepare(48000);
    d.setHost(&h);CHECK(block(d,2400)==0&&d.position()==-1);
    h.info.setIsPlaying(true);
    d.setHost(&h);CHECK(block(d,6000)>0&&d.position()==0);
    h.info.setPpqPosition(.25);
    h.info.setBpm(240.);
    d.setHost(&h);block(d,3000);CHECK(d.position()==1);
    h.info.setPpqPosition(.5);
    d.setHost(&h);block(d,1);CHECK(d.position()==2&&d.hostTempo()==240000);
    h.info.setPpqPosition(4.);
    d.setHost(&h);CHECK(block(d,512)>0&&d.position()==16);
    h.info.setPpqPosition(.001);d.setHost(&h);CHECK(block(d,13)==0);
    h.info.setPpqPosition(-.25);d.setHost(&h);CHECK(block(d,3000)==0);
    h.info.setPpqPosition(0.);d.setHost(&h);CHECK(block(d,512)>0&&d.position()==0);
    h.info.setPpqPosition(3.75);h.info.setLoopPoints(AudioPlayHead::LoopPoints{0,4});h.info.setIsLooping(true);
    d.setHost(&h);block(d,3001);CHECK(d.position()==0);
    h.info.setIsPlaying(false);
    d.setHost(&h);block(d,1024);CHECK(block(d,1024)==0&&d.position()==-1);
    song.enabled=true;song.startBar=3;
    CHECK(d.changeSong(song));
    d.setHost(DrumHost{true,true,136.3,1});CHECK(block(d,1500)==0);
    d.setHost(DrumHost{true,true,136.3,8.0});CHECK(block(d,1500)>0&&d.songSection()==0);
    d.setHost(DrumHost{true,true,136.3,12.0});CHECK(block(d,1500)>0&&d.songSection()==1);
    d.setHost(DrumHost{true,true,136.3,500.0});CHECK(block(d,1500)==0&&d.songSection()<0);
    d.setHost(DrumHost{true,true,136.3,8.0});CHECK(block(d,300)>0&&d.songSection()==0);
    d.setHost(DrumHost{true,true,NAN,0.0});block(d,512);CHECK(d.hostTempo()<0&&d.position()==-1);
    song.startBar=1;song.follow=false;song.count=1;song.parts[0]={DrumSong::Intro,0,1,1,0};
    d.changeSong(song);d.setHost(DrumHost{});d.prepare(48000);
    CHECK(d.framesToBar(120)==0);block(d,327);
    CHECK(d.framesToBar(120)==96000-327);
    block(d,96000-327);CHECK(!d.songFinished());block(d,10);CHECK(d.songFinished()&&d.position()==-1);
    song.loop=true;CHECK(d.changeSong(song));d.prepare(48000);
    block(d,96001);CHECK(!d.songFinished()&&d.position()==0);
    for(int bpm:{113,147,272}){
        d.prepare(44100);
        const int samples=int(std::ceil(44100.*240/bpm));
        block(d,263,0,bpm);CHECK(d.framesToBar(bpm)==samples-263);
        block(d,samples-263,0,bpm);CHECK(d.framesToBar(bpm)==0);
        block(d,1,0,bpm);CHECK(d.framesToBar(bpm)>0);
    }
    std::cout<<"DAW tempo, PPQ seek, pre-roll, in-block loop, arm, finite and looped song OK\n";
}
static void fileTests(){
    Drums d;
    auto song=d.song();
    song.enabled=true;song.follow=true;song.loop=true;song.count=4;song.startBar=9;
    song.parts[0]={DrumSong::Intro,0,1,2,2};song.parts[1]={DrumSong::Rest,2,1,1,0};
    song.parts[2]={DrumSong::Chorus,1,2,3,3};song.parts[3]={DrumSong::Ending,3,1,1,0};
    CHECK(d.changeSong(song)&&song.steps()==160);
    auto invalid=song;invalid.parts[3].repeats=17;CHECK(!d.changeSong(invalid));
    auto phrase=d.phrase(0);phrase.muted=1<<DrumPhrase::Snare;
    phrase.set(DrumPhrase::Click,3,1);d.change(0,phrase);
    MemoryOutputStream state;d.write(state);const auto old=state.getDataSize();d.writeSong(state);
    Drums other;
    for(size_t n=old;n<=state.getDataSize();++n){
        MemoryInputStream stream(state.getData(),n,false);
        other.restore(&stream);other.restoreSong(&stream);
        CHECK(other.phrase(0)==phrase);
        const auto expected=n==state.getDataSize()?song:DrumSong{};
        CHECK(SongData::pack(other.song())==SongData::pack(expected));
    }
    auto broken=state.getMemoryBlock();
    static_cast<char*>(broken.getData())[old+9]^=1;
    MemoryInputStream bad(broken,false);
    other.restore(&bad);other.restoreSong(&bad);
    CHECK(!other.song().enabled&&!other.song().follow);
    MemoryOutputStream bytes;CHECK(DrumMidi::write(bytes,d,0,137.5));
    MidiFile file;MemoryInputStream input(bytes.getData(),bytes.getDataSize(),false);
    CHECK(file.readFrom(input)&&file.getNumTracks()==1&&file.getTimeFormat()==960);
    CHECK(file.getLastTimestamp()==160*240);
    const auto* track=file.getTrack(0);
    int notes=0,marks=0,offs=0;
    bool tempo=false,ghost=false,ending=false;
    for(auto* item:*track){
        auto& m=item->message;
        const int time=int(m.getTimeStamp());
        if(m.isTempoMetaEvent())tempo=std::abs(m.getTempoSecondsPerQuarterNote()-60./137.5)<.000001;
        if(m.isMetaEvent()&&m.getMetaEventType()==6)++marks;
        if(m.isNoteOff())++offs;
        if(!m.isNoteOn())continue;
        ++notes;CHECK(m.getChannel()==10&&time%240==0);
        const int i=time/240;
        CHECK(i<32||i>=48);
        CHECK(i>=32||m.getNoteNumber()!=38);
        CHECK(i<=156);
        if(i==3&&m.getNoteNumber()==37&&m.getVelocity()==48)ghost=true;
        if(i==156&&m.getNoteNumber()==49&&m.getVelocity()==120)ending=true;
    }
    CHECK(tempo&&ghost&&ending&&marks==4&&notes==offs&&notes>70);
    const auto out=File::getCurrentWorkingDirectory().getChildFile("build-out/song.mid");
    CHECK(DrumMidi::save(out,d,0,137.5)&&out.getSize()==int64(bytes.getDataSize()));
    std::cout<<"Song state and GM SMF round trip OK, "<<notes<<" notes\n";
}
static void snapshot(Component& view,String name){
    auto im=view.createComponentSnapshot(view.getLocalBounds());
    FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build-out/"+name+".png"));
    out.setPosition(0);out.truncate();
    CHECK(PNGImageFormat().writeImageToStream(im,out));
}
int main(){
    ScopedJuceInitialiser_GUI gui;
    clockTests();fileTests();
    auto instance=std::make_unique<Processor>();
    auto& p=*instance;
    p.prepareToPlay(48000,512);
    DrumView view(p);
    view.setSize(990,768);view.openSong();
    auto* panel=view.findChildWithID("drumSong");
    CHECK(panel&&panel->isVisible());
    auto press=[&](String id){
        auto* button=dynamic_cast<Button*>(panel->findChildWithID("song"+id));
        CHECK(button&&button->isEnabled());button->onClick();
    };
    press("Song");press("FollowDAW");
    p.drums.setHost(DrumHost{true,true,143.5,4});*p.drumPlay=true;block(p.drums,512);view.openSong();
    snapshot(view,"song");press("Duplicate");CHECK(p.drums.song().count==7);
    press("Movedown");press("Moveup");press("Remove");CHECK(p.drums.song().count==6);
    press("Undo");CHECK(p.drums.song().count==7);
    auto* repeats=dynamic_cast<Slider*>(panel->findChildWithID("Section repeats"));
    CHECK(repeats);repeats->setValue(7,sendNotificationSync);
    CHECK(p.drums.song().parts[1].repeats==7);
    p.chooseSkin(2);view.setSize(720,559);view.openSong();snapshot(view,"song-small");
    press("Drumgrid");CHECK(!panel->isVisible());
    practice::Session session;std::atomic<bool> monitor{true};
    auto local=p.drums.song();local.follow=false;CHECK(p.drums.changeSong(local));
    Component owner;PracticeBar bar(p);owner.addAndMakeVisible(bar);bar.applyTheme(p.palette());
    {
        PracticeView tools(session,monitor,bar);tools.applyTheme(p.palette());
        tools.setSize(720,559);tools.setVisible(true);
        session.prepare(48000);
        session.loop.snapToBar=true;tools.refresh();snapshot(tools,"practice-snap");
        auto* snap=dynamic_cast<Button*>(tools.findChildWithID("snapLoop"));
        CHECK(bar.getParentComponent()==&tools&&snap&&snap->isEnabled()&&snap->getToggleState());
        *p.drumPlay=false;tools.refresh();CHECK(!snap->isEnabled()&&!snap->getToggleState()&&session.loop.snapToBar);
        tools.setVisible(false);CHECK(bar.getParentComponent()==&owner);
        tools.setSize(990,768);tools.setVisible(true);CHECK(bar.getParentComponent()==&tools);
        const bool language=uiRussian();
        uiChoice().store(true);tools.applyTheme(p.palette());bar.translate();snapshot(tools,"practice-ru");
        auto* selector=dynamic_cast<ComboBox*>(bar.findChildWithID("rhythmPattern"));
        CHECK(selector&&selector->getText()==uiText("Song","Песня"));
        uiChoice().store(language);
    }
    CHECK(bar.getParentComponent()==&owner);
    std::cout<<"Song editor controls and renders OK\n";
}
