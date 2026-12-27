/* score.h —— 排行榜、成绩统计与导出 */
#ifndef ENV_QUIZ_SCORE_H
#define ENV_QUIZ_SCORE_H

/* 【报告代码⑦ 排行榜统计】控制台排行榜、个人成绩与历史统计接口 */
void ShowRank(const ScoreRecord s[], int count);
void ShowScoreByUser(const char *id);
void ShowHistory(void);
void ExportCSV(void);

/* 【报告代码① 总体架构与接口设计】UI 无关的纯逻辑接口 */
int  SortScores(const ScoreRecord s[], int count, ScoreRecord *out); /* 返回条数 */
int  ExportCSVFile(void);                                           /* 返回导出条数，-1 失败 */

#endif
