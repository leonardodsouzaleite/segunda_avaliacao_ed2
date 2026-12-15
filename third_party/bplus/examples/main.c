#include "bmais.h"

#include <stdio.h>

int main(void)
{
    BMais arvore;
    tItem item;

    if (!bmais_abrir(&arvore, "arvore.dat", "raiz.dat"))
        return 1;

    bmais_limpar(&arvore); /* somente para reiniciar o exemplo */

    bmais_inserir(&arvore, (tItem){20, {0}, 0});
    bmais_inserir(&arvore, (tItem){5, {0}, 0});
    bmais_inserir(&arvore, (tItem){30, {0}, 0});
    bmais_inserir(&arvore, (tItem){10, {0}, 0});
    bmais_inserir(&arvore, (tItem){15, {0}, 0});

    bmais_remover(&arvore, 20);

    if (bmais_buscar(&arvore, 10, &item))
        printf("Encontrado: %d\n", item.chave);

    bmais_fechar(&arvore);

    return 0;
}