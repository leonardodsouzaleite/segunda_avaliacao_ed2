CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Iinclude
LDFLAGS = -lSDL2

all:
@mkdir -p build
@echo "Estrutura pronta. Adicione alvos de compilacao conforme os modulos."

clean:
rm -rf build
