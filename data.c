/* data.c —— 数据结构、文件持久化与内置样题（纯 C 语言） */
#include "data.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#ifdef _WIN32
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MKDIR(path) mkdir(path, 0755)
#endif

/* 【报告代码② 数据结构与文件读写】全局数据定义（与 data.h extern 声明对应） */
User        g_users[MAX_USERS];
int         g_userCount = 0;
Question   *g_qHead = NULL;
ScoreRecord g_scores[MAX_SCORES];
int         g_scoreCount = 0;
WrongRecord g_wrongs[MAX_WRONGS];
int         g_wrongCount = 0;
int         g_timeLimit = DEFAULT_LIMIT;   /* 【报告代码④ 后台菜单与限时设置】每题限时全局配置 */

/* ---------- 通用工具函数 ---------- */

void TrimNewline(char *s) {
    int n;
    if (s == NULL) return;
    n = (int)strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) s[--n] = '\0';
}

void ClearStdin(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) { }
}

void ReplacePipe(char *s) {
    char *p;
    if (s == NULL) return;
    while ((p = strchr(s, '|')) != NULL) *p = ' ';
}

void PauseScreen(void) {
    printf("\n按回车键继续...");
    ClearStdin();
    getchar();
}

int ReadLine(const char *prompt, char *buf, int size) {
    if (prompt != NULL) printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) return 0;
    if (strchr(buf, '\n') == NULL) ClearStdin();
    TrimNewline(buf);
    ReplacePipe(buf);
    return 1;
}

int ReadIntInRange(const char *prompt, int min, int max) {
    char buf[64];
    int i, val;
    while (1) {
        if (!ReadLine(prompt, buf, sizeof(buf))) return min;
        if (buf[0] == '\0') {
            printf("输入不能为空，请重新输入（%d~%d）：\n", min, max);
            continue;
        }
        for (i = 0; buf[i] != '\0'; ++i) {
            if (!isdigit((unsigned char)buf[i])) break;
        }
        if (buf[i] != '\0') {
            printf("请输入纯数字（%d~%d）：\n", min, max);
            continue;
        }
        val = atoi(buf);
        if (val >= min && val <= max) return val;
        printf("超出范围，请输入 %d~%d 之间的整数：\n", min, max);
    }
}

/* 【报告代码② 数据结构与文件读写】竖线分隔文本解析工具 */
/* 把一行按 '|' 原地切分成最多 max 个字段，返回字段个数 */
static int SplitByPipe(char *line, char *field[], int max) {
    int n = 0;
    char *p = line;
    while (n < max) {
        field[n++] = p;
        p = strchr(p, '|');
        if (p == NULL) break;
        *p = '\0';
        p++;
    }
    return n;
}

/* 按固定行序读取 questions.dat 的一行 */
static int ReadField(FILE *fp, char *buf, int size) {
    if (fgets(buf, size, fp) == NULL) return 0;
    TrimNewline(buf);
    return 1;
}

/* ---------- 名称映射 ---------- */

const char *TypeName(int type) {
    if (type == TYPE_SINGLE) return "单选";
    if (type == TYPE_MULTI)  return "多选";
    if (type == TYPE_JUDGE)  return "判断";
    return "未知";
}

const char *CategoryName(int category) {
    static const char *name[CAT_COUNT + 1] = {
        "", "水", "大气", "土壤", "生态", "垃圾分类", "碳中和"
    };
    if (category >= 1 && category <= CAT_COUNT) return name[category];
    return "未知";
}

const char *DifficultyName(int difficulty) {
    if (difficulty == 1) return "简单";
    if (difficulty == 2) return "中等";
    if (difficulty == 3) return "困难";
    return "未知";
}

/* ---------- 链表与顺序表操作 ---------- */

/* 【报告代码② 数据结构与文件读写】题库按编号有序单链表插入与查询 */
void InsertQuestionSorted(Question *node) {
    Question *pre = NULL, *cur = g_qHead;
    if (node == NULL) return;
    node->next = NULL;
    while (cur != NULL && cur->id < node->id) {
        pre = cur;
        cur = cur->next;
    }
    node->next = cur;
    if (pre == NULL) g_qHead = node;
    else pre->next = node;
}

