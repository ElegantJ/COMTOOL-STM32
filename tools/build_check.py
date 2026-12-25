"""Rebuild all uVision C/ASM sources with the installed ARM Compiler 5; never flashes hardware."""
import os, shutil, argparse, pathlib, subprocess, sys, xml.etree.ElementTree as ET
if hasattr(sys.stdout, 'reconfigure'): sys.stdout.reconfigure(encoding='utf-8', errors='replace')
root=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(); p.add_argument('--toolchain',default=os.getenv('ARMCC_BIN'))
p.add_argument('--log-level',type=int,choices=range(5),help='0=off, 1=error, 2=warning, 3=info, 4=bus traffic')
args=p.parse_args()
compiler = shutil.which('armcc.exe')
if not args.toolchain and not compiler:
    p.error('Provide --toolchain with the ARM Compiler 5 bin directory or set ARMCC_BIN')
tool = pathlib.Path(args.toolchain or pathlib.Path(compiler).parent).resolve()
for name in ('armcc.exe', 'armasm.exe', 'armlink.exe', 'fromelf.exe'):
    if not (tool / name).is_file():
        p.error(f'Missing {name} in {tool}')
out=root/'build-check'; out.mkdir(exist_ok=True)
project=ET.parse(root/'MDK-ARM/COMTOOL.uvprojx')
incs=project.find('.//Cads/VariousControls/IncludePath').text.split(';')
flags=['--cpu','Cortex-M4.fp','--c99','--no_multibyte_chars','--library_type=microlib','-D__MICROLIB','-DUSE_HAL_DRIVER','-DSTM32F407xx','-O2','--split_sections','-g']
if args.log_level is not None: flags.append('-DDEBUG_LOG_LEVEL='+str(args.log_level))
for inc in incs: flags+=['-I',str((root/'MDK-ARM'/inc).resolve())]
objects=[]; logs=[]; sources=set()
for file in project.findall('.//Groups/Group/Files/File'):
 src=(root/'MDK-ARM'/file.findtext('FilePath').replace('\\','/')).resolve()
 if src in sources or src.suffix.lower() not in ['.c','.s']: continue
 sources.add(src); obj=out/(str(len(objects))+'_'+src.stem+'.o'); objects.append(obj)
 if src.suffix.lower()=='.c': cmd=[str(tool/'armcc.exe'),'-c',*flags,str(src),'-o',str(obj)]
 else: cmd=[str(tool/'armasm.exe'),'--cpu','Cortex-M4.fp','--pd','__MICROLIB SETA 1',str(src),'-o',str(obj)]
 result=subprocess.run(cmd,cwd=root/'MDK-ARM',capture_output=True,text=True,errors='replace')
 logs.append(str(src)+'\n'+result.stdout+result.stderr)
 if result.returncode:
  print(logs[-1]); (out/'build.log').write_text('\n'.join(logs),encoding='utf-8'); raise SystemExit(result.returncode)
scatter=out/'COMTOOL.sct'
scatter.write_text('LR_IROM1 0x08000000 0x00100000 {\n ER_IROM1 0x08000000 0x00100000 { *.o (RESET, +First) *(InRoot$$Sections) .ANY (+RO) }\n RW_IRAM1 0x20000000 0x00020000 { .ANY (+RW +ZI) }\n}\n')
response=out/'link.rsp'
response.write_text('\n'.join('"'+str(o)+'"' for o in objects))
cmd=[str(tool/'armlink.exe'),'--cpu','Cortex-M4.fp','--library_type=microlib','--scatter',str(scatter),'--map','--info=sizes,totals','--list',str(out/'COMTOOL.map'),'--via',str(response),'-o',str(out/'COMTOOL.axf')]
r=subprocess.run(cmd,capture_output=True,text=True,errors='replace'); logs.append(r.stdout+r.stderr)
(out/'build.log').write_text('\n'.join(logs),encoding='utf-8'); print(r.stdout+r.stderr)
print(f'{len(objects)} translation units; link exit {r.returncode}; log: {out / "build.log"}')
if not r.returncode:
 subprocess.run([str(tool/'fromelf.exe'),'--i32combined','--output',str(out/'COMTOOL.hex'),str(out/'COMTOOL.axf')],check=True)
raise SystemExit(r.returncode)
