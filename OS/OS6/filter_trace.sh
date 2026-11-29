#!/bin/bash
# Оставляет в трассе только строки про разделяемую память и сигналы
grep -E 'lab6_|ftruncate|MAP_SHARED|SIGUSR|sigtimedwait|clone|wait4|unlink' "$1" \
 | sed -e 's/|O_NOFOLLOW|O_CLOEXEC//' -e 's/, child_stack=NULL//' \
       -e 's/, child_tidptr.*//' -e 's/{si_signo.*/{...}/' | cut -c1-90
