 /* auth.h —— 用户注册、登录与身份管理 */
#ifndef ENV_QUIZ_AUTH_H
#define ENV_QUIZ_AUTH_H

/* 【报告代码⑥ 注册登录与用户管理】控制台注册/登录与用户管理接口 */
/* 控制台版本接口 */
int  Register(void);        /* 返回 1 成功，0 失败 */
int  Login(User *out);      /* 返回 ROLE_PLAYER / ROLE_ADMIN，-1 失败 */
void ManageUsers(void);     /* 管理员：查看、删除选手、重置密码 */

/* 【报告代码① 总体架构与接口设计】UI 无关的纯逻辑接口（GUI 与控制台共用） */
int  AuthLogin(const char *id, const char *pwd, User *out); /* ROLE_PLAYER / ROLE_ADMIN，-1 失败 */
int  AuthRegister(const char *id, const char *name, const char *group,
                  const char *pwd, char *err, int errSize); /* 1 成功，0 失败，err 返回原因 */
int  AuthDeletePlayer(const char *id, char *err, int errSize);
int  AuthResetPassword(const char *id, const char *pwd, char *err, int errSize);

#endif
