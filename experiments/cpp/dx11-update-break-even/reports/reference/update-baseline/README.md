# Update 손익분기점 기준 측정

Q005 결론에 사용한 기존 측정 자료입니다. 2026-08-24 커밋 `bbbbdb3`에 기록된 CSV를 `experiments/reports/`에서 이 실험의 기준 측정 폴더로 이동했습니다. 이 날짜는 Git 기록일이며 별도로 확인한 실행 시각은 아닙니다. 파일 내용은 변경하지 않았고, 이번 정리에서 벤치마크를 다시 실행하지 않았습니다.

- [raw_results.csv](raw_results.csv): Update 수별 반복 측정
- [summary_results.csv](summary_results.csv): 반복 측정의 중앙값
- [summary_normalized_results.csv](summary_normalized_results.csv): 같은 원본 수치에서 계산한 상대 지표. 별도 브랜치의 기존 파생 자료이며 원본 CSV는 그대로 유지
- [측정 환경, 해석과 한계](../../../../../../docs/questions/game-development/q005-update-parallel-break-even/README.md): Intel Graphics, CPU 단일/작업 스레드/DX11 Compute Shader 비교
- [빌드와 실행](../../../README.md)

이 CSV는 초기 측정 형식입니다. 이후 코드에 추가된 P95 등의 열이나 별도 브랜치의 Bone Palette 실험 결과를 포함하지 않습니다. 새 실행에서 생성되는 `reports/raw_results.csv`와 `reports/summary_results.csv`는 로컬 출력으로 유지합니다.
