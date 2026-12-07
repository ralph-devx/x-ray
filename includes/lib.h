/******************************//*!
 * \file
 * \brief	Описание
 * \author
 * \date	Создан: 
 * \date	Изменён:
 */

#ifndef _LIB_H
#define _LIB_H
#include <dirent.h>

/*
 *	Macros definition
 */


/*
 *	Type declaration
 */


/*
 *	Data declaration
 */

struct f_status {
	char		name[30];
	int			pid;
	int			ppid;
	char		state[30];
	int			threads;
	// memory:
	int			vm_size;
	int			vm_rss;
	int			vm_stk;
};


/*
 *	Function declaration
 */

#ifdef __cplusplus
extern "C" {
#endif
	const char	*get_dt_type(int);
	void		get_value(const char*, const char*, void*, const char*);
	int			get_status(struct f_status*, char*);
	void		print_info(struct f_status*);
	void		proc_descriptors(char*);
	void		proc_maps(char*);
	void		proc_threads(char*);
#ifdef __cplusplus
}
#endif

#endif /* _LIB_H */