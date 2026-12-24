"""Run the native tests with temporary audio fixtures in a source-only checkout."""
from pathlib import Path
import subprocess, sys, tempfile, wave, shutil, os
exe,dll=map(lambda name: Path(name).resolve(),sys.argv[1:3])
with tempfile.TemporaryDirectory(prefix='wfs-',dir=exe.parent) as d:
    root=Path(d)
    if os.getenv("WFS_MESH_ARCHIVE") and not Path(os.environ["WFS_MESH_ARCHIVE"]).is_file():
        raise SystemExit("WFS_MESH_ARCHIVE must name an existing BA2 file")
    maker=root/'make_ping.py'
    shutil.copyfile(Path(__file__).with_name(maker.name),maker)
    subprocess.run([sys.executable,str(maker)],cwd=root,check=True)
    subprocess.run([sys.executable,str(Path(__file__).resolve().with_name("make_fx.py"))],cwd=root,check=True)
    for clip,frames in [('Request',115872),('Received',117008),('Coordinates',109056),('Approved',77248)]:
        with wave.open(str(root/'sound'/(clip+'.wav')),'wb') as f:
            f.setparams((1,2,44100,0,'NONE',''))
            f.writeframes(bytes(2*frames))
    subprocess.run([str(exe),str(dll),*sys.argv[3:]],cwd=root,check=True)
