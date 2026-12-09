"""Run the exact same Unity test functions without Ceedling. Requires Python 3 + GCC."""
from pathlib import Path
import os, re, subprocess, tempfile
root=Path(__file__).resolve().parent
src=root/'test/test_firmware_under_test.c'
names=re.findall(r'^void (test_\w+)\(void\)',src.read_text(),re.M)
with tempfile.TemporaryDirectory() as tmp:
    tmp=Path(tmp); runner=tmp/'runner.c'; exe=tmp/('run.exe' if os.name=='nt' else 'run')
    runner.write_text('#include "unity.h"\n'+''.join(f'void {n}(void);\n' for n in names)+'int main(void){UNITY_BEGIN();\n'+''.join(f'RUN_TEST({n});\n' for n in names)+'return UNITY_END();}\n')
    gcc=os.environ.get('CC','gcc')
    cmd=[gcc,'-std=c99','-Wall','-Wextra','-I'+str(root/'src'),'-I'+str(root/'vendor/unity'),str(root/'src/firmware_under_test.c'),str(src),str(root/'vendor/unity/unity.c'),str(runner),'-o',str(exe)]
    subprocess.run(cmd,check=True);subprocess.run([str(exe)],check=True)
