/* wrong.h —— 错题本保存与赛后复盘 */
#ifndef ENV_QUIZ_WRONG_H
#define ENV_QUIZ_WRONG_H

/* 【报告代码⑧ 错题复盘】错题记录与回顾接口 */
void AddWrongRecord(const char *id, int qid, const char *userAnswer,
                    const char *rightAnswer, int timeout);
void ReviewWrong(const char *id);

/* 【报告代码① 总体架构与接口设计】UI 无关的纯逻辑接口 */
int  ClearWrongsByUser(const char *id);

#endif
