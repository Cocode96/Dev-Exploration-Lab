"""Install immutable release files and merge official user hooks; never grant hook trust."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import sys
from datetime import datetime, timezone
from context_store import VERSION, default_home

FILES=['context_store.py','dashboard.py','index.html','VERSION','README.md','Open-Dashboard.ps1']


def install(home, codex_home, python=sys.executable):
    home=Path(home).resolve();codex_home=Path(codex_home).resolve()
    source=Path(__file__).parent
    target=home/'releases'/VERSION
    target.mkdir(parents=True,exist_ok=True)
    # Existing release files are immutable. A changed release requires a new version.
    for name in FILES:
        dest=target/name
        if dest.exists() and dest.read_bytes()!=(source/name).read_bytes():
            raise ValueError(f'Release differs: {name}. Use a new version or another installation folder.')
    for name in FILES: shutil.copyfile(source/name,target/name)
    def ps(text): return "'"+str(text).replace("'","''")+"'"
    wrapper=target/'hook.ps1'
    wrapper_text=("$ErrorActionPreference = 'Stop'\n"
                  "$OutputEncoding = [System.Text.UTF8Encoding]::new()\n"
                  "[Console]::InputEncoding = [System.Text.UTF8Encoding]::new()\n"
                  "[Console]::OutputEncoding = [System.Text.UTF8Encoding]::new()\n"
                  f"[Console]::In.ReadToEnd() | & {ps(python)} -X utf8 {ps(target/'context_store.py')} --home {ps(home)} hook\n")
    if wrapper.exists() and wrapper.read_text(encoding='utf-8-sig')!=wrapper_text:
        raise ValueError('Existing hook wrapper differs')
    wrapper.write_text(wrapper_text,encoding='utf-8-sig')
    command=f'powershell.exe -NoLogo -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "{wrapper}"'
    hooks_file=codex_home/'hooks.json'
    original=hooks_file.read_bytes() if hooks_file.exists() else None
    config=json.loads(original.decode('utf-8-sig')) if original else {'hooks':{}}
    hooks=config.setdefault('hooks',{})
    install_file=home/'installation.json'
    old=json.loads(install_file.read_text(encoding='utf-8')) if install_file.exists() else {}
    for event in ('SessionStart','UserPromptSubmit'):
        groups=hooks.setdefault(event,[])
        for group in groups:
            group['hooks']=[h for h in group.get('hooks',[]) if h.get('command') not in {command,old.get('command')}]
        hooks[event]=[g for g in groups if g.get('hooks')]
        hooks[event].append({'hooks':[{'type':'command','command':command,'timeout':5,
                                      'statusMessage':'작업 기억 확인','additionalContextLimit':2200}]})
    codex_home.mkdir(parents=True,exist_ok=True)
    rendered=(json.dumps(config,ensure_ascii=False,indent=2)+'\n').encode('utf-8')
    if original!=rendered:
        backup=None
        if original:
            backup=home/'backups'/('hooks-'+datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%f')+'.json')
            backup.parent.mkdir(parents=True,exist_ok=True);backup.write_bytes(original)
        # Do not overwrite changes made by another client while installing.
        if (hooks_file.read_bytes() if hooks_file.exists() else None)!=original:
            raise ValueError('Hook configuration changed concurrently')
        temp=hooks_file.with_name('hooks.personal-work-context.tmp')
        temp.write_bytes(rendered);temp.replace(hooks_file)
    result={'version':VERSION,'home':str(home),'release':str(target),'python':str(Path(python).resolve()),
            'hooks_file':str(hooks_file),'command':command,'trust':'requires Codex review; installer does not grant trust',
            'hashes':{n:hashlib.sha256((target/n).read_bytes()).hexdigest() for n in FILES}}
    install_file.write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--home',default=str(default_home()));p.add_argument('--codex-home',default=str(Path.home()/'.codex'))
    a=p.parse_args();print(json.dumps(install(a.home,a.codex_home),ensure_ascii=False,indent=2))
