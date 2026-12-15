#!/bin/bash
# Build x86_64-elf cross-compiler for MyOS

set -e

PREFIX="$HOME/opt/cross"
TARGET=x86_64-elf
PARALLEL=$(nproc)

echo "Building cross-compiler for $TARGET..."
echo "Prefix: $PREFIX"

# Create directories
mkdir -p $PREFIX
mkdir -p build-gcc
mkdir -p build-binutils

# Download sources
cd /tmp
wget -nc https://ftp.gnu.org/gnu/binutils/binutils-2.41.tar.gz
wget -nc https://ftp.gnu.org/gnu/gcc/gcc-13.2.0/gcc-13.2.0.tar.gz
wget -nc https://ftp.gnu.org/gnu/mpfr/mpfr-4.2.1.tar.gz
wget -nc https://ftp.gnu.org/gnu/gmp/gmp-6.3.0.tar.xz
wget -nc https://ftp.gnu.org/gnu/mpc/mpc-1.3.1.tar.gz
wget -nc https://ftp.gnu.org/gnu/isl/isl-0.26.tar.xz

# Extract
tar -xf binutils-2.41.tar.gz
tar -xf gcc-13.2.0.tar.gz
tar -xf mpfr-4.2.1.tar.gz
tar -xf gmp-6.3.0.tar.xz
tar -xf mpc-1.3.1.tar.gz
tar -xf isl-0.26.tar.xz

# Move dependencies into gcc source
cd gcc-13.2.0
ln -sf ../mpfr-4.2.1 mpfr
ln -sf ../gmp-6.3.0 gmp
ln -sf ../mpc-1.3.1 mpc
ln -sf ../isl-0.26 isl
cd ..

# Build binutils
echo "Building binutils..."
cd build-binutils
../binutils-2.41/configure --target=$TARGET --prefix=$PREFIX --with-sysroot --disable-nls --disable-werror
make -j$PARALLEL
make install
cd ..

# Build gcc (stage 1)
echo "Building gcc (stage 1)..."
cd build-gcc
../gcc-13.2.0/configure --target=$TARGET --prefix=$PREFIX --disable-nls --enable-languages=c,c++ --without-headers --disable-hosted-libstdcxx
make -j$PARALLEL all-gcc
make -j$PARALLEL all-target-libgcc
make install-gcc
make install-target-libgcc
cd ..

echo "Cross-compiler built successfully at $PREFIX/bin/"
echo "Add $PREFIX/bin to your PATH"