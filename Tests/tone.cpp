#include "../Source/ToneClient.h"
#include <iostream>
using namespace rift::t3k;
#define REQUIRE(x) do{if(!(x))throw std::runtime_error("Test failure line "+std::to_string(__LINE__));}while(false)
int main(){
    double now=0;
    int calls=0,polls=0,loads=0,lookups=0;
    auto reply=[](int n,String body){return Reply{n,MemoryBlock(body.toRawUTF8(),body.getNumBytesAsUTF8()),{}};};
    auto fixture=[&](const Request& req)->Reply {
        ++calls;
        if(req.address==root+"oauth/device_authorization"){
            REQUIRE(req.form=="client_id=public-123"&&req.bearer.isEmpty());
            return reply(200,R"({"user_code":"BCDF-GHJK","device_code":"test_device","interval":5,"expires_in":600})");
        }
        if(req.address==root+"oauth/token"){
            REQUIRE(req.form.contains("device_code=test_device")&&req.bearer.isEmpty());
            if(!polls++)return reply(400,R"({"error":"authorization_pending"})");
            if(polls==2)return reply(400,R"({"error":"slow_down"})");
            return reply(200,R"({"access_token":"sample","expires_in":30})");
        }
        if(req.address=="https://storage.example.supabase.co/item"){
            REQUIRE(req.bearer.isEmpty());++loads;
            return reply(200,"{}");
        }
        REQUIRE(req.bearer=="sample"&&firstParty(req.address));
        if(req.address==root+"user")return reply(200,R"({"username":"player"})");
        if(req.address==root+"tones/123?architecture=1")
            return reply(200,R"({"id":123,"title":"Test","gear":"amp","format":"nam","user":{"username":"builder"},"images":[],"license":"cc-by"})");
        if(req.address.startsWith(root+"tones/")){
            if(req.address.contains("wrong"))return reply(401,"{}");
            return reply(200,R"({"data":[{"id":123,"title":"Test","gear":"amp","format":"nam","user":{"username":"builder"},"images":[],"license":"cc-by"}],"total_pages":2})");
        }
        if(req.address.startsWith(root+"models?")){
            ++lookups;
            if(req.address.contains("tone_id=321&")){
                if(req.address.contains("architecture=1&"))return reply(200,R"({"data":[]})");
                return reply(200,R"({"data":[{"tone_id":321,"model_url":"https://www.tone3000.com/api/v1/models/1","name":"A2 only"}]})");
            }
            if(req.address.contains("tone_id=322&"))return reply(200,R"({"data":[]})");
            if(req.address.contains("tone_id=323&"))return reply(403,"{}");
            if(req.address.contains("tone_id=324&"))return reply(200,R"({"data":[{"tone_id":324,"model_url":"https://invalid.example/a"}]})");
            if(req.address.contains("tone_id=325&"))return reply(200,R"({"error":true})");
        }
        if(req.address.startsWith(root+"models?"))return reply(200,R"({"data":[{"tone_id":123,"model_url":"https://www.tone3000.com/api/v1/models/1","name":"Fixture","size":"lite"},{"tone_id":123,"model_url":"https://www.tone3000.com@invalid.example/api/v1/models/2"}]})");
        REQUIRE(req.address==root+"models/1");
        return {302,{},"https://storage.example.supabase.co/item"};
    };
    Client client(fixture,[&]{return now;});
    REQUIRE(!trustedResource("http://www.tone3000.com/file")&&!trustedResource("https://www.tone3000.com.invalid/file"));
    REQUIRE(!trustedResource("https://www.tone3000.com@127.0.0.1/")&&!trustedResource("https://127.0.0.1/private"));
    REQUIRE(client.perform({Login,"t3k_cs_test"}).error.isNotEmpty()&&calls==0);
    REQUIRE(client.perform({Login,"public-123"}).code=="BCDF-GHJK");
    REQUIRE(client.perform({Poll}).seconds==5&&polls==0);
    now=5;REQUIRE(client.perform({Poll}).seconds==5);
    now=10;REQUIRE(client.perform({Poll}).seconds==10);
    now=15;REQUIRE(client.perform({Poll}).seconds==5&&polls==2);
    now=20;auto list=client.perform({Poll});
    REQUIRE(list.connected&&list.code.isEmpty()&&list.user=="player"&&list.packs.size()==1);
    REQUIRE(list.packs[0].creator=="builder"&&list.pages==2&&list.packs[0].license=="cc-by");
    for(int i=1;i<=5;++i)REQUIRE(client.perform({List,{},i}).packs.size()==1);
    auto pinned=client.perform({Pinned,{},0,1,123});
    REQUIRE(pinned.packs.size()==1&&pinned.packs[0].id==123&&loads==0);
    REQUIRE(!client.perform({Pinned,{},0,1,999}).error.isEmpty()&&loads==0);
    auto models=client.perform({Variants,{},0,1,123});
    REQUIRE(models.models.size()==1&&models.models[0].address.isEmpty()&&loads==0);
    auto file=client.perform({Download});
    REQUIRE(file.modelName=="Fixture"&&file.file.getSize()==2&&loads==1);
    lookups=0;
    auto fallback=client.perform({Variants,{},0,1,321,1,0,true});
    REQUIRE(fallback.architecture==2&&fallback.models.size()==1&&fallback.error.isEmpty()&&loads==1&&lookups==2);
    auto manual=client.perform({Variants,{},0,1,321,1});
    REQUIRE(manual.models.empty()&&manual.error.contains("Try A2")&&lookups==3);
    REQUIRE(client.perform({Download}).file.isEmpty());
    auto empty=client.perform({Variants,{},0,1,322,2,0,true});
    REQUIRE(empty.error.contains("A1 or A2")&&lookups==5);
    for(int id:{323,324,325}){
        int before=lookups;
        auto failed=client.perform({Variants,{},0,1,id,1,0,true});
        REQUIRE(failed.connected&&failed.error.isNotEmpty()&&failed.models.empty()&&lookups==before+1);
        REQUIRE(client.perform({Download}).file.isEmpty()&&loads==1);
    }
    auto gone=client.perform({List,"wrong"});
    REQUIRE(!gone.connected&&gone.error.isNotEmpty());
    client.perform({Login,"public-123"});now+=601;
    REQUIRE(client.perform({Poll}).error.isNotEmpty());
    client.perform({Logout});REQUIRE(client.perform({Download}).file.isEmpty());
    std::cout<<"Device flow, backoff, expiry, tabs, origin checks, user-selected downloads and credential isolation OK\n";
}
