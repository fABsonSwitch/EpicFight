import json
import pathlib
import tempfile
from unittest.mock import patch
import prepare_local as package

def fake_convert(jar,out):
    out.mkdir()
    for name in ('animations.efac','armatures.efrg','upstream-notices.json','rigs.json'):
        (out/name).write_bytes(b'synthetic fixture only')

with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp).resolve()
    mod=root/'ci'
    mod.mkdir()
    (mod/'manifest.json').write_text(json.dumps({'name':'fABs Epic Fight','type':'native','entry':'EpicFightLeviLamina.dll'}))
    (mod/'EpicFightLeviLamina.dll').write_bytes(b'not a real dll')
    out=root/'prepared'
    with patch.object(package.convert,'convert',fake_convert):
        assert package.prepare(root/'reference.jar',mod,out).samefile(out)
        assert sorted(p.name for p in (out/'resources').iterdir())==['animations.efac','armatures.efrg','mob-calibration.flag','upstream-notices.json']
        assert not (mod/'resources').exists()
        assert 'Not a playable' in (out/'STATUS.txt').read_text()
        combat=root/'combat'
        assert package.prepare(root/'reference.jar',mod,combat,experimental_host_sword=True).samefile(combat)
        assert sorted(p.name for p in (combat/'resources').iterdir())==['animations.efac','armatures.efrg','experimental-host-sword.flag','upstream-notices.json']
        assert 'Live gameplay unverified' in (combat/'STATUS.txt').read_text()
        assert not (mod/'resources').exists()
        try:
            package.prepare(root/'reference.jar',mod,out)
            raise AssertionError('overwriting output permitted')
        except ValueError:
            pass
    with patch.object(package.convert,'convert',side_effect=ValueError('wrong SHA')):
        try:
            package.prepare(root/'reference.jar',mod,root/'failed')
            raise AssertionError('invalid source accepted')
        except ValueError:
            pass
        assert not (root/'failed').exists()
    (mod/'manifest.json').write_text(json.dumps({'name':'fABs Epic Fight','type':'native','entry':'../outside.dll'}))
    try:
        package.validate_mod(mod)
        raise AssertionError('path traversal accepted')
    except ValueError:
        pass
print('local diagnostic packaging tests passed')
