# Reconstructing the full kernel tree

`hexagon/` in this repo is a flattened, history-stripped snapshot of a Linux
kernel checkout, to keep this repo lightweight. The full upstream history
(multi-GB) lives at:

    https://kernel.googlesource.com/pub/scm/linux/kernel/git/bcain/linux

`hexagon/` was taken at branch `mathbern/qemu_boot`, tip commit:

    e04e3c368fd2ebc7cddfa597a32408d0ea8fb911

with 4 additional local commits applied on top (RubikPI board support),
provided here as patches in `hexagon-patches/`.

## To reconstruct the exact tree (with full history)

```sh
git clone https://kernel.googlesource.com/pub/scm/linux/kernel/git/bcain/linux
cd linux
git checkout e04e3c368fd2ebc7cddfa597a32408d0ea8fb911
git am ../hexagon-patches/*.patch
```

This reproduces the working tree under `hexagon/` byte-for-byte, with full
upstream git history available locally.

## To reconstruct just the tree (no history, fast)

```sh
git clone --depth 1 --branch mathbern/qemu_boot \
  https://kernel.googlesource.com/pub/scm/linux/kernel/git/bcain/linux hexagon
```
