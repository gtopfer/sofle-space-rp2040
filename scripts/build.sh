#!/usr/bin/env bash
set -euo pipefail

project_dir=$(cd -- "$(dirname -- "$0")/.." && pwd)
build_dir=${SOFLE_BUILD_DIR:-"$project_dir/.build"}
qmk_dir="$build_dir/vial-qmk"
revision=$(cat "$project_dir/firmware/qmk-revision")

for command_name in qmk arm-none-eabi-gcc; do
    if ! command -v "$command_name" >/dev/null; then
        printf '%s\n' "Ferramenta necessária no PATH: $command_name" >&2
        exit 1
    fi
done

mkdir -p "$build_dir"
if [[ ! -e "$qmk_dir/.git" ]]; then
    git init "$qmk_dir"
    git -C "$qmk_dir" remote add origin https://github.com/vial-kb/vial-qmk.git
    git -C "$qmk_dir" fetch --depth 1 origin "$revision"
    git -C "$qmk_dir" checkout --detach FETCH_HEAD
fi

if [[ $(git -C "$qmk_dir" rev-parse HEAD) != "$revision" ]]; then
    printf '%s\n' "O checkout em $qmk_dir está em outra revisão. Use um diretório de build vazio." >&2
    exit 1
fi

git -C "$qmk_dir" submodule update --init --depth 1
keymap_dir="$qmk_dir/keyboards/sofle/rev1/keymaps/space_rgb"
mkdir -p "$keymap_dir"
cp "$project_dir/firmware/space_rgb/"* "$keymap_dir/"
(
    cd "$qmk_dir"
    make -j"${SOFLE_JOBS:-4}" sofle/rev1:space_rgb CONVERT_TO=rp2040_ce
)

output="$build_dir/sofle-rev1-rp2040-space-rgb.uf2"
cp "$qmk_dir/sofle_rev1_space_rgb_rp2040_ce.uf2" "$output"
printf 'Firmware: %s\n' "$output"
