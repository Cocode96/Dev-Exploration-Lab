#include "MainApp.h"
#include "Experiment.h"
#include "define_version.h"
#include "Window.h"
#include "Ui.h"
#include "code_catalog.h"
#include <algorithm>
#include <cmath>
namespace UpdateOrder
{
using namespace ImGui;
using namespace std;
void MainApp::reset()
{
    m_simulation=Simulation(m_orders[m_order_index],m_motion);
    m_reference=Simulation({Simulation::Stage::player,Simulation::Stage::animation,Simulation::Stage::weapon,Simulation::Stage::camera},m_motion);
    m_paused=true;m_budget=0;
}
void MainApp::advance_frame()
{
    if(m_simulation.frame()>=m_fps)return;
    m_simulation.advance(1.0/m_fps);m_reference.advance(1.0/m_fps);
    if(m_simulation.frame()==m_fps)m_paused=true;
}
void MainApp::draw()
{
    Lab::Ui::begin("갱신 순서 비교 실험실","같은 프레임의 기준 순서 PAWC와 선택 순서를 비교합니다. 위치 오차와 데이터가 만들어진 프레임을 함께 봅니다.");
    if(BeginTabBar("보기"))
    {
        if(BeginTabItem("실행 비교"))
        {
            if(Button("다음 프레임 [Right]")||(!Lab::Ui::modal_open()&&Shortcut(ImGuiKey_RightArrow))){m_paused=true;advance_frame();}
            SameLine();
            if(Button(m_paused?"재생 [Space]":"일시정지 [Space]")||(!Lab::Ui::modal_open()&&Shortcut(ImGuiKey_Space))){if(m_simulation.frame()==m_fps)reset();m_paused=!m_paused;m_budget=0;}
            SameLine();if(Button("끝까지 계산"))while(m_simulation.frame()<m_fps)advance_frame();
            SameLine();if(Button("초기화"))reset();
            SameLine();
            if(Lab::Ui::help("설명","데이터 의존 순서",
                "P는 플레이어 월드 위치, A는 로컬 애니메이션 소켓, W는 무기 부착, C는 카메라 위치입니다.\n\n이 실험의 의존 관계는 P -> W, A -> W, P -> C입니다. A는 P를 읽지 않으므로 PAWC, PACW, PCAW, APWC, APCW가 모두 유효합니다.\n\nAWCP에서는 무기와 카메라가 함께 이전 플레이어 위치를 사용합니다. 화면 좌표 W-C에서는 두 오류가 상쇄되어 무기 화면 오차가 0이지만 월드 위치는 틀립니다. 그래서 입력 프레임 번호를 같이 비교합니다.\n\n빈 도형은 현재 프레임의 기준 상태, 채운 도형은 선택 순서의 결과입니다. 원은 플레이어, 사각형은 무기, 십자는 카메라입니다.\n\n0.25배속은 관찰용입니다. 입력 dt는 명목 FPS의 역수이며 실제 입력 지연이나 CPU/GPU 성능은 측정하지 않습니다."))m_paused=true;
            SetNextItemWidth(170);
            if(BeginCombo("선택 순서",Simulation::name(m_orders[m_order_index]).c_str()))
            {
                for(size_t i=0;i<m_orders.size();++i)if(Selectable(Simulation::name(m_orders[i]).c_str(),i==m_order_index)){m_order_index=i;reset();}
                EndCombo();
            }
            SameLine();for(const int fps:{30,60,144}){SameLine();if(RadioButton((to_string(fps)+" FPS").c_str(),m_fps==fps)){m_fps=fps;reset();}}
            bool reverse=m_motion==Simulation::Motion::reverse;SameLine();
            if(Checkbox("0.5초에 방향 전환",&reverse)){m_motion=reverse?Simulation::Motion::reverse:Simulation::Motion::steady;reset();}
            if(!m_paused&&!Lab::Ui::modal_open()){m_budget+=GetIO().DeltaTime*.25;while(!m_paused&&m_budget>=1.0/m_fps){m_budget-=1.0/m_fps;advance_frame();}}
            Text("현재 프레임 %d / %d  |  입력 시간 %.3f초  |  P 이동 / A 포즈 / W 무기 / C 카메라",m_simulation.frame(),m_fps,m_simulation.elapsed());
            const bool valid=Simulation::respects_dependencies(m_orders[m_order_index]);
            TextColored(valid?Lab::Ui::accent:Lab::Ui::difference,"%s",valid?"의존 관계 충족: 모든 소비자가 현재 프레임의 값을 읽습니다.":"의존 관계 위반: 일부 소비자가 이전 프레임의 값을 읽습니다.");
            if(BeginTable("지표",3,ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingStretchSame))
            {
                TableSetupColumn("동일 시점의 비교 항목");TableSetupColumn("기준 순서 PAWC");TableSetupColumn(Simulation::name(m_orders[m_order_index]).c_str());TableHeadersRow();
                const char* rows[]{"무기 월드 위치 오차","카메라 월드 위치 오차","무기 화면 위치 오차","플레이어 화면 위치 오차","무기가 읽은 이동 / 현재 프레임","무기가 읽은 포즈 / 현재 프레임","카메라가 읽은 이동 / 현재 프레임"};
                for(int r=0;r<7;++r)
                {
                    TableNextRow();TableNextColumn();TextUnformatted(rows[r]);
                    for(const auto* sim:{&m_reference,&m_simulation})
                    {
                        TableNextColumn();const auto e=sim->errors();const auto& s=sim->current();
                        if(r<4){const double values[]{e.weapon_world,e.camera_world,e.weapon_screen,e.player_screen};if(abs(values[r])>1e-8)TableSetBgColor(ImGuiTableBgTarget_CellBg,Lab::Ui::amber_fill);Text("%.6f",values[r]);}
                        else{const int values[]{s.weapon_player_frame,s.weapon_animation_frame,s.camera_player_frame};if(values[r-4]!=sim->frame())TableSetBgColor(ImGuiTableBgTarget_CellBg,Lab::Ui::amber_fill);Text("%d / %d",values[r-4],sim->frame());}
                    }
                }
                EndTable();
            }
            const auto errors=m_simulation.errors();
            if(errors.weapon_world>1e-8&&errors.weapon_screen<1e-8)TextColored(Lab::Ui::difference,"관찰: 무기 화면 오차는 0이지만 월드 위치는 다릅니다. 두 지연이 화면에서 상쇄됐습니다.");
            else TextWrapped("강조된 셀은 기준과 다른 값입니다. 위치 오차 단위는 월드 단위이며, 입력 프레임 번호가 현재와 같은지도 확인하세요.");
            if(BeginTable("장면",2,ImGuiTableFlags_SizingStretchSame))
            {
                for(int panel=0;panel<2;++panel)
                {
                    TableNextColumn();TextUnformatted(panel?"화면 좌표 = 월드 - 카메라":"월드 좌표");const ImVec2 p=GetCursorScreenPos();const float width=GetContentRegionAvail().x;
                    InvisibleButton(panel?"화면":"월드",ImVec2(width,210));auto* d=GetWindowDrawList();d->AddRectFilled(p,ImVec2(p.x+width,p.y+210),Lab::Ui::panel,4);
                    const auto map=[&](Simulation::Vec2 v){return ImVec2(p.x+(panel?.5f:.24f)*width+static_cast<float>(v.x)*width/450,p.y+112-static_cast<float>(v.y)*1.4f);};
                    for(float y=30;y<200;y+=30)d->AddLine(ImVec2(p.x+10,p.y+y),ImVec2(p.x+width-10,p.y+y),Lab::Ui::grid);
                    for(int pass=0;pass<2;++pass)
                    {
                        const auto& s=pass?m_simulation.current():m_reference.current();const auto offset=panel?s.camera:Simulation::Vec2{};
                        const auto player=map(s.player-offset),weapon=map(s.weapon-offset),camera=map(s.camera-offset);
                        const ImU32 color=GetColorU32(pass?Lab::Ui::accent:Lab::Ui::text);
                        d->AddLine(player,weapon,color,pass?2.f:1.f);
                        if(pass){d->AddCircleFilled(player,5,color);d->AddRectFilled(ImVec2(weapon.x-5,weapon.y-5),ImVec2(weapon.x+5,weapon.y+5),GetColorU32(Lab::Ui::difference));}
                        else{d->AddCircle(player,9,color,0,2);d->AddRect(ImVec2(weapon.x-9,weapon.y-9),ImVec2(weapon.x+9,weapon.y+9),color);}
                        d->AddLine(ImVec2(camera.x-8,camera.y),ImVec2(camera.x+8,camera.y),color,2);
                        d->AddLine(ImVec2(camera.x,camera.y-8),ImVec2(camera.x,camera.y+8),color,2);
                    }
                }
                EndTable();
            }
            TextUnformatted("빈 도형: 기준 / 채운 도형: 선택 순서  |  원: 플레이어 / 사각형: 무기 / 십자: 카메라");
            EndTabItem();
        }
        if(BeginTabItem("핵심 코드 비교")){m_paused=true;Lab::Ui::code_compare(code_catalog);EndTabItem();}
        EndTabBar();
    }
    Lab::Ui::end();
}
int MainApp::run()
{
    m_orders=Experiment::orders();
    for(size_t i=0;i<m_orders.size();++i)if(Simulation::name(m_orders[i])=="AWCP")m_order_index=i;
    reset();Lab::Window window;
    return window.run(L"갱신 순서 실험실 " UPDATE_ORDER_VERSION_WIDE,[this](ID3D11Device*,ID3D11DeviceContext*){draw();});
}
}
