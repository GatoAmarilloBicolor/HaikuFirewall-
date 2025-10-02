#ifndef __PATCHER_H__
#define __PATCHER_H__

#include <OS.h>
#include <SupportDefs.h>

#if !defined(_kern_dup_foreign)
extern int _kern_dup_foreign(team_id teamFrom, team_id teamTo, int filDes, int openMode);
#endif /* !defined(_kern_dup_foreign) */

#endif /* __PATCHER_H__ */

