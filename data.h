/* data.h —— 全局数据类型、常量与数据文件读写接口（纯 C 语言） */
#ifndef ENV_QUIZ_DATA_H
#define ENV_QUIZ_DATA_H

#include <stdio.h>
#include <time.h>

/* 【报告代码② 数据结构与文件读写】容量常量、组卷配额、数据文件路径与枚举定义 */
#define MAX_ID        32
#define MAX_NAME      32
#define MAX_GROUP     32
#define MAX_PWD       32
#define MAX_STEM      512
#define MAX_OPT       200
#define MAX_EXPLAIN   512
#define MAX_ANS       16
#define MAX_USERS     500
#define MAX_SCORES    2000
#define MAX_WRONGS    5000
/* 【报告代码⑩ 组卷算法测试与调参】试卷容量、题型配额与默认限时参数 */
#define MAX_PAPER     50

#define EXAM_COUNT    10     /* 每场试卷题目总数 */
#define Q_SINGLE      5      /* 单选题配额 */
#define Q_MULTI       3      /* 多选题配额 */
#define Q_JUDGE       2      /* 判断题配额 */
#define DEFAULT_LIMIT 20     /* 【报告代码④ 后台菜单与限时设置】每题默认限时（秒） */

#define DIR_DATA      "data"
#define F_USERS       "data/users.dat"
#define F_QUESTIONS   "data/questions.dat"
#define F_SCORES      "data/scores.dat"
#define F_WRONGS      "data/wrongbook.dat"
#define F_EXPORT      "data/scores_export.csv"

enum { ROLE_PLAYER = 0, ROLE_ADMIN = 1 };
enum { TYPE_SINGLE = 1, TYPE_MULTI = 2, TYPE_JUDGE = 3 };
enum { CAT_WATER = 1, CAT_AIR, CAT_SOIL, CAT_ECO, CAT_WASTE, CAT_CARBON, CAT_COUNT = 6 };
enum { DIFF_EASY = 1, DIFF_MID, DIFF_HARD };

/* 【报告代码② 数据结构与文件读写】核心数据结构定义 */
/* 用户记录 */
typedef struct {
    char id[MAX_ID];
    char name[MAX_NAME];
    char group[MAX_GROUP];
    int  role;                 /* 0 选手，1 管理员 */
    char password[MAX_PWD];
} User;

/* 题目记录：next 指针构成单链表 */
typedef struct Question {
    int  id;
    int  type;                 /* 1 单选 2 多选 3 判断 */
    int  category;             /* 1~6 对应六大环境类别 */
    int  difficulty;           /* 1 简单 2 中等 3 困难 */
    char stem[MAX_STEM];
    char opt[4][MAX_OPT];      /* A/B/C/D 四个选项 */
    char answer[MAX_ANS];      /* 如 "B"、"ABC"、"A" */
    char explain[MAX_EXPLAIN];
    struct Question *next;
} Question;

/* 单场单题作答记录 */
typedef struct {
    int  qid;
    char userAnswer[MAX_ANS];
    char rightAnswer[MAX_ANS];
    double score;
    int  usedSec;
    int  timeout;
} AnswerRecord;

/* 成绩记录 */
typedef struct {
    char matchId[32];
    char id[MAX_ID];
    char name[MAX_NAME];
    char group[MAX_GROUP];
    time_t submitTime;
    double totalScore;
    int  rightCount;
    int  totalCount;
    double accuracy;           /* 答对率，百分数 */
    int  totalUsedSec;
} ScoreRecord;

/* 错题记录 */
typedef struct {
    char id[MAX_ID];
    int  qid;
    char userAnswer[MAX_ANS];
    char rightAnswer[MAX_ANS];
    int  timeout;
} WrongRecord;

/* 【报告代码② 数据结构与文件读写】全局数据声明（定义在 data.c） */
/* 全局数据（定义在 data.c） */
extern User        g_users[MAX_USERS];
extern int         g_userCount;
extern Question   *g_qHead;
extern ScoreRecord g_scores[MAX_SCORES];
extern int         g_scoreCount;
extern WrongRecord g_wrongs[MAX_WRONGS];
extern int         g_wrongCount;
extern int         g_timeLimit;

/* 初始化与持久化 */
void DataInit(void);
void DataReload(void);
void DataSaveAll(void);
void SaveUsers(void);
void SaveQuestions(void);
void SaveScores(void);
void SaveWrongs(void);
void FreeQuestions(void);
void InsertQuestionSorted(Question *node);

/* 查询辅助 */
int       FindUserById(const char *id);
Question *FindQuestionById(int id);
int       NextQuestionId(void);
int       CountQuestionsBy(int type, int category, int difficulty); /* 0 表示不限 */
const char *TypeName(int type);
const char *CategoryName(int category);
const char *DifficultyName(int difficulty);

/* 通用输入与字符串工具 */
void TrimNewline(char *s);
void ClearStdin(void);
int  ReadLine(const char *prompt, char *buf, int size);
int  ReadIntInRange(const char *prompt, int min, int max);
void ReplacePipe(char *s);
void SafeCopy(char *dst, const char *src, int size);
void SortAnswerChars(char *s);
void PauseScreen(void);

#endif
