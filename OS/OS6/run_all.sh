#!/bin/bash
# Команды, по которым сделаны скриншоты (лаба 6, вариант 10).
# Использование: bash run_all.sh   (нужны gcc и strace)
gcc -Wall -Wextra lab6.c -o lab6 -lrt -lm || exit 1
run() { echo "user@ubuntu:~\$ $1"; bash -c "$1" 2>&1; }
echo "=== 1. Катеты 3 и 4 ==="
run "echo '3 4' | ./lab6"
echo "=== 2. Другие катеты ==="
run "echo '5 12' | ./lab6"
run "echo '1 1' | ./lab6"
echo "=== 3. Неверный ввод ==="
run "echo '-3 4' | ./lab6; echo \"код возврата: \$?\""
run "echo 'abc' | ./lab6; echo \"код возврата: \$?\""
echo "=== 4. Разделяемая память во время работы ==="
(sleep 2; echo '3 4') | ./lab6 > out.txt &
sleep 1
run "ls -l /dev/shm/lab6_triangle"
wait
run "ls /dev/shm/lab6_triangle"
run "cat out.txt"
echo "=== 5. strace ==="
run "echo '3 4' | strace -f -o trace.txt ./lab6 > /dev/null"
run "bash filter_trace.sh trace.txt"
