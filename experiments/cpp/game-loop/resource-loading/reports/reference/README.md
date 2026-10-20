# 측정 기록

2026-10-19, Windows 11 Pro 10.0.26200, Core Ultra 9 275HX, MSVC v145 x64 Release. 설치 GPU는 NVIDIA RTX 5060 Laptop GPU와 Intel Graphics이며 리소스 실험은 기본 하드웨어 D3D11 장치를 사용했다. 선택한 어댑터 모델별 비교는 수행하지 않았다.

summary.csv는 실제 실행의 원시 결과다. 테스트 조건과 단위는 상위 README를 따른다. 백그라운드 프로그램, CPU 주파수와 OS 스케줄을 고정하지 않은 한 PC 결과다.

24개/1024크기, background=0: 최대 step CPU 비용의 3회 범위 155.592..158.976 ms.

24개/1024크기, background=1: 최대 step CPU 비용의 3회 범위 5.941..6.989 ms.

24행 모두 gpu_valid=1, warp=0. 파일 생성은 측정 전이며 따뜻한 캐시 조건이다. 각 실행에서 첫 GPU 텍스처 전체를 readback 대조했다. 생성한 대용량 fixture는 reports/local에만 보존하고 패키지/소스에 포함하지 않는다.