Question *FindQuestionById(int id) {
    Question *p = g_qHead;
    while (p != NULL) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

int FindUserById(const char *id) {
    int i;
    for (i = 0; i < g_userCount; ++i) {
        if (strcmp(g_users[i].id, id) == 0) return i;
    }
    return -1;
}

int NextQuestionId(void) {
    int maxId = 0;
    Question *p = g_qHead;
    while (p != NULL) {
        if (p->id > maxId) maxId = p->id;
        p = p->next;
    }
    return maxId + 1;
}

int CountQuestionsBy(int type, int category, int difficulty) {
    int cnt = 0;
    Question *p = g_qHead;
    while (p != NULL) {
        if ((type == 0 || p->type == type) &&
            (category == 0 || p->category == category) &&
            (difficulty == 0 || p->difficulty == difficulty)) cnt++;
        p = p->next;
    }
    return cnt;
}

void FreeQuestions(void) {
    Question *p = g_qHead;
    while (p != NULL) {
        Question *next = p->next;
        free(p);
        p = next;
    }
    g_qHead = NULL;
}

/* 定长字符串安全拷贝，保证结尾一定有 '\0' */
void SafeCopy(char *dst, const char *src, int size) {
    int i;
    if (dst == NULL || src == NULL || size <= 0) return;
    for (i = 0; i < size - 1 && src[i] != '\0'; ++i) dst[i] = src[i];
    dst[i] = '\0';
}

/* 【报告代码③ 题库维护与答案规范化】答案字符升序排序并去重，例如 "DBA" -> "ABD" */
void SortAnswerChars(char *s) {
    int n = (int)strlen(s);
    int i, j;
    for (i = 0; i < n; ++i) {
        for (j = 0; j < n - 1 - i; ++j) {
            if (s[j] > s[j + 1]) {
                char t = s[j]; s[j] = s[j + 1]; s[j + 1] = t;
            }
        }
    }
    for (i = 1; n > 0 && i < n; ) {
        if (s[i] == s[i - 1]) {
            for (j = i; j < n; ++j) s[j - 1] = s[j];
            n--;
        } else i++;
    }
    s[n] = '\0';
}

/* ---------- 文件保存 ---------- */
/* 【报告代码② 数据结构与文件读写】用户与题库持久化（SaveUsers / SaveQuestions） */

void SaveUsers(void) {
    FILE *fp = fopen(F_USERS, "w");
    int i;
    if (fp == NULL) { printf("错误：无法写入 %s\n", F_USERS); return; }
    for (i = 0; i < g_userCount; ++i) {
        fprintf(fp, "%s|%s|%s|%d|%s\n",
                g_users[i].id, g_users[i].name, g_users[i].group,
                g_users[i].role, g_users[i].password);
    }
    fclose(fp);
}

void SaveQuestions(void) {
    FILE *fp = fopen(F_QUESTIONS, "w");
    Question *p;
    if (fp == NULL) { printf("错误：无法写入 %s\n", F_QUESTIONS); return; }
    for (p = g_qHead; p != NULL; p = p->next) {
        int i;
        fprintf(fp, "[Q]\n%d\n%d\n%d\n%d\n%s\n",
                p->id, p->type, p->category, p->difficulty, p->stem);
        for (i = 0; i < 4; ++i) fprintf(fp, "%s\n", p->opt[i]);
        fprintf(fp, "%s\n%s\n[/Q]\n", p->answer, p->explain);
    }
    fclose(fp);
}

/* 【报告代码② 数据结构与文件读写】竖线分隔 UTF-8 文本持久化 */
void SaveScores(void) {
    FILE *fp = fopen(F_SCORES, "w");
    int i;
    if (fp == NULL) { printf("错误：无法写入 %s\n", F_SCORES); return; }
    for (i = 0; i < g_scoreCount; ++i) {
        ScoreRecord *s = &g_scores[i];
        fprintf(fp, "%s|%s|%s|%s|%.2f|%d|%d|%.2f|%d|%ld\n",
                s->matchId, s->id, s->name, s->group, s->totalScore,
                s->rightCount, s->totalCount, s->accuracy,
                s->totalUsedSec, (long)s->submitTime);
    }
    fclose(fp);
}

void SaveWrongs(void) {
    FILE *fp = fopen(F_WRONGS, "w");
    int i;
    if (fp == NULL) { printf("错误：无法写入 %s\n", F_WRONGS); return; }
    for (i = 0; i < g_wrongCount; ++i) {
        WrongRecord *w = &g_wrongs[i];
        fprintf(fp, "%s|%d|%s|%s|%d\n",
                w->id, w->qid, w->userAnswer, w->rightAnswer, w->timeout);
    }
    fclose(fp);
}

void DataSaveAll(void) {
    SaveUsers();
    SaveQuestions();
    SaveScores();
    SaveWrongs();
}

/* ---------- 文件加载 ---------- */
/* 【报告代码② 数据结构与文件读写】四类 data 目录下 .dat 文件读取与结构体还原 */

static void LoadUsers(void) {
    FILE *fp = fopen(F_USERS, "r");
    char line[512];
    if (fp == NULL) return;
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *f[8];
        int n;
        User u;
        TrimNewline(line);
        if (line[0] == '\0') continue;
        n = SplitByPipe(line, f, 8);
        if (n < 5 || g_userCount >= MAX_USERS) continue;
        memset(&u, 0, sizeof(u));
        SafeCopy(u.id, f[0], MAX_ID - 1);
        SafeCopy(u.name, f[1], MAX_NAME - 1);
        SafeCopy(u.group, f[2], MAX_GROUP - 1);
        u.role = atoi(f[3]);
        SafeCopy(u.password, f[4], MAX_PWD - 1);
        g_users[g_userCount++] = u;
    }
    fclose(fp);
}

