#!/usr/bin/env bash
set -eu
# 公開VCの指定コミットのみを作業ディレクトリへ展開する。
repo=${1:?path to vector-calculator clone}
dest=$(mktemp -d)
git -C "$repo" archive 0fa6d00b850138378597e3ff4dccd3723caf7008 src/main/java | tar -xf - -C "$dest"
cp=$(find "$HOME/.m2/repository" \( -name 'lombok-*.jar' -o -name 'jakarta.xml.bind-api*.jar' \) | paste -sd:)
javac --release 21 -proc:full -cp "$cp" -d "$dest/classes" "$dest"/src/main/java/com/vectorcalculator/*.java "$(dirname "$0")/Sweep.java"
jar cf "$dest/sweep.jar" -C "$dest/classes" .
java -cp "$dest/sweep.jar" com.vectorcalculator.Sweep 40 20 > "$dest/check.csv"
echo "$dest"
