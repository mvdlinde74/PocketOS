"""PocketOS uses the pinned candidate RAITH-Ports target, not a local renderer."""
Import("env")
from pathlib import Path
import subprocess
import importlib.util
root=Path(env.subst("$PROJECT_DIR"))/".pio/waveshare-deps"
root.mkdir(parents=True,exist_ok=True)
def checkout(name,repo,rev):
    p=root/name
    if not (p/".git").is_dir():
        p.mkdir(parents=True,exist_ok=True)
        subprocess.check_call(["git","init",str(p)])
        subprocess.check_call(["git","-C",str(p),"remote","add","origin","https://github.com/"+repo+".git"])
    if subprocess.call(["git","-C",str(p),"cat-file","-e",rev+"^{commit}"]):
        subprocess.check_call(["git","-C",str(p),"fetch","--depth=1","origin",rev])
    subprocess.check_call(["git","-C",str(p),"checkout","--detach",rev])
    if subprocess.check_output(["git","-C",str(p),"rev-parse","HEAD"],text=True).strip()!=rev:
        raise RuntimeError("Dependency revision mismatch: "+name)
    return p
ports=checkout("raith-ports","vincentteuben/raith-ports","3230b7b217a68e097b755d03951637b9b53bf4c0")
contracts=checkout("contracts","vincentteuben/PocketOS-Contracts","dfc745064b8c35850cfd7b109e4a51248aeea5d0")
target=ports/"targets/waveshare-amoled-18"
env.Append(CPPPATH=[str(target/"include"),str(contracts)])
spec=importlib.util.spec_from_file_location("waveshare_raith_deps",target/"deps.py")
module=importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
module.build(env,target)
