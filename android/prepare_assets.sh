#!/bin/sh
# Copia os assets do jogo para dentro do APK (o caminho no APK fica assets/assets/..., igual ao do PC: "assets/map_sf/...").
set -e
cd "$(dirname "$0")"
rm -rf app/src/main/assets/assets
mkdir -p app/src/main/assets
cp -r ../assets app/src/main/assets/assets
echo "Assets copiados. Agora: gradle :app:assembleDebug  (ou :app:assembleRelease / :app:bundleRelease)"
