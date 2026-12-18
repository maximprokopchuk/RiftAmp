#pragma once
#include <juce_graphics/juce_graphics.h>
#include "ToneHttp.h"
#include <functional>
#include <deque>
namespace rift::t3k {
struct Pack {
    int id=0;
    String title,creator,gear,format,license,details,image,avatar;
    Image cover,portrait;
};
struct Capture {String name,address,size;};
enum Action {Login,Poll,List,Variants,Download,Logout,Pinned};
struct Job {
    Action action=List;
    String text;
    int tab=0,page=1,toneId=0,architecture=1,index=0;
};
struct Result {
    Action action=List;
    String error,user,code,description,modelName;
    int seconds=0,pages=1;
    bool connected=false;
    Image avatar;
    std::vector<Pack> packs;
    std::vector<Capture> models;
    MemoryBlock file;
};
class Client {
    std::function<Reply(const Request&)> send;
    std::function<double()> clock;
    String key,device,code,token,user;
    Image userAvatar;
    std::vector<Capture> current;
    int interval=5;
    double expires=0,next=0;
    std::deque<double> requests;
    static String escape(const String& s){return URL::addEscapeChars(s,true,false);}
    void clear(){
        key.clear();device.clear();code.clear();token.clear();user.clear();
        userAvatar={};current.clear();next=expires=0;
    }
    Reply fetch(Request req,bool redirect=false){
        if(!trustedResource(req.address)||(!firstParty(req.address)&&
           (req.bearer.isNotEmpty()||req.form.isNotEmpty())))return {};
        const double now=clock();
        while(!requests.empty()&&requests.front()+60<=now)requests.pop_front();
        if(requests.size()>=90)return {429,{},{}};
        requests.push_back(now);
        auto reply=send(req);
        if(redirect&&reply.code>=300&&reply.code<400&&trustedResource(reply.location)){
            // Never forward an OAuth token to object storage or a CDN.
            return fetch({reply.location,{},{},req.limit});
        }
        return reply;
    }
    static String failure(int status){
        switch(status){
            case 401:return "Session expired. Please sign in again.";
            case 403:return "This item is unavailable for your account.";
            case 404:return "This tone is no longer available.";
            case 429:return "Too many requests. Wait a minute before retrying.";
            case 0:return "Connection failed. Check your network or try again later.";
            default:return "TONE3000 could not complete this request ("+String(status)+").";
        }
    }
    static var json(const Reply& r){
        if(!r.bytes.getSize())return {};
        return JSON::parse(String::fromUTF8(static_cast<const char*>(r.bytes.getData()),int(r.bytes.getSize())));
    }
    var api(const String& path,Result& result){
        auto r=fetch({root+path,{},token});
        if(r.code!=200){
            result.error=failure(r.code);
            if(r.code==401)clear();
            return {};
        }
        auto data=json(r);
        if(!data.isObject())result.error="Invalid response from TONE3000.";
        return data;
    }
    Image picture(String address){
        if(!trustedResource(address)||Thread::currentThreadShouldExit())return {};
        auto r=fetch({address,{},{},1536*1024},true);
        if(r.code!=200||r.bytes.getSize()<32)return {};
        // Check dimensions before asking JUCE to decode remote artwork.
        auto* b=static_cast<const uint8*>(r.bytes.getData());
        const auto n=r.bytes.getSize();
        int w=0,h=0;
        if(!std::memcmp(b,"\x89PNG\r\n\x1a\n",8)){
            w=int(ByteOrder::bigEndianInt(b+16));h=int(ByteOrder::bigEndianInt(b+20));
        }else if(b[0]==255&&b[1]==216){
            for(size_t p=2;p+9<n&&b[p]==255;){
                if(b[p+1]==0xc0||b[p+1]==0xc1||b[p+1]==0xc2){
                    h=ByteOrder::bigEndianShort(b+p+5);w=ByteOrder::bigEndianShort(b+p+7);break;
                }
                auto length=ByteOrder::bigEndianShort(b+p+2);if(length<2)break;
                p+=2+length;
            }
        }
        if(w<=0||h<=0||w>4096||h>4096||int64(w)*h>10000000)return {};
        auto img=ImageFileFormat::loadFrom(b,n);
        return img.isValid()?img.rescaled(80,80):Image{};
    }
    void list(const Job& j,Result& r){
        const String page="page="+String(jlimit(1,10000,j.page))+"&page_size=4";
        String path="tones/";
        switch(j.tab){
            case 1:path+="favorited?"+page;break;
            case 2:path+="downloaded?"+page;break;
            case 3:path+="created?"+page;break;
            case 4:path+="trending";break;
            case 5:path+="latest";break;
            default:path+="search?"+page+"&format=nam&architecture="+String(j.architecture)+"&query="+escape(j.text.substring(0,120));
        }
        auto data=api(path,r);
        if(r.error.isNotEmpty())return;
        if(!data["data"].isArray()){r.error="The tone list is unavailable.";return;}
        r.pages=jlimit(1,10000,int(data["total_pages"]));
        int pos=0;
        if(j.tab>=4)r.pages=jmax(1,(data["data"].size()+3)/4);
        for(auto item:*data["data"].getArray()){
            if(j.tab>=4&&pos++<(j.page-1)*4)continue;
            if(r.packs.size()>=4||Thread::currentThreadShouldExit())break;
            if(!addPack(item,r))continue;
        }
    }
    bool addPack(const var& item,Result& r){
            Pack p;p.id=int(item["id"]);p.title=item["title"].toString().substring(0,160);
            if(p.id<=0||p.title.isEmpty())return false;
            p.creator=item["user"]["username"].toString().substring(0,80);
            p.gear=item["gear"].toString();p.format=item["format"].toString();
            p.license=item["license"].toString().substring(0,64);
            p.details=item["description"].toString().substring(0,480);
            auto images=item["images"];if(images.size())p.image=images[0].toString();
            p.avatar=item["user"]["avatar_url"].toString();
            p.cover=picture(p.image);p.portrait=picture(p.avatar);
            r.packs.push_back(std::move(p));return true;
    }
    void run(const Job& j,Result& r){
        if(j.action==Logout){clear();return;}
        if(j.action==Login){
            clear();
            const auto candidate=j.text.trim();
            if(candidate.length()<6||candidate.length()>256||candidate.startsWithIgnoreCase("t3k_cs")||
               !candidate.containsOnly("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._")){
                r.error="Enter only the public client ID from Settings. Never enter a secret.";return;
            }
            key=candidate;
            auto reply=fetch({root+"oauth/device_authorization","client_id="+escape(key),{}});
            auto body=json(reply);
            if(reply.code!=200){
                r.error=body["error"].toString()=="invalid_client"?"Unknown publishable key. Check your client ID.":failure(reply.code);
                clear();return;
            }
            code=body["user_code"].toString();device=body["device_code"].toString();
            if(code.length()<6||code.length()>16||!code.containsOnly("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-")||
               device.isEmpty()||device.length()>2048||int(body["expires_in"])<=0){
                clear();r.error="Invalid device authorization response.";return;
            }
            interval=jlimit(5,600,int(body["interval"]));
            next=clock()+interval;expires=clock()+jmin(1800,int(body["expires_in"]));return;
        }
        if(j.action==Poll){
            if(device.isEmpty()||clock()>=expires){clear();r.error="Code expired. Sign in again.";return;}
            if(clock()<next)return;
            auto reply=fetch({root+"oauth/token","grant_type=urn%3Aietf%3Aparams%3Aoauth%3Agrant-type%3Adevice_code&device_code="+escape(device)+"&client_id="+escape(key),{}});
            auto data=json(reply);auto error=data["error"].toString();
            if(error=="authorization_pending"||error=="slow_down"){
                if(error=="slow_down")interval+=5;
                next=clock()+interval;return;
            }
            auto access=data["access_token"].toString();
            if(reply.code!=200||access.isEmpty()||access.containsAnyOf("\r\n")||access.length()>16384){
                clear();r.error=error=="access_denied"?"Sign-in cancelled.":error=="expired_token"?"Code expired. Sign in again.":failure(reply.code);
                return;
            }
            device.clear();code.clear();token=access;key.clear();
            auto profile=api("user",r);
            if(r.error.isNotEmpty()){clear();return;}
            if(profile["data"].isObject())profile=profile["data"].clone();
            user=profile["username"].toString().substring(0,64);
            userAvatar=picture(profile["avatar_url"].toString());
            list(j,r);return;
        }
        if(token.isEmpty()){r.error="Sign in to browse TONE3000.";return;}
        if(j.action==List){current.clear();list(j,r);return;}
        if(j.action==Pinned){
            current.clear();
            if(j.toneId<=0||(j.architecture!=1&&j.architecture!=2)){r.error="Invalid pack reference.";return;}
            auto data=api("tones/"+String(j.toneId)+"?architecture="+String(j.architecture),r);
            if(r.error.isNotEmpty())return;
            auto item=data["data"].isObject()?data["data"]:data;
            if(int(item["id"])!=j.toneId||item["format"].toString()!="nam"||!addPack(item,r))
                r.error="This pack is no longer available for your account.";
            return;
        }
        if(j.action==Variants){
            current.clear();
            if(j.toneId<=0){r.error="Select a tone first.";return;}
            auto data=api("models?tone_id="+String(j.toneId)+"&architecture="+String(j.architecture)+"&page=1&page_size=300",r);
            if(r.error.isNotEmpty())return;
            if(auto* array=data["data"].getArray())for(auto item:*array){
                auto url=item["model_url"].toString();
                if(int(item["tone_id"])!=j.toneId||!trustedResource(url))continue;
                current.push_back({item["name"].toString().substring(0,160),url,item["size"].toString().substring(0,32)});
                r.models.push_back({current.back().name,{},current.back().size});
                if(current.size()==300)break;
            }
            if(current.empty())r.error="No NAM models for this architecture. Try A1 or A2.";
            return;
        }
        if(!isPositiveAndBelow(j.index,int(current.size()))){r.error="Select a model first.";return;}
        const auto& m=current[size_t(j.index)];
        auto reply=fetch({m.address,{},firstParty(m.address)?token:String(),8*1024*1024},true);
        if(reply.code!=200){r.error=failure(reply.code);if(reply.code==401)clear();return;}
        if(reply.bytes.isEmpty()||reply.bytes.getSize()>8388608){r.error="Empty or oversized capture.";return;}
        r.modelName=m.name;r.file=std::move(reply.bytes);
    }
public:
    explicit Client(std::function<Reply(const Request&)> transport=Transport{},
                    std::function<double()> time=[] {return Time::getMillisecondCounterHiRes()*.001;})
        :send(std::move(transport)),clock(std::move(time)){}
    Result perform(const Job& j){
        Result r;r.action=j.action;run(j,r);
        r.connected=token.isNotEmpty();r.user=user;r.code=code;r.avatar=userAvatar;
        if(code.isNotEmpty())r.seconds=jmax(1,int(std::ceil(next-clock())));
        return r;
    }
};
}
