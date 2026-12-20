#pragma once
#include "PracticeSession.h"
#include "Practice.h"

namespace rift {
class PracticeView final : public juce::Component,public juce::FileDragAndDropTarget {
    practice::Session& s;
    std::atomic<bool>& monitor;
    PracticeBar& rhythm;
    Component::SafePointer<Component> previousParent;
    int previousIndex=-1;
    practice::Import importer;
    std::unique_ptr<FileChooser> chooser;
    File music=File::getSpecialLocation(File::userMusicDirectory);
    File folder=music.getChildFile("RIFT Takes");
    String name,error;
    TextButton close{"Close"},load{"Load WAV"},play{"Play"},stop{"Stop"},repeat{"Repeat"};
    TextButton quantise{"Snap to bar"},pedal{"Record loop"},halt{"Stop"},clear{"Clear"},take{"Record take"},open{"Show folder"},select{"Save to..."};
    Slider tempo,pitch,trackLevel,loopLevel;
    Colour base,accent,ink,muted,edge,card,bed;
    const Colour red{0xffff7265};
    Rectangle<int> paper,head,drums,backing,loop,rec,wave,progress;
    void returnBar(){
        if(rhythm.getParentComponent()!=this)return;
        removeChildComponent(&rhythm);
        if(previousParent){
            previousParent->addChildComponent(&rhythm,previousIndex);
            previousParent->resized();
            previousParent=nullptr;
        }
    }
    static String clockText(double seconds){
        const int n=jmax(0,int(seconds));
        return String(n/60).paddedLeft('0',2)+":"+String(n%60).paddedLeft('0',2);
    }
    void style(TextButton& b,Colour bg,Colour fg){
        b.setColour(TextButton::buttonColourId,bg);
        b.setColour(TextButton::textColourOffId,fg);
        b.setColour(TextButton::buttonOnColourId,accent);
        b.setColour(TextButton::textColourOnId,bed);
    }
    void slider(Slider& v,String text,double lo,double hi,int init,const String& suffix){
        addAndMakeVisible(v);
        v.setTitle(text);v.setSliderStyle(Slider::LinearHorizontal);
        v.setTextBoxStyle(Slider::TextBoxRight,false,60,28);
        v.setRange(lo,hi,1);v.setDoubleClickReturnValue(true,init);
        v.setTextValueSuffix(suffix);v.setValue(init,dontSendNotification);
    }
    void begin(const File& file){
        if(!file.existsAsFile())return;
        error.clear();importer.begin(file);refresh();
    }
    void choose(bool directory){
        chooser=std::make_unique<FileChooser>(directory?uiText("Save guitar takes in","Куда сохранить записи"):uiText("Open a backing track","Открыть фонограмму"),
                    directory?folder:File::getSpecialLocation(File::userMusicDirectory),directory?"":"*.wav");
        const int pick=directory?FileBrowserComponent::canSelectDirectories:FileBrowserComponent::canSelectFiles;
        chooser->launchAsync(FileBrowserComponent::openMode|pick,
            [safe=juce::Component::SafePointer<PracticeView>(this),directory](const FileChooser& fc){
                if(!safe)return;
                auto file=fc.getResult();
                if(directory){if(file.isDirectory()){safe->folder=file;safe->open.setEnabled(true);}}
                else safe->begin(file);
            });
    }
    bool seeking=false,inputAvailable=true;
    void jump(int x){s.player.seek=jlimit(0.f,.999999f,float(x-wave.getX()-8)/(wave.getWidth()-16));}
public:
    PracticeView(practice::Session& session,std::atomic<bool>& m,PracticeBar& bar):s(session),monitor(m),rhythm(bar){
        setTitle("Recorder, looper and backing track");setWantsKeyboardFocus(true);
        for(auto* b:{&close,&load,&play,&stop,&repeat,&quantise,&pedal,&halt,&clear,&take,&open,&select}){
            addAndMakeVisible(b);b->setMouseCursor(MouseCursor::PointingHandCursor);
        }
        slider(tempo,"Track tempo",50,150,100," %");
        slider(pitch,"Transpose backing track",-12,12,0," st");
        slider(trackLevel,"Track volume",0,100,35," %");
        slider(loopLevel,"Loop volume",0,100,80," %");
        tempo.onValueChange=[this]{s.player.tempo=int(tempo.getValue());};
        pitch.onValueChange=[this]{s.player.pitch=int(pitch.getValue());};
        trackLevel.onValueChange=[this]{s.player.level=float(trackLevel.getValue()*.01);};
        loopLevel.onValueChange=[this]{s.loop.level=float(loopLevel.getValue()*.01);};
        close.onClick=[this]{setVisible(false);};
        load.onClick=[this]{choose(false);};
        play.onClick=[this]{s.player.playing=!s.player.playing.load();refresh();};
        stop.onClick=[this]{s.player.playing=false;s.player.seek=0;refresh();};
        repeat.setClickingTogglesState(true);
        repeat.onClick=[this]{s.player.repeat=repeat.getToggleState();};
        quantise.setClickingTogglesState(true);
        quantise.setComponentID("snapLoop");
        quantise.onClick=[this]{s.loop.snapToBar=quantise.getToggleState();};
        pedal.onClick=[this]{s.loop.request(practice::Action::pedal);};
        halt.onClick=[this]{s.loop.request(practice::Action::stop);};
        clear.onClick=[this]{s.loop.request(practice::Action::clear);};
        take.onClick=[this]{
            if(s.recorder.recording())s.recorder.stop();
            else if(monitor){error.clear();s.recorder.start(folder,s.rate.load());}
            refresh();
        };
        select.onClick=[this]{choose(true);};
        open.setEnabled(false);
        open.onClick=[this]{if(folder.isDirectory())folder.revealToUser();};
        applyTheme(Theme::get(0));
    }
    ~PracticeView()override{returnBar();}
    void setInputAvailable(bool ready){inputAvailable=ready;}
    // Keep the same transport, parameter attachments and rhythm selection in both views.
    void visibilityChanged()override{
        if(!isVisible()){returnBar();return;}
        if(rhythm.getParentComponent()!=this){
            previousParent=rhythm.getParentComponent();
            previousIndex=previousParent?previousParent->getIndexOfChildComponent(&rhythm):-1;
            addChildComponent(rhythm);
            if(!previousParent)rhythm.setVisible(true);
        }
        resized();refresh();
    }
    void preview(std::unique_ptr<practice::Track> track){
        name="Practice riff.wav";s.player.load(std::move(track));
        tempo.setValue(85,sendNotificationSync);
        pitch.setValue(-2,sendNotificationSync);
    }
    void applyTheme(const Theme& theme){
        close.setButtonText(uiText("Close","Закрыть"));
        load.setButtonText(uiText("Load WAV","Открыть WAV"));
        stop.setButtonText(uiText("Stop track","Стоп"));
        repeat.setButtonText(uiText("Repeat","Повтор"));
        halt.setButtonText(uiText("Stop loop","Стоп"));
        clear.setButtonText(uiText("Clear","Стереть"));
        open.setButtonText(uiText("Show folder","В папку"));
        select.setButtonText(uiText("Save to...","Сохранить в..."));
        quantise.setTooltip(uiText("Start and finish the loop on the next downbeat. Press again to cancel.","Начало и конец лупа на первой доле такта. Нажми ещё раз для отмены."));
        if(isVisible())open.setEnabled(folder.isDirectory());
        accent=theme.accent;ink=theme.text;muted=theme.tint(0xffc7b9ac);
        card=theme.tint(0xff251f1b);bed=theme.tint(0xff110f0d);
        base=theme.tint(0xff191614);edge=theme.tint(0xff56473b);
        for(auto* b:{&close,&load,&play,&stop,&repeat,&quantise,&pedal,&halt,&clear,&take,&open,&select})
            style(*b,theme.tint(0xff3a3028),ink);
        style(play,accent,bed);style(pedal,accent,bed);style(load,edge,ink);
        style(take,red,bed);
        for(auto* v:{&tempo,&pitch,&trackLevel,&loopLevel}){
            v->setColour(Slider::textBoxTextColourId,ink);v->setColour(Slider::textBoxBackgroundColourId,bed);
            v->setColour(Slider::textBoxOutlineColourId,edge);v->setColour(Slider::backgroundColourId,edge);
            v->setColour(Slider::trackColourId,accent);v->setColour(Slider::thumbColourId,ink);
        }
        refresh();
    }
    String indicator()const{
        if(s.recorder.recording())return "REC  "+clockText(double(s.recorder.frames)/jmax(1,s.recorder.sampleRate()));
        if(s.loop.mode==practice::Mode::recording)return uiText("LOOP REC","ЗАПИСЬ ЛУПА");
        if(s.loop.mode==practice::Mode::dubbing)return uiText("OVERDUB","НАЛОЖЕНИЕ");
        return {};
    }
    void refresh(){
        importer.poll(s.player,name,error);
        s.player.collect();
        if(!isVisible())return;
        using practice::Mode;
        const auto mode=s.loop.mode.load();
        const bool active=s.rate>0,input=monitor&&active&&inputAvailable;
        load.setEnabled(!importer.loading());
        for(auto* b:{&play,&stop})b->setEnabled(active&&s.player.track());
        play.setButtonText(s.player.playing?uiText("Pause","Пауза"):uiText("Play track","Играть WAV"));
        quantise.setEnabled(active&&rhythm.clockRunning());
        quantise.setButtonText(uiText("Snap to bar","По тактам"));
        quantise.setToggleState(quantise.isEnabled()&&s.loop.snapToBar,dontSendNotification);
        pedal.setButtonText(s.loop.waiting?uiText("Cancel cue","Отменить"):mode==Mode::empty?uiText("Record loop","Записать луп"):
            mode==Mode::playing?uiText("Overdub","Наложить"):mode==Mode::dubbing?uiText("End overdub","Готово"):
            mode==Mode::recording?uiText("Finish loop","Зациклить"):uiText("Play loop","Играть луп"));
        pedal.setEnabled(mode==Mode::empty||mode==Mode::playing?input:active);
        halt.setEnabled(active&&(s.loop.waiting || (mode!=Mode::empty&&mode!=Mode::stopped)));
        clear.setEnabled(active&&mode!=Mode::empty);
        take.setButtonText(s.recorder.recording()?uiText("Stop take","Завершить"):s.recorder.busy()?uiText("Saving...","Сохраняю..."):uiText("Record DI + FX","Запись DI + FX"));
        take.setEnabled(s.recorder.recording()||(!s.recorder.busy()&&input));
        auto result=s.recorder.result.load();
        using R=practice::Recorder::ResultCode;
        if(!open.isEnabled()&&(result==R::saved||result==R::full||result==R::limit))open.setEnabled(true);
        select.setEnabled(!s.recorder.busy());
        repaint();
    }
    void resized()override{
        const int w=jmin(868,getWidth()-32),h=jmin(676,getHeight()-22);
        paper=getLocalBounds().withSizeKeepingCentre(w,h);
        auto r=paper.reduced(16,0);
        head=r.removeFromTop(h<600?44:54);
        close.setBounds(head.withSizeKeepingCentre(head.getWidth(),30).removeFromRight(82));
        drums=r.removeFromTop(h<600?44:54);
        if(rhythm.getParentComponent()==this)rhythm.setBounds(drums.withTrimmedLeft(80));
        r.removeFromTop(8);rec=r.removeFromTop(92+(h-530)/6);
        r.removeFromTop(8);loop=r.removeFromTop(104+(h-530)/6);
        r.removeFromTop(8);backing=r.withTrimmedBottom(h<600?40:48);
        auto b=backing.reduced(16,12);
        auto line=b.removeFromTop(30);
        load.setBounds(line.removeFromRight(120));
        b.removeFromTop(10);
        auto row=b.removeFromBottom(30);
        const int width=row.getWidth()/3;
        tempo.setBounds(row.removeFromLeft(width).withTrimmedLeft(52).withTrimmedRight(8));
        pitch.setBounds(row.removeFromLeft(width).withTrimmedLeft(46).withTrimmedRight(8));
        trackLevel.setBounds(row.withTrimmedLeft(42));
        b.removeFromBottom(12);
        auto transport=b.removeFromBottom(30);
        for(auto* button:{&play,&stop,&repeat}){
            button->setBounds(transport.removeFromLeft(100));transport.removeFromLeft(8);
        }
        wave=b.withTrimmedBottom(10);
        auto a=loop.reduced(16,12);
        auto foot=a.removeFromBottom(32);
        pedal.setBounds(foot.removeFromLeft(128));foot.removeFromLeft(8);
        halt.setBounds(foot.removeFromLeft(86));foot.removeFromLeft(8);
        clear.setBounds(foot.removeFromLeft(76));foot.removeFromLeft(8);
        quantise.setBounds(foot.removeFromLeft(jmin(114,foot.getWidth()-width-6)));
        loopLevel.setBounds(foot.removeFromRight(width-42));
        progress=a.withSizeKeepingCentre(a.getWidth(),5).translated(0,10);
        auto capture=rec.reduced(16,12).removeFromBottom(32);
        take.setBounds(capture.removeFromLeft(138));
        open.setBounds(capture.removeFromRight(103));capture.removeFromRight(8);
        select.setBounds(capture.removeFromRight(110));
    }
    bool isInterestedInFileDrag(const StringArray& paths)override{
        return paths.size()==1&&paths[0].endsWithIgnoreCase(".wav")&&!importer.loading();
    }
    void filesDropped(const StringArray& paths,int,int)override{if(isInterestedInFileDrag(paths))begin(File(paths[0]));}
    void mouseDown(const MouseEvent& e)override{
        if(!paper.contains(e.getPosition()))setVisible(false);
        seeking=wave.contains(e.getPosition())&&s.player.track();
        if(seeking)jump(e.x);
    }
    void mouseDrag(const MouseEvent& e)override{if(seeking)jump(e.x);}
    bool keyPressed(const KeyPress& k)override{
        if(k!=KeyPress::escapeKey)return false;
        setVisible(false);return true;
    }
    void paint(Graphics& g)override{
        using practice::Mode;using ResultCode=practice::Recorder::ResultCode;
        auto label=[&](String text,Rectangle<int> r,Colour fg,float size=15,int align=Justification::centredLeft,bool bold=false){
            g.setColour(fg);g.setFont(FontOptions(size,bold?Font::bold:Font::plain));
            g.drawText(text,r,Justification(align),true);
        };
        g.fillAll(Colour(0xbd090808));
        g.setGradientFill(ColourGradient(base.interpolatedWith(edge,.18f),0,float(paper.getY()),
                                         base,0,float(paper.getBottom()),false));
        g.fillRoundedRectangle(paper.toFloat(),14);
        g.setColour(edge);g.drawRoundedRectangle(paper.toFloat(),14,1);
        auto heading=head.withTrimmedLeft(6);
        label(uiText("STUDIO","СТУДИЯ"),heading.removeFromLeft(120),accent,23,Justification::centredLeft,true);
        const bool ready=s.rate>0&&inputAvailable;
        label(!ready?uiText("Choose an input and output in Audio Settings","Выбери вход и выход в настройках аудио"):
            monitor?uiText("Guitar monitoring on","Мониторинг гитары включён"):
            uiText("Choose Enable monitor above to record guitar","Для записи включи мониторинг сверху"),heading.withTrimmedRight(94),monitor?muted:accent);
        g.setColour(card);g.fillRoundedRectangle(drums.toFloat(),9);
        label(uiText("DRUMS","РИТМ"),drums.withWidth(80),accent,14,Justification::centred,true);
        if(!rhythm.isVisible())label(uiText("Turn on RIFT to play drums and use the metronome","Включи RIFT для барабанов и метронома"),drums.withTrimmedLeft(94),muted);
        auto section=[&](Rectangle<int> r,const String& title,int width){
            g.setGradientFill(ColourGradient(card.brighter(.045f),0,float(r.getY()),card,0,float(r.getBottom()),false));
            g.fillRoundedRectangle(r.toFloat(),9);
            g.setColour(edge.withAlpha(.66f));g.drawRoundedRectangle(r.toFloat(),9,1);
            auto caption=r.reduced(16,12).removeFromTop(30);
            label(title,caption.removeFromLeft(width),accent,16,Justification::centredLeft,true);
            return caption;
        };
        auto title=section(backing,uiText("BACKING TRACK","ФОНОГРАММА"),158);
        label(importer.loading()?uiText("Loading WAV...","Загрузка WAV..."):name,title.withTrimmedRight(132),ink);
        g.setColour(bed);g.fillRoundedRectangle(wave.toFloat(),6);
        const auto* t=s.player.track();
        const float fraction=s.player.position;
        if(t){
            const auto peak=*std::max_element(t->peaks.begin(),t->peaks.end());
            auto bars=wave.reduced(8,5);const int n=bars.getWidth()/3;
            for(int i=0;i<n;++i){
                float p=0;
                for(int j=512*i/n;j<512*(i+1)/n;++j)p=jmax(p,t->peaks[j]);
                int half=jmax(1,roundToInt(.48f*bars.getHeight()*p/jmax(peak,.00001f)));
                g.setColour(i<n*fraction?accent:muted.withAlpha(.72f));
                g.fillRect(bars.getX()+3*i,bars.getCentreY()-half,2,2*half);
            }
            g.setColour(ink);g.fillRect(bars.getX()+int((bars.getWidth()-2)*fraction),bars.getY()-2,2,bars.getHeight()+4);
        }else{
            g.setColour(edge);
            for(int i=14;i<wave.getWidth()-14;i+=6)
                if(std::abs(i-wave.getWidth()/2)>(uiRussian()?180:148))g.fillRect(wave.getX()+i,wave.getCentreY(),3,1);
            label(uiText("Drop a WAV here or choose Load WAV","Перетащи WAV сюда или нажми «Открыть WAV»"),wave,muted,16,Justification::centred);
        }
        const double seconds=t?double(t->data.size())/t->sr:0;
        label(clockText(seconds*fraction)+"   /   "+clockText(seconds),Rectangle<int>(wave.getRight()-160,play.getY(),160,30),ink,16,Justification::centredRight,true);
        auto tag=[&](const Slider& v,String text,int width){
            label(text,Rectangle<int>(v.getX()-width,v.getY(),width,v.getHeight()),muted,14);
        };
        tag(tempo,uiText("Speed","Темп"),52);tag(pitch,uiText("Pitch","Тон"),46);tag(trackLevel,uiText("Level","Ур."),42);
        auto loopTitle=section(loop,uiText("LOOPER","ЛУПЕР"),85);
        tag(loopLevel,uiText("Level","Ур."),42);
        const auto m=s.loop.mode.load();
        const bool writing=m==Mode::recording;
        const int rate=jmax(1,s.loop.sampleRate.load()),length=s.loop.frames;
        const String loopStatus=s.loop.waiting?uiText("Waiting for the next bar","Ждём начала такта"):writing?uiText("Recording","Идёт запись"):
            m==Mode::playing?uiText("Playing","Играет"):m==Mode::dubbing?uiText("Overdubbing","Наложение"):
            m==Mode::stopped?uiText("Stopped","Остановлен"):uiText("Stereo   /   60 seconds","Стерео   /   60 секунд");
        const bool freeTime=!quantise.isEnabled()&&!s.loop.waiting&&m==Mode::empty;
        label(freeTime?uiText("Play drums to snap the loop to bars.","Включи ритм для привязки к тактам."):loopStatus,
              loopTitle.withTrimmedRight(160),m==Mode::dubbing||writing?red:muted);
        const double duration=writing||!length?60.:double(length)/rate;
        const double elapsed=double(writing?length:s.loop.cursor.load())/rate;
        auto precise=[](double t){return clockText(t)+"."+String(int(t*10)%10);};
        label(precise(elapsed)+"   /   "+precise(duration),loopTitle,ink,16,Justification::centredRight,true);
        g.setColour(bed);g.fillRoundedRectangle(progress.toFloat(),2.5f);
        g.setColour(writing?red:accent);
        g.fillRoundedRectangle(progress.withWidth(roundToInt(progress.getWidth()*jmin(1.,elapsed/duration))).toFloat(),2.5f);
        auto recTitle=section(rec,uiText("GUITAR TAKES","ЗАПИСЬ ГИТАРЫ"),158);
        label(uiText("Mono DI + stereo FX   /   32-bit float WAV","Моно DI + стерео FX   /   WAV 32-bit float"),recTitle.withTrimmedRight(86),muted);
        label(clockText(double(s.recorder.frames)/jmax(1,s.recorder.sampleRate())),recTitle,s.recorder.recording()?red:ink,17,Justification::centredRight,true);
        auto path=rec.reduced(16,0).withY(take.getY()).withHeight(32);
        auto displayed=folder.isAChildOf(music)?"Music / "+folder.getRelativePathFrom(music):folder.getFullPathName();
        label(displayed,path.withTrimmedLeft(150).withTrimmedRight(234),muted,14);
        String msg=uiText("Loops and takes capture only the guitar. Drums and backing play alongside it.","В луп и запись попадёт только гитара. Барабаны и фонограмма звучат отдельно.");
        Colour colour=muted;
        switch(s.recorder.result.load()){
            case ResultCode::running:msg=s.recorder.recording()?
                uiText("Recording both WAVs. Choose Stop take when you finish.","Записываются два WAV. В конце нажми «Завершить»."):uiText("Saving both WAVs...","Сохраняются два WAV...");colour=red;break;
            case ResultCode::saved:msg=uiText("Saved both WAV files. Choose Show folder to find your take.","Оба WAV сохранены. Нажми «В папку», чтобы найти их.");colour=accent;break;
            case ResultCode::error:msg=uiText("Could not save this take. Check the folder and free space.","Ошибка записи. Проверь папку и свободное место.");colour=red;break;
            case ResultCode::full:msg=uiText("Disk too slow. Recording stopped early and the partial take was saved.","Диск слишком медленный. Сохранена часть записи.");colour=red;break;
            case ResultCode::limit:msg=uiText("Take reached the WAV size limit. Start a new take to continue.","Достигнут предел размера WAV. Начни новую запись.");colour=accent;break;
            default:break;
        }
        if(error.isNotEmpty()&&!s.recorder.recording()){msg=error;colour=red;}
        label(msg,paper.withTop(backing.getBottom()).reduced(18,0),colour,14,Justification::centred);
    }
};
}
