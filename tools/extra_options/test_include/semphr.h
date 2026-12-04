#ifndef TEST_SEMPHR_H
#define TEST_SEMPHR_H
static inline SemaphoreHandle_t xSemaphoreCreateRecursiveMutexStatic(StaticSemaphore_t *s) { return s; }
static inline int xSemaphoreTakeRecursive(SemaphoreHandle_t s, int timeout) { (void)s; (void)timeout; return 1; }
static inline int xSemaphoreGiveRecursive(SemaphoreHandle_t s) { (void)s; return 1; }
#endif
