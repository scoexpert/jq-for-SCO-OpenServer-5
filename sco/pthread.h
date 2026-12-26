/* pthread.h for jq on SCO OpenServer 5, which has no threads. jq uses thread-specific data and
 * once-only initialisation in three files, each with keys of its own; in a program with one thread they are a
 * pointer and a flag. There is no pthread_create: nothing can start a second thread. */
#ifndef SCO_JQ_PTHREAD_H
#define SCO_JQ_PTHREAD_H
#include <stdlib.h>
#include <errno.h>
typedef struct { void *value; } *pthread_key_t;
typedef int pthread_once_t;
#define PTHREAD_ONCE_INIT 0
static inline int pthread_key_create(pthread_key_t *key, void (*destructor)(void *))
{
	(void)destructor;	/* run when a thread ends; the main thread's data is freed by jq's own atexit handlers */
	*key = calloc(1, sizeof **key);
	return *key ? 0 : ENOMEM;
}
static inline void *pthread_getspecific(pthread_key_t key) { return key->value; }
static inline int pthread_setspecific(pthread_key_t key, const void *value) { key->value = (void *)value; return 0; }
static inline int pthread_once(pthread_once_t *once, void (*init)(void))
{
	if (!*once) { *once = 1; init(); }
	return 0;
}
#endif
