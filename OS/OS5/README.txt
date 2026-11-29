ВАРИАНТ 6. Положить все файлы в одну папку в Linux.
  lab5.c            - части II и III (версия из отчёта)
  lab5_commented.c  - то же с комментариями (для защиты)
  lab5_part1.c      - часть I (нумерация строк)
  var_test          - тестовые данные в формате `ls -l /var` (я их составил)
  var_small         - 3 первые нужные строки для strace
  file1             - тестовый текст для части I
  run_all.sh        - выполняет все команды из скриншотов

БЫСТРО: bash run_all.sh   (нужны gcc и strace: sudo apt install gcc strace)

ПО ОДНОМУ:
  gcc -Wall -Wextra lab5.c -o lab5
  gcc -Wall -Wextra lab5_part1.c -o lab5_part1
  cat var_test | ./lab5                       # строки с группой не root
  ls -l /var | ./lab5                         # на твоём реальном /var
  cat files_student.txt                       # файлы пользователя
  strace -o trace.txt ./lab5 < var_small >/dev/null
  cat trace.txt
Если trace.txt не появился: strace не установлен или не запустился
(на WSL1 не работает; попробуй sudo strace ...).
