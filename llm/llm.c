/*
 * simple_llm_utf8.c
 * UTF-8 版本：不使用 wchar_t，支持中文（通过 UTF-8 -> codepoints）
 * 编译: gcc -std=c11 -O2 -o llm_utf8.exe simple_llm_utf8.c
 * 运行: ./llm_utf8.exe
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
#endif

/* ---------- small helpers ---------- */

static void set_utf8_console_output_if_windows(void) {
#if defined(_WIN32)
    /* 只设置输出编码以便打印 UTF-8 中文（不改输入编码以避免 wide-char 问题） */
    SetConsoleOutputCP(CP_UTF8);
#endif
}

/* trim newline and spaces */
static void trim_newline(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r' || s[n-1] == ' ' || s[n-1] == '\t'))
        s[--n] = '\0';
}

/* strdup for portability */
static char *strdup_portable(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

/* ---------- UTF-8 -> Unicode codepoints conversion ---------- */
/* returns dynamically allocated array of uint32_t; length is out_len; NULL on error */
#include <stdint.h>
static uint32_t *utf8_to_codepoints(const char *s, size_t *out_len) {
    if (!s) { *out_len = 0; return NULL; }
    size_t cap = 64, len = 0;
    uint32_t *arr = malloc(cap * sizeof(uint32_t));
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        uint32_t cp = 0;
        if (*p < 0x80) {
            cp = *p++;
        } else if ((*p & 0xE0) == 0xC0) {
            if (p[1] == 0) break;
            cp = ((p[0] & 0x1F) << 6) | (p[1] & 0x3F);
            p += 2;
        } else if ((*p & 0xF0) == 0xE0) {
            if (p[1] == 0 || p[2] == 0) break;
            cp = ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
            p += 3;
        } else if ((*p & 0xF8) == 0xF0) {
            if (p[1] == 0 || p[2] == 0 || p[3] == 0) break;
            cp = ((p[0] & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
            p += 4;
        } else {
            /* invalid byte, skip */
            p++;
            continue;
        }
        if (len + 1 > cap) {
            cap *= 2;
            arr = realloc(arr, cap * sizeof(uint32_t));
        }
        arr[len++] = cp;
    }
    *out_len = len;
    return arr;
}

/* Levenshtein on codepoint arrays */
static int levenshtein_cp(const uint32_t *a, size_t na, const uint32_t *b, size_t nb) {
    if (!a || !b) return 9999;
    size_t m = na, n = nb;
    if (m == 0) return (int)n;
    if (n == 0) return (int)m;
    int *v0 = malloc((n + 1) * sizeof(int));
    int *v1 = malloc((n + 1) * sizeof(int));
    for (size_t j = 0; j <= n; ++j) v0[j] = (int)j;
    for (size_t i = 0; i < m; ++i) {
        v1[0] = (int)(i + 1);
        for (size_t j = 0; j < n; ++j) {
            int cost = (a[i] == b[j]) ? 0 : 1;
            int deletion = v0[j + 1] + 1;
            int insertion = v1[j] + 1;
            int substitution = v0[j] + cost;
            int best = deletion < insertion ? deletion : insertion;
            if (substitution < best) best = substitution;
            v1[j + 1] = best;
        }
        memcpy(v0, v1, (n + 1) * sizeof(int));
    }
    int dist = v1[n];
    free(v0);
    free(v1);
    return dist;
}

/* wrapper: compute levenshtein distance between two UTF-8 C strings */
static int levenshtein_utf8(const char *s1, const char *s2) {
    size_t n1=0,n2=0;
    uint32_t *a = utf8_to_codepoints(s1 ? s1 : "", &n1);
    uint32_t *b = utf8_to_codepoints(s2 ? s2 : "", &n2);
    int d = levenshtein_cp(a,b,n1,n2); /* note: fix below after signature change */
    /* OOPS: correct call is levenshtein_cp(a,n1,b,n2) - fix: */
    d = levenshtein_cp(a, n1, b, n2);
    free(a); free(b);
    return d;
}

/* ---------- Knowledge base ---------- */

typedef struct {
    char *q;
    char *a;
} KnowledgeItem;

static KnowledgeItem *kb = NULL;
static size_t kb_count = 0, kb_cap = 0;

static void kb_init(void) {
    kb_cap = 32; kb_count = 0;
    kb = malloc(kb_cap * sizeof(KnowledgeItem));
}

static void kb_add(const char *q, const char *a) {
    if (!q || !a) return;
    if (kb_count >= kb_cap) {
        kb_cap *= 2;
        kb = realloc(kb, kb_cap * sizeof(KnowledgeItem));
    }
    kb[kb_count].q = strdup_portable(q);
    kb[kb_count].a = strdup_portable(a);
    kb_count++;
}

static void kb_free(void) {
    for (size_t i=0;i<kb_count;i++){
        free(kb[i].q);
        free(kb[i].a);
    }
    free(kb);
    kb = NULL; kb_count = kb_cap = 0;
}

/* save/load as UTF-8 text: question=answer per line */
static void kb_save(const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    for (size_t i=0;i<kb_count;i++){
        fprintf(f, "%s=%s\n", kb[i].q, kb[i].a);
    }
    fclose(f);
}

static void kb_load(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return;
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char *q = line;
        char *a = eq + 1;
        kb_add(q, a);
    }
    fclose(f);
}

/* ---------- preset rules ---------- */
typedef struct { const char *pattern; const char *response; } Rule;
static Rule rules[] = {
    {"你好", "你好呀！有什么想聊的吗？"},
    {"你是谁", "我是一个C语言写的对话AI~"},
    {"你会什么", "我会聊天，还能学习新知识！"},
    {"天气", "我虽然不能看天气，但希望你那边是晴天 ☀"},
    {"笑话", "为什么程序员喜欢黑暗模式？因为光会吸引 bug！"},
    {NULL, NULL}
};

/* ---------- find in kb by fuzzy matching ---------- */
static const char *kb_find_fuzzy(const char *input) {
    if (!input) return NULL;
    int best = 999999; ssize_t best_i = -1;
    for (size_t i=0;i<kb_count;i++) {
        int d = levenshtein_utf8(input, kb[i].q);
        if (d < best) { best = d; best_i = (ssize_t)i; }
    }
    /* threshold: use relative measure; small strings require small threshold */
    if (best_i >= 0 && best <= 2) return kb[best_i].a;
    return NULL;
}

/* ---------- reply selection ---------- */
static const char *get_reply(const char *input) {
    if (!input) return "我没听清楚。";

    /* 1. knowledge base fuzzy */
    const char *k = kb_find_fuzzy(input);
    if (k) return k;

    /* 2. preset rules: substring or fuzzy */
    for (size_t i=0; rules[i].pattern; i++) {
        if (strstr(input, rules[i].pattern) != NULL) return rules[i].response;
        if (levenshtein_utf8(input, rules[i].pattern) <= 2) return rules[i].response;
    }

    /* 3. fallback */
    static const char *fallbacks[] = {
        "这个问题我还不会，你可以教我吗？",
        "听起来很有趣，我还没学到那部分。",
        "或许你可以告诉我更多？",
        "我不太确定，但我愿意学习！",
        "这问题有点难，我再想想。"
    };
    return fallbacks[rand() % (sizeof(fallbacks)/sizeof(fallbacks[0]))];
}

/* ---------- learning mode ---------- */
static void learning_mode(void) {
    char q[512], a[512];
    printf("\n=== 学习模式（输入 '退出学习' 返回） ===\n");
    for (;;) {
        printf("问题: ");
        if (!fgets(q, sizeof(q), stdin)) break;
        trim_newline(q);
        if (strcmp(q, "退出学习") == 0) { printf("已退出学习模式。\n"); return; }
        if (q[0] == '\0') { printf("问题不能为空。\n"); continue; }

        printf("答案: ");
        if (!fgets(a, sizeof(a), stdin)) break;
        trim_newline(a);
        if (a[0] == '\0') { printf("答案不能为空。\n"); continue; }

        kb_add(q, a);
        kb_save("knowledge.txt");
        printf("学会了！\n\n");
    }
}

/* ---------- main chat loop ---------- */
int main(void) {
    set_utf8_console_output_if_windows();
    srand((unsigned)time(NULL));
    kb_init();
    kb_load("knowledge.txt");
    /* add some initial KB if empty */
    if (kb_count == 0) {
        kb_add("C语言", "C语言是一种通用的编程语言，广泛应用于系统编程。");
        kb_add("中文", "中文是世界上最古老的语言之一，使用汉字书写。");
        kb_add("编程", "编程是用计算机语言告诉计算机做什么的过程。");
    }

    printf("===== 简单 UTF-8 对话助手 =====\n");
    printf("命令：退出 / 学习模式 / 显示知识 / 清屏 / 时间\n\n");

    char input[512];
    for (;;) {
        printf("\n你: ");
        if (!fgets(input, sizeof(input), stdin)) { /* EOF */ break; }
        trim_newline(input);
        if (input[0] == '\0') { continue; }

        if (strcmp(input, "退出") == 0) {
            printf("助手: 再见！\n");
            break;
        } else if (strcmp(input, "学习模式") == 0) {
            learning_mode();
            continue;
        } else if (strcmp(input, "清屏") == 0) {
#if defined(_WIN32)
            system("cls");
#else
            system("clear");
#endif
            continue;
        } else if (strcmp(input, "显示知识") == 0) {
            printf("\n当前知识库：\n");
            for (size_t i=0;i<kb_count;i++){
                printf(" [%zu] %s -> %s\n", i+1, kb[i].q, kb[i].a);
            }
            continue;
        } else if (strcmp(input, "时间") == 0) {
            time_t now = time(NULL);
            struct tm *t = localtime(&now);
            printf("助手: 当前时间是 %02d:%02d:%02d\n", t->tm_hour, t->tm_min, t->tm_sec);
            continue;
        }

        const char *reply = get_reply(input);
        printf("助手: %s\n", reply);
    }

    kb_save("knowledge.txt");
    kb_free();
    return 0;
}
