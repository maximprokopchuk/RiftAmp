#include "../Source/Rift.cpp"
#include <iostream>
#define CHECK(v) do{if(!(v)){std::cerr<<"Check failed, line "<<__LINE__<<std::endl;return 1;}}while(false)
int main(){
    juce::ScopedJuceInitialiser_GUI gui;
    auto headOffset=[](const juce::MemoryBlock& b){
        for(int i=int(b.getSize())-8;i>=0;--i)
            if(juce::ByteOrder::littleEndianInt(static_cast<const char*>(b.getData())+i)==0x48454144)return i;
        return -1;
    };
    auto qualityRender=[](bool offline,int live,int bounce){
        auto instance=std::make_unique<rift::Processor>();
        instance->setNonRealtime(offline);
        *instance->liveQuality=live;*instance->bounceQuality=bounce;
        instance->prepareToPlay(48000,512);
        juce::AudioBuffer<float> data(2,512);
        juce::MidiBuffer midi;
        for(int block=0;block<8;++block){
            for(int i=0;i<512;++i)for(int c=0;c<2;++c)
                data.setSample(c,i,.13f*std::sin((block*512+i)*.45f));
            instance->processBlock(data,midi);
        }
        return std::vector<float>(data.getReadPointer(0),data.getReadPointer(0)+512);
    };
    auto live=qualityRender(false,0,2),bounce=qualityRender(true,0,2);
    CHECK(live!=bounce&&live==qualityRender(true,2,0)&&bounce==qualityRender(false,2,0));
    CHECK(qualityRender(false,1,1)==qualityRender(true,1,1));
    std::cout<<"Live and offline host render flags select independent quality settings OK\n";
    rift::Processor p;
    p.prepareToPlay(48000,512);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> data(2,512);
    for(int i=0;i<rift::factory::size;i++){
        p.setCurrentProgram(i);
        auto state=rift::factory::tone(i);
        for(int k=0;k<rift::count;k++)CHECK(std::abs(state[k]-p.read(k))<.003f);
        p.write(rift::gain,1.45f,true);
        juce::MemoryBlock mem;
        p.getStateInformation(mem);p.applyPreset((i+1)%rift::factory::size,true);
        p.setStateInformation(mem.getData(),int(mem.getSize()));
        CHECK(p.getCurrentProgram()==i&&std::abs(p.read(rift::gain)-1.45f)<.001f);
        data.clear();data.setSample(0,0,.2f);p.processBlock(data,midi);
        CHECK(std::isfinite(data.getMagnitude(0,512)));
    }
    p.setCurrentProgram(0);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    auto& view=static_cast<rift::Panel&>(*editor);
    auto* button=view.findChildWithID("theme");
    CHECK(button&&button->isVisible()&&p.skin.load()==0);
    juce::AudioBuffer<float> referenceAudio(2,512);
    for(int i=0;i<rift::Theme::count;i++){
        view.setSkin(i);
        CHECK(p.skin.load()==i&&button->getTitle().contains(p.palette().name));
        juce::MemoryBlock state;
        p.getStateInformation(state);
        p.setCurrentProgram(1);
        CHECK(p.skin.load()==i);
        p.chooseSkin((i+1)%rift::Theme::count);
        p.setStateInformation(state.getData(),int(state.getSize()));
        CHECK(p.skin.load()==i&&p.getCurrentProgram()==0);
        // The themed editor stays detached from the audio path.
        p.prepareToPlay(48000,512);
        data.clear();data.setSample(0,12,.2f);data.setSample(1,63,-.15f);
        p.processBlock(data,midi);
        if(i==0)referenceAudio.makeCopyOf(data);
        for(int ch=0;ch<2;ch++)for(int k=0;k<512;k++)
            CHECK(data.getSample(ch,k)==referenceAudio.getSample(ch,k));
        for(int tab=0;tab<5;tab++){
            view.setTab(tab);
            auto im=view.createComponentSnapshot(view.getLocalBounds());
            auto prefix=i==0?juce::String("screen"):juce::String(p.palette().name)+"-";
            juce::File save=juce::File::getCurrentWorkingDirectory().getChildFile("build-out/"+prefix+juce::String(tab)+".png");
            juce::FileOutputStream stream(save);stream.setPosition(0);stream.truncate();
            CHECK(juce::PNGImageFormat().writeImageToStream(im,stream));
        }
    }
    for(int style=1;style<rift::Console::total;style++){
        view.setStyle(style);
        for(int colour=0;colour<rift::Theme::count;colour++){
            view.setSkin(colour);
            juce::MemoryBlock state;p.getStateInformation(state);
            p.chooseStyle(0);p.chooseSkin(0);
            p.setStateInformation(state.getData(),int(state.getSize()));
            CHECK(p.displayStyle.load()==style&&p.skin.load()==colour);
            p.prepareToPlay(48000,512);
            data.clear();data.setSample(0,12,.2f);data.setSample(1,63,-.15f);
            p.processBlock(data,midi);
            for(int ch=0;ch<2;ch++)for(int k=0;k<512;k++)
                CHECK(data.getSample(ch,k)==referenceAudio.getSample(ch,k));
            for(int tab=0;tab<5;tab++){
                view.setTab(tab);
                auto im=view.createComponentSnapshot(view.getLocalBounds());
                auto name=juce::String(rift::Console::names[style])+"-"+p.palette().name+"-"+juce::String(tab);
                juce::FileOutputStream stream(juce::File::getCurrentWorkingDirectory().getChildFile("build-out/"+name+".png"));
                stream.setPosition(0);stream.truncate();
                CHECK(juce::PNGImageFormat().writeImageToStream(im,stream));
            }
        }
    }
    // Dispatch scaled JUCE events to the same editor used by the plug-in.
    for(int width:{720,990,1536}){
        view.setSize(width,juce::roundToInt(width*1192./1536.));
        for(int style:{1,2}){
            const bool vector=style==2;
            view.setStyle(style);
            p.setCurrentProgram(0);
            p.selectHead(int(rift::Head::Rift)); // Three-channel face
            p.write(rift::gain,6.4f,false);
            auto gesture=[&](float x,float y,float drag=0,int clicks=1){
                // Hardware has a different face in each skin. Simulate gestures
                // where the strip is actually drawn, below the common header.
                const bool footer=y>866;
                const float sy=vector?(y<849?244+(y-99)*695/750:939+(y-849)*161/175)
                                     :(y<400?244+(y-105)*305/295:549+(y-507)*551/517);
                const float sx=vector&&y<849?(x-246)*1536/1290:x;
                const auto pos=juce::Point<float>(sx,sy)*(width/1536.f);
                auto event=juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),
                    pos,juce::ModifierKeys::leftButtonModifier,1,0,0,0,0,&view,&view,juce::Time::getCurrentTime(),
                    pos,juce::Time::getCurrentTime(),clicks,drag!=0);
                view.mouseDown(event);
                if(drag!=0)view.mouseDrag(event.withNewPosition(pos.translated(vector&&footer?-drag*width/1536.f:0,drag*width/1536.f)));
                view.mouseUp(event);
            };
            auto page=[&](int i){
                auto* key=dynamic_cast<juce::Button*>(view.findChildWithID("section"+juce::String(i)));
                if(key&&key->isVisible())key->onClick();
            };
            auto select=[&](int i){gesture(vector?366+i*183:1042+i*156,vector?346:243);};
            page(1);select(0);CHECK(p.read(rift::channel)==0);
            select(2);CHECK(p.read(rift::channel)==2);
            gesture(vector?360:170,655,-92);
            const auto raised=p.read(rift::gain);
            auto* undo=dynamic_cast<juce::Button*>(view.findChildWithID("Undo"));
            auto* redo=dynamic_cast<juce::Button*>(view.findChildWithID("Redo"));
            CHECK(raised>6.8f&&undo&&redo&&undo->isEnabled());
            undo->onClick();CHECK(std::abs(p.read(rift::gain)-6.4f)<.01f&&redo->isEnabled());
            redo->onClick();CHECK(p.read(rift::gain)==raised&&!redo->isEnabled());
            // Automation supersedes an old drag, including between timer ticks.
            p.write(rift::gain,1.2f,true);undo->onClick();
            CHECK(std::abs(p.read(rift::gain)-1.2f)<.01f);
            gesture(vector?360:170,655,0,2);
            CHECK(std::abs(p.read(rift::gain)-rift::factory::tone(0)[rift::gain])<.01f);
            gesture(135,940,-36);CHECK(p.read(rift::input)>1);
            page(2);
            auto* cab=view.findChildWithID("powerView");CHECK(cab&&cab->isVisible());
            auto* next=dynamic_cast<juce::Button*>(cab->findChildWithID("nextCab"));
            auto* sw=dynamic_cast<juce::Button*>(cab->findChildWithID("cabSwitch"));
            CHECK(next&&next->isVisible()&&sw&&sw->isVisible());
            next->onClick();CHECK(p.read(rift::cabType)==1);
            sw->onClick();CHECK(p.read(rift::cabinet)==0);
            cab->setVisible(false);
            page(3);
            auto* editor=view.findChildWithID("masterEq");
            CHECK(editor&&editor->isVisible());
            auto* graphic=dynamic_cast<juce::Button*>(editor->findChildWithID("Graphic"));
            CHECK(graphic&&graphic->isEnabled());graphic->onClick();CHECK(!editor->isVisible());
            gesture(vector?340:154,641,-38);
            CHECK(p.read(rift::band0)>1.f);
            page(0);gesture(vector?398:220,vector?443:550);
            CHECK(p.read(rift::oct)==1);
            page(4);gesture(vector?468:289,vector?446:550);
            CHECK(p.read(rift::chorus)==1);
        }
    }
    std::cout<<"Both console layouts accept scaled gestures at 720, 990 and 1536 px\n";
    view.setSize(990,768);view.setTab(1);p.setCurrentProgram(0);
    view.setStyle(0);
    p.chooseSkin(-1);
    CHECK(p.skin.load()==rift::Theme::count-1);
    juce::MemoryBlock dataBlock;
    *p.beat=2;
    p.getStateInformation(dataBlock);
    const int size=int(dataBlock.getSize());
    constexpr int ampBytes=8+4*rift::Processor::legacyCount;
    const int skinOffset=ampBytes+12+4+4+4*(rift::count-rift::Processor::legacyCount);
    CHECK(size>=skinOffset+4);
    for(int n=ampBytes;n<skinOffset+4;n++){
        p.chooseSkin(2);
        p.setStateInformation(dataBlock.getData(),n);
        CHECK(p.skin.load()==0&&p.displayStyle.load()==0);
        CHECK(p.beat->getIndex()==(n>=ampBytes+12?2:0));
    }
    p.chooseSkin(2);
    std::memset(static_cast<char*>(dataBlock.getData())+skinOffset,0xff,4);
    p.setStateInformation(dataBlock.getData(),size);
    CHECK(p.skin.load()==0);
    view.setSkin(0);
    view.setSize(720,559);
    CHECK(button->getWidth()>=28 && button->getHeight()>=23);
    std::cout<<"Program changes, audio, project restore and all 60 layout and colour renders OK\n";
    view.setSize(990,768);view.setTab(1);p.setCurrentProgram(0);
    auto* response=dynamic_cast<rift::LeadResponse*>(view.findChildWithID("response"));
    CHECK(response!=nullptr);
    response->open();
    for(int k=rift::power+1;k<rift::count;k++){
        auto* s=dynamic_cast<juce::Slider*>(response->findChildWithID(rift::spec[k].key));
        CHECK(s!=nullptr && s->isEnabled());
        s->setValue(8.5,juce::sendNotificationSync);
        CHECK(std::abs(p.read(k)-8.5f)<.01f);
    }
    juce::MemoryBlock extended;p.getStateInformation(extended);
    p.setCurrentProgram(0);
    p.setStateInformation(extended.getData(),int(extended.getSize()));
    for(int k=rift::power+1;k<rift::count;k++)CHECK(std::abs(p.read(k)-8.5f)<.01f);
    p.setStateInformation(extended.getData(),8+4*(rift::power+1)+12);
    for(int k=rift::power+1;k<rift::count;k++)CHECK(p.read(k)==rift::spec[k].def);
    response->setVisible(false);
    auto* cal=dynamic_cast<rift::CalibrationView*>(view.findChildWithID("calibration"));
    CHECK(cal!=nullptr);
    auto press=[&](const char* id){
        auto* button=dynamic_cast<juce::TextButton*>(cal->findChildWithID(id));
        if(!button||!button->isEnabled()||!button->isVisible())return false;
        button->onClick();return true;
    };
    auto capture=[&](const char* name){
        auto im=view.createComponentSnapshot(view.getLocalBounds());
        juce::FileOutputStream stream(juce::File::getCurrentWorkingDirectory().getChildFile("build-out/"+juce::String(name)+".png"));
        stream.setPosition(0);stream.truncate();
        return juce::PNGImageFormat().writeImageToStream(im,stream);
    };
    CHECK(!p.modernLead.load());
    p.setCurrentProgram(0);
    CHECK(!p.legacyTone());
    view.setTab(1);
    response->open();CHECK(capture("response"));response->setVisible(false);
    cal->open();CHECK(press("primary"));
    // The dry channel reads -30 dBFS even while the drums play and the amp is bypassed.
    *p.drumPlay=true;
    p.write(rift::power,0,true);
    for(int j=0;j<940;j++){
        data.clear();
        for(int i=0;i<512;i++)data.setSample(1,i,(i%2?1.f:-1.f)*rift::lin(-30.f));
        p.processBlock(data,midi);
        if(j==380){cal->refresh();CHECK(capture("cal-listening"));}
    }
    cal->refresh();CHECK(capture("cal-result"));
    CHECK(press("compare"));
    CHECK(p.calibration.gainDb(p.inputTrim->get())==6.f && p.inputTrim->get()==0.f);
    CHECK(press("compare"));CHECK(p.calibration.gainDb(0.f)==0.f);
    CHECK(press("primary"));CHECK(!cal->isVisible());
    CHECK(std::abs(p.inputTrim->get()-6.f)<.01f);
    p.write(rift::power,1,true);*p.drumPlay=false;
    p.setCurrentProgram(1);
    CHECK(std::abs(p.inputTrim->get()-6.f)<.01f);
    juce::MemoryBlock state;p.getStateInformation(state);
    cal->open();CHECK(press("compare"));CHECK(p.inputTrim->get()==0.f);
    p.setStateInformation(state.getData(),int(state.getSize()));
    CHECK(std::abs(p.inputTrim->get()-6.f)<.01f);
    p.setStateInformation(state.getData(),8+4*(rift::power+1)+12);
    CHECK(p.inputTrim->get()==0.f);
    CHECK(press("primary"));CHECK(press("primary"));CHECK(press("close"));
    CHECK(p.getLatencySamples()==0);
    std::cout<<"Dry input, A/B preview, apply, reset, presets and legacy recall OK\n";
    p.setCurrentProgram(0);
    auto* open=dynamic_cast<juce::Button*>(view.findChildWithID("tune"));
    auto* overlay=dynamic_cast<rift::TunerView*>(view.findChildWithID("tuner"));
    CHECK(open && overlay && !overlay->isVisible() && !p.tuner.enabled());
    view.setTab(1);
    auto* close=dynamic_cast<juce::Button*>(overlay->findChildWithID("closeTuner"));
    CHECK(close);
    open->onClick();
    CHECK(overlay->isVisible() && p.tuner.enabled());
    // A shifted preset and a loud drum track must not influence the dry note.
    rift::Processor reference;
    for(auto* proc:{&p,&reference}){
        proc->prepareToPlay(48000,512);
        proc->setCurrentProgram(5);
        *proc->beat=0;*proc->bpm=120; // Reset the earlier state-restore fixture.
        *proc->drumPlay=true;
        *proc->kitVolume=87;
    }
    juce::AudioBuffer<float> other(2,512);
    for(int k=0;k<32;++k){
        data.clear();
        for(int i=0;i<512;++i)
            data.setSample(1,i,.08f*std::sin(2*rift::pi*110.1f*(k*512+i)/48000.f));
        other.makeCopyOf(data);
        p.processBlock(data,midi);
        reference.processBlock(other,midi);
        for(int c=0;c<2;++c)for(int i=0;i<512;++i)
            CHECK(data.getSample(c,i)==other.getSample(c,i));
    }
    CHECK(p.tuner.read().midi==45 && std::abs(p.tuner.read().hz-110.1f)<.1f);
    overlay->refresh();
    for(int width:{990,720}){
        view.setSize(width,juce::roundToInt(width*1192./1536.));
        auto image=view.createComponentSnapshot(view.getLocalBounds());
        juce::File save=juce::File::getCurrentWorkingDirectory().getChildFile("build-out/tuner"+juce::String(width)+".png");
        juce::FileOutputStream stream(save);stream.setPosition(0);stream.truncate();
        CHECK(juce::PNGImageFormat().writeImageToStream(image,stream));
    }
    close->onClick();
    CHECK(!overlay->isVisible() && !p.tuner.enabled());
    open->onClick();
    CHECK(p.tuner.read().hz==0);
    close->onClick();
    view.setSize(990,768);view.setTab(1);p.setCurrentProgram(0);
    p.prepareToPlay(48000,512);*p.drumPlay=false;*p.kitVolume=38;
    auto* rack=dynamic_cast<rift::RigView*>(view.findChildWithID("rigView"));
    auto* flow=dynamic_cast<rift::FlowView*>(view.findChildWithID("graphView"));
    auto click=[&](const char* id){
        auto* b=dynamic_cast<juce::TextButton*>(view.findChildWithID(id));
        if(!b||!b->isEnabled())return false;
        b->onClick();return true;
    };
    auto routeChoice=[&](const char* id){
        auto* b=dynamic_cast<juce::Button*>(flow->findChildWithID(id));
        if(!b||!b->isVisible()||!b->isEnabled())return false;
        b->onClick();return true;
    };
    CHECK(rack&&flow&&!p.route().advanced&&click("Full chain")&&flow->isVisible());
    CHECK(routeChoice("done")&&!p.route().advanced);
    juce::MemoryBlock initial;p.getStateInformation(initial);
    CHECK(click("Amp / NAM"));
    auto headButton=[&](int i){
        return dynamic_cast<juce::TextButton*>(rack->findChildWithID("head"+juce::String(i)));
    };
    for(int i:rift::catalogue){
        auto* button=headButton(i);
        CHECK(button&&button->isVisible()&&button->isEnabled());
        button->onClick();
        CHECK(button->getToggleState()&&p.currentHead()==i);
        juce::MemoryBlock saved;p.getStateInformation(saved);
        p.setCurrentProgram(0);
        CHECK(p.currentHead()==int(rift::Head::Strike));
        p.setStateInformation(saved.getData(),int(saved.getSize()));
        CHECK(p.currentHead()==i);
    }
    for(int style=0;style<3;++style){
        view.setStyle(style);
        for(int width:{720,990,1536}){
            view.setSize(width,juce::roundToInt(width*1192./1536.));
            rack->open(0);
            for(int i:rift::catalogue)
                CHECK(rack->getLocalBounds().contains(headButton(i)->getBounds()));
            if(style==0&&width==990)CHECK(capture("amp-models"));
        }
    }
    view.setSize(990,768);view.setStyle(0);
    // A real 0.14 session ends after the IR and NAM payloads.
    p.setStateInformation(initial.getData(),headOffset(initial));
    rack->refresh();
    CHECK(p.ampModel->getIndex()==0&&headButton(0)->getToggleState());
    *p.ampModel=3;
    rack->refresh();CHECK(headButton(3)->getToggleState());
    rack->setVisible(false);
    std::cout<<"Five native amps, UI selection, state, old projects and program changes OK\n";
    auto legacyMode=[&](bool enabled){auto route=p.route();route.advanced=enabled;p.changeRoute(route);};
    legacyMode(true);
    CHECK(click("Full chain")&&flow->isVisible()&&!p.matrix.active());
    CHECK(capture("chain-editor"));
    auto order=p.route();order.move(3,8);p.changeRoute(order);p.toggleBlock(rift::Route::Gate);
    CHECK(!p.enabledBlock(0)&&p.route().order[8]==3);
    flow->setVisible(false);
    legacyMode(false);
    CHECK(click("Full chain")&&routeChoice("done")&&p.enabledBlock(0));
    legacyMode(true);
    CHECK(click("Full chain")&&!p.matrix.active()&&!p.enabledBlock(0)&&p.route().order[8]==3);
    flow->setVisible(false);
    auto dir=juce::File::getCurrentWorkingDirectory().getChildFile("build-out");
    auto fixture=dir.getChildFile("reference.nam");
    // Minimal linear capture. No artist model or external paths in the fixture.
    CHECK(fixture.replaceWithText(R"({"version":"0.5.4","architecture":"Linear","sample_rate":48000,"config":{"receptive_field":1,"bias":false},"weights":[0.5]})"));
    CHECK(click("Amp / NAM")&&rack->loadFile(2,fixture));
    CHECK(headButton(3)->isEnabled()&&!headButton(3)->getToggleState());
    auto captureKey=[&](juce::String key){
        auto* button=dynamic_cast<juce::Button*>(rack->findChildWithID(key));
        if(!button||!button->isVisible()||!button->isEnabled())return false;
        button->onClick();return true;
    };
    CHECK(capture("nam-loader"));
    headButton(1)->onClick();CHECK(!p.rig.setup().nam&&p.ampModel->getIndex()==1);
    CHECK(captureKey("capture0")&&p.rig.setup().nam);
    CHECK(captureKey("forget0")&&!p.rig.setup().nam&&p.rig.setup().files[2].bytes.isEmpty());
    CHECK(fixture.existsAsFile()&&rack->loadFile(2,fixture));
    CHECK(captureKey("head6")&&!p.rig.setup().nam&&p.currentHead()==int(rift::Head::Strike));
    CHECK(!rack->findChildWithID("Razor Lead + Strike")&&!headButton(4)&&!headButton(5));
    headButton(3)->onClick();CHECK(captureKey("capture0")&&p.rig.setup().nam);
    // Session payload is independent of the original path.
    juce::MemoryBlock portable;p.getStateInformation(portable);
    auto raw=std::string(static_cast<const char*>(portable.getData()),portable.getSize());
    CHECK(raw.find(fixture.getFullPathName().toStdString())==std::string::npos);
    CHECK(fixture.deleteFile());
    headButton(0)->onClick();CHECK(captureKey("capture0")&&p.rig.setup().nam);
    headButton(3)->onClick();CHECK(captureKey("capture0"));
    auto* entry=dynamic_cast<juce::TextButton*>(rack->findChildWithID("browseTones"));
    auto* browser=rack->findChildWithID("toneView");
    CHECK(entry&&browser);entry->onClick();CHECK(browser->isVisible());
    CHECK(capture("tone-signin"));
    browser->setVisible(false);
    {
        auto setup=p.rig.setup();
        setup.files[2].online=true;
        CHECK(p.configureRig(setup));
        juce::MemoryBlock data;
        p.getStateInformation(data);
        rift::Processor clean;
        clean.setStateInformation(data.getData(),int(data.getSize()));
        CHECK(!clean.rig.setup().nam&&clean.rig.setup().files[2].bytes.isEmpty());
        setup.files[2].online=false;CHECK(p.configureRig(setup));
    }
    {
        // Inject an offline device flow. These captures show fixture data only.
        juce::MemoryOutputStream cover;
        CHECK(juce::PNGImageFormat().writeImageToStream(rift::CabArt::image(0).rescaled(400,400),cover));
        auto fake=[&cover](const rift::t3k::Request& req)->rift::t3k::Reply{
            if(req.address=="https://www.tone3000.com/fixture.png")return {200,cover.getMemoryBlock(),{}};
            auto body=[](juce::String s){return rift::t3k::Reply{200,{s.toRawUTF8(),s.getNumBytesAsUTF8()},{}};};
            auto tail=req.address.fromFirstOccurrenceOf("/api/v1/",false,false);
            if(tail=="oauth/device_authorization")return body(R"({"device_code":"test","user_code":"TEST-CODE","interval":5,"expires_in":600})");
            if(tail=="oauth/token")return body(R"({"access_token":"example"})");
            if(tail=="user")return body(R"({"username":"demo"})");
            const auto pack=juce::String::fromUTF8(R"({"id":22,"images":["https://www.tone3000.com/fixture.png"],"title":"Studio Jubilee 2555 / British Drive • Test Pack","gear":"amp-cab","format":"nam","user":{"username":"demo_creator"},"license":"Test only","description":"High-gain rhythm capture with a 4x12 cabinet.\nChoose the balanced version for a close-miked sound.\n\nAMP SETTINGS\nBass 4   Mid 5   Treble 6   Presence 5\n\nCABINET\nClosed-back 4x12\n\nMICS\nDynamic and ribbon\n\nThis offline test description must scroll independently.\nhttps://example.invalid/long-example-reference-for-layout-testing-only/amp-settings-cabinet-microphones-reference-1234567890\nEnd of description"})");
            if(tail=="tones/22?architecture=2")return body(pack);
            if(tail.startsWith("tones/"))return body(R"({"data":[)"+pack+R"(,
            {"id":23,"title":"Crunch / Fixture 02","gear":"amp-cab","format":"nam","user":{"username":"demo_creator"},"license":"Test only"},
            {"id":24,"title":"Boost / Fixture 03","gear":"pedal","format":"nam","user":{"username":"demo_creator"},"license":"Test only"},
            {"id":25,"title":"Clean / Fixture 04","gear":"amp","format":"nam","user":{"username":"demo_creator"},"license":"Test only"}]})");
            if(tail.startsWith("models?")&&tail.contains("architecture=1"))return body(R"({"data":[]})");
            if(tail.startsWith("models?"))return body(R"({"data":[{"id":4,"name":"Unselected","size":"test","tone_id":22,"model_url":"https://www.tone3000.com/api/v1/models/4"},{"id":5,"name":"Drive 02 BAL CAB / Linear","size":null,"tone_id":22,"model_url":"https://www.tone3000.com/api/v1/models/5"}]})");
            if(tail=="models/5")return body(R"({"version":"0.5.4","architecture":"Linear","sample_rate":48000,"config":{"receptive_field":1,"bias":false},"weights":[0.7]})");
            return {};
        };
        rift::Processor audition;
        rift::ToneView demo(audition,rift::t3k::Client(fake));
        demo.setSize(990,768);demo.open(juce::Colours::orange);
        auto clickDemo=[&](juce::String id){
            auto* b=dynamic_cast<juce::Button*>(demo.findChildWithID(id));
            if(!b||!b->isVisible()||!b->isEnabled())return false;
            b->onClick();return true;
        };
        auto waitUntil=[](auto predicate){
            for(int i=0;i<100;++i){
                juce::Thread::sleep(80);juce::Timer::callPendingTimersSynchronously();
                if(predicate())return true;
            }
            return false;
        };
        auto snapshot=[&](juce::Component& target,juce::String name){
            auto image=target.createComponentSnapshot(target.getLocalBounds());
            auto file=dir.getChildFile(name+".png");
            juce::MemoryOutputStream stream;
            return juce::PNGImageFormat().writeImageToStream(image,stream)&&file.replaceWithData(stream.getData(),stream.getDataSize());
        };
        auto shot=[&](juce::String name){return snapshot(demo,name);};
        auto* field=dynamic_cast<juce::TextEditor*>(demo.findChildWithID("clientId"));
        CHECK(field);field->setText("test-public");CHECK(clickDemo("Connect"));
        CHECK(waitUntil([&]{return demo.findChildWithID("Open activation page")->isVisible();}));
        CHECK(shot("tone-code"));
        CHECK(waitUntil([&]{return demo.findChildWithID("pack0")->isVisible();}));
        CHECK(shot("tone-list")&&clickDemo("pack0"));
        CHECK(waitUntil([&]{return demo.findChildWithID("Load model")->isEnabled();}));
        auto* filter=dynamic_cast<juce::TextEditor*>(demo.findChildWithID("modelFilter"));
        auto* desc=dynamic_cast<juce::TextEditor*>(demo.findChildWithID("packDescription"));
        auto* arch=dynamic_cast<juce::ComboBox*>(demo.findChildWithID("architecture"));
        auto* models=dynamic_cast<juce::ComboBox*>(demo.findChildWithID("modelChoices"));
        CHECK(filter&&desc&&arch&&models&&desc->isReadOnly()&&desc->isMultiLine());
        CHECK(arch->getSelectedId()==2&&models->getNumItems()==2);
        CHECK(desc->getTextHeight()>desc->getHeight());
        CHECK(desc->getText().endsWith("End of description")&&!audition.rig.setup().nam);
        for(int w:{720,1536,990}){
            demo.setSize(w,juce::roundToInt(w*1192./1536.));
            for(auto* c:demo.getChildren())if(c->isVisible()){
                CHECK(demo.getLocalBounds().contains(c->getBounds()));
                for(auto* other:demo.getChildren())if(other!=c&&other->isVisible())
                    CHECK(!c->getBounds().intersects(other->getBounds()));
            }
        }
        filter->setText("not found",false);filter->onTextChange();
        CHECK(!models->isEnabled()&&!clickDemo("Load model")&&clickDemo("Recover"));
        filter->setText("linear",false);filter->onTextChange();
        CHECK(models->getSelectedId()==2&&models->getText()=="Drive 02 BAL CAB / Linear");
        CHECK(shot("tone-details")&&clickDemo("Load model"));
        CHECK(waitUntil([&]{return audition.rig.setup().nam;}));
        auto active=audition.rig.currentTone();
        CHECK(active.pack==22&&active.architecture==2&&active.includesCab()&&active.key=="5"&&active.cover.getWidth()==384);
        CHECK(audition.rig.setup().files[2].online&&!clickDemo("Load model")&&shot("tone-active"));
        CHECK(clickDemo("Pin pack")&&audition.toneBookmark.load()==active.reference());
        CHECK(demo.findChildWithID("Go to Amp")->isVisible());
        bool returned=false;
        demo.onReturnToAmp=[&]{returned=true;};
        CHECK(clickDemo("Go to Amp")&&returned&&!demo.isVisible());
        demo.open(juce::Colours::orange,true);
        CHECK(models->getSelectedId()==2&&clickDemo("Back")&&arch->getSelectedId()==1);
        CHECK(clickDemo("Pinned pack"));
        CHECK(waitUntil([&]{return demo.findChildWithID("Go to Amp")->isVisible()&&arch->isEnabled();}));
        CHECK(models->getSelectedId()==2&&arch->getSelectedId()==2);
        arch->setSelectedId(1,juce::dontSendNotification);arch->onChange();
        CHECK(waitUntil([&]{return arch->isEnabled();}));
        CHECK(!models->isEnabled()&&!clickDemo("Load model")&&!clickDemo("Pin pack")&&shot("tone-empty"));
        CHECK(clickDemo("Recover")&&waitUntil([&]{return arch->isEnabled();}));
        CHECK(arch->getSelectedId()==2&&models->getSelectedId()==2&&clickDemo("Done"));
        // Recreate the editor while keeping the processor, as in a DAW.
        std::unique_ptr<juce::AudioProcessorEditor> live(audition.createEditor());
        auto& panel=static_cast<rift::Panel&>(*live);
        auto* deck=panel.findChildWithID("toneDeck");
        auto* gallery=dynamic_cast<rift::RigView*>(panel.findChildWithID("rigView"));
        CHECK(gallery);panel.setSize(990,768);gallery->open(0);
        auto* web=dynamic_cast<juce::TextButton*>(gallery->findChildWithID("capture0"));
        CHECK(web&&web->isVisible()&&web->getToggleState()&&web->getButtonText()==active.model);
        CHECK(snapshot(panel,"amp-gallery"));
        auto* head=dynamic_cast<juce::Button*>(gallery->findChildWithID("head6"));
        CHECK(head&&head->isEnabled());head->onClick();CHECK(!audition.rig.setup().nam);
        web->onClick();CHECK(audition.rig.currentTone().pack==22);gallery->setVisible(false);
        CHECK(deck&&deck->isVisible()&&deck->getTitle().contains(active.model)&&deck->getTitle().contains("A2"));
        for(int style=0;style<3;++style){
            panel.setStyle(style);
            for(int w:{720,990,1536}){
                panel.setSize(w,juce::roundToInt(w*1192./1536.));
                CHECK(deck->isVisible()&&deck->getBottom()<w*.65);
                for(auto* c:deck->getChildren())CHECK(deck->getLocalBounds().contains(c->getBounds()));
                if(w==720)CHECK(snapshot(panel,"tone-amp-"+juce::String(style)));
                if(!style&&w==990)CHECK(snapshot(panel,"tone-amp"));
            }
        }
        panel.setStyle(0);panel.setSize(990,768);
        auto* toggle=dynamic_cast<juce::Button*>(deck->findChildWithID("Cab"));
        CHECK(toggle&&audition.enabledBlock(rift::Route::Cabinet));toggle->onClick();
        CHECK(!audition.enabledBlock(rift::Route::Cabinet)&&audition.rig.currentTone().pack==22);
        audition.write(rift::power,0,true);CHECK(rift::toneBypass(audition).isNotEmpty());
        audition.write(rift::power,1,true);CHECK(rift::toneBypass(audition).isEmpty());
        auto route=audition.route();route.advanced=true;audition.changeRoute(route);
        audition.toggleBlock(rift::Route::Amplifier);CHECK(rift::toneBypass(audition).isNotEmpty());
        audition.toggleBlock(rift::Route::Amplifier);CHECK(rift::toneBypass(audition).isEmpty());
        auto* graph=dynamic_cast<rift::FlowView*>(panel.findChildWithID("graphView"));
        CHECK(graph);graph->open();CHECK(snapshot(panel,"tone-chain"));graph->setVisible(false);
        rift::uiChoice().store(true);panel.setTab(1);demo.open(juce::Colours::orange);
        CHECK(snapshot(panel,"tone-amp-ru")&&shot("tone-active-ru"));
        rift::uiChoice().store(false);panel.setTab(1);
        juce::MemoryBlock state;audition.getStateInformation(state);
        rift::Processor reopened;reopened.setStateInformation(state.getData(),int(state.getSize()));
        CHECK(reopened.toneBookmark.load()==active.reference()&&!reopened.rig.currentTone().pack&&!reopened.rig.setup().nam);
        auto raw=std::string(static_cast<const char*>(state.getData()),state.getSize());
        CHECK(raw.find("Jubilee")==std::string::npos&&raw.find("demo_creator")==std::string::npos&&raw.find("BAL CAB")==std::string::npos);
        auto* builtin=dynamic_cast<juce::Button*>(deck->findChildWithID("Built-in amp"));
        CHECK(builtin);builtin->onClick();panel.setTab(1);
        CHECK(!deck->isVisible()&&!audition.rig.setup().nam);
        CHECK(clickDemo("Sign out"));
        CHECK(waitUntil([&]{return !audition.rig.setup().files[2].online;}));
        // Drive the real editor, including the shared catalog and an independent path B.
        auto unit=std::make_unique<rift::Processor>();
        unit->prepareToPlay(48000,128);
        unit->applyPreset(0,false);
        auto f=unit->flowSnapshot();
        using N=rift::FlowNode;
        const int pos=f.find(N::Native,0,rift::Route::Amplifier),gap=pos+3;
        CHECK(pos>=0&&f.split(pos,pos+1)&&unit->applyFlow(f));
        auto editor=std::make_unique<rift::Panel>(*unit,nullptr,rift::t3k::Client(fake));
        editor->setSize(990,768);editor->setVisible(true);
        auto* map=dynamic_cast<rift::FlowView*>(editor->findChildWithID("graphView"));
        auto* library=editor->findChildWithID("rigView");
        CHECK(map&&library);
        auto* picker=map->findChildWithID("flowPicker");
        auto* catalog=library->findChildWithID("toneView");
        CHECK(picker&&catalog);
        auto hit=[](juce::Component* parent,const char* id){
            auto* b=dynamic_cast<juce::Button*>(parent->findChildWithID(id));
            if(!b||!b->isVisible()||!b->isEnabled()||!b->onClick)return false;
            b->onClick();return true;
        };
        auto* idField=dynamic_cast<juce::TextEditor*>(catalog->findChildWithID("clientId"));
        auto* choices=dynamic_cast<juce::ComboBox*>(catalog->findChildWithID("modelChoices"));
        auto* confirm=catalog->findChildWithID("Load model");
        CHECK(choices&&confirm&&idField);
        map->open();map->openPicker(gap);
        CHECK(hit(picker,"flowAmps")&&hit(picker,"flowTONE3000")&&library->isVisible());
        idField->setText("test-public");CHECK(hit(catalog,"Connect"));
        CHECK(waitUntil([&]{return catalog->findChildWithID("pack0")->isVisible();}));
        auto choosePack=[&]{
            if(!hit(catalog,"pack0")||!waitUntil([&]{return confirm->isEnabled()&&choices->getNumItems()==2;}))return false;
            choices->setSelectedId(2,juce::sendNotificationSync);
            return true;
        };
        CHECK(choosePack()&&snapshot(*editor,"flow-tone-confirm"));
        // A failed download or closing the window before completion cannot insert a node.
        choices->setSelectedId(1,juce::sendNotificationSync);
        CHECK(hit(catalog,"Load model")&&waitUntil([&]{return confirm->isEnabled();}));
        CHECK(unit->flowSnapshot().count==f.count&&!unit->source(1).currentTone().pack);
        choices->setSelectedId(2,juce::sendNotificationSync);
        CHECK(hit(catalog,"Load model")&&hit(catalog,"Done"));
        CHECK(waitUntil([&]{return choices->isEnabled();})&&picker->isVisible()&&!library->isVisible());
        CHECK(unit->flowSnapshot().count==f.count&&!unit->rig.setup().nam&&!unit->source(1).setup().nam);
        rift::uiChoice().store(true);
        CHECK(hit(picker,"flowTONE3000")&&choosePack()&&snapshot(*editor,"flow-tone-confirm-ru"));
        CHECK(hit(catalog,"Load model")&&waitUntil([&]{return !library->isVisible();}));
        const auto modified=unit->flowSnapshot();
        CHECK(modified.count==f.count+1&&modified.nodes[gap].external&&modified.nodes[gap].slot==1);
        CHECK(!unit->rig.setup().nam&&unit->source(1).currentTone().pack==22&&map->isVisible()&&!picker->isVisible());
        CHECK(snapshot(*editor,"flow-tone-loaded-ru"));
        rift::uiChoice().store(false);
        CHECK(hit(map,"undo")&&unit->flowSnapshot().count==f.count&&!unit->source(1).setup().nam);
        CHECK(hit(map,"redo")&&unit->source(1).currentTone().pack==22&&snapshot(*editor,"flow-tone-loaded"));
        CHECK(hit(map,"external")&&catalog->findChildWithID("Go to Amp")->isVisible());
        CHECK(hit(catalog,"Done")&&!picker->isVisible()&&unit->source(1).currentTone().pack==22);
        CHECK(hit(map,"replace")&&hit(picker,"flowAmp1")&&!unit->source(1).setup().nam);
        CHECK(hit(map,"external")&&choosePack()&&hit(catalog,"Load model"));
        CHECK(waitUntil([&]{return !library->isVisible();})&&unit->source(1).currentTone().pack==22);
        CHECK(unit->flowSnapshot().count==modified.count&&!unit->rig.setup().nam);
        juce::MemoryBlock save;unit->getStateInformation(save);
        const std::string packed(static_cast<const char*>(save.getData()),save.getSize());
        for(auto* value:{"test-public","demo_creator","Jubilee","BAL CAB","Linear"})
            CHECK(packed.find(value)==std::string::npos);
        // No late writes to the original slot after a project change.
        map->openPicker(pos+1,true,rift::FlowPicker::amps);
        CHECK(hit(picker,"flowTONE3000")&&choosePack()&&hit(catalog,"Load model"));
        CHECK(unit->applyFlow(modified));
        CHECK(waitUntil([&]{return confirm->isEnabled();})&&!unit->rig.setup().nam&&library->isVisible());
        CHECK(hit(catalog,"Sign out")&&waitUntil([&]{return idField->isVisible();}));
        CHECK(!unit->source(1).setup().files[2].online&&!unit->flowSnapshot().nodes[gap].external);
        CHECK(hit(catalog,"Done")&&!map->findChildWithID("undo")->isEnabled());
        std::cout<<"Independent TONE3000 insertion, cancel, replacement, undo, late response and sign-out OK\n";
        std::cout<<"Embedded catalog sign-in, user selection, model application and sign-out OK\n";
    }
    auto makeWave=[&](int at,const char* name,int value){
        juce::MemoryOutputStream w;
        w.write("RIFF",4);w.writeInt(36+1024);w.write("WAVEfmt ",8);w.writeInt(16);
        w.writeShort(1);w.writeShort(1);w.writeInt(48000);w.writeInt(96000);
        w.writeShort(2);w.writeShort(16);w.write("data",4);w.writeInt(1024);
        for(int i=0;i<512;i++)w.writeShort(i==at?short(value):0);
        auto file=dir.getChildFile(name);
        return file.replaceWithData(w.getData(),w.getDataSize())&&rack->loadFile(at==0?0:1,file)&&file.deleteFile();
    };
    rack->open(1);
    CHECK(makeWave(0,"Close.wav",8192)&&makeWave(24,"Room.wav",-4096));
    auto files=p.rig.setup();
    CHECK(files.a==3&&files.b==3&&files.nam&&files.dual);
    files.align=true;CHECK(p.configureRig(files));
    *p.cabBlend=37.f;*p.lowTune=true;*p.liveQuality=0;*p.bounceQuality=2;
    auto report=p.rig.status();CHECK(report.shift==-24&&report.inverted&&report.alignment.confidence>.99f);
    rack->open(1);CHECK(capture("ir-loader"));
    // Loading just the first IR must survive a complete host round-trip,
    // with the second slot and phase settings stored but inaudible.
    auto single=p.rig.setup();single.dual=false;single.singleIR=true;
    CHECK(p.configureRig(single));
    juce::MemoryBlock impulse;p.getStateInformation(impulse);
    rift::Processor playback;playback.setStateInformation(impulse.getData(),int(impulse.getSize()));
    CHECK(playback.rig.setup().singleIR&&!playback.rig.setup().dual&&playback.rig.setup().a==3);
    CHECK(playback.rig.setup().files[0].name=="Close.wav"&&playback.rig.status().shift==0);
    CHECK(playback.rig.setup().files[1].name=="Room.wav"&&playback.rig.setup().align);
    rack->setVisible(false);
    auto* cab=dynamic_cast<rift::PowerView*>(view.findChildWithID("powerView"));CHECK(cab);
    cab->open(1);CHECK(capture("single-ir"));cab->setVisible(false);
    CHECK(p.configureRig(files));
    rack->open(2);CHECK(capture("quality"));
    juce::MemoryBlock custom;p.getStateInformation(custom);
    {
        // A 0.13 state has three Lead controls before the appearance and rig.
        auto old=custom;
        CHECK(headOffset(old)>0);old.setSize(size_t(headOffset(old)));
        old.removeSection(skinOffset-4,4);
        auto* raw=static_cast<unsigned char*>(old.getData());
        raw[skinOffset-20]=3;
        rift::Processor fromOld;
        fromOld.setStateInformation(old.getData(),int(old.getSize()));
        CHECK(fromOld.read(rift::impact)==0&&fromOld.rig.setup().dual&&fromOld.route().advanced);
        CHECK(fromOld.rig.setup().files[2].name=="reference.nam");
    }
    rift::Processor restored;
    restored.setStateInformation(custom.getData(),int(custom.getSize()));
    restored.prepareToPlay(48000,512);
    CHECK(restored.ampModel->getIndex()==3);
    CHECK(restored.rig.status().shift==-24&&restored.route().pack()==p.route().pack());
    CHECK(restored.lowTune->get()&&restored.liveQuality->getIndex()==0&&restored.bounceQuality->getIndex()==2);
    CHECK(std::abs(restored.cabBlend->get()-37.f)<.01f);
    CHECK(restored.rig.setup().files[2].name=="reference.nam");
    double total=0;
    for(int k=0;k<8;++k){
        data.clear();data.setSample(0,0,.125f);other.makeCopyOf(data);
        p.processBlock(data,midi);restored.processBlock(other,midi);
        for(int c=0;c<2;++c)for(int j=0;j<512;++j){
            CHECK(data.getSample(c,j)==other.getSample(c,j));
            total+=std::abs(data.getSample(c,j));
        }
    }
    CHECK(total>.02);
    auto* removeA=dynamic_cast<juce::TextButton*>(rack->findChildWithID("removeA"));
    CHECK(removeA&&removeA->isEnabled());removeA->onClick();
    CHECK(p.rig.setup().a==0&&!p.rig.setup().files[0].bytes.getSize()&&p.rig.setup().b==3);
    files.files[2].bytes.reset();
    CHECK(!restored.configureRig(files)&&restored.rig.setup().files[2].bytes.getSize()>0);
    restored.prepareToPlay(96000,64);
    CHECK(restored.getLatencySamples()==48&&restored.rig.status().shift==-48);
    restored.toggleBlock(rift::Route::Amplifier);CHECK(restored.getLatencySamples()==0);
    restored.setStateInformation(initial.getData(),skinOffset+8);
    CHECK(!restored.rig.setup().nam&&!restored.rig.setup().dual&&!restored.route().advanced);
    CHECK(restored.liveQuality->getIndex()==1&&!restored.lowTune->get());
    // Losing the trailer must not throw away a complete rig. Truncating
    // the actual capture must still invalidate the rig.
    restored.setStateInformation(custom.getData(),headOffset(custom)+7);
    CHECK(restored.ampModel->getIndex()==0&&restored.rig.setup().nam&&restored.rig.setup().dual);
    restored.setStateInformation(custom.getData(),headOffset(custom)-1);
    CHECK(!restored.rig.setup().nam&&!restored.rig.setup().dual);
    p.setStateInformation(initial.getData(),int(initial.getSize()));
    rack->setVisible(false);
    p.setCurrentProgram(8);view.setTab(1);response->open();
    auto responseMatches=[&](int program){
        auto v=rift::factory::tone(program);
        for(int k=rift::power+1;k<rift::count;k++){
            auto* slider=dynamic_cast<juce::Slider*>(response->findChildWithID(rift::spec[k].key));
            if(!slider||std::abs(slider->getValue()-v[k])>.01f)return false;
        }
        return true;
    };
    CHECK(responseMatches(8)&&capture("ironclad"));
    p.setCurrentProgram(0);response->refresh();CHECK(responseMatches(0));
    response->setVisible(false);
    open->onClick();
    std::cout<<"Embedded IRs and capture, alignment, delayed model, advanced order and legacy recall OK\n";
    editor.reset();CHECK(!p.tuner.enabled());
    std::cout<<"Dry tuner, transparent output, monitor lifecycle and tuner snapshots OK\n";
    std::cout<<"Program changes, audio, project restore and all five renders OK\n";
}
