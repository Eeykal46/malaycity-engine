#!/bin/bash
# Bash, tools/net_test/check_server_log.sh, Linux. Semak log server lawan senarai corak satu fasa.
#
#   tools/net_test/check_server_log.sh <server.log> <fail semakan>
#
# Setiap baris fail semakan: "<n>+ <corak grep>" = sekurang-kurangnya n baris, "<n> <corak grep>" = tepat n baris; '#' =
# komen. Keluar 1 kalau ada yang gagal.
failed=0
while read -r count pattern; do
  case $count in ""|\#*) continue;; esac
  n=$(grep -c -- "$pattern" "$1")
  case $count in
    *+) want=${count%+}; test "$n" -ge "$want"; ok=$?; need="need $want";;
    *) want=$count; test "$n" -eq "$want"; ok=$?; need="need exactly $want";;
  esac
  if [ $ok -eq 0 ]; then echo "CHECK server \"$pattern\" x$n PASS"
  else echo "CHECK server \"$pattern\" x$n ($need) FAIL"; failed=1; fi
done < "$2"
exit $failed
