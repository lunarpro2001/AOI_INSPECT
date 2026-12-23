"""Black-box test of the optional local engine, without any visible windows."""
import ctypes as ct
import json
import mmap
import os
from pathlib import Path
import struct
import subprocess
import sys
import time

exe = Path(sys.argv[1]).resolve()
workspace = exe.parent / "self-test" / "ipc"
pipe = r"\\.\pipe\AOIControlPipe"
process = subprocess.Popen([exe, "--headless"], env={**os.environ, "AOI_WORKSPACE":str(workspace)})
try:
    for _ in range(100):
        assert process.poll() is None, process.returncode
        if ct.windll.kernel32.WaitNamedPipeW(pipe, 50):
            break
        time.sleep(.03)
    with open(pipe, "r+b", buffering=0) as f, mmap.mmap(-1, 4096, tagname=r"Local\AOIFrameSHM", access=mmap.ACCESS_READ) as shm:
        magic, version, _, pid = struct.unpack_from("<4I",shm)
        assert (magic,version,pid)==(0x414f4948,2,process.pid)
        def request(method, **kwargs):
            raw = json.dumps(dict(jsonrpc="2.0",id=31,method=method,params=kwargs),ensure_ascii=True).encode()+b"\n"
            f.write(raw)
            reply = json.loads(f.readline())
            assert reply["ok"] and reply["id"] == 31, (raw,reply)
            return reply
        def idle():
            for _ in range(150):
                reply = request("ping")
                if not reply["busy"]:
                    return reply
            raise TimeoutError
        assert 'MODEL-A01' in request("ping")["result"]
        request("open_model",machine=15,bot=True,model="MODEL-C03")
        assert "MODEL-C03" in request("ping")["result"]
        request("load_image",side=0,image_idx=1)
        idle()
        assert struct.unpack_from("<5i",shm,24)==(1,0,15,1,0)
        assert struct.unpack_from("<4i",shm,64)==(1,1024,2048,1024)
        request("trigger_insp",side=1)
        assert idle()["defects"]==96
        exported = workspace / "Sandbox" / "Image" / "ST15"
        previous = set(exported.glob("MODEL-C03-*"))
        request("click_menu", cmd=32912)
        for _ in range(20):
            idle()
            dirs = set(exported.glob("MODEL-C03-*")) - previous
            if dirs:
                break
        assert len(dirs) == 1
        files = sorted(next(iter(dirs)).glob("*pad0-*.img"))
        assert len(files) == 3 and all(Path(str(p)+"002").is_file() for p in files)
        request("load_image",side="PSR",image_idx=2)
        assert not idle()["defects"]
        request("trigger_insp",side="PSR",image_idx=2)
        assert idle()["defects"] == 96
        assert struct.unpack_from("<i",shm,1184)[0] == 0  # PSR inspection code
        request("trigger_teach",open=True)
        assert request("write_dlg_value",dlg=111,control=1020,value=7)["result"]=="7"
        assert request("read_dlg_values",dlg=111,control=1020)["result"]=="7"
        request("trigger_teach",open=False)
        name="工位 경로 \U0001F52C"
        assert request("write_dlg_value",dlg=243,control=1545,value=name)["result"]==name
        f.write(br'{"name":"ping","value":"\uDC11"}'+b'\n')
        assert not json.loads(f.readline())["ok"]
        saved = Path(request("save_recipe")["result"])
        assert saved.exists() and workspace / "Sandbox" in saved.parents
        request("quit_engine")
    assert process.wait(timeout=5)==0

    # Use relative paths with a space, non-ASCII text and a switch-like
    # substring in a directory name. None may be parsed as extra options.
    working = workspace / "试验 --self-test 경로"
    working.mkdir(exist_ok=True)
    args = [os.path.join("..", working.name, os.path.relpath(p, working))
            for p in [saved, *files]]
    process = subprocess.Popen([exe, "--headless", *args], cwd=working,
                               env={**os.environ, "AOI_WORKSPACE":str(workspace)})
    for _ in range(100):
        assert process.poll() is None, process.returncode
        if ct.windll.kernel32.WaitNamedPipeW(pipe, 50):
            break
        time.sleep(.03)
    with open(pipe, "r+b", buffering=0) as f, mmap.mmap(-1, 4096, tagname=r"Local\AOIFrameSHM", access=mmap.ACCESS_READ) as shm:
        assert "MODEL-C03" in idle()["result"]
        assert struct.unpack_from("<I", shm, 12)[0] == process.pid
        assert struct.unpack_from("<5i", shm, 24) == (1,0,15,1,0)
        assert struct.unpack_from("<3i", shm, 1196) == (0,1024,6144)
        request("trigger_insp",side="Pad",image_idx=2)
        assert idle()["defects"] > 0
        assert struct.unpack_from("<3i", shm, 1196) == (2,1024,6144)
        request("quit_engine")
    assert process.wait(timeout=5)==0
finally:
    if process.poll() is None:
        process.kill()
        process.wait()

