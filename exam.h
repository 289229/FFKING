/* exam.h —— 随机组卷、限时答题与自动判分 */
#ifndef ENV_QUIZ_EXAM_H
#define ENV_QUIZ_EXAM_H

/* 【报告代码⑨ 随机组卷、限时答题与判分计分】组卷、判分与竞赛入口声明 */
int    MakePaper(int paper[]);
double GradeOne(const Question *q, const char *ans, int *correct);
void   StartExam(const User *u);

/* 【报告代码① 总体架构与接口设计】UI 无关的纯逻辑接口 */
int    SaveScoreRecord(const ScoreRecord *s); /* 1 成功保存，0 记录已满 */

#endif
