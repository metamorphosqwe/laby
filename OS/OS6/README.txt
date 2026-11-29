ЛАБА 6, ВАРИАНТ 10 (разделяемая память, катеты -> наименьший острый угол)
  lab6.c            - программа (версия из отчёта)
  lab6_commented.c  - то же с комментариями (для защиты)
  filter_trace.sh   - оставляет в трассе strace нужные строки
  run_all.sh        - выполняет все команды из скриншотов

Сборка:  gcc -Wall -Wextra lab6.c -o lab6 -lrt -lm
Запуск:  ./lab6          (вводишь два катета, например: 3 4)
         echo "3 4" | ./lab6
Быстро:  bash run_all.sh   (sudo apt install gcc strace)
Если программа оборвалась и остался объект: rm /dev/shm/lab6_triangle