static void LoadQuestions(void) {
    FILE *fp = fopen(F_QUESTIONS, "r");
    char line[1024];
    if (fp == NULL) return;
    while (fgets(line, sizeof(line), fp) != NULL) {
        Question *q;
        int i, ok = 1;
        TrimNewline(line);
        if (strcmp(line, "[Q]") != 0) continue;
        q = (Question *)calloc(1, sizeof(Question));
        if (q == NULL) break;
        if (!ReadField(fp, line, sizeof(line))) { ok = 0; } else q->id = atoi(line);
        if (ok && !ReadField(fp, line, sizeof(line))) { ok = 0; } else if (ok) q->type = atoi(line);
        if (ok && !ReadField(fp, line, sizeof(line))) { ok = 0; } else if (ok) q->category = atoi(line);
        if (ok && !ReadField(fp, line, sizeof(line))) { ok = 0; } else if (ok) q->difficulty = atoi(line);
        if (ok && !ReadField(fp, line, sizeof(line))) { ok = 0; } else if (ok) SafeCopy(q->stem, line, MAX_STEM - 1);
        for (i = 0; ok && i < 4; ++i) {
            if (!ReadField(fp, line, sizeof(line))) { ok = 0; break; }
            SafeCopy(q->opt[i], line, MAX_OPT - 1);
        }
        if (ok && !ReadField(fp, line, sizeof(line))) { ok = 0; } else if (ok) SafeCopy(q->answer, line, MAX_ANS - 1);
        if (ok && !ReadField(fp, line, sizeof(line))) { ok = 0; } else if (ok) SafeCopy(q->explain, line, MAX_EXPLAIN - 1);
        if (ok && !ReadField(fp, line, sizeof(line))) { ok = 0; }  /* [/Q] */
        if (ok) InsertQuestionSorted(q);
        else free(q);
        if (!ok) break;
    }
    fclose(fp);
}

static void LoadScores(void) {
    FILE *fp = fopen(F_SCORES, "r");
    char line[1024];
    if (fp == NULL) return;
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *f[12];
        int n;
        ScoreRecord s;
        TrimNewline(line);
        if (line[0] == '\0') continue;
        n = SplitByPipe(line, f, 12);
        if (n < 10 || g_scoreCount >= MAX_SCORES) continue;
        memset(&s, 0, sizeof(s));
        SafeCopy(s.matchId, f[0], sizeof(s.matchId) - 1);
        SafeCopy(s.id, f[1], MAX_ID - 1);
        SafeCopy(s.name, f[2], MAX_NAME - 1);
        SafeCopy(s.group, f[3], MAX_GROUP - 1);
        s.totalScore   = atof(f[4]);
        s.rightCount   = atoi(f[5]);
        s.totalCount   = atoi(f[6]);
        s.accuracy     = atof(f[7]);
        s.totalUsedSec = atoi(f[8]);
        s.submitTime   = (time_t)atol(f[9]);
        g_scores[g_scoreCount++] = s;
    }
    fclose(fp);
}

