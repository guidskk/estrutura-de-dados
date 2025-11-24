#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "expressao.h"

#define MAXSTACK 1024
#define MAXTOKENLEN 128
#define MAXSTR 512

static int isNumberToken(const char *t) {
    if (!t || !*t) return 0;
    char *end;
    strtod(t, &end);
    return (*end == '\0');
}

static int isFunctionToken(const char *t) {
    if (!t) return 0;
    if (strcasecmp(t, "raiz") == 0) return 1;
    if (strcasecmp(t, "sen") == 0) return 1;
    if (strcasecmp(t, "cos") == 0) return 1;
    if (strcasecmp(t, "tg") == 0) return 1;
    if (strcasecmp(t, "log") == 0) return 1;
    return 0;
}

static int isOperatorToken(const char *t) {
    if (!t) return 0;
    return (strlen(t) == 1 && strchr("+-*/%^", t[0]) != NULL);
}


char * getFormaInFixa(char *Str) {
    static char resultado[MAXSTR];
    resultado[0] = '\0';
    if (!Str) return resultado;
    char *tokens[MAXSTACK];
    int top = 0;

    char buf[MAXSTR];
    strncpy(buf, Str, MAXSTR-1); buf[MAXSTR-1] = '\0';
    char *tok = strtok(buf, " ");
    while (tok) {
        if (isNumberToken(tok)) {
            tokens[top++] = strdup(tok);
        } else if (isFunctionToken(tok)) {
            if (top < 1) { 
                snprintf(resultado, MAXSTR, "ERRO: função sem operando");
                for (int i=0;i<top;i++) free(tokens[i]);
                return resultado;
            }
            char *a = tokens[--top];
            int len = strlen(a) + strlen(tok) + 4;
            char *s = malloc(len);
            snprintf(s, len, "%s(%s)", tok, a);
            free(a);
            tokens[top++] = s;
        } else if (isOperatorToken(tok)) {
            if (top < 2) {
                snprintf(resultado, MAXSTR, "ERRO: operador sem operandos");
                for (int i=0;i<top;i++) free(tokens[i]);
                return resultado;
            }
            char *b = tokens[--top];
            char *a = tokens[--top];
            int len = strlen(a) + strlen(b) + strlen(tok) + 5;
            char *s = malloc(len);
            snprintf(s, len, "(%s %s %s)", a, tok, b);
            free(a); free(b);
            tokens[top++] = s;
        } else {
            tokens[top++] = strdup(tok);
        }
        tok = strtok(NULL, " ");
    }

    if (top == 1) {
        strncpy(resultado, tokens[0], MAXSTR-1);
        resultado[MAXSTR-1] = '\0';
        free(tokens[0]);
    } else {
        snprintf(resultado, MAXSTR, "ERRO: pilha com %d elementos após conversão", top);
        for (int i=0;i<top;i++) free(tokens[i]);
    }
    return resultado;
}


float getValorPosFixa(char *StrPosFixa) {
    if (!StrPosFixa) return 0.0f;
    double stackd[MAXSTACK];
    int top = 0;

    char buf[MAXSTR];
    strncpy(buf, StrPosFixa, MAXSTR-1); buf[MAXSTR-1] = '\0';
    char *tok = strtok(buf, " ");
    while (tok) {
        if (isNumberToken(tok)) {
            double v = strtod(tok, NULL);
            stackd[top++] = v;
        } else if (isFunctionToken(tok)) {
            if (top < 1) { return NAN; }
            double a = stackd[--top];
            double res = 0.0;

            if (strcasecmp(tok, "raiz") == 0) {
                res = (a < 0) ? NAN : sqrt(a);
            } else if (strcasecmp(tok, "sen") == 0) {
                res = sin(a * M_PI / 180.0);
            } else if (strcasecmp(tok, "cos") == 0) {
                res = cos(a * M_PI / 180.0);
            } else if (strcasecmp(tok, "tg") == 0) {
                res = tan(a * M_PI / 180.0);
            } else if (strcasecmp(tok, "log") == 0) {
                res = (a <= 0) ? NAN : log10(a);
            }

            stackd[top++] = res;
        } else if (isOperatorToken(tok)) {
            if (top < 2) return NAN;
            double b = stackd[--top];
            double a = stackd[--top];
            double res = 0.0;
            switch (tok[0]) {
                case '+': res = a + b; break;
                case '-': res = a - b; break;
                case '*': res = a * b; break;
                case '/': res = (b == 0.0) ? NAN : a / b; break;
                case '%': res = fmod(a, b); break;
                case '^': res = pow(a, b); break;
            }
            stackd[top++] = res;
        } else {
            return NAN;
        }
        tok = strtok(NULL, " ");
    }

    return (top == 1) ? (float)stackd[0] : NAN;
}


static int prioridade(char op) {
    switch (op) {
        case '^': return 4;
        case '*': case '/': case '%': return 3;
        case '+': case '-': return 2;
    }
    return 0;
}

float getValorInFixa(char *StrInf) {
    char posfixa[MAXSTR] = "";
    char opstack[MAXSTACK];
    int top = -1;

    char token[MAXTOKENLEN];
    int tpos = 0;

    for (int i = 0; StrInf[i]; i++) {
        char c = StrInf[i];

        if (c == ' ') continue;

        if (isdigit(c)) {
            token[tpos++] = c;
        } else {
            if (tpos > 0) {
                token[tpos] = '\0';
                strcat(posfixa, token);
                strcat(posfixa, " ");
                tpos = 0;
            }

            if (isalpha(c)) {
                char func[16];
                int k=0;
                while (isalpha(StrInf[i])) func[k++] = StrInf[i++];
                func[k]='\0';
                i--;
                strcat(posfixa, func);
                strcat(posfixa, " ");
            } 
            else if (c == '(') {
                opstack[++top] = c;
            }
            else if (c == ')') {
                while (top >= 0 && opstack[top] != '(') {
                    char op = opstack[top--];
                    char s[4]={op,0};
                    strcat(posfixa, s);
                    strcat(posfixa, " ");
                }
                top--;
            }
            else {
                while (top >= 0 &&
                       prioridade(opstack[top]) >= prioridade(c)) {
                    char op = opstack[top--];
                    char s[4]={op,0};
                    strcat(posfixa, s);
                    strcat(posfixa, " ");
                }
                opstack[++top] = c;
            }
        }
    }

    if (tpos > 0) {
        token[tpos] = '\0';
        strcat(posfixa, token);
        strcat(posfixa, " ");
    }

    while (top >= 0) {
        char op = opstack[top--];
        if (op != '(') {
            char s[4]={op,0};
            strcat(posfixa, s);
            strcat(posfixa, " ");
        }
    }

    return getValorPosFixa(posfixa);
}