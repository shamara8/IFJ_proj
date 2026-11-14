/*
 * test_parser.c - testy pre parser (parser.c + scanner.c + ast.c + stack.c + symtable.c)
 *
 * Kazdy test = kratky zdrojovy program (retazec). Test ho prejde cez scanner a parser
 * a porovna vysledny AST s ocakavanym zapisom v zatvorkach, napr.
 *     "(program (main main () ->Unit (block (var x 5) (assign x (+ x 1)))))"
 * Specialne ocakavania:
 *     OK  - program sa musi nacitat bez chyby (tvar stromu sa nekontroluje)
 *     ERR - parser musi skoncit s kodom 2 (syntakticka chyba); pad (SIGSEGV...) = FAIL
 *
 * Bez fork(): bez argumentov spusti kazdy test ako samostatny proces (zavola sam seba
 * s nazvom testu), takze exit(2) z parsera alebo pad nezhodi cely beh. Funguje na
 * Windows (MinGW/PowerShell) aj na Linuxe/WSL.
 *
 * Spustenie (Makefile):  mingw32-make test-parser      (alebo make test-parser)
 * Jeden test:            .\test_parser.exe string_literal
 * Zoznam testov:         .\test_parser.exe --list
 */

// Test je AI generated, pouzite len na overenie funkcionality
// Neni zarucena spravnost, prompt: make test 

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include "parser.h"

#ifdef _WIN32
#define NULL_DEVICE "NUL"
#else
#define NULL_DEVICE "/dev/null"
#endif

/* ================= vypis AST do textu ================= */
static const char *tname(dataType t)
{
    switch (t) {
    case typeInt:    return "Int";
    case typeDouble: return "Double";
    case typeString: return "String";
    case typeBool:   return "Bool";
    case typeUnit:   return "Unit";
    default:         return "?";
    }
}

static const char *opname(tokenType t)
{
    switch (t) {
    case TOK_PLUS: return "+";   case TOK_MINUS: return "-";
    case TOK_MUL: return "*";    case TOK_DIV: return "/";
    case TOK_LT: return "<";     case TOK_GT: return ">";
    case TOK_LE: return "<=";    case TOK_GE: return ">=";
    case TOK_EQ: return "==";    case TOK_NEQ: return "!=";
    case TOK_AND: return "&&";   case TOK_OR: return "||";
    case TOK_DOT: return ".";    case TOK_NOT: return "!";
    case TOK_UNARY_PLUS: return "u+";
    case TOK_UNARY_MINUS: return "u-";
    default: return "?op";
    }
}

static void ap(char *buf, size_t cap, const char *fmt, ...)
{
    size_t n = strlen(buf);
    if (n >= cap) return;
    va_list a;
    va_start(a, fmt);
    vsnprintf(buf + n, cap - n, fmt, a);
    va_end(a);
}

static void dump(const ASTNode *n, char *b, size_t c);

static void dumpList(const NodeList *l, char *b, size_t c)
{
    for (int i = 0; i < l->count; i++) {
        ap(b, c, " ");
        dump(l->items[i], b, c);
    }
}

static void dump(const ASTNode *n, char *b, size_t c)
{
    if (!n) { ap(b, c, "nil"); return; }
    switch (n->type) {
    case nodeProgram:
        ap(b, c, "(program"); dumpList(&n->data.program.funcs, b, c); ap(b, c, ")");
        break;
    case nodeFunction:
        ap(b, c, "(%s %s (", n->data.func.isMain ? "main" : "def",
           n->data.func.name ? n->data.func.name : "nil");
        for (int i = 0; i < n->data.func.params.count; i++) {
            const ASTNode *p = n->data.func.params.items[i];
            ap(b, c, "%s%s:%s", i ? " " : "", p->data.ident.name, tname(p->exprType));
        }
        ap(b, c, ")");
        if (n->data.func.hasRetType) ap(b, c, " ->%s", tname(n->data.func.retType));
        ap(b, c, " "); dump(n->data.func.body, b, c); ap(b, c, ")");
        break;
    case nodeBlock:
        ap(b, c, "(block"); dumpList(&n->data.block.stmts, b, c); ap(b, c, ")");
        break;
    case nodeVar:
        ap(b, c, "(%s %s", n->data.var.isMutable ? "var" : "val", n->data.var.name);
        if (n->data.var.hasDeclType) ap(b, c, " :%s", tname(n->data.var.declType));
        ap(b, c, " "); dump(n->data.var.init, b, c); ap(b, c, ")");
        break;
    case nodeAssign:
        ap(b, c, "(assign %s ", n->data.assign.name); dump(n->data.assign.value, b, c); ap(b, c, ")");
        break;
    case nodeCall:
        ap(b, c, "(call %s", n->data.call.name); dumpList(&n->data.call.args, b, c); ap(b, c, ")");
        break;
    case nodeIf:
        ap(b, c, "(%s ", n->data.ifn.isExpression ? "ifx" : "if");
        dump(n->data.ifn.cond, b, c); ap(b, c, " "); dump(n->data.ifn.thenB, b, c);
        if (n->data.ifn.elseB) { ap(b, c, " "); dump(n->data.ifn.elseB, b, c); }
        ap(b, c, ")");
        break;
    case nodeWhile:
        ap(b, c, "(while "); dump(n->data.whilen.cond, b, c);
        ap(b, c, " "); dump(n->data.whilen.body, b, c); ap(b, c, ")");
        break;
    case nodeFor:
        ap(b, c, "(for %s ", n->data.forn.var); dump(n->data.forn.from, b, c);
        ap(b, c, " %s ", n->data.forn.isInclusive ? "to" : "until"); dump(n->data.forn.to, b, c);
        if (n->data.forn.step) { ap(b, c, " by "); dump(n->data.forn.step, b, c); }
        for (int i = 0; i < n->data.forn.guards.count; i++) {
            ap(b, c, " guard "); dump(n->data.forn.guards.items[i], b, c);
        }
        ap(b, c, " "); dump(n->data.forn.body, b, c); ap(b, c, ")");
        break;
    case nodeReturn:
        ap(b, c, "(return");
        if (n->data.ret.value) { ap(b, c, " "); dump(n->data.ret.value, b, c); }
        ap(b, c, ")");
        break;
    case nodeBinOp:
        ap(b, c, "(%s ", opname(n->data.bin.op)); dump(n->data.bin.left, b, c);
        ap(b, c, " "); dump(n->data.bin.right, b, c); ap(b, c, ")");
        break;
    case nodeUnOp:
        ap(b, c, "(%s ", opname(n->data.un.op)); dump(n->data.un.operand, b, c); ap(b, c, ")");
        break;
    case nodeLiteral:
        switch (n->exprType) {
        case typeInt:    ap(b, c, "%lld", n->data.lit.intVal); break;
        case typeDouble: ap(b, c, "%g", n->data.lit.doubleVal); break;
        case typeString: ap(b, c, "\"%s\"", n->data.lit.strVal ? n->data.lit.strVal : "(null)"); break;
        case typeBool:   ap(b, c, "%s", n->data.lit.boolVal ? "true" : "false"); break;
        default:         ap(b, c, "unit"); break;
        }
        break;
    case nodeIdent:
        ap(b, c, "%s", n->data.ident.name ? n->data.ident.name : "nil");
        break;
    }
}

