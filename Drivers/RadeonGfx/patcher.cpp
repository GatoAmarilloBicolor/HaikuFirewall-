#include "patcher.h"

#if !defined(_kern_dup_foreign)
#include <fs/fd.h>
int _kern_dup_foreign(team_id from, team_id to, int fd, int mode)
{
	(void)to; // unused
	(void)mode; // unused
	return dup_foreign_fd(from, fd, true);
}
#endif /* !defined(_kern_dup_foreign) */

