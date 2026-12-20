set -e
sed -e "s/ls(65)/ls($1)/g" -e "s/ls(121)/ls(${2:-121})/" -e "s/0.11;267.1/0.11;${3:-267.1}/" later.tsv > KFRCascade5.tsv
python3 "${KFR_TSV_TAS:?}" -s KFRCascade5.tsv test.stas
cp test.stas "${KFR_STAS:?}"
python3 -B -c 'import lunakit as l;assert not l.yuzu_lunakit_load("KFRCascade5.stas")["result"]'
python3 -B qtwatch.py "later$1-${2:-121}" | tail -7
