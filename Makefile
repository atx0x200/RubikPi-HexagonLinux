# -----------------------------------------------------------------------------
# Makefile Configuration for Hexagon LLVM Toolchain
#
# This Makefile sets up the environment for building with the Hexagon LLVM tools.
# - TOOLS: Points to the installed toolchain directory.
# - PATH: Updated to include Hexagon LLVM binaries for build commands.
# - CLANG_VERSION: Full version string of the LLVM toolchain.
# - CLANG_VERSION_MAJOR: Extracted major version number for conditional logic.
#
# LIBGCC: Path to the appropriate libclang runtime archive based on version.
# -----------------------------------------------------------------------------

#
# NOTE: This Makefile assumes it resides in the "toolchain_for_hexagon" build
#       structure.
#       Update TOOLS to point the the toolchain in use if needed.
#

ARCH=v68
TOOLS:= $(abspath ../clang+llvm-main/aarch64-linux-gnu)
CLANG_VERSION := $(shell $(TOOLS)/bin/llvm-config --version)
CLANG_VERSION_MAJOR := $(shell $(TOOLS)/bin/llvm-config --version | cut -d'.' -f1)


OBJ_DIR=obj
OBJ_DIR=obj
CC=${TOOLS}/bin/hexagon-unknown-linux-musl-clang
LIBGCC := $(shell ${CC} --print-file-name libclang_rt.builtins-hexagon.a)

LDFLAGS="-m hexagonelf --allow-multiple-definition"
OBJCOPY=${TOOLS}/bin/hexagon-unknown-linux-musl-objcopy
OBJDUMP=${TOOLS}/bin/hexagon-unknown-linux-musl-objdump
NM=${TOOLS}/bin/hexagon-unknown-linux-musl-nm
AR=${TOOLS}/bin/hexagon-unknown-linux-musl-ar
LD=${TOOLS}/bin/hexagon-unknown-linux-musl-ld.lld


all:
	@echo "Step 0: Look at the Makefile, its not that bad"
	@echo "Step 1: \"make config\" to configure the kernel"
	@echo "Step 2: \"make linux\" to build the kernel"

config:
	make -C hexagon O=../$(OBJ_DIR) \
             ARCH=hexagon \
	     LLVM=1 \
             LIBGCC=${LIBGCC} \
             CC=${CC} \
             LD=${LD} \
             AR=${AR} \
             NM=${NM} \
             OBJCOPY=${OBJCOPY} \
             KBUILD_VERBOSE=1 \
             KBUILD_CFLAGS_KERNEL="-mv68" \
             iq8275_defconfig

menuconfig:
	make -C $(OBJ_DIR) -j 16 \
             ARCH=hexagon \
	     LLVM=1 \
             CC=${CC} \
             LD=${LD} \
             OBJDUMP=${OBJDUMP} \
             OBJCOPY=${OBJCOPY} \
             LIBGCC=${LIBGCC} \
             KBUILD_CFLAGS_KERNEL="-mlong-calls -fno-builtin-bcmp -fno-builtin-stpcpy" \
             KBUILD_VERBOSE=1 \
             menuconfig

bear:
	cd hexagon && bear -- \
	make -C ../$(OBJ_DIR) -j $(shell nproc) \
             ARCH=hexagon \
	     LLVM=1 \
             CC='ccache hexagon-clang' \
             LD=${LD} \
             LDFLAGS=${LDFLAGS} \
             OBJDUMP=${OBJDUMP} \
             OBJCOPY=${OBJCOPY} \
             LIBGCC=${LIBGCC} \
             KBUILD_CFLAGS_KERNEL="--target=hexagon-linux -static -mlong-calls -fno-builtin-bcmp -fno-builtin-stpcpy -Wno-int-conversion" \
             KBUILD_VERBOSE=1 \
             vmlinux

	#make -C $(OBJ_DIR) -j 1 \

linux:
	make -C $(OBJ_DIR) -j $(shell nproc) \
             ARCH=hexagon \
	     LLVM=1 \
             CC='ccache ${CC}' \
             LD=${LD} \
             AR=${AR} \
             NM=${NM} \
             LDFLAGS=${LDFLAGS} \
             OBJDUMP=${OBJDUMP} \
             OBJCOPY=${OBJCOPY} \
             LIBGCC=${LIBGCC} \
             KBUILD_CFLAGS_KERNEL="-mv68 -static -mlong-calls -fno-builtin-bcmp -fno-builtin-stpcpy -Wno-int-conversion" \
             KBUILD_VERBOSE=1 \
             vmlinux
headers:
	make -n -C $(OBJ_DIR) -j $(shell nproc) \
             ARCH=hexagon \
	     LLVM=1 \
             CC='ccache hexagon-clang' \
             LD=${LD} \
             LDFLAGS=${LDFLAGS} \
             OBJDUMP=${OBJDUMP} \
             OBJCOPY=${OBJCOPY} \
             LIBGCC=${LIBGCC} \
             KBUILD_CFLAGS_KERNEL="--target=hexagon-linux -static -mlong-calls -fno-builtin-bcmp -fno-builtin-stpcpy -Wno-int-conversion" \
             KBUILD_VERBOSE=1 \
	     INSTALL_HDR_PATH=../../MUSL/kernel \
             headers_install


dtb: sm7325dsp.dtb
sm7325dsp.dtb: hexagon/arch/hexagon/boot/dts/sm7325.dts
	dtc -I dts -O dtb $^ -o $@

bin: linux
	rm -f $(OBJ_DIR)/vmlinux.bin
	${OBJCOPY} -O binary $(OBJ_DIR)/vmlinux $(OBJ_DIR)/vmlinux.bin

saveconfig:
	make -C $(OBJ_DIR) -j 16 \
             ARCH=hexagon \
	     LLVM=1 \
             CC='ccache ${CC}' LD=${LD} \
             OBJDUMP=${OBJDUMP} \
             OBJCOPY=${OBJCOPY} \
             LIBGCC=${LIBGCC} \
             KBUILD_CFLAGS_KERNEL="-mlong-calls -fno-builtin-bcmp -fno-builtin-stpcpy" \
             KBUILD_VERBOSE=1 \
             savedefconfig

push:
	scp ${OBJ_DIR}/vmlinux.bin aus-rpi:/home/ubuntu/hexagon/startup
	scp sm7325dsp.dtb rpi:/home/ubuntu/hexagon/startup
pushk:
	scp ${OBJ_DIR}/vmlinux.bin rpi:/home/ubuntu/hexagon/startup
pushd:
	scp sm7325dsp.dtb rpi:/home/ubuntu/hexagon/startup

clean:
	rm -rf $(OBJ_DIR) sm7325dsp.dtb
