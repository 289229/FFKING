/* score.c —— 快速排序排行榜、成绩统计与 CSV 导出 */
#include "data.h"
#include "score.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

/* 【报告代码⑦ 排行榜统计】排名比较与手写快速排序：总分降序、用时升序、学号升序 */
/* 排名比较：总分降序 -> 总用时升序 -> 学号升序 */
static int BetterScore(const ScoreRecord *a, const ScoreRecord *b) {
    if (fabs(a->totalScore - b->totalScore) > 1e-6)
        return a->totalScore > b->totalScore;
    if (a->totalUsedSec != b->totalUsedSec)
        return a->totalUsedSec < b->totalUsedSec;
    return strcmp(a->id, b->id) < 0;
}

/* 手写快速排序（数据结构课程重点算法） */
static void QuickSortScores(ScoreRecord s[], int left, int right) {
    if (left >= right) return;
    {
        ScoreRecord key = s[left];
        int i = left, j = right;
        while (i < j) {
            while (i < j && !BetterScore(&s[j], &key)) j--;
            if (i < j) s[i++] = s[j];
            while (i < j && BetterScore(&s[i], &key)) i++;
            if (i < j) s[j--] = s[i];
        }
        s[i] = key;
        QuickSortScores(s, left, i - 1);
        QuickSortScores(s, i + 1, right);
    }
}

/* 【报告代码⑦ 排行榜统计】控制台排行榜输出与平均总分/答对率/用时统计 */
void ShowRank(const ScoreRecord s[], int count) {
    ScoreRecord *tmp;
    int i;
    double sumTime = 0, sumAcc = 0, sumScore = 0;
    if (count <= 0) {
        printf("暂无成绩记录。\n");
        return;
    }
    tmp = (ScoreRecord *)malloc(sizeof(ScoreRecord) * count);
    if (tmp == NULL) { printf("内存不足，无法显示排行榜。\n"); return; }
    for (i = 0; i < count; ++i) tmp[i] = s[i];
    QuickSortScores(tmp, 0, count - 1);

    printf("\n===== 实时排行榜（共 %d 条成绩）=====\n", count);
    printf("名次 | 学号 | 姓名 | 组别 | 总分 | 答对率 | 总用时\n");
    for (i = 0; i < count; ++i) {
        printf("%-4d | %s | %s | %s | %.2f | %.1f%% | %ds\n",
               i + 1, tmp[i].id, tmp[i].name, tmp[i].group,
               tmp[i].totalScore, tmp[i].accuracy, tmp[i].totalUsedSec);
        sumScore += tmp[i].totalScore;
        sumTime  += tmp[i].totalUsedSec;
        sumAcc   += tmp[i].accuracy;
    }
    printf("平均总分：%.2f  平均答对率：%.1f%%  平均用时：%.1f 秒\n",
           sumScore / count, sumAcc / count, (double)sumTime / count);
    free(tmp);
}

/* 【报告代码⑦ 排行榜统计】个人成绩查询、历史成绩筛选与最高分/平均统计 */
void ShowScoreByUser(const char *id) {
    int i, cnt = 0;
    double best = -1.0;
    printf("\n===== 个人成绩查询：%s =====\n", id);
    for (i = g_scoreCount - 1; i >= 0; --i) {
        if (strcmp(g_scores[i].id, id) == 0) {
            char timeBuf[32];
            struct tm *tmInfo = localtime(&g_scores[i].submitTime);
            if (tmInfo) strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", tmInfo);
            else strcpy(timeBuf, "未知时间");
            printf("场次 %s | 总分 %.2f | 答对 %d/%d | 答对率 %.1f%% | 用时 %d 秒 | %s\n",
                   g_scores[i].matchId, g_scores[i].totalScore,
                   g_scores[i].rightCount, g_scores[i].totalCount,
                   g_scores[i].accuracy, g_scores[i].totalUsedSec, timeBuf);
            if (g_scores[i].totalScore > best) best = g_scores[i].totalScore;
            cnt++;
        }
    }
    if (cnt == 0) printf("该选手暂无竞赛成绩。\n");
    else printf("共 %d 次参赛记录，最高分：%.2f\n", cnt, best);
}

void ShowHistory(void) {
    char key[MAX_NAME];
    int i, cnt = 0;
    double sumScore = 0, sumAcc = 0;
    int sumTime = 0;
    printf("\n===== 历史竞赛记录 =====\n");
    ReadLine("输入学号或组别筛选（直接回车查看全部）：", key, sizeof(key));
    for (i = 0; i < g_scoreCount; ++i) {
        if (key[0] != '\0' &&
            strcmp(g_scores[i].id, key) != 0 &&
            strcmp(g_scores[i].group, key) != 0) continue;
        printf("%s | %s | %s | %s | 总分 %.2f | 答对 %d/%d | 用时 %d 秒\n",
               g_scores[i].matchId, g_scores[i].id, g_scores[i].name,
               g_scores[i].group, g_scores[i].totalScore,
               g_scores[i].rightCount, g_scores[i].totalCount,
               g_scores[i].totalUsedSec);
        sumScore += g_scores[i].totalScore;
        sumAcc   += g_scores[i].accuracy;
        sumTime  += g_scores[i].totalUsedSec;
        cnt++;
    }
    if (cnt == 0) printf("没有符合条件的成绩记录。\n");
    else printf("共 %d 条记录，平均总分 %.2f，平均答对率 %.1f%%，平均用时 %.1f 秒\n",
                cnt, sumScore / cnt, sumAcc / cnt, (double)sumTime / cnt);
    ShowRank(g_scores, g_scoreCount);
}

int ExportCSVFile(void) {
    FILE *fp;
    int i;
    if (g_scoreCount == 0) return 0;
    fp = fopen(F_EXPORT, "wb");
    if (fp == NULL) return -1;
    /* 写入 UTF-8 BOM，方便 Excel 直接识别中文 */
    fputc(0xEF, fp); fputc(0xBB, fp); fputc(0xBF, fp);
    fprintf(fp, "比赛编号,学号,姓名,组别,总分,答对数,总题数,答对率(%%),总用时(秒),提交时间\n");
    for (i = 0; i < g_scoreCount; ++i) {
        char timeBuf[32];
        struct tm *tmInfo = localtime(&g_scores[i].submitTime);
        if (tmInfo) strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", tmInfo);
        else strcpy(timeBuf, "未知时间");
        fprintf(fp, "%s,%s,%s,%s,%.2f,%d,%d,%.1f,%d,%s\n",
                g_scores[i].matchId, g_scores[i].id, g_scores[i].name,
                g_scores[i].group, g_scores[i].totalScore,
                g_scores[i].rightCount, g_scores[i].totalCount,
                g_scores[i].accuracy, g_scores[i].totalUsedSec, timeBuf);
    }
    fclose(fp);
    return g_scoreCount;
}

void ExportCSV(void) {
    int n = ExportCSVFile();
    if (n < 0) printf("导出失败：无法创建 %s\n", F_EXPORT);
    else if (n == 0) printf("暂无成绩可导出。\n");
    else printf("已导出 %d 条成绩到 %s\n", n, F_EXPORT);
}

/* 【报告代码⑦ 排行榜统计】GUI 排行榜排序接口，返回按名次排序后的条数 */
/* 返回按名次排序后的成绩副本条数；out 需至少可容纳 count 条 */
int SortScores(const ScoreRecord s[], int count, ScoreRecord *out) {
    int i;
    if (s == NULL || out == NULL || count <= 0) return 0;
    for (i = 0; i < count; ++i) out[i] = s[i];
    QuickSortScores(out, 0, count - 1);
    return count;
}
