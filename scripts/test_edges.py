#!/usr/bin/env python3
"""Additional filesystem boundary checks on a private disk, through real FUSE IO."""
from pathlib import Path
import errno
import os
import sys
import tempfile

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / 'fs/newfs/bonus/tests'))
from run_bonus import Mounted

def rejects(code, fn):
    try:
        fn()
    except OSError as error:
        assert error.errno == code, (error, code)
    else:
        raise AssertionError(f'expected errno {code}')

with tempfile.TemporaryDirectory(prefix='lab5-edges-') as tmp:
    tmp = Path(tmp)
    root = tmp / 'mnt'; root.mkdir()
    with (tmp / 'fuse.log').open('w+') as log:
        mount = Mounted(REPO / 'fs/newfs/build/newfs', tmp / 'disk', root, log)
        try:
            mount.start()
            # 1.25MiB crosses direct, single, and several double-indirect tables.
            data = bytes(range(256)) * 5121 + b'tail'
            big = root / 'large'; big.write_bytes(data)
            assert big.read_bytes() == data
            with big.open('r+b', buffering=0) as stream:
                stream.seek(1023); stream.write(b'boundary')
            data = data[:1023] + b'boundary' + data[1031:]
            assert big.read_bytes() == data
            print('PASS large file: direct, single, double indirect and cross-block overwrite', flush=True)
            # Truncation must clear an old tail before subsequent expansion.
            small = root / 'small'; small.write_bytes(b'x'*4097)
            os.truncate(small, 513); os.truncate(small, 4097)
            assert small.read_bytes() == b'x'*513 + b'\0'*(4097-513)
            with small.open('r+b', buffering=0) as stream:
                stream.seek(6000); stream.write(b'Z')
            assert small.read_bytes()[4097:] == b'\0'*(6000-4097)+b'Z'
            # Failed expansion must retain file size/content and reclaim its allocations.
            fd = os.open(root/'full', os.O_CREAT | os.O_RDWR, 0o600)
            try:
                rejects(errno.ENOSPC, lambda: os.ftruncate(fd, 4*1024*1024))
                assert os.fstat(fd).st_size == 0
            finally:
                os.close(fd)
            (root/'full').unlink()
            print('PASS truncate: zero-fill, holes, ENOSPC rollback', flush=True)
            a = root/'a'; a.mkdir(); (a/'child').mkdir()
            rejects(errno.EINVAL, lambda: os.rename(a, a/'child'/'cycle'))
            rejects(errno.ENOTEMPTY, a.rmdir)
            rejects(errno.EPERM, lambda: os.link(a, root/'dir-link'))
            rejects(errno.ENOENT, lambda: (root/'missing'/'file').touch())
            # Open handles must survive unlink and target replacement.
            opened = root/'opened'; opened.write_bytes(b'old')
            with opened.open('r+b', buffering=0) as stream:
                opened.unlink(); stream.seek(0); assert stream.read() == b'old'
                stream.seek(0); stream.write(b'new'); stream.seek(0); assert stream.read() == b'new'
            alias = root/'alias'; os.link(big, alias)
            assert alias.stat().st_nlink == 2
            os.rename(big, alias)  # Same inode: both names must stay present.
            assert big.exists() and alias.exists() and alias.stat().st_nlink == 2
            print('PASS namespace: cycles, errors, open-unlink and same-inode rename', flush=True)
            mount.stop(); mount.start()
            assert big.read_bytes() == data and alias.read_bytes() == data
            assert alias.stat().st_ino == big.stat().st_ino and alias.stat().st_nlink == 2
            big.unlink(); assert alias.stat().st_nlink == 1
            alias.unlink()
            # Reuse the reclaimed double-indirect blocks after remount.
            reuse = root/'reuse'; reuse.write_bytes(data)
            assert reuse.read_bytes() == data
            print('PASS large-file remount, link counts and block reuse', flush=True)
        except Exception:
            log.seek(0); print(log.read(), file=sys.stderr); raise
        finally:
            mount.stop()
