#include "NeuralPolicy.h"
#include <algorithm>
#include <cmath>
#include <limits>

using namespace ArenaLab;
namespace {
Arena arenas[2];
QTable unused;
void output(int index,float* observation,int* mask){
    auto x=NeuralPolicy::observe(arenas[index]);copy(x.begin(),x.end(),observation);
    auto legal=arenas[index].legal();for(int i=0;i<ActionCount;++i)mask[i]=legal[i]?1:0;
}
void player_output(const Arena& a,float* x){
    auto base=NeuralPolicy::observe(a);copy(base.begin(),base.end(),x);
    fill(x+16,x+20,0.f);x[21]=0;
    float nearest=numeric_limits<float>::max();
    for(const auto& b:a.bullets)if(b.enemy){
        Vec delta=b.position-a.player.position;float distance=length(delta);
        if(distance<nearest){nearest=distance;x[16]=delta.x/920;x[17]=delta.y/640;x[18]=b.velocity.x/620;x[19]=b.velocity.y/620;x[21]=1;}
    }
    float cover=1100;for(Vec pillar:a.pillars)cover=min(cover,length(pillar-a.player.position));x[22]=cover/1100;
    for(int i=0;i<5;++i)x[24+i]=static_cast<int>(a.phase)==i?1.f:0.f;
    x[29]=a.lockedAim.x;x[30]=a.lockedAim.y;x[31]=max(0.f,a.phase_remaining());
}
Input player_input(const Arena& a,int action){
    // 9 movement directions, optionally dodge. Aim/fire are automatic at human speed.
    static const array<Vec,9> moves{{{0,0},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}}};
    Input input;input.move=moves[action%9];input.aim=a.boss.position;input.fire=true;input.dodge=action>=9;return input;
}
}
extern "C" {
__declspec(dllexport) int arena_version(){return 1;}
__declspec(dllexport) int arena_league_version(){return 1;}
__declspec(dllexport) int arena_player_observe(int index,float* observation){
    if(index<0||index>1||!observation)return -1;player_output(arenas[index],observation);return 0;
}
// At most six 60Hz ticks. Return early at a boss decision so its FSM contract stays intact.
// playerAction=-1 selects the original rule bot. Existing arena_step remains unchanged.
__declspec(dllexport) int arena_league_step(int index,int bossAction,int playerAction,float* observation,int* mask,float* playerObservation,float* result){
    if(index<0||index>1||!observation||!mask||!playerObservation||!result||bossAction<0||bossAction>=ActionCount||playerAction< -1||playerAction>=18)return -1;
    auto& a=arenas[index];if(a.done||(a.phase==Phase::Decide&&!a.legal()[bossAction]))return -2;
    float hp=a.player.hp,bhp=a.boss.hp,time=a.elapsed;
    for(int i=0;i<6;++i){a.tick(unused,playerAction<0?a.botInput():player_input(a,playerAction),false,bossAction);if(a.done||a.phase==Phase::Decide)break;}
    float seconds=a.elapsed-time;
    result[0]=(hp-a.player.hp)*.12f-(bhp-a.boss.hp)*.1f-seconds*.008f;
    if(a.done)result[0]+=a.player.hp<=0?20.f:a.boss.hp<=0?-20.f:0.f;
    result[1]=a.done?1.f:0.f;result[2]=seconds;result[3]=a.player.hp<=0?1.f:0.f;
    result[4]=a.boss.hp<=0?1.f:0.f;result[5]=a.phase==Phase::Decide?1.f:0.f;
    output(index,observation,mask);player_output(a,playerObservation);return 0;
}
__declspec(dllexport) int arena_set_bot(int index,int bot){
    if(index<0||index>1||bot<0||bot>=Arena::BotCount)return -1;
    arenas[index].bot=static_cast<Arena::Bot>(bot);return 0;
}
__declspec(dllexport) int arena_baseline(int index){return index>=0&&index<2?arenas[index].baselineAction():-1;}
__declspec(dllexport) int arena_stats(int index,float* output){
    if(index<0||index>1||!output)return -1;
    const auto& s=arenas[index].stats;output[0]=s.dealt;output[1]=s.taken;output[2]=float(s.attempts);output[3]=float(s.hits);
    for(int i=0;i<ActionCount;++i)output[4+i]=float(s.choices[i]);return 0;
}
__declspec(dllexport) int arena_reset(int index,unsigned seed,float* observation,int* mask){
    if(index<0||index>1||!observation||!mask)return -1;
    arenas[index].reseed(seed);output(index,observation,mask);return 0;
}
// 한 step은 한 프레임이 아니라 FSM 행동이 끝날 때까지 진행한다.
__declspec(dllexport) int arena_step(int index,int action,float* observation,int* mask,float* result){
    if(index<0||index>1||!observation||!mask||!result||action<0||action>=ActionCount)return -1;
    auto& a=arenas[index];if(a.done||!a.legal()[action])return -2;
    float hp=a.player.hp,bhp=a.boss.hp,time=a.elapsed;
    do{a.tick(unused,a.botInput(),false,action);}while(!a.done&&a.phase!=Phase::Decide);
    float seconds=a.elapsed-time;
    result[0]=(hp-a.player.hp)*.12f-(bhp-a.boss.hp)*.1f-seconds*.008f;
    if(a.done)result[0]+=a.player.hp<=0?20.f:a.boss.hp<=0?-20.f:0.f;
    result[1]=a.done?1.f:0.f;result[2]=seconds;result[3]=a.player.hp<=0?1.f:0.f;
    result[4]=a.boss.hp<=0?1.f:0.f;result[5]=a.state();
    output(index,observation,mask);return 0;
}
__declspec(dllexport) int policy_forward(const char* path,const float* observation,float* values){
    if(!path||!observation||!values)return -1;NeuralPolicy policy;if(!policy.load(path))return -2;
    NeuralPolicy::Observation x;copy_n(observation,x.size(),x.begin());auto out=policy.forward(x);copy(out.begin(),out.end(),values);return 0;
}
}
