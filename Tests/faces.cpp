#include "../Source/Rift.cpp"
#include <iostream>
#include <set>
#define CHECK(v) do { if(!(v)){std::cerr<<"Check failed, line "<<__LINE__<<std::endl;return 1;} }while(false)

int main(int argc,char**){
    juce::ScopedJuceInitialiser_GUI gui;
    using namespace rift;
    auto p=std::make_unique<Processor>();
    p->prepareToPlay(48000,512);
    // Check an immediate host snapshot including the header. Independently
    // compare just the hardware, so changing a caption cannot pass the test.
    auto fingerprint=[](const Image& image,bool faceOnly=false){
        unsigned hash=0;
        for(int y=faceOnly?160:60;y<548;y+=3)for(int x=20;x<959;x+=3)
            hash=hash*31u+image.getPixelAt(x,y).getARGB();
        return hash;
    };
    for(int style=0;style<Console::total;style++){
        for(int skin=0;skin<(argc>1?Theme::count:1);skin++){
            std::set<unsigned> hashes;
            unsigned original=0;
            for(int index=0;index<catalogueSize;index++){
                *p->ampModel=index;
                std::unique_ptr<Panel> view(static_cast<Panel*>(p->createEditor()));
                view->setStyle(style);view->setSkin(skin);view->setTab(1);
                const auto snapshot=[&]{return view->createComponentSnapshot(view->getLocalBounds());};
                auto im=snapshot();
                CHECK(im.isValid() && p->ampModel->getIndex()==index);
                const auto hash=fingerprint(im);
                CHECK(hashes.insert(fingerprint(im,true)).second);
                if(index==0)original=hash;
                else if(skin==0){
                    const float saved=p->read(gain);
                    p->write(gain,1.f,true);
                    CHECK(fingerprint(snapshot())!=hash);
                    p->write(gain,saved,true);
                    CHECK(fingerprint(snapshot())==hash);
                    *p->ampModel=0;
                    CHECK(fingerprint(snapshot())==original);
                    *p->ampModel=index;
                    CHECK(fingerprint(snapshot())==hash);
                }
                auto name=String("head-")+Console::names[style]+"-"+p->palette().name+"-"+String(index)+".png";
                FileOutputStream out(File::getCurrentWorkingDirectory().getChildFile("build-out/"+name));
                out.setPosition(0);out.truncate();
                CHECK(PNGImageFormat().writeImageToStream(im,out));
                std::cout<<name<<std::endl;
            }
        }
    }
}
