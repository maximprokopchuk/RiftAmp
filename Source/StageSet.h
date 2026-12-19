#pragma once
namespace rift {
// A show is local to this machine. A user tone is copied into its song so the
// performance path never opens the original file or resolves a saved path.
class StageSet {
public:
    struct Song {
        String title;
        int program=-1;
        var tone;
        String id=Uuid().toString();
        String sound()const{return program<0?tone["name"].toString():String(presets[program]);}
        bool valid()const{
            return title.length()<=48&&title.trim().isNotEmpty()&&!title.containsAnyOf("\r\n\t")
                &&((isPositiveAndBelow(program,numPresets)&&tone.isVoid())||(program==-1&&Library::valid(tone)&&Scenes::valid(tone)));
        }
    };
    using Rows=std::vector<Song>;
    static constexpr int limit=128;
    explicit StageSet(File root):file(root.getChildFile("Stage/setlist.json")){}
    const Rows& songs()const{return current;}
    int size()const{return int(current.size());}
    bool contains(int i)const{return isPositiveAndBelow(i,size());}
    bool canUndo()const{return undoReady;}
    const String& error()const{return message;}
    bool loaded()const{return ready;}

    static var importTone(const File& source){
        if(!source.hasFileExtension("rift")||!source.existsAsFile()||source.getSize()>65536)return {};
        auto text=source.loadFileAsString();
        if(!bounded(text))return {};
        auto data=JSON::parse(text);
        return Library::valid(data)&&Scenes::valid(data)?data:var{};
    }
    bool load(){
        String text;
        Rows candidate;
        if(!read(text))return fail("Cannot read the set list. Check Stage/setlist.json.");
        if(text.isEmpty()){
            for(int i:{8,14,19,25,33})if(isPositiveAndBelow(i,numPresets))
                candidate.push_back({presets[i],i,{}});
        }else{
            auto data=JSON::parse(text);
            auto* array=data["songs"].getArray();
            if(!data.isObject()||data["format"].toString()!="RIFT-SET-1"||!array||array->size()>limit)
                return fail("Invalid set list. The last working set stays in memory.");
            for(auto& row:*array){
                if(!row.isObject()||!row["title"].isString()||!row["program"].isInt())
                    return fail("Invalid song. Check the set list file.");
                Song song{row["title"].toString(),int(row["program"]),row["tone"]};
                if(!song.valid())return fail("Invalid sound. Check the set list file.");
                candidate.push_back(std::move(song));
            }
        }
        original=std::move(text);current=std::move(candidate);previous.clear();
        message.clear();ready=true;undoReady=false;
        return true;
    }
    bool commit(Rows next){
        if(!ready)return fail("Reload the set list first.");
        if(next.size()>limit)return fail("A set holds up to 128 songs.");
        var doc(new DynamicObject);
        doc.getDynamicObject()->setProperty("format","RIFT-SET-1");
        Array<var> entries;
        for(auto& song:next){
            if(!song.valid())return fail("Choose a valid sound and enter a song name.");
            var row(new DynamicObject);
            row.getDynamicObject()->setProperty("title",song.title);
            row.getDynamicObject()->setProperty("program",song.program);
            if(song.program<0)row.getDynamicObject()->setProperty("tone",song.tone);
            entries.add(row);
        }
        doc.getDynamicObject()->setProperty("songs",entries);
        auto text=JSON::toString(doc,true,16);
        if(text.getNumBytesAsUTF8()>maxBytes||!bounded(text))return fail("Set list is too large to save.");
        String prior;
        if(!read(prior)||original!=prior)return fail("Set changed on disk. Reload before editing.");
        if(file.getParentDirectory().createDirectory().failed()||!file.replaceWithText(text))
            return fail("Cannot save the set list. Check folder permissions.");
        previous=std::move(current);current=std::move(next);undoReady=true;
        original=std::move(text);message.clear();
        return true;
    }
    bool undo(){
        if(!undoReady||!commit(previous))return false;
        previous.clear();undoReady=false;
        return true;
    }
private:
    File file;
    Rows current,previous;
    String original,message;
    bool ready=false,undoReady=false;
    static constexpr int maxBytes=8*1024*1024;
    bool fail(String text){message=text;return false;}
    bool read(String& text)const{
        if(file.isSymbolicLink())return false;
        if(!file.exists())return true;
        if(!file.existsAsFile()||file.getSize()<=0||file.getSize()>maxBytes)return false;
        text=file.loadFileAsString();
        return bounded(text);
    }
    static bool bounded(const String& text){
        if(text.isEmpty())return false;
        // Bound nesting before entering the recursive JSON reader.
        int depth=0;bool quoted=false,escaped=false;
        for(auto p=text.getCharPointer();!p.isEmpty();){
            auto c=p.getAndAdvance();
            if(escaped){escaped=false;continue;}
            if(quoted&&c=='\\'){escaped=true;continue;}
            if(c=='"'){quoted=!quoted;continue;}
            if(quoted)continue;
            if((c=='{'||c=='[')&&++depth>32)return false;
            if((c=='}'||c==']')&&--depth<0)return false;
        }
        return !quoted&&depth==0;
    }
};
}