static void LoadWrongs(void) {
    FILE *fp = fopen(F_WRONGS, "r");
    char line[512];
    if (fp == NULL) return;
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *f[8];
        int n;
        WrongRecord w;
        TrimNewline(line);
        if (line[0] == '\0') continue;
        n = SplitByPipe(line, f, 8);
        if (n < 5 || g_wrongCount >= MAX_WRONGS) continue;
        memset(&w, 0, sizeof(w));
        SafeCopy(w.id, f[0], MAX_ID - 1);
        w.qid = atoi(f[1]);
        SafeCopy(w.userAnswer, f[2], MAX_ANS - 1);
        SafeCopy(w.rightAnswer, f[3], MAX_ANS - 1);
        w.timeout = atoi(f[4]);
        g_wrongs[g_wrongCount++] = w;
    }
    fclose(fp);
}

/* ---------- 内置环境知识样题（30 题，覆盖 6 类、3 题型、3 难度） ---------- */
/* 【报告代码⑩ 组卷算法测试与调参】内置 30 道样题作为组卷算法测试数据集 */

typedef struct {
    int type, category, difficulty;
    const char *stem;
    const char *opt[4];
    const char *answer;
    const char *explain;
} SampleQuestion;

static const SampleQuestion g_samples[] = {
    /* 水 */
    {1,1,1,"生活污水的“一级处理”主要采用哪种方法？",
     {"A. 生物法去除有机物","B. 物理法去除悬浮物","C. 化学法脱氮除磷","D. 深度过滤后直接饮用"},
     "B","一级处理以格栅、沉砂池、初沉池等物理法为主，主要去除悬浮物。"},
    {1,1,2,"活性污泥法中 MLSS 表示什么？",
     {"A. 生化需氧量","B. 混合液悬浮固体浓度","C. 化学需氧量","D. 溶解氧饱和度"},
     "B","MLSS 指混合液悬浮固体浓度，可大致反映曝气池中的微生物量。"},
    {1,1,3,"水体富营养化的主要限制性营养元素是？",
     {"A. 碳和氧","B. 氮和磷","C. 钾和钙","D. 铁和锰"},
     "B","氮、磷过量输入是富营养化的关键诱因，常导致藻类大量繁殖。"},
    {2,1,2,"下列属于污水物理处理法的有？",
     {"A. 格栅","B. 沉淀","C. 气浮","D. 活性污泥法"},
     "ABC","格栅、沉淀、气浮均属物理法；活性污泥法属于生物处理法。"},
    {3,1,1,"工业废水必须处理达到排放标准后方可排放。",
     {"A. 正确","B. 错误"},"A","达标排放是水污染防治的基本要求。"},

    /* 大气 */
    {1,2,1,"PM2.5 是指空气动力学当量直径不大于多少的颗粒物？",
     {"A. 2.5 毫米","B. 2.5 微米","C. 25 微米","D. 0.25 微米"},
     "B","PM2.5 即细颗粒物，当量直径小于等于 2.5 微米。"},
    {1,2,2,"酸雨的主要成因污染物是？",
     {"A. 二氧化碳和甲烷","B. 二氧化硫和氮氧化物","C. 一氧化碳和臭氧","D. 氨气和氢气"},
     "B","二氧化硫与氮氧化物在大气中转化为硫酸、硝酸，是酸雨主要成因。"},
    {1,2,3,"光化学烟雾形成的主要一次污染物是？",
     {"A. 氮氧化物和碳氢化合物","B. 二氧化硫和烟尘","C. 二氧化碳和水汽","D. 甲烷和氮气"},
     "A","氮氧化物与挥发性有机物在阳光照射下发生光化学反应生成二次污染物。"},
    {2,2,2,"下列属于温室气体的有？",
     {"A. 二氧化碳","B. 甲烷","C. 氧化亚氮","D. 氧气"},
     "ABC","二氧化碳、甲烷、氧化亚氮均为温室气体；氧气不是。"},
    {3,2,1,"平流层臭氧层破坏与氟氯烃（CFCs）等物质的排放有关。",
     {"A. 正确","B. 错误"},"A","氟氯烃在平流层分解释放氯自由基，会催化破坏臭氧。"},

    /* 土壤 */
    {1,3,1,"下列哪项是土壤重金属污染的常见来源？",
     {"A. 施用腐熟有机肥","B. 矿山开采与冶炼","C. 种植绿肥作物","D. 雨水自然降落"},
     "B","矿山开采、冶炼和含重金属废水灌溉是土壤重金属污染的重要来源。"},
    {1,3,2,"土壤 pH 值明显下降通常表明土壤发生了？",
     {"A. 盐碱化","B. 酸化","C. 板结","D. 沙漠化"},
     "B","pH 下降表示氢离子浓度升高，即土壤酸化。"},
    {1,3,3,"植物修复技术主要利用植物的何种作用处理污染土壤？",
     {"A. 吸收富集与降解","B. 单纯遮蔽地表","C. 提高地下水位","D. 增加土壤砂粒含量"},
     "A","植物修复通过植物吸收、富集、转运或根际降解来去除或固定污染物。"},
    {2,3,2,"下列属于土壤污染修复技术的有？",
     {"A. 客土置换","B. 化学淋洗","C. 微生物修复","D. 未经处理直接翻耕"},
     "ABC","客土、淋洗、生物修复均为常用技术；直接翻耕不能消除污染。"},
    {3,3,1,"过量施用化肥可能造成土壤板结并加剧水体污染。",
     {"A. 正确","B. 错误"},"A","过量施肥会破坏土壤结构，氮磷随径流流失还会污染水体。"},

    /* 生态 */
    {1,4,1,"一个完整的生态系统通常包括？",
     {"A. 仅有动物和植物","B. 生物成分与非生物环境","C. 仅有生产者","D. 仅有微生物"},
     "B","生态系统由生物群落与非生物环境共同组成。"},
    {1,4,2,"生态系统中能量沿食物链传递的效率一般约为？",
     {"A. 1%~2%","B. 10%~20%","C. 50%~60%","D. 90%以上"},
     "B","相邻营养级间能量传递效率通常约为 10%~20%，其余以热能散失。"},
    {1,4,3,"生物多样性通常包含的三个层次是？",
     {"A. 基因、物种、生态系统多样性","B. 细胞、组织、器官多样性",
      "C. 森林、草原、湿地多样性","D. 生产者、消费者、分解者多样性"},
     "A","生物多样性包括遗传（基因）、物种和生态系统三个层次。"},
    {2,4,2,"下列属于可再生能源的有？",
     {"A. 太阳能","B. 风能","C. 合理经营下的森林生物质","D. 煤炭"},
     "ABC","煤炭属于不可再生化石能源；前三项可自然补充。"},
    {3,4,1,"外来物种入侵可能破坏本地生态系统的平衡。",
     {"A. 正确","B. 错误"},"A","外来物种缺少天敌时可能大量繁殖，挤压本地物种生存空间。"},

    /* 垃圾分类 */
    {1,5,1,"废铅酸蓄电池应归入哪一类生活垃圾？",
     {"A. 可回收物","B. 有害垃圾","C. 厨余垃圾","D. 其他垃圾"},
     "B","废铅酸蓄电池含铅和电解液，属于有害垃圾，需专门回收处理。"},
    {1,5,2,"厨余垃圾资源化利用的常用方式是？",
     {"A. 堆肥或厌氧发酵","B. 直接露天堆放","C. 混入可回收物","D. 未经处理直接填埋"},
     "A","易腐厨余垃圾可通过好氧堆肥或厌氧发酵转化为肥料或沼气。"},
    {1,5,3,"我国生活垃圾分类通常划分为哪四类？",
     {"A. 可回收物、有害垃圾、厨余垃圾、其他垃圾",
      "B. 干垃圾、湿垃圾、金属垃圾、塑料垃圾",
      "C. 工业垃圾、建筑垃圾、医疗垃圾、生活垃圾",
      "D. 可降解、不可降解、重金属、有机物"},
     "A","现行常用四分类为可回收物、有害垃圾、厨余垃圾和其他垃圾。"},
    {2,5,2,"下列属于可回收物的有？",
     {"A. 废纸张","B. 塑料饮料瓶","C. 玻璃瓶","D. 用过的餐巾纸"},
     "ABC","用过的餐巾纸受污染且纤维短，通常归入其他垃圾。"},
    {3,5,1,"按多数城市分类标准，猪大骨属于其他垃圾而非厨余垃圾。",
     {"A. 正确","B. 错误"},"A","大骨质地坚硬难降解，多数城市将其归入其他垃圾。"},

    /* 碳中和 */
    {1,6,1,"“碳中和”的基本含义是？",
     {"A. 完全停止一切能源消耗","B. 通过减排与碳汇抵消实现净排放为零",
      "C. 只植树不减排","D. 仅减少工业用水"},
     "B","碳中和强调减排与碳汇（或碳抵消）相结合，使净温室气体排放为零。"},
    {1,6,2,"我国提出的“双碳”目标中，二氧化碳排放力争于何时达到峰值？",
     {"A. 2025 年前","B. 2030 年前","C. 2040 年前","D. 2050 年前"},
     "B","我国提出力争 2030 年前实现碳达峰、2060 年前实现碳中和。"},
    {1,6,3,"下列关于“碳汇”的说法正确的是？",
     {"A. 指向大气释放二氧化碳的过程","B. 森林、海洋等吸收并储存二氧化碳的过程或机制",
      "C. 仅指化石燃料燃烧","D. 与温室气体无关"},
     "B","碳汇是从大气中清除并固定二氧化碳的过程、活动或机制。"},
    {2,6,2,"下列有助于实现碳中和的措施有？",
     {"A. 发展可再生能源","B. 提高能源利用效率","C. 植树造林增加碳汇","D. 扩大燃煤发电规模"},
     "ABC","扩大燃煤发电会增加碳排放，与碳中和目标相悖。"},
    {3,6,1,"碳达峰是指二氧化碳排放量达到峰值后进入平台期并逐步下降。",
     {"A. 正确","B. 错误"},"A","碳达峰指排放量由增转降的历史拐点。"}
};

