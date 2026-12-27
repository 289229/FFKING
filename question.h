/* question.h —— 题库管理与题目显示 */
#ifndef ENV_QUIZ_QUESTION_H
#define ENV_QUIZ_QUESTION_H

/* 【报告代码③ 题库维护与答案规范化】题库管理与答案处理接口 */
void QuestionMenu(void);
void ShowQuestionsByCategory(void);
void PrintQuestion(const Question *q, int showAnswer);
void NormalizeAnswer(char *ans);
int  ValidAnswer(int type, char *ans);

/* 【报告代码① 总体架构与接口设计】UI 无关的纯逻辑接口（与控制台共用） */
double QuestionFullScore(const Question *q);
int  QuestionAdd(int type, int category, int difficulty, const char *stem,
                 const char *opt0, const char *opt1, const char *opt2, const char *opt3,
                 const char *answer, const char *explain, char *err, int errSize);
int  QuestionModify(int id, int type, int category, int difficulty, const char *stem,
                    const char *opt0, const char *opt1, const char *opt2, const char *opt3,
                    const char *answer, const char *explain, char *err, int errSize);
int  QuestionDelete(int id, char *err, int errSize);

#endif
