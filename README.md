# x-ray

gcc -g -O0 -Wall -Wextra -fsanitize=address,undefined main.c -o xray && ./xray $$