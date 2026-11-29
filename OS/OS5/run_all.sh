#!/bin/bash
# Все команды, по которым сделаны скриншоты (вариант 6).
# Использование: bash run_all.sh   (в папке со всеми файлами)
gcc -Wall -Wextra lab5.c -o lab5 || exit 1
gcc -Wall -Wextra lab5_part1.c -o lab5_part1 || exit 1
run() { echo "user@ubuntu:~\$ $1"; bash -c "$1"; }
echo "=== 1. Часть I ==="
run "cat file1 | ./lab5_part1"
run "cat file1 | sort | head -3 | ./lab5_part1"
echo "=== 2. Часть II ==="
run "cat var_test | ./lab5"
echo "=== 3. Конвейеры ==="
run "head -n 8 var_test | ./lab5"
run "tail -n 4 var_test | ./lab5"
run "sort -k4 var_test | ./lab5 | head -n 3"
run "cat var_test | ./lab5 | sort -k9 | tail -n 2"
echo "=== 4. Часть III ==="
run "cat var_test | ./lab5 >/dev/null"
run "ls files_*"
run "cat files_student.txt"
run "cat files_www-data.txt"
run "head -n 4 files_root.txt"
echo "=== 5. strace ==="
run "strace -o trace.txt ./lab5 < var_small >/dev/null"
run "sed -n '/read(0/,\$p' trace.txt"
echo "=== 6. Реальный /var ==="
run "ls -l /var | ./lab5"