static void InitSampleQuestions(void) {
    int i;
    int total = (int)(sizeof(g_samples) / sizeof(g_samples[0]));
    for (i = 0; i < total; ++i) {
        Question *q = (Question *)calloc(1, sizeof(Question));
        int j;
        if (q == NULL) break;
        q->id = NextQuestionId();
        q->type = g_samples[i].type;
        q->category = g_samples[i].category;
        q->difficulty = g_samples[i].difficulty;
        SafeCopy(q->stem, g_samples[i].stem, MAX_STEM - 1);
        for (j = 0; j < 4; ++j) SafeCopy(q->opt[j], g_samples[i].opt[j], MAX_OPT - 1);
        SafeCopy(q->answer, g_samples[i].answer, MAX_ANS - 1);
        SafeCopy(q->explain, g_samples[i].explain, MAX_EXPLAIN - 1);
        InsertQuestionSorted(q);
    }
}

/* ---------- 初始化入口 ---------- */
/* 【报告代码② 数据结构与文件读写】DataReload / DataInit：加载磁盘数据并初始化默认管理员与样题 */
/* 从磁盘重新载入全部数据，避免多窗口或外部改动导致视图读到旧内存 */
void DataReload(void) {
    FreeQuestions();
    g_userCount = 0;
    g_scoreCount = 0;
    g_wrongCount = 0;
    LoadUsers();
    LoadQuestions();
    LoadScores();
    LoadWrongs();
}

void DataInit(void) {
    MKDIR(DIR_DATA);           /* 目录已存在时忽略返回值 */
    LoadUsers();
    LoadQuestions();
    LoadScores();
    LoadWrongs();

    if (g_userCount == 0) {
        User admin;
        memset(&admin, 0, sizeof(admin));
        strcpy(admin.id, "admin");
        strcpy(admin.name, "系统管理员");
        strcpy(admin.group, "管理组");
        admin.role = ROLE_ADMIN;
        strcpy(admin.password, "123456");
        g_users[g_userCount++] = admin;
        SaveUsers();
        printf("[初始化] 已创建默认管理员：admin / 123456\n");
    }
    if (g_qHead == NULL) {
        InitSampleQuestions();
        SaveQuestions();
        printf("[初始化] 已写入 %d 道环境知识样题\n", CountQuestionsBy(0, 0, 0));
    }
}
