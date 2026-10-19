#include "MainApp.h"
#include "Experiment.h"
#include "define_experiment.h"
#include "define_version.h"
#include "Window.h"
#include "Ui.h"
#include "code_catalog.h"
#include <algorithm>
#include <cstdio>
namespace Timestep
{
using namespace ImGui;
using namespace std;
void MainApp::reset()
{
    m_simulations={Simulation(Simulation::Mode::variable),Simulation(Simulation::Mode::fixed),Simulation(Simulation::Mode::interpolated)};
    m_frames=Experiment::schedule(m_fps,m_stall); m_frame=0; m_budget=0; m_paused=true; m_steps_this_frame.fill(0);
}
void MainApp::advance_frame()
{
    if(m_frame>=m_frames.size())return;
    for(size_t i=0;i<3;++i){const int before=m_simulations[i].steps();m_simulations[i].advance(m_frames[m_frame]);m_steps_this_frame[i]=m_simulations[i].steps()-before;}
    ++m_frame; if(m_frame==m_frames.size())m_paused=true;
}
void MainApp::draw()
{
    Lab::Ui::begin("시간 간격 비교 실험실","같은 시간표를 가변 dt, 고정 120 Hz, 고정 갱신 + 렌더 보간으로 처리합니다.");
    if(BeginTabBar("보기"))
    {
        if(BeginTabItem("실행 비교"))
        {
            if(Button("다음 프레임 [Right]")||(!Lab::Ui::modal_open()&&Shortcut(ImGuiKey_RightArrow))){m_paused=true;advance_frame();}
            SameLine();
            if(Button(m_paused?"재생 [Space]":"일시정지 [Space]")||(!Lab::Ui::modal_open()&&Shortcut(ImGuiKey_Space))){if(m_frame==m_frames.size())reset();m_paused=!m_paused;m_budget=0;}
            SameLine();if(Button("끝까지 계산")){while(m_frame<m_frames.size())advance_frame();}
            SameLine();if(Button("초기화 [R]")||(!Lab::Ui::modal_open()&&Shortcut(ImGuiKey_R)))reset();
            SameLine();
            if(Lab::Ui::help("설명","시간 간격과 보간",
                "가변 dt는 받은 프레임 시간만큼 한 번 갱신합니다. 고정 방식은 시간을 누적하고 1/120초 단위로 여러 번 갱신합니다.\n\n보간은 이전 상태와 현재 상태 사이의 표시 위치만 계산합니다. 시뮬레이션 결과는 고정 방식과 같고 초기 한 tick 이후 표시가 약 8.333ms 늦습니다.\n\n100ms 공백은 화면 자체의 멈춤을 재현합니다. 보간이 그 공백을 없애지는 않습니다. 재생은 관찰을 위해 0.25배속이며 계산 dt는 바꾸지 않습니다.\n\n가속도 오차는 semi-implicit Euler 적분과 해석해의 차이입니다. 고정 갱신이 항상 더 정확하지는 않습니다. 벽 판정은 프레임 끝의 겹침만 검사하며 고속에서는 고정 갱신도 충돌을 놓칠 수 있습니다."))m_paused=true;
            TextUnformatted("입력 시간표");SameLine();
            for(const int fps:{30,60,144}){SameLine();if(RadioButton((to_string(fps)+" FPS").c_str(),m_fps==fps)){m_fps=fps;reset();}}
            SameLine();if(Checkbox("0.4초에 100ms 공백",&m_stall))reset();
            if(!m_paused&&!Lab::Ui::modal_open())
            {
                m_budget+=GetIO().DeltaTime*.25;
                while(!m_paused&&m_frame<m_frames.size()&&m_budget+epsilon>=m_frames[m_frame])
                {m_budget-=m_frames[m_frame];advance_frame();}
            }
            Text("입력 프레임 %zu / %zu  |  경과 %.3f초  |  이번 입력 dt %.3fms  |  0.25배속",
                m_frame,m_frames.size(),m_simulations[0].elapsed(),m_frame?m_frames[m_frame-1]*1000:0);
            const char* names[]{"가변 dt","고정 120 Hz","고정 + 렌더 보간"};
            if(BeginTable("지표",4,ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingStretchSame))
            {
                TableSetupColumn("동일 시점의 비교 항목");for(auto name:names)TableSetupColumn(name);TableHeadersRow();
                const char* rows[]{"시뮬레이션 위치","화면 표시 위치","가속도 위치 오차","표시 상태 지연 (ms)","이번 프레임 / 누적 갱신","벽 충돌 결과"};
                for(int r=0;r<6;++r)
                {
                    TableNextRow();TableNextColumn();TextUnformatted(rows[r]);
                    for(size_t i=0;i<3;++i)
                    {
                        TableNextColumn();const auto& sim=m_simulations[i];const auto& s=sim.current();const auto shown=sim.displayed();
                        if(r==0)Text("%.3f",s.free_x);
                        if(r==1)Text("%.3f",shown.free_x);
                        if(r==2)Text("%.6f",s.accelerated_x-.5*acceleration*sim.elapsed()*sim.elapsed());
                        if(r==3)Text("%.3f",(sim.elapsed()-shown.free_x/speed)*1000);
                        if(r==4)Text("%d / %d회",m_steps_this_frame[i],sim.steps());
                        if(r==5)TextColored(s.missed?Lab::Ui::danger:Lab::Ui::text,"%s",s.hit?"충돌 감지":s.missed?"충돌 누락":"접근 중");
                    }
                }
                EndTable();
            }
            Spacing();TextUnformatted("동일한 위치 축 0 ~ 750  |  위: 일정 속도 이동 / 아래: 얇은 벽 통과");
            if(BeginTable("장면",3,ImGuiTableFlags_SizingStretchSame))
            {
                for(size_t i=0;i<3;++i)
                {
                    TableNextColumn();TextUnformatted(names[i]);const auto p=GetCursorScreenPos();const float width=GetContentRegionAvail().x;
                    InvisibleButton(names[i],ImVec2(width,145));auto* d=GetWindowDrawList();
                    d->AddRectFilled(p,ImVec2(p.x+width,p.y+145),Lab::Ui::panel,4);
                    const auto x=[&](double value){return p.x+12+static_cast<float>(value/750)*(width-24);};
                    for(float y:{45.f,105.f})d->AddLine(ImVec2(p.x+12,p.y+y),ImVec2(p.x+width-12,p.y+y),Lab::Ui::grid);
                    const auto shown=m_simulations[i].displayed();const float ref=x(speed*m_simulations[i].elapsed());
                    d->AddCircle(ImVec2(ref,p.y+45),7,GetColorU32(Lab::Ui::text),0,2);
                    d->AddRectFilled(ImVec2(x(wall_left)-2,p.y+87),ImVec2(x(wall_right)+2,p.y+123),GetColorU32(Lab::Ui::danger));
                    d->AddCircleFilled(ImVec2(x(shown.free_x),p.y+45),5,GetColorU32(Lab::Ui::accent));
                    d->AddCircleFilled(ImVec2(x(shown.collision_x),p.y+105),5,GetColorU32(Lab::Ui::difference));
                    d->AddText(ImVec2(p.x+10,p.y+10),GetColorU32(Lab::Ui::muted),"빈 원: 해석해 / 채운 원: 표시 위치");
                }
                EndTable();
            }
            TextWrapped("보간은 표시만 바꿉니다. 고정 갱신과 보간의 시뮬레이션 위치, 누적 갱신 수를 먼저 비교하세요.");
            TextDisabled("명목 FPS는 입력 dt 조건입니다. 실제 CPU/GPU 성능이나 입력 장치 지연을 측정한 수치가 아닙니다.");
            EndTabItem();
        }
        if(BeginTabItem("핵심 코드 비교")){m_paused=true;Lab::Ui::code_compare(code_catalog);EndTabItem();}
        EndTabBar();
    }
    Lab::Ui::end();
}
int MainApp::run()
{
    reset();Lab::Window window;
    return window.run(L"시간 간격 실험실 " TIMESTEP_VERSION_WIDE,[this](ID3D11Device*,ID3D11DeviceContext*){draw();});
}
}
