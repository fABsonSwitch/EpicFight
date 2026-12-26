#!/usr/bin/env python3
"""Prepare a local diagnostic or experimental combat candidate from an authorized reference JAR."""
import argparse
import json
import pathlib
import shutil
import tempfile
import convert

MOD = "fABs Epic Fight"


def validate_mod(mod):
    mod=mod.resolve(strict=True)
    manifest=json.loads((mod/'manifest.json').read_text(encoding='utf-8-sig'))
    if manifest.get('name')!=MOD or manifest.get('type')!='native':
        raise ValueError('not the fABs Epic Fight native artifact')
    entry=manifest.get('entry','')
    if not isinstance(entry,str) or not entry.lower().endswith('.dll') or pathlib.PureWindowsPath(entry).name!=entry or pathlib.Path(entry).name!=entry:
        raise ValueError('invalid native entry')
    dll=mod/entry
    if not dll.is_file() or dll.is_symlink():
        raise ValueError('missing native DLL')
    if (mod/'resources').exists():
        raise ValueError('use a clean CI artifact without local resources')
    if any(p.is_symlink() for p in mod.rglob('*')):
        raise ValueError('artifact must not contain symlinks')
    return mod

def prepare(jar,mod,out,*,experimental_host_sword=False):
    mod=validate_mod(mod)
    out=out.resolve()
    if out.exists() or out.is_relative_to(mod) or mod.is_relative_to(out):
        raise ValueError('choose a new output folder outside the input artifact')
    out.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='.epicfight-local-',dir=out.parent) as work:
        work=pathlib.Path(work)
        converted=work/'converted'
        convert.convert(jar,converted)
        staged=work/'mod'
        shutil.copytree(mod,staged)
        resources=staged/'resources'
        resources.mkdir()
        for name in ('animations.efac','armatures.efrg','upstream-notices.json'):
            shutil.copy2(converted/name,resources/name)
        if experimental_host_sword:
            (resources/'experimental-host-sword.flag').write_text('Explicitly opted into experimental native host sword testing.\n',encoding='utf-8')
            status=(
                'EXPERIMENTAL COMBAT CANDIDATE. Live gameplay unverified.\n'
                'Disposable test worlds only. Not full Epic Fight parity.\n'
                'Expected scope: three sword clips and targeted grounded sword contact.\n'
                'Remove resources/experimental-host-sword.flag and restart to restore vanilla damage.\n'
                'The native DLL must be from a successful host-combat build; this script cannot verify hook support.\n'
                'Locally generated original assets: do not redistribute outside permission scope.\n')
        else:
            (resources/'mob-calibration.flag').write_text('Read-only mob calibration enabled for this test kit.\n',encoding='utf-8')
            status=(
                'LOCAL DIAGNOSTIC ONLY. Not a playable Epic Fight release.\n'
                'Original source animation caches generated locally. Do not redistribute outside permission scope.\n'
                'Expected: original pose sampling and native diagnostics. Vanilla damage unchanged.\n')
        (staged/'STATUS.txt').write_text(status,encoding='utf-8')
        if out.exists():
            raise FileExistsError(out)
        staged.rename(out)
    return out

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('jar',type=pathlib.Path)
    p.add_argument('native_artifact',type=pathlib.Path)
    p.add_argument('output',type=pathlib.Path)
    p.add_argument('--experimental-host-sword',action='store_true',help='Opt into experimental targeted sword damage; disposable worlds only')
    args=p.parse_args()
    print(prepare(args.jar,args.native_artifact,args.output,experimental_host_sword=args.experimental_host_sword))
