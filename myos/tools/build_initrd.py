#!/usr/bin/env python3
"""Build initrd with userspace programs"""

import os
import subprocess
import sys
import tarfile

def run(cmd, cwd=None):
    print(f"Running: {cmd}")
    result = subprocess.run(cmd, shell=True, cwd=cwd)
    if result.returncode != 0:
        print(f"Command failed: {cmd}")
        sys.exit(1)

def main():
    # Directories
    base = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    initrd_dir = os.path.join(base, 'initrd')
    build_dir = os.path.join(base, 'build', 'initrd')
    iso_root = os.path.join(base, 'iso_root')
    
    os.makedirs(build_dir, exist_ok=True)
    os.makedirs(os.path.join(build_dir, 'bin'), exist_ok=True)
    os.makedirs(os.path.join(build_dir, 'lib'), exist_ok=True)
    
    # Build init program
    print("Building init program...")
    run(f"x86_64-elf-gcc -nostdlib -static -T {os.path.join(initrd_dir, 'user.ld')} "
        f"{os.path.join(initrd_dir, 'init.c')} -o {os.path.join(build_dir, 'bin', 'init')}")
    
    # Strip binary
    run(f"x86_64-elf-strip {os.path.join(build_dir, 'bin', 'init')}")
    
    # Create initrd tarball
    print("Creating initrd...")
    with tarfile.open(os.path.join(iso_root, 'initrd.tar'), 'w') as tar:
        tar.add(os.path.join(build_dir, 'bin', 'init'), arcname='bin/init')
    
    print("Initrd created successfully!")

if __name__ == '__main__':
    main()