#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "expressao.h"

#define MAXSTR 512

typedef struct {
    char op[64];
} OpItem;

int is_op_char(char c) {
    return strchr("+-*/%^()", c) != NULL;
}

int is_alpha(char c) {
    return isalpha((unsigned char)c);
}

int prec(const char *op) {
    if (strcasecmp(op, "raiz") == 0) return 5;
    if (strcasecmp(op, "sen") == 0) return 5;
    if (strcasecmp(op, "cos") == 0) return 5;
    if (strcasecmp(op, "tg") == 0) return 5;
    if (strcasecmp(op, "log") == 0) return 5;
    if (strcmp(op, "^") == 0) return 4;
    if (strcmp(op, "*") == 0 || strcmp(op, "/") == 0 || strcmp(op, "%") == 0) return 3;
    if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0) return 2;
    return 0;
}

int is_right_associative(const char *op) {
    return (strcmp(op, "^") == 0);
}

int is_func_token(const char *s) {
    if (!s) return 0;
    return (strcasecmp(s, "raiz")==0 || strcasecmp(s, "sen")==0 || strcasecmp(s, "cos")==0 ||
            strcasecmp(s, "tg")==0 || strcasecmp(s, "log")==0);
}

static int next_token_infix(const char *s, int *pos, char *out) {
    while (s[*pos] && isspace((unsigned char)s[*pos])) (*pos)++;
    if (!s[*pos]) return 0;
    int i = *pos;
    if (is_alpha(s[i])) {
        int j = 0;
        while (s[i] && (is_alpha(s[i]) || s[i]=='_' || isdigit((unsigned char)s[i]))) {
            out[j++] = s[i++]; if (j>=60) break;
        }
        out[j] = '\0';
        *pos = i;
        return 1;
    } else if (isdigit((unsigned char)s[i]) || s[i]=='.' || s[i]==',') {
        int j = 0;
        while (s[i] && (isdigit((unsigned char)s[i]) || s[i]=='.' || s[i]==',')) {
            out[j++]=s[i++]; if (j>=120) break;
        }
        out[j] = '\0';
        *pos = i;
        return 1;
    } else {
        out[0] = s[i];
        out[1] = '\0';
        (*pos)++;
        return 1;
    }
}

void infixa_para_posfixa(const char *infixa, char *posfixa_out, size_t outlen) {
    posfixa_out[0] = '\0';
    OpItem stack[MAXSTR];
    int top = 0;
    char token[128];
    int pos = 0;
    while (next_token_infix(infixa, &pos, token)) {
        if (isdigit((unsigned char)token[0]) || token[0]=='.' || token[0]==',') {
            char tmp[128];
            strncpy(tmp, token, sizeof(tmp)-1); tmp[sizeof(tmp)-1]='\0';
            for (char *p=tmp; *p; ++p) if (*p==',') *p='.';
            if (strlen(posfixa_out) + strlen(tmp) + 2 < outlen) {
                if (posfixa_out[0]) strcat(posfixa_out, " ");
                strcat(posfixa_out, tmp);
            }
        } else if (is_func_token(token)) {
            strncpy(stack[top++].op, token, sizeof(stack[top-1].op)-1);
            stack[top-1].op[sizeof(stack[top-1].op)-1] = '\0';
        } else if (strcmp(token, ",") == 0) {
            while (top > 0 && strcmp(stack[top-1].op, "(") != 0) {
                if (strlen(posfixa_out) + strlen(stack[top-1].op) + 2 < outlen) {
                    strcat(posfixa_out, " ");
                    strcat(posfixa_out, stack[top-1].op);
                }
                top--;
            }
        } else if (strcmp(token, "(") == 0) {
            strncpy(stack[top++].op, token, sizeof(stack[top-1].op)-1);
            stack[top-1].op[sizeof(stack[top-1].op)-1] = '\0';
        } else if (strcmp(token, ")") == 0) {
            while (top > 0 && strcmp(stack[top-1].op, "(") != 0) {
                if (strlen(posfixa_out) + strlen(stack[top-1].op) + 2 < outlen) {
                    strcat(posfixa_out, " ");
                    strcat(posfixa_out, stack[top-1].op);
                }
                top--;
            }
            if (top > 0 && strcmp(stack[top-1].op, "(") == 0) top--;
            if (top > 0 && is_func_token(stack[top-1].op)) {
                if (strlen(posfixa_out) + strlen(stack[top-1].op) + 2 < outlen) {
                    strcat(posfixa_out, " ");
                    strcat(posfixa_out, stack[top-1].op);
                }
                top--;
            }
        } else {
            while (top > 0 && strcmp(stack[top-1].op, "(") != 0 &&
                   ((prec(stack[top-1].op) > prec(token)) ||
                    (prec(stack[top-1].op) == prec(token) && !is_right_associative(token)))) {
                if (strlen(posfixa_out) + strlen(stack[top-1].op) + 2 < outlen) {
                    strcat(posfixa_out, " ");
                    strcat(posfixa_out, stack[top-1].op);
                }
                top--;
            }
            strncpy(stack[top++].op, token, sizeof(stack[top-1].op)-1);
            stack[top-1].op[sizeof(stack[top-1].op)-1] = '\0';
        }
    }
    while (top > 0) {
        if (strcmp(stack[top-1].op, "(") == 0 || strcmp(stack[top-1].op, ")") == 0) {
            top--;
            continue;
        }
        if (strlen(posfixa_out) + strlen(stack[top-1].op) + 2 < outlen) {
            strcat(posfixa_out, " ");
            strcat(posfixa_out, stack[top-1].op);
        }
        top--;
    }
}


