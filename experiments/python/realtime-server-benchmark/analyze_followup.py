import json
import statistics
from pathlib import Path

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

from analyze import COLORS, configure_korean_font


def main():
    configure_korean_font()
    root=Path('reports/reference/2026-11-20/followup-256')
    rows=[json.loads(p.read_text()) for p in sorted(root.glob('*/result.json'))]
    assert len(rows)==6
    metrics=('rtt_ms_p95','tick_lag_ms_p95','snapshot_delivery_ms_p95','schedule_lag_ms_p95',
             'server_cpu_pct_one_core_mean','generator_cpu_pct_one_core_mean','server_rss_mb_max')
    summary={}
    for variant in COLORS:
        subset=[r for r in rows if r['variant']==variant]
        assert len(subset)==3
        summary[variant]={m:{'median':statistics.median(r[m] for r in subset),
                            'min':min(r[m] for r in subset),'max':max(r[m] for r in subset)} for m in metrics}
        summary[variant]['generator_flags']=sum(r['generator_suspect'] for r in subset)
    (root/'summary.json').write_text(json.dumps(summary,indent=2))
    fig,axes=plt.subplots(1,3,figsize=(13,4.7))
    for ax,metric,title in zip(axes,metrics[:3],('입력 응답 지연 p95','서버 틱 시작 지연 p95','틱 실행부터 상태 수신까지 p95')):
        for x,variant in enumerate(COLORS):
            s=summary[variant][metric]
            ax.bar(x,s['median'],width=.5,color=COLORS[variant])
            ax.errorbar(x,s['median'],yerr=[[s['median']-s['min']],[s['max']-s['median']]],color='black',capsize=5)
            ax.text(x,s['max']+.4,f"{s['median']:.2f}",ha='center')
        ax.set_xticks([0,1],['FastAPI','ASP.NET Core'])
        ax.set_ylabel('지연 시간 (ms)'); ax.set_title(title); ax.grid(axis='y',alpha=.2); ax.set_axisbelow(True)
        ax.set_ylim(0,max(summary[v][metric]['max'] for v in COLORS)*1.2+1)
    axes[0].axhline(10,color='#555',linestyle='--',label='입력 응답 기준: 10ms')
    axes[0].legend(fontsize=8)
    fig.suptitle('추가 확인: 전체 256명, 8인 방, 인당 입력 초당 10회, 상태 전송 초당 10회',fontsize=16,fontweight='bold')
    fig.text(.5,.01,'실행 순서를 바꾼 추가 3쌍의 중앙값과 최솟값~최댓값. 본 측정 120회와 별도로 표시합니다.',ha='center',fontsize=9)
    fig.tight_layout(rect=(0,.04,1,.93))
    fig.savefig(root/'followup.png',dpi=160); fig.savefig(root/'followup.svg')
    print(json.dumps(summary,indent=2))


if __name__=='__main__':
    main()
