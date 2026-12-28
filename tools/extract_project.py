"""Generate an editable BG3E project from a cartridge and local sources."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
DIGEST = '940ad5f01db4465b8877dfe739510cbf34f4ea3d390f3df13519808bc36f059e'
# Known modified dump: five instructions of the save memory check are blanked at 08008B66-08008B90.
PATCHED = '15df2fbbe072cc5d28a699ae9af9c56657e290cdb47c92e57d6ce14a01be4b64'
TABLES = 'names false_starts externs placement'.split()


def prepare(project):
    template = ROOT / 'tools/project'
    shutil.copytree(ROOT / 'src', project / 'src')
    (project / 'tools').mkdir()
    for item in template.iterdir():
        if item.suffix in {'.py', '.c'}:
            shutil.copyfile(item, project / 'tools' / item.name)
    shutil.copyfile(template / 'Makefile', project / 'Makefile')
    shutil.copyfile(template / 'README.md', project / 'README.md')
    shutil.copyfile(template / 'game.ld', project / 'game.ld')
    (project / 'data/code').mkdir(parents=True)
    for name in TABLES:
        shutil.copyfile(template / f'{name}.csv', project / f'data/code/{name}.csv')
    shutil.copyfile(ROOT / 'docs/functions.csv', project / 'data/code/functions.csv')
    (project / 'data/sprites').mkdir()
    shutil.copyfile(template / 'sprite_names.csv', project / 'data/sprites/names.csv')


def run(project, *command):
    result = subprocess.run(command, cwd=project, capture_output=True, text=True)
    if result.returncode:
        raise SystemExit(f'{" ".join(command)} failed.\n{result.stdout}{result.stderr}')
    return result.stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom', type=Path)
    parser.add_argument('--out', type=Path, default=ROOT / 'editable')
    args = parser.parse_args()
    if args.out.exists() or args.out.is_symlink():
        parser.error('Output already exists. Choose a new directory with --out.')
    cart = args.rom.read_bytes()
    digest = hashlib.sha256(cart).hexdigest()
    if digest == PATCHED:
        parser.error('This dump was modified: five instructions at 08008B66-08008B90 are blanked. '
                     'Dump the cartridge again to get an intact copy.')
    if digest != DIGEST:
        parser.error('Expected the US BG3E revision 0 ROM.')
    args.out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.out.parent, prefix='.extract-') as tmp:
        project = Path(tmp) / 'project'
        prepare(project)
        reference = project / 'reference'
        reference.mkdir()
        (reference / 'us.gba').write_bytes(cart)
        run(project, sys.executable, '-B', 'tools/write_asm.py')
        print('Extracted code', flush=True)
        run(project, sys.executable, '-B', 'tools/assets.py', '--extract')
        print('Extracted resources', flush=True)
        shutil.rmtree(reference)
        # Before any edit, the assembly and the resources must give back the cartridge exactly.
        print(run(project, 'make', '-s', 'verify').strip().splitlines()[-1], flush=True)
        print(run(project, 'make', '-s', 'compile').strip().splitlines()[-1], flush=True)
        project.rename(args.out)
    print(args.out / 'build/rom.gba')


if __name__ == '__main__':
    main()
