"""Install accepted local artwork; no commercial/generated data belongs in Git."""
import argparse, json, pathlib, re, shutil
p=argparse.ArgumentParser();p.add_argument('experiment',type=pathlib.Path);p.add_argument('--runtime-home',type=pathlib.Path,default=pathlib.Path(__file__).resolve().parent);a=p.parse_args()
src=a.experiment/'all-menu-test';pack=a.experiment/'menu-pack-v1';dest=a.runtime_home/'presentation-assets';dest.mkdir(parents=True,exist_ok=True)
header=(src/'menu-data.h').read_text();paths={}
def install(path):
    file=(src/path).resolve()
    if not file.is_file():raise RuntimeError(f'Missing accepted artwork: {file}')
    if file not in paths:
        name=f'images/{len(paths)}.png';(dest/'images').mkdir(exist_ok=True);shutil.copyfile(file,dest/name);paths[file]=name
    return paths[file]
header=re.sub(r'"([^"\n]+\.png)"',lambda m:json.dumps(install(m[1])),header)
manifest=json.loads((pack/'menu-pack.json').read_text());assets={v['key']:v for v in manifest['assets']}
cursors=[]
for i in range(10):cursors.append(install('../menu-pack-v1/'+assets[f'cursor/magnet/frame/{i}']['banks']['enhanced']['file']))
prepared=json.loads((src/'prepared.json').read_text());names=list(prepared['records']);controller=names.index(prepared['pause']['confirm']['controller'])
# All generated asset declarations live in their own namespace.
lines=header.splitlines();includes=[v for v in lines if v.startswith('#')];body=[v for v in lines if not v.startswith('#')]
out='\n'.join(includes)+'\nnamespace tanktics_presentation_data {\n'+'\n'.join(body)+f'\ninline constexpr int pauseControllerConfirm={controller};\ninline constexpr std::array<const char*,10> cursors{{{{'+','.join(json.dumps(v) for v in cursors)+'}};\n}\n'
(pathlib.Path(__file__).parent/'generated-presentation.h').write_text(out)
movies=dest/'original-videos';movies.mkdir(exist_ok=True)
for name in ['intro','dragon','heli','saucer','dmaman','inter','exit']:shutil.copyfile(pack/'original/runtime-videos'/(name+'.mp4'),movies/(name+'.mp4'))
(dest/'installation.json').write_text(json.dumps({'images':len(paths),'originalVideoCopies':7,'source':str(a.experiment.resolve()),'quality':'accepted contextual menu artwork; original AVIs remain untouched'},indent=2))
print(f'Installed {len(paths)} artwork images and 7 original-resolution movie copies; generated presentation metadata.')
