#!/bin/bash
# sysroot.sh <folder> <folder for downloads>: the headers and libraries the program is built against. They are Debian 11's packages
# for arm64: its glibc 2.31 is the oldest one that the firmwares for these handhelds have, so the program starts on all of them. The
# C++ library, which is linked in, is GCC 13's as Ubuntu's toolchain team makes it for a system of that age. (build.sh runs this)
set -euo pipefail
. "$(dirname "$0")/common.sh"
out=$1; download=$2; patch=$(dirname "$0")/../patches/libstdc++.patch
debian="https://deb.debian.org/debian/pool/main/PATH https://archive.debian.org/debian/pool/main/PATH https://snapshot.debian.org/archive/debian/20240901T000000Z/pool/main/PATH"
ubuntu="https://ppa.launchpadcontent.net/ubuntu-toolchain-r/test/ubuntu/pool/main/PATH https://launchpad.net/~ubuntu-toolchain-r/+archive/ubuntu/test/+files/NAME"
packages='
debian g/glibc/libc6_2.31-13+deb11u11_arm64.deb baaa9aa184e2f21738c5819055e6740cc5b22f198e3f416e33f82b40ff6933d8
debian g/glibc/libc6-dev_2.31-13+deb11u11_arm64.deb 28d478134722dcd4b0bd2045a199301d18713bf95947b9fce66634e7aeacab2e
debian l/linux/linux-libc-dev_5.10.223-1_arm64.deb 8b6374a64412d33eac61d74f77b8f932da4b8a707ea8a614791e2a35b8917618
debian g/gcc-10/libgcc-s1_10.2.1-6_arm64.deb e2fcdb378d3c1ad1bcb64d4fb6b37aab44011152beca12a4944f435a2582df1f
debian libg/libglvnd/libglvnd0_1.3.2-1_arm64.deb 5d7a05a966d1df43ca440245dfc7e18a51fc974f665441fc87180a605a0481d9
debian libg/libglvnd/libegl1_1.3.2-1_arm64.deb 4b531a79399010d3377ce9b6094c8f5f3508bd18ea5b32008a6a1ec16e019a81
debian libg/libglvnd/libegl-dev_1.3.2-1_arm64.deb e2ad8f861b423620dd202ee6dbd1f79ff09e427656d84b395cb19ff43cc77f2d
debian libg/libglvnd/libgles2_1.3.2-1_arm64.deb ae3fda1556b677519ff13d43295d7df678d3a9c39a21042e87d9255de1bc78b6
debian libg/libglvnd/libgles-dev_1.3.2-1_arm64.deb 8fd9943bd37d02e0ef9e8983d880fe71aa171f2973c2c19d9fc5d9492bc13fe8
debian libg/libglvnd/libgl-dev_1.3.2-1_arm64.deb cb40f975a9bf6916bb435378a1bdab4f2aec93ef4df91c7f2708900c84211e7d
debian a/alsa-lib/libasound2_1.2.4-1.1_arm64.deb 8fabd77256593c42e2ad1578f938b56d0a5ed19aa61c6c72c890fd761fd129a8
debian a/alsa-lib/libasound2-dev_1.2.4-1.1_arm64.deb 5acd1f3cd1aa11aeeb9dcd2467e8142ced0bdf112b813d134e63baebf342ee29
debian s/systemd/libudev1_247.3-7+deb11u5_arm64.deb df88275dafcc3b0759ef03d5027fa1f90f48bf7aeec461887798bd18298fe799
debian s/systemd/libudev-dev_247.3-7+deb11u5_arm64.deb 608eecca1c50230a5488ce436e30926f3b93c57ed018fd7318f1fd278070bdef
ubuntu g/gcc-13/gcc-13-base_13.1.0-8ubuntu1~20.04.2_arm64.deb 3e10d0c4d18ac67b5f3ad60d12086971f19dbbd63cafec39bbc834bf66d864fc
ubuntu g/gcc-13/libgcc-13-dev_13.1.0-8ubuntu1~20.04.2_arm64.deb 6ec2733a5e36011f8686c6c92bc334329a45506712e058d7e7e7806227f8602e
ubuntu g/gcc-13/libstdc++-13-dev_13.1.0-8ubuntu1~20.04.2_arm64.deb 211ed34b21f4cfc8f125331975b4bded39e4aea6bb718f5ec644ba59e9b85e55'
made=$packages$'\n'$(sum < "$patch")
! is "$out/packages.txt" "$made" || exit 0
echo "system root: Debian 11 for arm64"
new=$out.new; rm -rf "$new"; mkdir -p "$new" "$download"
while read -r from path want; do
	[ -n "$path" ] || continue
	name=${path##*/}; addresses=${!from}; addresses=${addresses//PATH/$path}
	fetch "$want" "$download/$name" ${addresses//NAME/$name}
	"llvm-ar${CLANG:-}" p "$download/$name" data.tar.xz | tar -xJm -C "$new"   # (as new: ninja goes by dates)
done <<< "$packages"
# (links that name an absolute path would lead into this computer's own system)
find "$new" -type l -lname '/*' | while IFS= read -r link; do ln -sfnr "$new$(readlink "$link")" "$link"; done
patch -s -p1 -F0 -d "$new/usr/include/c++/13" < "$patch"
echo "$made" > "$new/packages.txt"
rm -rf "$out"; mv -T "$new" "$out"