/* ================= testovacie pripady ================= */
#define ERR "@ERR"   /* ocakavame exit code 2 */
#define OK  "@OK"    /* staci, ze sa program nacita */

#define IMP  "import ifj26.*\n\n"
#define MAIN IMP "@main\ndef main(): Unit =\n"

typedef struct {
    const char *name;
    const char *src;
    const char *expect;
} Case;

static const Case cases[] = {
#include "test_parser_cases.inc"
};
#define N_CASES (sizeof cases / sizeof cases[0])

/* ================= beh jedneho testu (v potomkovi) ================= */
static int run_case(const Case *c)
{
    int expectErr = strcmp(c->expect, ERR) == 0;
    int expectOk = strcmp(c->expect, OK) == 0;

    if (!freopen(NULL_DEVICE, "w", stdout)) return 4;
    if (expectErr && !freopen(NULL_DEVICE, "w", stderr)) return 4; /* hlasku parsera nechceme vidiet */

    char *src = malloc(strlen(c->src) + 1);
    strcpy(src, c->src);

    Scanner *s = scannerCtor(src);
    if (!s) return 5;
    Parser p;
    parserInit(&p, s, NL_OPTIONAL);
    ASTNode *root = parseProgram(&p);   /* pri syntaktickej chybe sa tu skonci exit(2) */

    if (expectErr) return 10;           /* mal skoncit chybou, ale presiel */

    int rc = 0;
    if (!expectOk) {
        static char out[16384];
        out[0] = '\0';
        dump(root, out, sizeof out);
        if (strcmp(out, c->expect) != 0) {
            fprintf(stderr, "    ocakavane: %s\n    ziskane:   %s\n", c->expect, out);
            rc = 1;
        }
    }
    NodeFree(root);
    parserFree(&p);
    scannerDtor(s);
    free(src);
    return rc;
}

/* ================= spustac ================= */
int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "--list") == 0) {
        for (size_t i = 0; i < N_CASES; i++) printf("%s\n", cases[i].name);
        return 0;
    }
    if (argc >= 2) {                      /* rezim potomka: jeden test */
        for (size_t i = 0; i < N_CASES; i++)
            if (strcmp(cases[i].name, argv[1]) == 0) return run_case(&cases[i]);
        fprintf(stderr, "neznamy test: %s\n", argv[1]);
        return 3;
    }

    int failed = 0;
    for (size_t i = 0; i < N_CASES; i++) {
        char cmd[1024];
#ifdef _WIN32
        snprintf(cmd, sizeof cmd, "\"\"%s\" %s\"", argv[0], cases[i].name);
#else
        snprintf(cmd, sizeof cmd, "\"%s\" %s", argv[0], cases[i].name);
#endif
        fflush(stdout);
        fflush(stderr);
        int rc = system(cmd);
        int code, sig = 0;
#ifdef _WIN32
        code = rc;
#else
        if (WIFEXITED(rc)) code = WEXITSTATUS(rc);
        else { code = -1; sig = WIFSIGNALED(rc) ? WTERMSIG(rc) : 0; }
#endif
        int wantErr = strcmp(cases[i].expect, ERR) == 0;
        int pass = wantErr ? (code == 2) : (code == 0);
        if (pass) {
            printf("[ OK ]   %s\n", cases[i].name);
        } else {
            failed++;
            if (sig)
                printf("[FAIL]   %s (padol na signal %d)\n", cases[i].name, sig);
            else if (wantErr && code == 10)
                printf("[FAIL]   %s (mal skoncit chybou 2, ale program presiel)\n", cases[i].name);
            else if (wantErr)
                printf("[FAIL]   %s (exit code %d, ocakavane 2)\n", cases[i].name, code);
            else
                printf("[FAIL]   %s (exit code %d)\n", cases[i].name, code);
        }
    }
    printf("\n%d testov, %d zlyhalo\n", (int)N_CASES, failed);
    return failed ? 1 : 0;
}
