#!/usr/bin/env python3
"""Run the course model-branch workload on newfs, then remount and evaluate."""
from pathlib import Path
import hashlib
import os
import subprocess
import sys
import tempfile

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / 'fs/newfs/bonus/tests'))
from run_bonus import Mounted

env = dict(os.environ, OMP_NUM_THREADS='2', MKL_NUM_THREADS='2', PYTHONUNBUFFERED='1')
source = REPO/'fs/newfs/tests/mtrain'
with tempfile.TemporaryDirectory(prefix='lab5-model-') as tmp:
    tmp = Path(tmp)
    build = tmp/'build'
    subprocess.run(['cmake','-S',str(REPO/'fs/newfs'),'-B',str(build),'-DLAB5_DISK_MB=80','-DCMAKE_BUILD_TYPE=Debug'],check=True)
    subprocess.run(['cmake','--build',str(build),'-j2'],check=True)
    root = tmp/'mnt'; root.mkdir()
    # Keep downloaded datasets outside Git and the mounted filesystem.
    cache = Path(os.environ.get('LAB5_MNIST_CACHE', '/tmp/lab5-mnist'))
    cache.mkdir(parents=True, exist_ok=True)
    def run(script):
        subprocess.run([sys.executable,str(source/script),str(root)],cwd=cache,env=env,check=True,timeout=600)
    with (tmp/'fuse.log').open('w+') as log:
        mount = Mounted(build/'newfs', tmp/'disk', root, log)
        try:
            mount.start()
            run('data_setup.py'); run('model.py'); run('train.py')
            files = sorted((root/'trimmed').glob('*.pt'))
            assert len(files) == 20
            assert max(p.stat().st_size for p in files) > 1_000_000
            model = root/'model/model.pth'
            digest = hashlib.sha256(model.read_bytes()).hexdigest()
            tensors = {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in files}
            print('PASS MNIST training: five epochs, twenty dataset files, model checkpoint saved',flush=True)
            mount.stop(); mount.start()
            assert hashlib.sha256(model.read_bytes()).hexdigest() == digest
            for name, expected in tensors.items():
                assert hashlib.sha256((root/'trimmed'/name).read_bytes()).hexdigest() == expected
            run('eval.py')
            print('PASS MNIST remount: all file hashes unchanged; saved model loaded and evaluated',flush=True)
        except Exception:
            log.seek(0); print(log.read(),file=sys.stderr); raise
        finally:
            mount.stop()
