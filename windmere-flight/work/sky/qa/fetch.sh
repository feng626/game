#!/bin/bash
set -eu
for a in "$@"
do
  for kind in diff nor_gl
  do
    path="assets/${a}_${kind}.jpg"
    if [ ! -s "$path" ]; then
      curl --fail --silent --show-error --location --retry 1 --max-time 45 "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/${a}/${a}_${kind}_1k.jpg" --output "$path" || continue
    fi
    file "$path"
  done
done
