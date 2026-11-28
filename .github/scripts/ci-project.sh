ci_dependencies(){
  sudo apt-get install -y --no-install-recommends libcurl4-openssl-dev libssl-dev
}
ci_build(){
  cmake -S "$CI_ROOT" -B "$CI_BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -Dlibobs_DIR="$CI_SDK/lib/cmake/libobs" -Dobs-frontend-api_DIR="$CI_SDK/lib/cmake/obs-frontend-api" \
      -DENABLE_QT=ON -DENABLE_FRONTEND_API=ON -DUSE_SYSTEM_CURL=ON -DUSE_SYSTEM_PUGIXML=OFF
  cmake --build "$CI_BUILD" --parallel 4
}
ci_test(){
  python3 "$CI_ROOT/tests/run-http-policy-test.py"
  for name in worker-state snapshot; do
    c++ -std=c++17 -pthread -I"$CI_ROOT/src" -I"$CI_ROOT/vendor/nlohmann-json" "$CI_ROOT/tests/$name-test.cpp" -o "$CI_WORK/$name"
    "$CI_WORK/$name"
  done
}
ci_stage(){
  mkdir "$CI_WORK/install"
  DESTDIR="$CI_WORK/install" cmake --install "$CI_BUILD" --prefix /package
  mapfile -t binaries < <(find "$CI_WORK/install" -type f -name "$MODULE.so")
  [[ "${#binaries[@]}" == 1 ]]
  mapfile -t locales < <(find "$CI_WORK/install" -type f -path '*/locale/en-US.ini')
  [[ "${#locales[@]}" == 1 ]]
  data="$(dirname "$(dirname "${locales[0]}")")"
  dest="$CI_STAGE/$MODULE"
  rel=bin/64bit; [[ "$CI_LAYOUT" != modern ]] || rel=.
  mkdir -p "$dest/$rel"
  cp "${binaries[0]}" "$dest/$rel/$MODULE.so"
  cp -a "$data" "$dest/data"
  cmp "$CI_ROOT/data/locale/en-US.ini" "$dest/data/locale/en-US.ini"
  cp "$CI_ROOT/LICENSE" "$dest/LICENSE"
}
