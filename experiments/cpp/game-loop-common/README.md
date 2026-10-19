# Game Loop 비교 UI

여섯 Windows 실험이 공유하는 ImGui 테마, 설명 팝업, 원본 코드 비교와 Win32/DX11 호스트다. 저장소 내부 공통 기반이며 바이너리 SDK는 아니다.

## 연결과 수명

C++20 프로젝트에서 Microsoft.Cpp.targets 앞에 LabUi.props를 import하고 .filters에 LabUi.filters를 import한다. ImGui 컴파일 항목을 중복 등록하지 않는다. 저장소의 dx11-wboit-benchmark/ThirdParty/imgui 1.91.8, Windows SDK와 v145를 사용한다.

~~~cpp
#include "Window.h"
#include "Ui.h"
Lab::Window window;
window.run(L"실험", [](ID3D11Device*, ID3D11DeviceContext*) {
    Lab::Ui::begin("실험", "비교 조건");
    Lab::Ui::help("설명", "원리", "자세한 설명");
    Lab::Ui::end();
});
~~~

Window는 HWND와 D3D11 자원을 소유하고 종료 때 회수한다. 콜백은 매 프레임 메인 스레드에서 호출되며 device/context는 빌려 쓴다. 참조하는 앱 상태는 run 동안 살아 있어야 한다. GPU 자원을 보관하는 앱은 자신의 참조와 정리 범위를 관리한다. LifecycleLab은 기존 호스트를 유지하고 테마/코드 UI만 공유한다.

code-map.json의 title/file/start/end/focus가 원본 함수 추출 범위를 정한다. start는 원본 한 줄에서만 발견돼야 하고 end 경계는 포함하지 않는다. Embed-Code.ps1이 build/code_catalog.h에 코드와 첫 줄 번호를 넣는다. Ui::code_compare(code_catalog)는 함수 선택, 복사와 동기 스크롤을 제공한다.

## 색과 가독성

| 역할 | 색 |
|---|---|
| 배경 / 패널 | #181A1F / #22252B |
| 본문 / 보조 | #E6E8EB / #A8ADB7 |
| 선택 / 활성 | #69C5B5 |
| 차이 / 핵심 코드 | #E3B35A |
| 삭제 / 오류 | #D77A82 |

패널 배경에 대한 전경 대비는 본문 12.51:1, 보조 6.82:1, 청록 7.50:1, 호박 7.94:1, 빨강 5.12:1이다. 상태에는 글자나 도형을 함께 사용한다. 이 계산은 앱 전체 접근성 인증을 뜻하지 않는다. [색 사용](https://www.w3.org/WAI/WCAG22/Understanding/use-of-color.html)과 [텍스트 대비](https://www.w3.org/WAI/WCAG22/Understanding/contrast-minimum.html) 기준을 참고했다.

UI는 Windows 맑은 고딕, 코드는 설치된 Consolas를 사용한다. Consolas가 없으면 UI 글꼴을 쓴다. 폰트는 배포하지 않는다. 가로/세로 스크롤을 지원하고 팝업 크기를 뷰포트 안으로 제한한다. 단일 ImGui 컨텍스트를 전제로 하며 범용 플러그인 ABI는 없다.

각 앱 Package.ps1은 Stage-Ui.ps1로 소스 사본과 라이선스를 넣는다. Source는 코드 확인용이며 독립 빌드에 필요한 전체 ImGui 배포본은 원본 저장소에 있다.

## 통합 실행 묶음 1.0.0

각 앱의 Package.ps1과 Verify-Package.ps1을 통과한 뒤 이 폴더의 Package-Suite.ps1을 실행한다. dist/GameLoopLabs-v1.0.0-win64.zip에 여섯 앱을 각각 넣는다. 압축을 풀고 START.cmd에서 번호를 선택하거나 각 폴더의 실행 파일을 직접 연다. 기존 버전을 덮어쓰지 않으며 업데이트는 새 폴더에서 실행한다.

실제 확인 범위는 [검증 기록](VALIDATION.md)에 있다.
