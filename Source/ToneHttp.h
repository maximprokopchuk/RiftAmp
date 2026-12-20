#pragma once
#include <juce_core/juce_core.h>
#if JUCE_LINUX
 #include <curl/curl.h>
#endif

namespace rift::t3k {
using namespace juce;
struct Reply {int code=0; MemoryBlock bytes; String location;};
struct Request {
    String address,form,bearer;
    int limit=1024*1024;
};
inline const String root="https://www.tone3000.com/api/v1/";
inline bool firstParty(const String& url){
    return url.startsWith(root)&&!url.containsAnyOf("\r\n\\");
}
inline bool trustedResource(const String& url){
    if(!url.startsWith("https://")||url.containsAnyOf("\r\n\\")||url.length()>8192)return false;
    auto host=url.substring(8).upToFirstOccurrenceOf("/",false,false).toLowerCase();
    if(host.isEmpty()||!host.containsOnly("abcdefghijklmnopqrstuvwxyz0123456789-."))return false;
    return host=="tone3000.com"||host.endsWith(".tone3000.com")||
           host.endsWith(".supabase.co")||host.endsWith(".supabase.in")||
           host.endsWith(".supabase.com")||host.endsWith(".r2.cloudflarestorage.com")||
           host.endsWith(".amazonaws.com")||host.endsWith(".cloudfront.net")||
           host.endsWith(".googleusercontent.com")||host=="imagedelivery.net"||
           host.endsWith(".r2.dev")||host=="storage.googleapis.com";
}
#if JUCE_LINUX
// Resolve the system TLS library only when the user explicitly connects.
class Curl {
    DynamicLibrary library{"libcurl.so.4"};
    template<class T> T symbol(const char* name){return reinterpret_cast<T>(library.getFunction(name));}
    decltype(&curl_easy_init) start=symbol<decltype(start)>("curl_easy_init");
    decltype(&curl_easy_cleanup) stop=symbol<decltype(stop)>("curl_easy_cleanup");
    decltype(&curl_easy_setopt) set=symbol<decltype(set)>("curl_easy_setopt");
    decltype(&curl_easy_perform) perform=symbol<decltype(perform)>("curl_easy_perform");
    decltype(&curl_easy_getinfo) info=symbol<decltype(info)>("curl_easy_getinfo");
    decltype(&curl_slist_append) append=symbol<decltype(append)>("curl_slist_append");
    decltype(&curl_slist_free_all) clear=symbol<decltype(clear)>("curl_slist_free_all");
    struct Body {Reply reply;size_t limit;};
    static size_t collect(char* data,size_t n,size_t size,void* context){
        auto& b=*static_cast<Body*>(context);
        const size_t count=n*size;
        if(count>b.limit-b.reply.bytes.getSize())return 0;
        b.reply.bytes.append(data,count);return count;
    }
    static int progress(void*,curl_off_t,curl_off_t,curl_off_t,curl_off_t){
        return Thread::currentThreadShouldExit()?1:0;
    }
public:
    Reply operator()(const Request& req){
        if(!start||!stop||!set||!perform||!info||!append||!clear)return {};
        auto* handle=start();if(!handle)return {};
        Body body{{},size_t(req.limit)};
        curl_slist* headers=nullptr;
        if(req.bearer.isNotEmpty())headers=append(headers,("Authorization: Bearer "+req.bearer).toRawUTF8());
        set(handle,CURLOPT_URL,req.address.toRawUTF8());
        set(handle,CURLOPT_HTTPHEADER,headers);
        set(handle,CURLOPT_USERAGENT,"RIFT/0.24.1");
        set(handle,CURLOPT_CONNECTTIMEOUT,5L);set(handle,CURLOPT_TIMEOUT,12L);
        set(handle,CURLOPT_NOSIGNAL,1L);
        set(handle,CURLOPT_WRITEFUNCTION,&collect);set(handle,CURLOPT_WRITEDATA,&body);
        set(handle,CURLOPT_XFERINFOFUNCTION,&progress);set(handle,CURLOPT_NOPROGRESS,0L);
        if(req.form.isNotEmpty())set(handle,CURLOPT_POSTFIELDS,req.form.toRawUTF8());
        if(perform(handle)==CURLE_OK){
            long code=0;char* location=nullptr;
            info(handle,CURLINFO_RESPONSE_CODE,&code);body.reply.code=int(code);
            info(handle,CURLINFO_REDIRECT_URL,&location);
            if(location)body.reply.location=String::fromUTF8(location);
        }
        stop(handle);clear(headers);
        return std::move(body.reply);
    }
};
#endif
struct Transport {
    Reply operator()(const Request& req)const{
        if(!trustedResource(req.address)||req.bearer.containsAnyOf("\r\n")||
           ((req.bearer.isNotEmpty()||req.form.isNotEmpty())&&!firstParty(req.address)))return {};
       #if JUCE_LINUX
        return Curl{}(req);
       #else
        URL url(req.address);
        const bool post=req.form.isNotEmpty();
        if(post)url=url.withPOSTData(req.form);
        WebInputStream stream(url,post);
        stream.withConnectionTimeout(8000).withNumRedirectsToFollow(0);
        if(req.bearer.isNotEmpty())stream.withExtraHeaders("Authorization: Bearer "+req.bearer+"\r\n");
        if(post)stream.withExtraHeaders("Content-Type: application/x-www-form-urlencoded\r\n");
        if(!stream.connect(nullptr)&&stream.getStatusCode()<=0)return {};
        Reply out;out.code=stream.getStatusCode();
        out.location=stream.getResponseHeaders()["Location"];
        if(out.code>=300&&out.code<400)return out;
        if(stream.getTotalLength()>req.limit)return {};
        char buf[16384];
        while(!stream.isExhausted()){
            if(Thread::currentThreadShouldExit())return {};
            int n=stream.read(buf,sizeof buf);
            if(n<=0)break;
            if(out.bytes.getSize()+size_t(n)>size_t(req.limit))return {};
            out.bytes.append(buf,size_t(n));
        }
        return out;
       #endif
    }
};
}