void executar_testes() {
    struct { char *pos; char *in; } testes[] = {
        {"3 4 + 5 *", "(3 + 4) * 5"},
        {"7 2 * 4 +", "7 * 2 + 4"},
        {"8 5 2 4 + * +", "8 + (5 * (2 + 4))"},
        {"6 2 / 3 + 4 *", "(6 / 2 + 3) * 4"},
        {"9 5 2 8 * 4 + * +", "9 + (5 * (4 + 8 * 2))"}, 
        {"2 3 + log 5 /", "log(2 + 3) / 5"},
        {"10 log 3 ^ 2 +", "(log10)^3 + 2" }, 
        {"45 60 + 30 cos *", "(45 + 60) * cos(30)"},
        {"0.5 45 sen 2 ^ +", "sen(45)^2 + 0.5"}
    };
    int n = sizeof(testes)/sizeof(testes[0]);
    for (int i=0;i<n;i++) {
        char pos[MAXSTR];
        if (testes[i].pos && strlen(testes[i].pos)>0) {
            strncpy(pos, testes[i].pos, MAXSTR-1);
            pos[MAXSTR-1] = '\0';
        } else {
            infixa_para_posfixa(testes[i].in, pos, sizeof(pos));
        }
        char *inf = getFormaInFixa(pos);
        float val = getValorPosFixa(pos);
        printf("Teste %d\n POS-FIXA: %s\n IN-FIXA: %s\n VALOR: %.6g\n\n", i+1, pos, inf, val);
    }
}

int main() {
    printf("Programa de conversao e avaliacao de expressoes (infixa/prefixa/postfixa)\n");
    printf("Suporta operadores + - * / %% ^ e funcoes: raiz, sen, cos, tg, log\n\n");

    int opc = 0;
    char linha[MAXSTR];
    while (1) {
    printf("Menu:\n");
    printf(" 1) Infixa -> Posfixa\n");
    printf(" 2) Posfixa -> Infixa\n");
    printf(" 3) Avaliar Posfixa\n");
    printf(" 4) Avaliar Infixa\n");      
    printf(" 5) Executar testes exemplares\n"); 
    printf(" 0) Sair\nEscolha: ");

    if (!fgets(linha, sizeof(linha), stdin)) break;
    opc = atoi(linha);

    if (opc == 0) break;

    if (opc == 1) {
        printf("Digite expressao infixa:\n> ");
        if (!fgets(linha, sizeof(linha), stdin)) break;
        linha[strcspn(linha, "\r\n")] = '\0';
        char pos[MAXSTR] = "";
        infixa_para_posfixa(linha, pos, sizeof(pos));
        printf("Posfixa: %s\n\n", pos);

    } else if (opc == 2) {
        printf("Digite expressao posfixa:\n> ");
        if (!fgets(linha, sizeof(linha), stdin)) break;
        linha[strcspn(linha, "\r\n")] = '\0';
        char *inf = getFormaInFixa(linha);
        printf("Infixa: %s\n\n", inf);

    } else if (opc == 3) {
        printf("Digite expressao posfixa:\n> ");
        if (!fgets(linha, sizeof(linha), stdin)) break;
        linha[strcspn(linha, "\r\n")] = '\0';
        float v = getValorPosFixa(linha);
        if (isnan(v)) printf("Resultado: ERRO\n\n");
        else printf("Resultado: %.6g\n\n", v);

    } else if (opc == 4) {  
        printf("Digite expressao infixa:\n> ");
        if (!fgets(linha, sizeof(linha), stdin)) break;
        linha[strcspn(linha, "\r\n")] = '\0';

        char pos[MAXSTR] = "";
        infixa_para_posfixa(linha, pos, sizeof(pos));
        float v = getValorPosFixa(pos);

        printf("Posfixa convertida: %s\n", pos);
        if (isnan(v)) printf("Resultado: ERRO\n\n");
        else printf("Resultado da avaliacao: %.6g\n\n", v);

    } else if (opc == 5) {
        executar_testes();

    } else {
        printf("Opcao invalida.\n");
    }
}
    printf("Encerrando.\n");
    return 0;
}
