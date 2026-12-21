from pathlib import Path
import subprocess,os,concurrent.futures,sys,json,time,zlib
# One isolated process per ROM. IDs preserve the original sorted inventory
# (including an intermediate directory with a dot in its name).
root=Path(os.environ.get('IRIS_AUDIT_DIR','build/audit-jag')).resolve()
root.mkdir(exist_ok=True)
exe=Path('build/Qt/Release/iris_tests.exe').resolve()
files={i:p for i,p in enumerate(sorted(Path(os.environ.get('IRIS_JAGUAR_ROMS','E:/jaguar')).rglob('*.*'))) if p.is_file()}
def run(i,group='base',frames=None,keys=None,env=None):
 p=files[i]
 demo=37<=i<=120
 out=root/group/str(i)
 out.mkdir(parents=True,exist_ok=True)
 if (out/'result.json').exists():
  saved=json.loads((out/'result.json').read_text())
  if saved['path']!=str(p) or saved['crc']!='%08X'%zlib.crc32(p.read_bytes()):
   raise ValueError('Use a separate IRIS_AUDIT_DIR for a different ROM set')
  return
 crc=zlib.crc32(p.read_bytes())
 fight=crc in (0xB14C4753,0xC6C7BA62)
 if crc==0x5B6BB205 and keys is None:
  # Select Ruiner, launch with A and alternate left and right flippers.
  delay=756 if (env or {}).get("IRIS_TEST_BIOS") else 0
  keys=','.join('B%d:10'%(i+delay) for i in range(130,856,145))
  keys+=',A%d:45,A%d:30,'%(1320+delay,1490+delay)
  keys+=','.join('L%d:28,B%d:28'%(i+delay,i+42+delay) for i in range(1550,3000,90))
  frames=frames or 3000+delay
 if crc==0x892BC67C and keys is None:
  # Flip Out! Move the green tile to the center. The next board reads 2 of 11.
  import re
  delay=756 if (env or {}).get("IRIS_TEST_BIOS") else 0
  keys='A150:12,A305:12,A460:12,A615:12,A770:12,A925:12,A1080:12,A1235:12,R1370:60,A1390:12,U1540:66,A1545:12,L1670:50,A1700:12,B1780:30,R1840:8,A1880:8,U1895:10,A1915:8'
  keys=re.sub(r'(?<=[A-Z])\d+',lambda m:str(int(m[0])+delay),keys)
  frames=frames or 2700+delay
 frames=frames or (3600 if fight else 960 if demo else 2100)
 if keys is None:
  if fight:
   # Move up to Begin Game, confirm, then alternate attacks and movement.
   keys='A450:12,U640:10,C730:12,C910:12,B1100:14,A1280:16,'+','.join('C%d:12,B%d:12,A%d:12'%(k,k+55,k+105) for k in range(1440,3400,165))+',L2380:46,R2900:70'
  elif i==125:keys='C200:8,C390:8,C540:8,B720:8,B960:8,B1200:8,B1450:400,R1660:45'
  else:
   k='B' if i in [3,4,5,9,10,12,14,15,19,20,24,25,26,33,35,36,121,124,126,127,129,130,133,135,138,139] else 'A'
   keys=','.join(k+str(j)+':12' for j in range(150,frames,155))+(',R600:54,U720:55,C830:14' if demo else ',R1370:60,U1540:66,L1670:50,B1780:30,C1930:12')
 params=dict(IRIS_AUDIT='1',IRIS_TEST_KEYS=keys,IRIS_TEST_SHOTS='120' if demo else '150',IRIS_CAPTURE_FRAME='1',SDL_AUDIODRIVER='dummy')
 params.update(env or {})
 start=time.time()
 with open(out/'log.txt','wb') as log:
  try:code=subprocess.run([exe,'j64-auto',p,str(frames)],cwd=out,env=dict(os.environ,**params),stdout=log,stderr=log,timeout=125).returncode
  except subprocess.TimeoutExpired:code='timeout'
 data=dict(path=str(p),crc='%08X'%zlib.crc32(p.read_bytes()),status=code,frames=frames,keys=keys,seconds=round(time.time()-start,1),env=env or {})
 (out/'result.json').write_text(json.dumps(data))
 print(i,code,data['seconds'],flush=True)
if __name__=='__main__':
 order=[i for i in files if i<37 or i>120]+[i for i in files if 37<=i<=120]
 with concurrent.futures.ThreadPoolExecutor(8) as pool:list(pool.map(run,order))
