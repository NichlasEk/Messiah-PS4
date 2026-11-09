"""Real-asset Bob static-world landing regression; not an original game scheduler."""
import argparse,json,re,subprocess
from pathlib import Path

def check(binary,app):
    pc=app/'pc';scenes=sorted(pc.glob('*.scn'))
    if len(scenes)!=8:raise ValueError('Expected eight level SCNs for this local asset corpus')
    rows=[]
    for scene in scenes:
        run=subprocess.run([str(binary.resolve()),str(scene),str(pc/'3dxprj'),str(app/'Messiah.cmp'),'1439',
            str(pc/'actors/bob/Mod/Test/bob.dcr'),str(pc/'actors/bob/Mod/Test/BOB.000max'),
            str(pc/'anim.idx'),str(pc/'anim.dta'),'1','2','3','--motion-probe'],capture_output=True,text=True)
        if run.returncode:raise ValueError(f'{scene.name}: probe failed {run.returncode}: {run.stderr[-2000:]}')
        lines=[s for s in run.stdout.splitlines() if s.startswith('diagnostic_motion actor=')]
        if len(lines)!=1:raise ValueError(f'{scene.name}: expected one diagnostic actor')
        values=dict(re.findall(r'(\w+)=([\w.+-]+)',lines[0].split(';')[0]))
        row=dict(scene=scene.name,steps=int(values['steps']),initial_y=float(values['initial_y']),
            final_y=float(values['final_y']),changed=int(values['changed']),contacts=int(values['contacts']),
            grounded=int(values['grounded']),stationary_tail=int(values['stationary_tail']),settled_tail=int(values['settled_tail']),velocity_y=float(values['velocity_y']))
        assert row['steps']==120 and row['changed']>0 and row['final_y']<row['initial_y'],row
        assert row['settled_tail']>=60 and row['velocity_y']==0 and row['grounded']>=60,row
        script_lines=[s for s in run.stdout.splitlines() if s.startswith('diagnostic_contact_script actor=')]
        assert len(script_lines)==1 and 'operations=4;' in script_lines[0],scene.name
        row['script_query_operations']=4
        rows.append(row)
    return dict(result='PASS',scenes=rows,steps=sum(r['steps'] for r in rows),script_query_operations=sum(r['script_query_operations'] for r in rows),scope='Explicit native pose/ground/sphere/history sequence on Bob1439 action534 with seeds1,2,3. Diagnostic single-scene registry and resumed orientation snapshot, synthetic contact query scripts only; no original actor scripts/scene activation/dynamic platforms or original scheduler/PS4 proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('binary',type=Path);p.add_argument('app',type=Path)
    a=p.parse_args();print(json.dumps(check(a.binary,a.app),indent=2))
