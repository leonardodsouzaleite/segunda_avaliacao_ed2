#include "bmais.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static long tamanho_arquivo(const char *caminho) {
    struct stat st;
    assert(stat(caminho, &st) == 0);
    return (long)st.st_size;
}

static void preencher_item(tItem *item, int chave) {
    memset(item, 0, sizeof(*item));
    item->chave = chave;
    snprintf((char *)item->dados, sizeof(item->dados), "payload-%d", chave);
    item->tamanhoDados = (int)strlen((char *)item->dados);
}

static void testar_criacao_busca_persistencia_e_copia(void) {
    BMais arvore = {0};
    tItem item;
    const char *dados = "s02_nos.dat";
    const char *raiz = "s02_raiz.dat";

    unlink(dados);
    unlink(raiz);
    assert(bmais_abrir(&arvore, dados, raiz));
    assert(tamanho_arquivo(dados) == 0);
    assert(fflush(arvore.arquivo_raiz) == 0);
    assert(tamanho_arquivo(raiz) == (long)sizeof(int));
    assert(!bmais_buscar(&arvore, 17, &item));

    /* O conjunto inicial de chaves exercita divisões de folhas. */
    for (int chave = 0; chave < 500; ++chave) {
        preencher_item(&item, chave);
        assert(bmais_inserir(&arvore, item));
    }

    const int chaves[] = {0, 250, 499};
    for (size_t i = 0; i < sizeof(chaves) / sizeof(chaves[0]); ++i) {
        char esperado[64];
        memset(&item, 0, sizeof(item));
        assert(bmais_buscar(&arvore, chaves[i], &item));
        assert(item.chave == chaves[i]);
        snprintf(esperado, sizeof(esperado), "payload-%d", chaves[i]);
        assert(strcmp((char *)item.dados, esperado) == 0);
        assert(item.tamanhoDados == (int)strlen(esperado));
    }
    assert(!bmais_buscar(&arvore, 999999, &item));
    assert(bmais_buscar(&arvore, 42, NULL));

    /* O buffer de saída pertence ao chamador e não deve ser invalidado por novas buscas/escritas. */
    tItem resultado_preservado;
    memset(&resultado_preservado, 0, sizeof(resultado_preservado));
    assert(bmais_buscar(&arvore, 42, &resultado_preservado));
    for (int chave = 500; chave < 750; ++chave) {
        preencher_item(&item, chave);
        assert(bmais_inserir(&arvore, item));
    }
    assert(resultado_preservado.chave == 42);
    assert(strcmp((char *)resultado_preservado.dados, "payload-42") == 0);

    bmais_fechar(&arvore);
    memset(&arvore, 0, sizeof(arvore));
    assert(bmais_abrir(&arvore, dados, raiz));
    memset(&item, 0, sizeof(item));
    assert(bmais_buscar(&arvore, 749, &item));
    assert(item.chave == 749);
    assert(strcmp((char *)item.dados, "payload-749") == 0);
    assert(!bmais_buscar(&arvore, 750, &item));
    bmais_fechar(&arvore);

    assert(tamanho_arquivo(dados) % 104016L == 0);
    assert(tamanho_arquivo(raiz) == (long)sizeof(int));
    printf("PASS: 750 insercoes, splits, buscas (primeira/intermediaria/ultima/inexistente), item=NULL, copia e persistencia.\n");
    printf("INFO: arquivo de nos = %ld bytes; arquivo raiz = %ld bytes.\n",
           tamanho_arquivo(dados), tamanho_arquivo(raiz));
}

static void testar_abertura_cria_arquivos_ausentes(void) {
    BMais arvore = {0};
    unlink("s02_novo.dat");
    unlink("s02_nova_raiz.dat");
    assert(bmais_abrir(&arvore, "s02_novo.dat", "s02_nova_raiz.dat"));
    assert(fflush(arvore.arquivo_raiz) == 0);
    assert(tamanho_arquivo("s02_novo.dat") == 0);
    assert(tamanho_arquivo("s02_nova_raiz.dat") == (long)sizeof(int));
    bmais_fechar(&arvore);
    puts("PASS: bmais_abrir cria os dois arquivos quando eles nao existem.");
}

static void testar_raiz_truncada(void) {
    BMais arvore = {0};
    FILE *fp = fopen("s02_raiz_invalida.dat", "wb");
    assert(fp != NULL);
    assert(fputc(0x7f, fp) != EOF);
    assert(fclose(fp) == 0);
    fp = fopen("s02_nos_vazios.dat", "wb");
    assert(fp != NULL);
    assert(fclose(fp) == 0);
    assert(!bmais_abrir(&arvore, "s02_nos_vazios.dat", "s02_raiz_invalida.dat"));
    puts("PASS: arquivo de raiz truncado e rejeitado.");
}

int main(void) {
    testar_criacao_busca_persistencia_e_copia();
    testar_abertura_cria_arquivos_ausentes();
    testar_raiz_truncada();
    puts("TODOS OS TESTES S0.2 PASSARAM");
    return 0;
}
